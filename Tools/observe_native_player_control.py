"""Bounded, read-only Metro control-layer/look-target sampler. Does not inject code or input."""
import argparse,ctypes as c,json,struct,time
from ctypes import wintypes as w
from pathlib import Path

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--pid',type=int);ap.add_argument('--base',type=lambda x:int(x,0))
    ap.add_argument('--wait-for-game',type=float,default=0)
    ap.add_argument('--output',required=True);ap.add_argument('--seconds',type=float,default=300);args=ap.parse_args()
    assert 0<args.seconds<=1800
    k=c.WinDLL('kernel32',use_last_error=True)
    k.OpenProcess.argtypes=[w.DWORD,w.BOOL,w.DWORD];k.OpenProcess.restype=w.HANDLE
    k.ReadProcessMemory.argtypes=[w.HANDLE,c.c_void_p,c.c_void_p,c.c_size_t,c.POINTER(c.c_size_t)]
    k.CloseHandle.argtypes=[w.HANDLE];k.GetTickCount64.restype=c.c_uint64
    if args.wait_for_game:
        assert 0<args.wait_for_game<=900 and args.pid is None and args.base is None
        # Toolhelp is used only while waiting/attaching, never in the sample loop.
        class Process(c.Structure):
            _fields_=[('size',w.DWORD),('usage',w.DWORD),('pid',w.DWORD),('heap',c.c_size_t),('module',w.DWORD),('threads',w.DWORD),('parent',w.DWORD),('priority',w.LONG),('flags',w.DWORD),('name',w.WCHAR*260)]
        class Module(c.Structure):
            _fields_=[('size',w.DWORD),('id',w.DWORD),('pid',w.DWORD),('globalUsage',w.DWORD),('usage',w.DWORD),('base',c.c_void_p),('bytes',w.DWORD),('handle',w.HMODULE),('name',w.WCHAR*256),('path',w.WCHAR*260)]
        k.CreateToolhelp32Snapshot.argtypes=[w.DWORD,w.DWORD];k.CreateToolhelp32Snapshot.restype=w.HANDLE
        for fn,typ in (('Process32FirstW',Process),('Process32NextW',Process),('Module32FirstW',Module),('Module32NextW',Module)):
            getattr(k,fn).argtypes=[w.HANDLE,c.POINTER(typ)];getattr(k,fn).restype=w.BOOL
        deadline=time.monotonic()+args.wait_for_game
        print('Read-only diagnostics waiting for Metro; will not launch it or SteamVR.',flush=True)
        while time.monotonic()<deadline:
            snap=k.CreateToolhelp32Snapshot(2,0);entry=Process();entry.size=c.sizeof(entry);matches=[]
            try:
                ok=k.Process32FirstW(snap,c.byref(entry))
                while ok:
                    if entry.name.lower()=='metro.exe':matches.append(entry.pid)
                    ok=k.Process32NextW(snap,c.byref(entry))
            finally:k.CloseHandle(snap)
            assert len(matches)<=1,'Multiple Metro processes'
            if matches:
                snap=k.CreateToolhelp32Snapshot(0x18,matches[0]);module=Module();module.size=c.sizeof(module)
                try:
                    ok=k.Module32FirstW(snap,c.byref(module))
                    while ok:
                        if module.name.lower()=='metro.exe':
                            assert Path(module.path)==Path('H:/Games/Steam/steamapps/common/Metro 2033 Redux/metro.exe')
                            args.pid=matches[0];args.base=module.base;break
                        ok=k.Module32NextW(snap,c.byref(module))
                finally:k.CloseHandle(snap)
                if args.base:break
            time.sleep(.5)
        assert args.pid and args.base,'Game attach timeout'
    else:assert args.pid and args.base,'Supply pid/base or wait-for-game'
    handle=k.OpenProcess(0x410,False,args.pid);assert handle
    def read(address,size):
        buf=c.create_string_buffer(size);done=c.c_size_t()
        if not address or not k.ReadProcessMemory(handle,address,buf,size,c.byref(done)) or done.value!=size:raise OSError(c.get_last_error())
        return buf.raw
    def q(address):return struct.unpack('<Q',read(address,8))[0]
    # Supported native producers/consumers, checked against actual process bytes.
    for rva,expected in ((0x1fcaa0,bytes.fromhex('48895c2420554883ec40')),
                         (0x2996f0,bytes.fromhex('40534883ec204585c0')),
                         (0x28cce0,bytes.fromhex('40534883ec20488b02'))):
        assert read(args.base+rva,len(expected))==expected,hex(rva)
    path=Path(args.output);path.parent.mkdir(parents=True,exist_ok=True)
    start=time.monotonic();samples=0
    try:
        with path.open('x') as out:
            out.write(json.dumps({'schema':1,'pid':args.pid,'base':hex(args.base),'readOnly':True,'frequencyHz':20})+'\n')
            while time.monotonic()-start<args.seconds:
                record={'tick':k.GetTickCount64()}
                try:
                    root=q(args.base+0xd01ea8);holder=q(root+0x38);ref=q(holder+0xa0);player=q(ref)-0xa0
                    record['player']=hex(player)
                    fields=read(player+0xf60,64);stack=read(player+0x15c8,24)
                    vector,capacity,count=struct.unpack_from('<QHH',stack)
                    lock=struct.unpack_from('<i',stack,20)[0]
                    target=struct.unpack_from('<Q',fields,24)[0]
                    record.update(targetRef=hex(target),targetBone=struct.unpack_from('<H',fields,48)[0],targetFlags=fields[50],
                                  capacity=capacity,count=count,layerLock=lock,normalControl=read(player+0x1850,1)[0],
                                  health=struct.unpack('<f',read(player+0x308,4))[0])
                    record['lookDelay']=struct.unpack_from('<I',fields,36)[0]
                    record['lookStart']=struct.unpack('<I',read(player+0xf50,4))[0]
                    record['nativeTime']=struct.unpack('<I',read(args.base+0xd076a4,4))[0]
                    # Native +3AA220 derives this source camera from the skeleton
                    # camera bone, then blends the active camera state. Compare it
                    # with the global camera used for engine pitch/culling.
                    try:
                        camera=q(player+0x640);data=read(camera,0x98)
                        stateIndex=struct.unpack_from('<i',data,0x68)[0]
                        record['cameraSource']={'pointer':hex(camera),'position':list(struct.unpack_from('<3f',data)),
                            'forward':list(struct.unpack_from('<3f',data,0x10)),'up':list(struct.unpack_from('<3f',data,0x20)),
                            'owner':hex(struct.unpack_from('<Q',data,0x30)[0]),'stateIndex':stateIndex,
                            'blendFields':list(struct.unpack_from('<10f',data,0x6c))}
                        record['engineForward']=list(struct.unpack('<3f',read(args.base+0xd271b0+0x170,12)))
                        record['playerAngles']=list(struct.unpack('<3f',read(player+0x650,12)))
                        record['cameraBone']=struct.unpack('<H',read(player+0x610,2))[0]
                        if 0<=stateIndex<6:
                            state=struct.unpack_from('<Q',data,0x38+stateIndex*8)[0]
                            stateData=read(state,0x110);descriptor=struct.unpack_from('<Q',stateData,0x108)[0]
                            profile=read(descriptor,64)
                            record['cameraSource'].update(stateVtable=hex(struct.unpack_from('<Q',stateData)[0]-args.base),
                                stateAngles=list(struct.unpack_from('<3f',stateData,0x10)),
                                stateForward=list(struct.unpack_from('<3f',stateData,0x28)),
                                descriptor=hex(descriptor),descriptorBytes=list(profile),
                                descriptorCoherent=stateIndex==struct.unpack('<i',read(camera+0x68,4))[0]
                                    and state==q(camera+0x38+stateIndex*8) and camera==q(player+0x640))
                    except (OSError,ValueError,struct.error) as e:record['cameraInvalid']=str(e)
                    if target:
                        record['targetPayload']=hex(q(target));record['targetRefCount']=struct.unpack('<I',read(target+8,4))[0]
                    if lock==0 and 0<count<=capacity:
                        entry=read(vector+(count-1)*24,24)
                        # Verify a coherent published vector, without taking its native lock.
                        if read(player+0x15c8,24)==stack:
                            record['top']=list(struct.unpack('<Q4I',entry))
                            owner=struct.unpack_from('<Q',entry)[0]
                            record['layerOwnerFlags']=list(read(owner+0x68,28))
                    inputRoot=q(args.base+0xd01e50);inputObj=q(inputRoot+8);manager=q(inputRoot+0x10)
                    inputData=read(inputObj+0xe0,0xb8);device=q(inputObj+0x190)
                    record['inputFlags']=list(inputData[:4]);record['input137']=inputData[0x57]
                    record['deviceFlags']=list(read(device,4));record['inputVtable']=hex(q(inputObj)-args.base)
                    description=read(manager+0x18,16);entries,cap,n=struct.unpack_from('<QHH',description)
                    if 0<=n<=cap and n<=32:
                        flags=[]
                        for eff in struct.unpack('<'+'Q'*n,read(entries,n*8)) if n else ():
                            descriptor=q(eff+8);flags.append(struct.unpack('<H',read(descriptor+8,2))[0])
                        record['effectors']=flags
                except (OSError,ValueError,struct.error) as e:record['invalid']=str(e)
                out.write(json.dumps(record,separators=(',',':'))+'\n');samples+=1
                if samples%20==0:out.flush()
                time.sleep(.05)
    finally:k.CloseHandle(handle)
    print('Read-only samples:',samples)
if __name__=='__main__':main()
