
const paths=PATHS;
const redirects=REDIRECTS;
const shell=Process.getModuleByName('shell32.dll');
const metro=Process.getModuleByName('metro.exe');
Interceptor.attach(shell.getExportByName('SHGetSpecialFolderPathW'),{
 onEnter(args){
   if(this.returnAddress.compare(metro.base)<0||this.returnAddress.compare(metro.base.add(metro.size))>=0)return;
   this.out=args[1];this.csidl=args[2].toInt32()&0xff;
 },
 onLeave(result){
   if(!this.out||!result.toInt32())return;
   const before=this.out.readUtf16String();
   const replacement=paths[this.csidl];
   if(replacement)this.out.writeUtf16String(replacement);
   send({event:'special-folder',csidl:this.csidl,before,after:this.out.readUtf16String(),redirected:!!replacement});
 }
});
const seen=new Set();
for(const name of ['CreateFileW','GetFileAttributesW','DeleteFileW','SetFileAttributesW','MoveFileExW','CopyFileW']){
 Interceptor.attach(Process.getModuleByName('kernel32.dll').getExportByName(name),{
  onEnter(args){this.keep=[];for(let index=0;index<((name==='MoveFileExW'||name==='CopyFileW')?2:1);index++)try{
   let p=args[index].readUtf16String();if(!p)continue;
   const before=p;
   for(const [original,replacement] of redirects){if(p.toLowerCase()===original.toLowerCase()||p.toLowerCase().startsWith(original.toLowerCase()+'\\')){
    p=replacement+p.slice(original.length);const allocated=Memory.allocUtf16String(p);this.keep.push(allocated);args[index]=allocated;break;
   }}
   if(/user\.cfg|2033_auto_save|4A Games|\.player$/i.test(p)&&!seen.has(name+p)){
    seen.add(name+p);send({event:'profile-io',api:name,before,path:p,redirected:p!==before});
   }
  }catch(e){}}
 });
}

const ntdll=Process.getModuleByName('ntdll.dll');
const terminate=new NativeFunction(ntdll.getExportByName('NtTerminateProcess'),'int',['pointer','int']);
function redirectNtPath(path){
 const prefix=path.startsWith('\\??\\')?'\\??\\':path.startsWith('\\DosDevices\\')?'\\DosDevices\\':'';
 const plain=prefix?path.slice(prefix.length):path;
 for(const [original,replacement]of redirects)if(plain.toLowerCase()===original.toLowerCase()||plain.toLowerCase().startsWith(original.toLowerCase()+'\\'))return prefix+replacement+plain.slice(original.length);
 return path;
}
for(const [api,index]of [['NtCreateFile',2],['NtOpenFile',2],['NtQueryAttributesFile',0],['NtQueryFullAttributesFile',0]]){
 Interceptor.attach(ntdll.getExportByName(api),{
  onEnter(args){this.keep=[];let before='';try{
   const oa=args[index];if(oa.isNull())return;
   const us=oa.add(16).readPointer();if(us.isNull())return;
   const length=us.readU16();if(!length||length>32760)return;
   before=us.add(8).readPointer().readUtf16String(length/2);const after=redirectNtPath(before);
   if(after!==before){
    if(oa.readU32()!==48)throw Error('Unsupported OBJECT_ATTRIBUTES size');
    const name=Memory.allocUtf16String(after),u=Memory.alloc(16),copy=Memory.alloc(48);
    u.writeU16(after.length*2);u.add(2).writeU16(after.length*2+2);u.add(8).writePointer(name);
    Memory.copy(copy,oa,48);copy.add(16).writePointer(u);args[index]=copy;this.keep=[name,u,copy];
   }
   if((/4A Games/i.test(before)||/4A Games/i.test(after))&&!seen.has(api+after)){
    seen.add(api+after);send({event:'native-profile-io',api,before,path:after,redirected:before!==after});
   }
  }catch(e){send({event:'isolation-failure',api,before,error:String(e)});terminate(ptr(-1),-1073741790);}}
 });
}
Interceptor.attach(ntdll.getExportByName('NtSetInformationFile'),{
 onEnter(args){this.keep=[];const kind=args[4].toUInt32();if(kind!==10&&kind!==65)return;
  try{const info=args[2],bytes=args[3].toUInt32();if(bytes<20)return;
   const length=info.add(16).readU32();if(length>bytes-20||length%2)return;
   const before=info.add(20).readUtf16String(length/2),after=redirectNtPath(before);
   if(after!==before){const size=20+after.length*2,copy=Memory.alloc(size);Memory.copy(copy,info,20);copy.add(16).writeU32(after.length*2);const name=Memory.allocUtf16String(after);Memory.copy(copy.add(20),name,after.length*2);this.keep=[copy,name];args[2]=copy;args[3]=ptr(size);send({event:'native-profile-rename',before,path:after,redirected:true});}
  }catch(e){send({event:'isolation-failure',api:'NtSetInformationFile',error:String(e)});terminate(ptr(-1),-1073741790);}
 }
});
send({event:'isolation-ready',pid:Process.id,base:metro.base.toString()});
rpc.exports = {
 ready(requireSteam, marker) {
   if (!metroRemoteStorageIsolation.ready(requireSteam)) return false;
   const store = createMetroLocalRemoteStore(redirects[0][0]);
   const output = Memory.alloc(marker.length);
   const count = store.read(marker, output, marker.length);
   const ready = count === marker.length && output.readUtf8String(count) === marker;
   send({event:'local-save-selftest',passed:ready});
   return ready;
 }
};
