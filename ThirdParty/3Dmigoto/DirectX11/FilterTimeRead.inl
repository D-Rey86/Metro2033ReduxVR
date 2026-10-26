// Existing equipment cache, populated by Metro. Read-only; no native calls,
// object enumeration, allocations, or retention of inventory pointers.
static int ReadFilterInventorySeconds(void* player) {
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
    if(NativeGameBuild::ExperimentalNextGen())return NextGenNativeFilter::Seconds(player);
#endif
    const BYTE*base=sGasMaskDamageModule;
    if(!base||!player)return -1;
    __try {
        const BYTE*e=*(const BYTE**)((const BYTE*)player+0xB70);
        if(!e||!*(const unsigned*)(e+0xE8))return -1;
        const BYTE*const*vt=*(const BYTE*const**)e;
        if(!vt||vt[0xC8/8]!=base+0x4F70D0||vt[0x180/8]!=base+0x4F8BA0)return -1;
        const BYTE*reserve=*(const BYTE**)(e+0x78);
        const BYTE*mask=*(const BYTE**)(e+0x58);
        if(!reserve||!mask||reserve[0xAA]!=8)return -1;
        vt=*(const BYTE*const**)reserve;
        if(!vt||vt[0x200/8]!=base+0x1EA334||vt[0x470/8]!=base+0x1D6440)return -1;
        vt=*(const BYTE*const**)mask;
        if(!vt||vt[0x430/8]!=base+0x1D6440)return -1;
        return FilterTime::Seconds(*(const float*)(reserve+0x250),
            *(const float*)(mask+0x1C),*(const float*)(mask+0x24));
    } __except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
