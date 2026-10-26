// Included inside VRPose. Read only the verified, already-populated native
// equipment cache. Never invoke its lazy getter, scan objects or alter health.
static const BYTE* const sGasMaskDamageModule=(const BYTE*)GetModuleHandleA(NULL);
static bool ReadGasMaskCracked(void* player)
{
    const BYTE* const base=sGasMaskDamageModule;
    if(!base||!player)return false;
    __try {
        const BYTE* equipment=*(const BYTE**)((const BYTE*)player+0xB70);
        if(!equipment||!*(const unsigned*)(equipment+0xE8))return false;
        const BYTE* const* vt=*(const BYTE* const**)equipment;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
        const bool nextGen=NativeGameBuild::ExperimentalNextGen();
        if(!vt||vt[0xC8/8]!=base+(nextGen?0x4E3B80:0x4F70D0))return false;
#else
        if(!vt||vt[0xC8/8]!=base+0x4F70D0)return false;
#endif
        const BYTE* item=*(const BYTE**)(equipment+0x58);
        if(!item)return false;
        vt=*(const BYTE* const**)item;
#if defined(METRO_NEXTGEN_EXPERIMENTAL)
        if(!vt||vt[0x430/8]!=base+(nextGen?0x1C2A50:0x1D6440))return false;
#else
        if(!vt||vt[0x430/8]!=base+0x1D6440)return false;
#endif
        const BYTE* mask=item-0x430;
        const float health=*(const float*)(mask+0x308);
        const BYTE* descriptor=*(const BYTE**)(mask+0x1B8);
        if(!descriptor)return false;
        descriptor-=0xA8;
        const unsigned count=*(const WORD*)(descriptor+0x412);
        const BYTE* entries=*(const BYTE**)(descriptor+0x408);
        if(!entries||!count||count>32)return false;
        float thresholds[32];
        for(unsigned i=0;i<count;++i)thresholds[i]=*(const float*)(entries+i*0x48);
        const int selected=GasMaskDamage::Select(health,thresholds,count);
        if(selected<0)return false;
        const BYTE* name=*(const BYTE**)(entries+selected*0x48+0x18);
        return name&&GasMaskDamage::CrackedMesh((const char*)name+0x14);
    } __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
