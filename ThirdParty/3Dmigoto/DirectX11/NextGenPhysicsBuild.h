#pragma once
#include "NativeGameBuild.h"

// Cold admission only. The two 3.3.1 DLLs have different code from Legacy;
// the version resource alone cannot admit a native function or vtable.
namespace NextGenPhysicsBuild {
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
inline bool Image(const unsigned char* module,unsigned stamp,unsigned size){
    __try {
        if(!module)return false;
        const auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(module);
        if(dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<0||dos->e_lfanew>4096)return false;
        const auto pe=reinterpret_cast<const IMAGE_NT_HEADERS64*>(module+dos->e_lfanew);
        return pe->Signature==IMAGE_NT_SIGNATURE&&pe->FileHeader.Machine==IMAGE_FILE_MACHINE_AMD64
            &&pe->FileHeader.TimeDateStamp==stamp&&pe->OptionalHeader.SizeOfImage==size;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
inline bool File(const unsigned char* module,const unsigned char expected[32]){
    wchar_t path[32768]={};
    const DWORD length=GetModuleFileNameW(reinterpret_cast<HMODULE>(const_cast<unsigned char*>(module)),path,ARRAYSIZE(path));
    if(!length||length>=ARRAYSIZE(path))return false;
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL|FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    HCRYPTPROV provider=0;HCRYPTHASH hash=0;
    bool valid=CryptAcquireContextW(&provider,nullptr,nullptr,PROV_RSA_AES,CRYPT_VERIFYCONTEXT)
        &&CryptCreateHash(provider,CALG_SHA_256,0,0,&hash);
    unsigned char bytes[65536];DWORD count=0;
    while(valid){
        if(!ReadFile(file,bytes,sizeof(bytes),&count,nullptr)){valid=false;break;}
        if(!count)break;
        valid=CryptHashData(hash,bytes,count,0)!=FALSE;
    }
    unsigned char digest[32]={};DWORD size=sizeof(digest);
    if(valid)valid=CryptGetHashParam(hash,HP_HASHVAL,digest,&size,0)&&size==sizeof(digest);
    if(hash)CryptDestroyHash(hash);if(provider)CryptReleaseContext(provider,0);CloseHandle(file);
    return valid&&!std::memcmp(digest,expected,32);
}
inline bool Supported(){
    if(!NativeGameBuild::ExperimentalNextGen())return false;
    static const bool supported=[](){
        const auto physics=reinterpret_cast<const unsigned char*>(GetModuleHandleW(L"PhysX3_x64.dll"));
        const auto common=reinterpret_cast<const unsigned char*>(GetModuleHandleW(L"PhysX3Common_x64.dll"));
        static const unsigned char physicsHash[]={
            0xad,0xa7,0x27,0xa2,0x88,0xfb,0x03,0x79,0x66,0x88,0xad,0x55,0x67,0x71,0x04,0x3d,
            0x76,0xc1,0xd7,0x05,0xc9,0x7c,0x96,0xad,0x5c,0xdf,0x49,0xdb,0x29,0xda,0x0e,0xfb};
        static const unsigned char commonHash[]={
            0x53,0x87,0x10,0x4a,0xa5,0x55,0x17,0xaa,0x6c,0xae,0xaa,0x11,0xec,0x3e,0x3e,0xa6,
            0xf5,0x06,0x01,0xc9,0xfb,0x87,0xd1,0x89,0x39,0x67,0x1e,0x01,0x55,0xdc,0x53,0x19};
        return Image(physics,0x69510a91,0x22d000)&&Image(common,0x69510a8f,0x17d000)
            &&File(physics,physicsHash)&&File(common,commonHash);
    }();
    return supported;
}
#else
inline bool Supported(){return false;}
#endif
}
