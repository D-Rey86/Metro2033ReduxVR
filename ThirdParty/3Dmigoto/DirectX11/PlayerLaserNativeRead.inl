// Render-thread reader for the supported Metro executable. No native calls,
// writes, allocations, object searches, GPU readbacks, or additional raycasts.
    struct PlayerLaserNativeCache {
        const BYTE* weapon=nullptr;const BYTE* const* attachments=nullptr;
        const BYTE* members[16]={};unsigned count=0,index=16;
    };
    static PlayerLaserNativeCache sPlayerLaserNativeCache;
    static const BYTE* const sPlayerLaserNativeBase=(const BYTE*)GetModuleHandleA(NULL);
bool ReadOwnedPlayerLaserPose(float world[16],uintptr_t* playerIdentity) {
    if(playerIdentity)*playerIdentity=0;
    const BYTE* base=sPlayerLaserNativeBase;
    if(!base||!world)return false;
    PlayerLaserNativeCache& cache=sPlayerLaserNativeCache;
    __try {
        const BYTE* root=*(const BYTE**)(base+0xD01EA8);if(!root)return false;
        const BYTE* holder=*(const BYTE**)(root+0x38);if(!holder)return false;
        const BYTE* reference=*(const BYTE**)(holder+0xA0);if(!reference)return false;
        const BYTE* player=*(const BYTE**)reference;if(!player)return false;player-=0xA0;
        if(playerIdentity)*playerIdentity=reinterpret_cast<uintptr_t>(player);
        const BYTE* equipment=*(const BYTE**)(player+0xB70);
        if(!equipment||!*(const unsigned*)(equipment+0xE8)
            ||(*(const BYTE* const**)equipment)[0xC8/8]!=base+0x4F70D0)return false;
        const unsigned slot=*(const unsigned short*)(equipment+0x6A0);if(!slot||slot>3)return false;
        const unsigned kind=*(const unsigned short*)(equipment+(slot-1)*0x1E0+0x100);if(kind>3)return false;
        static const unsigned types[4]={1,2,16,6};
        const BYTE* item=*(const BYTE**)(equipment+0x38+8*types[kind]);
        if(!item||item[0xAA]!=types[kind])return false;
        const BYTE* can=(*(const BYTE* const**)item)[0x2B0/8];
        if(can!=base+0x1CE8C0&&can!=base+0x1D659C)return false;
        const BYTE* weapon=item-0x430;
        // Native base-weapon routines enumerate +B78 using the size at +B82;
        // +B80 is capacity. The laser attachment's class is shared by weapons.
        const unsigned count=*(const unsigned short*)(weapon+0xB82);if(count>16)return false;
        const BYTE* const* attachments=*(const BYTE* const**)(weapon+0xB78);if(!attachments)return false;
        bool changed=cache.weapon!=weapon||cache.attachments!=attachments||cache.count!=count;
        for(unsigned i=0;!changed&&i<count;++i)changed=cache.members[i]!=attachments[i];
        if(changed){
            cache.weapon=weapon;cache.attachments=attachments;cache.count=count;cache.index=16;
            for(unsigned i=0;i<count;++i){
                const BYTE* member=cache.members[i]=attachments[i];
                if(member&&*(const BYTE* const*)member==base+0xAAB4C0)cache.index=i;
            }
        }
        if(cache.index>=count)return false;
        const BYTE* attachment=attachments[cache.index];
        if(!attachment||*(const BYTE* const*)attachment!=base+0xAAB4C0)return false;
        const BYTE* hud=*(const BYTE**)(attachment+0x4F8);
        if(!hud||*(const BYTE* const*)hud!=base+0xB1F360
            ||*(const BYTE* const*)(hud+0x110)!=attachment+8)return false;
        memcpy(world,hud+0xC0,64);return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){cache.weapon=nullptr;}
    return false;
}
