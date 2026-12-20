#include <cassert>
#include <cstring>
#include <set>
#include <string>
#include "../ThirdParty/3Dmigoto/DirectX11/VRTipsDraw.h"
#include "../ThirdParty/3Dmigoto/DirectX11/VRWelcome.h"
#include "../ThirdParty/3Dmigoto/DirectX11/VRWelcomeDraw.h"

// Check the same topic and geometry callbacks as the overlay, without a headset.
// Font metrics and final line breaks are checked separately in the renderer.
static void CheckPage(int page, const VRTips::Preferences& p)
{
    const auto topic = VRTips::Topic(page, p);
    assert(topic.name && *topic.name && topic.section && *topic.section);
    if (page > 1) {
        for (const auto& block : {topic.a, topic.b, topic.c}) {
            assert(block.heading && *block.heading && block.body && *block.body);
        }
    }
    if (page == 12) {
        assert(strstr(topic.a.body, "Page 2") && strstr(topic.a.body, "reserve ammo"));
        assert(strstr(topic.b.body, "Trigger") && strstr(topic.c.body, "Trigger"));
    }
    if (page == 23 && p.manual)
        assert(strstr(topic.a.body, p.triggerGrab ? "support Trigger" : "Grip"));
    if (page == 24)
        assert(strstr(topic.b.body, p.triggerGrab ? "hold the support Grip" : "hold the support Trigger"));
    if (page == 31) {
        assert(strstr(topic.a.body, "Calibrate Left Hand") && strstr(topic.a.body, "Calibrate Right Hand"));
        assert(strstr(topic.a.body, "autosave") && strstr(topic.a.body, "A to retry"));
        assert(strstr(topic.c.body, "A again to save") && strstr(topic.c.body, "B to cancel"));
        assert(strstr(topic.b.body, "Left stick") && strstr(topic.b.body, "gun") && strstr(topic.b.body, "empty hand") && strstr(topic.b.body, "both"));
    }
    if (page == 13) {
        assert(strstr(topic.c.body, "9 cm") && strstr(topic.c.body, "either free hand"));
        assert(strstr(topic.c.body, "release to stow"));
    }
    if (page == 25) assert(strstr(topic.c.body, p.buttonOnly ? "is on" : "Flick"));
    if (page == 26) assert(strstr(topic.a.body, "throwing knife count"));
    if (page == 36) {
        assert(strstr(topic.a.body, p.bodyTurn ? "Turn both hands" : "Stick only is active"));
        assert(strstr(topic.b.body, "100%") && strstr(topic.c.body, p.swap ? "left stick" : "right stick"));
    }
    if (page == 39) assert(strstr(topic.b.body, "average") && strstr(topic.b.body, "difference"));
    if (page == 40) assert(strstr(topic.b.body, "Kalash") && strstr(topic.b.body, "Tikhar"));
    if (page == 41) assert(strstr(topic.a.body, "Skip intro"));
    if (page == 42) assert(strstr(topic.c.body, "MetroVR-last-events.txt"));
    int vertices = 0, selected = 0, labels = 0;
    std::set<std::string> text;
    std::set<std::string> bindings[2];
    auto measure = [](const char* s, float h) { return float(strlen(s)) * h * .45f; };
    auto label = [&](const char* s, float x, float y, float h, VRTips::Color) {
        assert(s && *s && x >= 0 && y >= 0 && h > 0);
        assert(x + measure(s, h) <= 4096 && y + h <= 4096);
        if (x == 107 && y > 418 && y < 1670) {
            ++labels;
            if (strcmp(s, topic.name) == 0) ++selected;
        }
        text.insert(s);
        if (page < 2 && y >= 1030 && y < 1632)
            bindings[x < 1302 ? 0 : 1].insert(s);
    };
    auto vertex = [&](float x, float y, VRTips::Color) {
        assert(x >= 0 && x <= 4096 && y >= 0 && y <= 4096);
        ++vertices;
    };
    VRTips::Paint(page, p, measure, label, vertex);
    assert(vertices > 0 && vertices % 3 == 0 && vertices * 7 * sizeof(float) <= 262144);
    assert(selected == 1 && labels == 12);
    assert(text.count(p.pad ? "D-PAD   UP / DOWN" : "LEFT STICK   UP / DOWN"));
    if (page < 2) {
        assert(strcmp(topic.name, page ? "Left-hand controls" : "Right-hand controls") == 0);
        for (auto button : {"A", "B", "X", "Y", "Stick", "Trigger", "Grip", "System", "Menu"})
            assert(text.count(button));
        assert(text.count(page ? "Right Trigger + L3 (press left stick)" :
            p.swap ? "Left Trigger + L3 (press left stick)" : "Left Trigger + R3 (press right stick)"));
        const auto& mainHand = bindings[page == 0 ? 1 : 0];
        const auto& support = bindings[page == 0 ? 0 : 1];
        assert(bindings[0].count("L3") && bindings[1].count("R3"));
        assert(bindings[p.swap ? 1 : 0].count("Sprint"));
        const char* manualAction = "Drop mag / open or close gun";
        assert(bindings[p.swap ? 0 : 1].count(p.manual ? manualAction : "Manual reload off"));
        assert(support.count("Night vision gesture") && support.count("Use / grab / support"));
        assert(support.count(p.manual && p.triggerGrab ? "Pump / reload grab" : "Pump Grab"));
        assert(support.count("Reload grab") == size_t(p.manual && !p.triggerGrab));
        assert(!mainHand.count("Pump Grab") && !mainHand.count("Pump / reload grab"));
        for (auto expected : {"Fire / use item in hand", "Use / holster /", "Unholster / grab"})
            assert(mainHand.count(expected));
        const bool splitX = page == 1 && p.manual;
        for (auto expected : {"X tap", "X hold", "Auto reload"})
            assert(bindings[0].count(expected) == size_t(splitX));
        assert(bindings[0].count("Reload") == size_t(!splitX));
        if (splitX) assert(bindings[0].count(manualAction));
        assert(!text.count("Click"));
    }
    for (const auto& line : text) {
        assert(line.find("wheel") == std::string::npos && line.find("Wheel") == std::string::npos);
        assert(line != "Equipment shortcuts");
        assert(line.find("Quest") == std::string::npos && line.find("QUEST") == std::string::npos);
    }
    if (strcmp(topic.name, "Inventory swaps") == 0) {
        assert(strcmp(topic.a.body, "With all three long weapon slots filled, hold the pack in your support hand.") == 0);
        assert(strstr(topic.b.heading, "third long weapon") && strstr(topic.b.body, "dominant hand") && strstr(topic.b.body, "Tap Grip to swap"));
    }
}

static void CheckWelcome()
{
    VRWelcome::Confirm key;
    assert(!key.Update(false, false));
    assert(!key.Update(true, true));  // Already held when the image appears.
    assert(!key.Update(true, false));
    assert(!key.Update(true, true));
    assert(!key.Update(false, true)); // Tracking lost during a press.
    assert(!key.Update(true, false));
    assert(!key.Update(true, true));
    assert(!key.Update(true, true));
    assert(key.Update(true, false));

    std::string copy;
    int vertices = 0;
    VRWelcome::Paint([](const char* s, float h) { return float(strlen(s))*h*.45f; },
        [&](const char* s, float x, float y, float h, VRTips::Color) {
            assert(h > 0 && x >= 0 && y >= 0 && y+h < 4096);
            if (strcmp(s, "Press A to Continue") == 0) assert(x > 1024 && y > 1500);
            if (copy != s) {
                if (!copy.empty()) copy += " ";
                copy += s;
            }
        }, [&](float, float, VRTips::Color) { ++vertices; });
    assert(vertices > 0 && vertices % 3 == 0 && vertices * 7 * sizeof(float) <= 262144);
    assert(copy == "Metro 2033 Redux VR Mod By D-Rey Thank you for playing my mod for this amazing game! "
        "Please go through the VR Menu located in the game's Options screen (Main Menu and Pause Menu) "
        "to set up the game the way you want to play it. Open VR Menu > Tips for help with controls. "
        "The last tip covers diagnostics and sending logs. You can test every gun, attachment, and manual "
        "reloading in the Firing Range located in the Chapters selection screen. Press A to Continue");
}

int main()
{
    CheckWelcome();
    const auto support = VRTips::Topic(VRTips::Count - 1, {});
    assert(strcmp(support.name, "Diagnostics") == 0);
    assert(strstr(support.a.body, "crash") && strstr(support.a.body, "Send Logs"));
    assert(strstr(support.b.body, "Capture Now") && strstr(support.c.body, "Start Capture"));
    assert(strstr(support.c.body, "Stop Capture") && strstr(support.c.body, "Send Logs"));
    const auto stereo = VRTips::Topic(VRTips::Count - 2, {});
    assert(strstr(stereo.a.body, "Stereo alignment") && strstr(stereo.b.body, "once"));
    assert(strstr(stereo.c.body, "stereo-left.jpg") && strstr(stereo.c.body, "stereo-right.jpg"));
    const auto last = VRTips::Topic(VRTips::Count - 3, {});
    assert(strcmp(last.name, "OFXR frame generation") == 0);
    assert(strstr(last.b.body, "OpenXR and True Stereo") && strstr(last.b.body, "OFXR frame generation"));
    for (int flags = 0; flags < 16384; ++flags) {
        auto flag = [=](int bit) { return (flags & (1 << bit)) != 0; };
        VRTips::Preferences p{flag(0), flag(1), flag(2), flag(3), flag(4), flag(5),
            flag(6), flag(7), flag(8), flag(9), flag(10), flag(11), flag(12), flag(13)};
        std::set<std::string> topics;
        for (int i = 0; i < VRTips::Count; ++i) {
            CheckPage(i, p);
            assert(topics.insert(VRTips::Topic(i, p).name).second);
        }
    }
    printf("PASS %d Tips pages across 16384 preference combinations\n", VRTips::Count);
}
