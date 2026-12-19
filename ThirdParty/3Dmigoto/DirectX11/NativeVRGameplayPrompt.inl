// Legacy's text token resolver can return a literal UTF-16 expansion instead
// of a font glyph. Both layout and draw call it, sharing the same wrap metrics.
using NativePromptResolver = int (__fastcall*)(const wchar_t**, const wchar_t**, wchar_t*, unsigned*, unsigned*);
static NativePromptResolver sNativePromptResolver = nullptr;

using NativeWorldHintText = void *(__fastcall*)(const BYTE*,const BYTE**,unsigned);
static NativeWorldHintText sNativeWorldHintText = nullptr;
using NativeHintFormat = void *(__fastcall*)(const BYTE**,const char*,const void*);
static NativeHintFormat sNativeHintFormat = nullptr;
using NativeTutorialPopup = void (__fastcall*)(BYTE*);
static NativeTutorialPopup sNativeTutorialPopup = nullptr;
using NativeButtonText = void (__fastcall*)(const BYTE*,const BYTE*,float,float,unsigned,unsigned,unsigned);
static NativeButtonText sNativeButtonText = nullptr;
static const BYTE* sNativeOptionsBase = nullptr;
static const BYTE* sNativeDialogueBase = nullptr;
static thread_local bool sDialogueHintText = false;
static GripInteract::Button sDialogueGripChoices;
static std::atomic<unsigned> sUsePromptFrame{~0u};

static bool IsDialogueHint(const BYTE* key) {
    return WorldCollisionNative::ModelPrefix(key,"$dialog_hint_");
}

static volatile LONG* HintStringReferences(const BYTE* string) {
    return reinterpret_cast<volatile LONG*>(const_cast<BYTE*>(string) + 8);
}

static VRTutorials::Controls PromptControls(const char* key, size_t size) {
    const auto& settings = VRMenu::GetSettings();
    bool mountedTrolley = false;
#if defined(METRO_CONTROLLER_GRIP_HANDS) && defined(METRO_WEAPON_HOLSTER)
    if (VRTutorials::KeyMatches(key, size, "$turret_control_hint"))
        mountedTrolley = MountedTurretTrolleyControlsActive();
#endif
    return {VRMenu::LeftHandedActive(), settings.swapAnalogSticks,
        mountedTrolley, VRMenu::ImmersivePickupsActive(), VRMenu::ManualReloadActive()};
}

static bool OfferNativeVRCard(const BYTE* key, bool popup) {
    if (!key || !sVRSystem || VRMenu::GetSettings().gamepadMode
        || IsNativeMenuInputActive()) return false;
    const auto size = *reinterpret_cast<const unsigned short*>(key + 0xc);
    if (!size || size > 64) return false;
    const auto* name = reinterpret_cast<const char*>(key + 0x14);
    if (VRTutorials::HideNativeJournalHint(name, size)) return true;
    if (!IsGameplayModeActive()) return false;
    const auto tip = VRTutorials::NativeCard(name, size, PromptControls(name, size));
    if (tip == VRTutorials::Tip::PrologueMask) {
        if (IsConnectedCampaignWorld("2033\\l00_intro")) OfferPrologueMaskTutorial();
        else QueueTutorial(VRTutorials::Tip::GasMask);
        return true;
    }
    if (tip != VRTutorials::Tip::None) {
        QueueTutorial(tip);
        return true;
    }
    const auto contains = [name, size](const char* phrase, size_t length) {
        return std::search(name, name + size, phrase, phrase + length) != name + size;
    };
    if (popup || contains("stealth", 7) || contains("sneak", 5)
        || (size >= 9 && !memcmp(name, "$npc_hint", 9))
        || (size >= 12 && !memcmp(name, "hint_ingame_", 12)))
        sNativeInstructionUntil.store(GetTickCount64() + 350, std::memory_order_relaxed);
    return false;
}

static void __fastcall DrawNativeTutorialPopup(BYTE* popup) {
    // Read the same authored key under the same lock as the original draw.
    // Skip the backing panel as well as the text for hidden or replaced tutorials.
    bool replaced = false;
    if (popup && sVRSystem && !VRMenu::GetSettings().gamepadMode) {
        auto* lock = reinterpret_cast<volatile LONG*>(popup + 0x294);
        if (InterlockedCompareExchange(lock, -1, 0) == 0) {
            __try {
                replaced = OfferNativeVRCard(*reinterpret_cast<const BYTE* const*>(popup + 0x1f8), true);
                if (replaced) {
                    // The stock draw advances this timer before drawing the backing panel.
                    auto& remaining = *reinterpret_cast<int*>(popup + 0x288);
                    const int elapsed = *reinterpret_cast<const int*>(sNativeDialogueBase + 0xd07690);
                    if (remaining > 0 && elapsed > 0) remaining = elapsed < remaining ? remaining - elapsed : 0;
                }
            } __finally { InterlockedExchange(lock, 0); }
        }
    }
    if (!replaced) sNativeTutorialPopup(popup);
}

static const BYTE* FormatTutorialHint(const char* replacement) {
    // Native HUD layout asks for the same localized phrase again while the
    // tooltip is on screen. Keep one native reference per phrase and locale.
    struct Entry { const char* phrase; const BYTE* encoded; };
    static thread_local Entry entries[24]{};
    static thread_local size_t count = 0;
    static thread_local const void* locale = nullptr;
    const auto* currentLocale = *reinterpret_cast<const void* const*>(sNativeDialogueBase + 0xd01e90);
    if (locale != currentLocale) {
        for (size_t i = 0; i < count; ++i) InterlockedDecrement(HintStringReferences(entries[i].encoded));
        count = 0;
        locale = currentLocale;
    }
    for (size_t i = 0; i < count; ++i) {
        if (entries[i].phrase != replacement) continue;
        InterlockedIncrement(HintStringReferences(entries[i].encoded));
        return entries[i].encoded;
    }
    const BYTE* formatted = nullptr;
    sNativeHintFormat(&formatted, replacement, locale);
    if (formatted && count < ARRAYSIZE(entries)) {
        InterlockedIncrement(HintStringReferences(formatted));
        entries[count++] = {replacement, formatted};
    }
    return formatted;
}

static const BYTE* FormatNativeOptionText(const char* value) {
    struct Entry { char text[64]; const BYTE* encoded; };
    // Five titles, five values, notices and two help lines can be live together.
    static thread_local Entry cache[16]{};
    static thread_local size_t next=0;
    static thread_local const void* locale=nullptr;
    const auto* activeLocale=*reinterpret_cast<const void* const*>(sNativeOptionsBase+0xd01e90);
    if (locale!=activeLocale) {
        for (auto& entry:cache) {
            if (entry.encoded) InterlockedDecrement(HintStringReferences(entry.encoded));
            entry={};
        }
        locale=activeLocale;
    }
    for (const auto& entry:cache) {
        if (!entry.encoded || strcmp(entry.text,value)) continue;
        InterlockedIncrement(HintStringReferences(entry.encoded));
        return entry.encoded;
    }
    const BYTE* formatted=nullptr;
    sNativeHintFormat(&formatted,value,locale);
    if (!formatted) return nullptr;
    auto& entry=cache[next++%ARRAYSIZE(cache)];
    if (entry.encoded) InterlockedDecrement(HintStringReferences(entry.encoded));
    strcpy_s(entry.text,value);
    InterlockedIncrement(HintStringReferences(formatted));
    entry.encoded=formatted;
    return formatted;
}

// Metro lays out both notebooks on a 768-unit page. The title book draws at
// that height, while pause uses the current render target's height.
static float NativeNotebookScale() {
    return *reinterpret_cast<const unsigned*>(sNativeOptionsBase+0xd044b4) / 768.0f;
}

// Row centers are 70 page units apart and the ink is 20 units tall.
// A 30-unit line pitch leaves 10 units between lines and at each edge.
static float NativeNoticeOffset() { return 15.0f * NativeNotebookScale(); }

static void DrawNativeOptionDescription(const BYTE* button, const char* label,
    float x, unsigned color, unsigned align, unsigned kind) {
    // Read this button's current focus flag, including mouse and stick input.
    // Never remember a slot across scrolling, page changes or Back.
    if (!button[0x78]) return;
    const auto* option=VRMenu::NativeOptionDescription(label);
    if (!option || !option->first) return;
    const float scale=NativeNotebookScale();
    // Page ink, with the same fade as the highlighted row. The stock divider
    // under Back sits at 620. Leave a full line above the bottom of the page.
    const unsigned ink=(color & 0xff000000u) | 0x00544132u;
    const auto line=[&](const char* text,float y) {
        if (const auto* encoded=FormatNativeOptionText(text)) {
            sNativeButtonText(button,encoded+0x14,x,y*scale,ink,align,kind);
            InterlockedDecrement(HintStringReferences(encoded));
        }
    };
    line(option->first,665.0f);
    if (option->second) line(option->second,705.0f);
}

static void __fastcall DrawNativeVRButtonText(const BYTE* button,const BYTE* text,float x,float y,
    unsigned color,unsigned align,unsigned kind) {
    const auto caller = _ReturnAddress();
    if (caller==sNativeOptionsBase+0x6efab8) {
        const auto* key=*reinterpret_cast<const BYTE* const*>(button+0x98);
        constexpr char scroll[]="$metro_vr_scroll_";
        constexpr char direct[]="$metro_vr_label_";
        const auto* label=key ? reinterpret_cast<const char*>(key+0x14) : nullptr;
        const auto length=key ? *reinterpret_cast<const WORD*>(key+0xc) : 0;
        if (length==sizeof(direct)+2 && !memcmp(label,direct,sizeof(direct)-1)) {
            DrawNativeOptionDescription(button,label,x,color,align,kind);
        } else if (length==sizeof(scroll)+2 && !memcmp(label,scroll,sizeof(scroll)-1)) {
            if (const auto* title=VRMenu::NativeScrollOptionTitle(label)) {
                if (!*title) return;
                DrawNativeOptionDescription(button,label,x,color,align,kind);
                if (const auto* name=FormatNativeOptionText(title)) {
                    const float titleY=VRMenu::NativeTitleAboveNotice(title) ? y-NativeNoticeOffset() : y;
                    sNativeButtonText(button,name+0x14,x,titleY,color,align,kind);
                    InterlockedDecrement(HintStringReferences(name));
                    return;
                }
            }
        }
    } else if (caller==sNativeOptionsBase+0x6ee3af) {
        constexpr char prefix[]="$metro_vr_label_";
        const auto* key=*reinterpret_cast<const BYTE* const*>(button+0x98);
        if (key) {
            const auto length=*reinterpret_cast<const WORD*>(key+0xc);
            const auto* label=reinterpret_cast<const char*>(key+0x14);
            constexpr char category[]="$metro_vr_category_";
            constexpr char more[]="$metro_vr_more";
            constexpr char scroll[]="$metro_vr_scroll_";
            if ((length==sizeof(category) && !memcmp(label,category,sizeof(category)-1))
                || (length==sizeof(more)-1 && !memcmp(label,more,sizeof(more)-1))) return;
            if ((length==sizeof(prefix)+2 && !memcmp(label,prefix,sizeof(prefix)-1)) ||
                (length==sizeof(scroll)+2 && !memcmp(label,scroll,sizeof(scroll)-1))) {
                char formatted[64];
                const char* restartNotice=nullptr;
                if (!VRMenu::CopyNativeOptionValue(label,formatted,&restartNotice) || !formatted[0]) return;
                const auto* value=FormatNativeOptionText(formatted);
                if (!value) return;
                const auto* notice=restartNotice?FormatNativeOptionText(restartNotice):nullptr;
                const float lineOffset=notice ? NativeNoticeOffset() : 0.0f;
                sNativeButtonText(button,value+0x14,x,y-lineOffset,color,align,kind);
                if (notice) {
                    sNativeButtonText(button,notice+0x14,x,y+lineOffset,color,align,kind);
                    InterlockedDecrement(HintStringReferences(notice));
                }
                InterlockedDecrement(HintStringReferences(value));
                return;
            }
        }
    }
    sNativeButtonText(button,text,x,y,color,align,kind);
}

static void InstallNativeVRButtonText() {
    static bool installed=false;
    if (installed) return;
    const auto base=reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    constexpr BYTE formatter[]={0x40,0x55,0x56,0x41,0x57,0xb8,0x30,0x20,0x00,0x00,0xe8};
    constexpr BYTE draw[]={0x48,0x85,0xd2,0x0f,0x84,0xd9,0x00,0x00,0x00,0x48,0x89,0x5c,0x24,0x08};
    constexpr BYTE caller[]={0xe8,0xc1,0x9d,0x00,0x00,0x48,0x8b,0x84,0x24,0xd0,0,0,0};
    constexpr BYTE titleCaller[]={0x49,0x8b,0xce,0x89,0x5c,0x24,0x20,0xe8,0xb8,0x86,0x00,0x00};
    if (!base||memcmp(base+0x674c30,formatter,sizeof(formatter))
        ||memcmp(base+0x6f8170,draw,sizeof(draw))
        ||memcmp(base+0x6ee3aa,caller,sizeof(caller))
        ||memcmp(base+0x6efaac,titleCaller,sizeof(titleCaller))) return;
    sNativeOptionsBase=base;
    sNativeHintFormat=reinterpret_cast<NativeHintFormat>(base+0x674c30);
    SIZE_T id=0;
    installed=!cHookMgr.Hook(&id,reinterpret_cast<LPVOID*>(&sNativeButtonText),
        base+0x6f8170,DrawNativeVRButtonText);
}

static void* __fastcall ReadVRWorldHintText(const BYTE* hint,const BYTE** text,unsigned flags) {
    const auto caller = _ReturnAddress();
    const bool worldHint = caller == sNativeDialogueBase + 0x66DCFB;
    if(worldHint) {
        sDialogueHintText = false;
        __try { sDialogueHintText = hint && IsDialogueHint(*reinterpret_cast<const BYTE* const*>(hint)); }
        __except(EXCEPTION_EXECUTE_HANDLER) {}
    }
    auto* result = sNativeWorldHintText(hint,text,flags);
    if (!sNativeHintFormat || !hint || !text || !*text || !sVRSystem
        || (!worldHint && caller != sNativeDialogueBase + 0x670249)
        || (worldHint && sDialogueHintText)) return result;
    const auto& settings = VRMenu::GetSettings();
    if (settings.gamepadMode) return result;
    const auto* key = *reinterpret_cast<const BYTE* const*>(hint);
    if (!key) return result;
    if (worldHint && OfferNativeVRCard(key, false)) {
        // The world-hint loop skips layout and decoration when the text is null.
        InterlockedDecrement(HintStringReferences(*text));
        *text = nullptr;
        return result;
    }
    if (!IsGameplayModeActive()) return result;
    const auto size = *reinterpret_cast<const unsigned short*>(key + 0xc);
    if (!size || size > 64) return result;
    const auto* name = reinterpret_cast<const char*>(key + 0x14);
    const char* replacement = VRTutorials::NativeText(name, size, PromptControls(name, size));
    if (!replacement || IsNativeMenuInputActive()) return result;
    if (const auto* formatted = FormatTutorialHint(replacement)) {
        // The formatter returns an owned native string. Move its reference
        // into the caller's output slot and release the original reference.
        InterlockedDecrement(HintStringReferences(*text));
        *text = formatted;
    }
    return result;
}

static bool NativeDialogueChoicesVisible() {
    using MountedTurretNative::Pointer;
    if(!sNativeWorldHintText||!IsGameplayModeActive()||IsNativeMenuInputActive()||IsCinemaFrame()
        ||VRMenu::IsOpen()||IsInventoryMenuHeld()||IsJournalPresented())return false;
    __try {
        const auto* manager=Pointer(sNativeDialogueBase+0xD01EA0);
        if(!manager)return false;
        auto* lock=reinterpret_cast<volatile LONG*>(const_cast<BYTE*>(manager)+0x290);
        if(InterlockedCompareExchange(lock,-1,0)!=0)return false;
        const BYTE* first=nullptr;
        bool paired=false;
        __try {
            const auto* hints=Pointer(manager+0x50);
            const auto count=*reinterpret_cast<const WORD*>(manager+0x5A);
            // Only this small native HUD list is inspected. The active records
            // already supply localization keys for the two authored choices.
            for(unsigned i=0;hints&&count<=24&&i<count;++i) {
                const auto* hint=hints+i*0x90;
                const auto* key=Pointer(hint+0x58);
                if(!IsDialogueHint(key))continue;
                if(first&&first!=key){paired=true;break;}
                first=key;
            }
        }__finally { InterlockedExchange(lock,0); }
        return paired;
    }__except(EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static void InstallVRDialogueChoiceHook(BYTE* base) {
    constexpr BYTE entry[]={0x40,0x55,0x53,0x56,0x41,0x56,0x41,0x57,0x48,0x8D,0xAC,0x24};
    constexpr BYTE list[]={0x41,0x0F,0xB7,0x45,0x5A,0x4D,0x8B,0x7D,0x50};
    const auto *drawCall=base+0x66DCF6;
    auto *function=base+0x707770;
    std::int32_t displacement;
    memcpy(&displacement,drawCall+1,sizeof(displacement));
    if(drawCall[0]!=0xE8||drawCall+5+displacement!=function
        ||memcmp(function,entry,sizeof(entry))||memcmp(base+0x66DBBC,list,sizeof(list)))return;
    sNativeDialogueBase=base;
    constexpr BYTE formatEntry[]={0x40,0x55,0x56,0x41,0x57,0xb8,0x30,0x20,0x00,0x00,0xe8};
    const auto* tutorialCall=base+0x670244;
    std::int32_t tutorialDisplacement;
    memcpy(&tutorialDisplacement,tutorialCall+1,sizeof(tutorialDisplacement));
    if (tutorialCall[0]==0xe8 && tutorialCall+5+tutorialDisplacement==function
        && !memcmp(base+0x674c30,formatEntry,sizeof(formatEntry)))
        sNativeHintFormat=reinterpret_cast<NativeHintFormat>(base+0x674c30);
    SIZE_T id=0;
    cHookMgr.Hook(&id,reinterpret_cast<LPVOID*>(&sNativeWorldHintText),function,ReadVRWorldHintText);
    constexpr BYTE popupEntry[]={0x48,0x8b,0xc4,0x55,0x48,0x81,0xec,0xb0,0x00,0x00,0x00};
    constexpr BYTE popupKey[]={0x48,0x8b,0x85,0xf8,0x01,0x00,0x00,0x45,0x33,0xe4};
    constexpr BYTE popupTimer[]={0x2b,0x05,0x7d,0x78,0x69,0x00,0x0f,0x57,0xc0,0x41,0x0f,0x48,0xc4};
    if (sNativeHintFormat && !memcmp(base+0x66fd70,popupEntry,sizeof(popupEntry))
        && !memcmp(base+0x66fdac,popupKey,sizeof(popupKey))
        && !memcmp(base+0x66fe0d,popupTimer,sizeof(popupTimer))) {
        SIZE_T popupId=0;
        cHookMgr.Hook(&popupId,reinterpret_cast<LPVOID*>(&sNativeTutorialPopup),base+0x66fd70,DrawNativeTutorialPopup);
    }
}

static int __fastcall ResolveVRGameplayPrompt(const wchar_t** text, const wchar_t** next,
    wchar_t* expansion, unsigned* style, unsigned* spaces) {
    const wchar_t* start = *text;
    const int original = sNativePromptResolver(text, next, expansion, style, spaces);
    if (*start != L'<' || !sVRSystem || IsNativeMenuInputActive()) return original;
    const auto& settings = VRMenu::GetSettings();
    if (settings.gamepadMode) return original;

    // The localization lookup and token expansion run synchronously on the
    // same render thread. Limit overrides to the native world-hint text pass.
    const auto callSite = _ReturnAddress();
    if (sDialogueHintText && sNativeWorldHintText
        && (callSite == sNativeDialogueBase + 0x67263D || callSite == sNativeDialogueBase + 0x672BF2)) {
        constexpr wchar_t accept[] = L"<use>", decline[] = L"<crouch_toggle>";
        const bool left = std::wcsncmp(start,accept,ARRAYSIZE(accept)-1)==0;
        const bool right = std::wcsncmp(start,decline,ARRAYSIZE(decline)-1)==0;
        if(left||right) {
            *next = start + (left ? ARRAYSIZE(accept)-1 : ARRAYSIZE(decline)-1);
            const auto* label = left ? L"[Left Grip]" : L"[Right Grip]";
            std::memcpy(expansion,label,(std::wcslen(label)+1)*sizeof(wchar_t));
            return 0x112;
        }
    }
    if (original <= 0) return original;
    const auto extent = *next - start;
    if (extent < 3 || extent > 34 || start[extent - 1] != L'>') return original;
    const wchar_t* token = start + 1;
    const auto size = static_cast<std::size_t>(extent - 2);
#if defined(METRO_VR_GAMEPLAY_PROMPTS)
    VRGameplayPrompt::Controls controls;
    controls.leftDominant = VRMenu::LeftHandedActive();
    controls.swapSticks = settings.swapAnalogSticks;
    controls.rightGameplayFaces = controls.leftDominant && RightApplicationMenuIsFaceButton(sMenuRightDevice);
    controls.stickJumpCrouch = settings.stickJumpCrouch;
    controls.support = sPromptControllerStyles[0].load(std::memory_order_relaxed);
    controls.weapon = sPromptControllerStyles[1].load(std::memory_order_relaxed);
    if (VRGameplayPrompt::Token(token, size, "xpad_left_thumb")) {
#if defined(METRO_CONTROLLER_GRIP_HANDS) && defined(METRO_WEAPON_HOLSTER)
        controls.trolley = MountedTurretTrolleyControlsActive();
#endif
        controls.weaponWheel = IsWeaponInventoryHeld();
    }
    const wchar_t* label = VRGameplayPrompt::Label(token, size, controls);
#else
    const wchar_t* label = VRGameplayPrompt::GripLabel(token, size);
#endif
    if (!label) return original;
    // Dialogue choices returned above have fixed physical sides. Reuse
    // Metro's own hint expansion for the door and subsequent timed Use.
    if (VRGameplayPrompt::GripLabel(token, size) && G && IsGameplayModeActive())
        sUsePromptFrame.store(G->frame_no, std::memory_order_relaxed);
    std::memcpy(expansion, label, (std::wcslen(label) + 1) * sizeof(wchar_t));
    return 0x112; // Native literal text, also used by timer and localized action expansions.
}

static void InstallVRGameplayPromptHook() {
    static bool installed = false;
    if (installed) return;
    auto* base = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    constexpr unsigned resolverRva = 0x672c40;
    constexpr BYTE entry[] = {0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,
        0x55,0x57,0x41,0x54,0x41,0x56,0x41,0x57,0x48,0x8d,0xac,0x24,0x00,0xfc,0xff,0xff};
    constexpr BYTE literalReturn[] = {0xb8,0x12,0x01,0x00,0x00,0xeb,0x5b,0x41,0x8b,0x41,0x08,0xeb};
    if (!base || std::memcmp(base + resolverRva, entry, sizeof(entry)) != 0
        || std::memcmp(base + 0x6734bd, literalReturn, sizeof(literalReturn)) != 0) return;
    SIZE_T id = 0;
    installed = true;
    const DWORD error = cHookMgr.Hook(&id, reinterpret_cast<LPVOID*>(&sNativePromptResolver),
        base + resolverRva, ResolveVRGameplayPrompt);
    if(!error)InstallVRDialogueChoiceHook(base);
    LogInfo("VR prompt resolver: hook result=%lu\n", error);
}
