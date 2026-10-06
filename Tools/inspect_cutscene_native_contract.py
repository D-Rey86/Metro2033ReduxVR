"""Offline instruction inventory; image-layout dump offsets are RVAs, not PE raw offsets."""
from pathlib import Path
import argparse,bisect,hashlib,json,struct
import capstone,pefile

def main():
    p=argparse.ArgumentParser();p.add_argument('--dump',required=True);p.add_argument('--output',required=True)
    args=p.parse_args();data=Path(args.dump).read_bytes();pe=pefile.PE(data=data,fast_load=True)
    sections={s.Name.rstrip(b'\0').decode():s for s in pe.sections}
    text=sections['.text'];pdata=sections['.pdata']
    functions=[struct.unpack_from('<III',data,o) for o in range(pdata.VirtualAddress,pdata.VirtualAddress+pdata.Misc_VirtualSize-11,12)]
    functions=[f for f in functions if f[0] and f[0]<f[1]];starts=[f[0] for f in functions]
    assert starts==sorted(starts)
    dis=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_64);dis.detail=True
    fields=(0xf78,0xf90,0x15d0,0x15d2,0x1850)
    candidates=set()
    for field in fields:
        needle=struct.pack('<I',field);pos=text.VirtualAddress
        while True:
            pos=data.find(needle,pos,text.VirtualAddress+text.Misc_VirtualSize)
            if pos<0:break
            n=bisect.bisect_right(starts,pos)-1
            if n>=0 and functions[n][0]<=pos<functions[n][1]:candidates.add(n)
            pos+=4
    out=Path(args.output);out.mkdir(parents=True,exist_ok=True);records=[]
    for n in sorted(candidates):
        begin,end,unwind=functions[n];ins=list(dis.disasm(data[begin:end],begin));hits=[]
        for i,x in enumerate(ins):
            for op in x.operands:
                if op.type==capstone.x86.X86_OP_MEM and op.mem.disp in fields:
                    hits.append({'rva':hex(x.address),'field':hex(op.mem.disp),'base':x.reg_name(op.mem.base),'index':x.reg_name(op.mem.index),'access':op.access,'instruction':x.mnemonic+' '+x.op_str})
        if not hits:continue
        name=f'{begin:08x}.asm';(out/name).write_text('\n'.join(f'{x.address:08x} {x.mnemonic:8s} {x.op_str}' for x in ins)+'\n')
        records.append({'begin':hex(begin),'end':hex(end),'file':name,'hits':hits})
    receipt={'dump':str(Path(args.dump)),'dumpSha256':hashlib.sha256(data).hexdigest(),'imageBaseHeader':hex(pe.OPTIONAL_HEADER.ImageBase),'addressing':'memory-layout dump indexed by RVA','functionCount':len(functions),'candidateCount':len(candidates),'records':records}
    (out/'field-xrefs.json').write_text(json.dumps(receipt,indent=2))
    for r in records:
        print(r['begin'],[(h['field'],h['access'],h['instruction']) for h in r['hits']])
if __name__=='__main__':main()
