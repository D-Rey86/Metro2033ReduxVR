// Run only in the isolated directory created by run_cpp_tests.ps1.
#define NOMINMAX
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <share.h>
#include <string>
#include <d3d11.h>
#include "../ThirdParty/3Dmigoto/DirectX11/VRDiagnostics.h"
#include "../ThirdParty/3Dmigoto/DirectX11/VRDiagnostics.inl"

#pragma comment(lib,"dxgi.lib")
#pragma comment(lib,"psapi.lib")
static std::string readReport(const char* name)
{
    std::ifstream file(name);
    assert(file);
    return {std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>()};
}

int main()
{
    using namespace VRDiagnostics;
    assert(!Recording());
    FrameSample title;
    title.scene = 1;
    title.paused = true;
    assert(Ready(title));
    FrameSample pause = title;
    pause.scene = 3;
    assert(!Ready(pause));
    InputSample input;
    input.paused = true;
    assert(!Ready(input));

    // The previous capture ends before Measure consumes the final Present.
    // No part of that unfinished interval belongs to the next capture.
    submitMs = 17;
    presentMs = 23;
    title.eyeW = title.eyeH = 1024;
    ConsumePresentation(title, 0);
    assert(title.submit < 0 && title.present < 0 && !title.eyeW && !title.eyeH);
    assert(submitMs < 0 && presentMs < 0);
    submitMs = 2;
    presentMs = 3;
    ConsumePresentation(title, 1);
    assert(title.submit == 2 && title.present == 3);
    displayHz = 90;
    frames.marker = 100;
    frames.resumed = 105;
    frames.count = frames.next = 6;
    for (unsigned i = 0; i < frames.count; ++i) {
        auto& row = frames.samples[i];
        row = i < 3 ? title : pause;
        if (i == 4) row.scene = 2;
        if (i == 5) { row.scene = 0; row.paused = false; }
        row.frame = i;
        row.time = 105 + i * 10;
        row.interval = i == 2 ? 30 : 10;
        row.predictedPeriodMs = 20;
    }
    frames.samples[2].span = 4.5;
    SaveHistory<FrameSample>(&frames);
    assert(state.load() == State::Saved);
    const auto summary = readReport("vr_diagnostics/frame-summary.txt");
    for (auto expected : {"scene=main_menu samples=3 intervals=2 d3d_missing=2 compositor_valid=0",
            "fps=50.00 median_ms=20.000 p95_ms=30.000 p99_ms=30.000",
            "over_period=1/2", "period_disagreement_gt2pct=2",
            "scene=pause samples=1 intervals=0", "scene=loading samples=1 intervals=0",
            "scene=gameplay samples=1 intervals=0"})
        assert(summary.find(expected) != std::string::npos);
    const auto csv = readReport("vr_diagnostics/frame-pacing.csv");
    assert(csv.find(",0,,,,,,20.0000,,main_menu,") != std::string::npos);
    assert(std::count(csv.begin(),csv.end(),'\n') == 7);

    auto& inputs = Buffer(input);
    inputs.resumed = 3;
    inputs.count = inputs.next = 3;
    inputs.samples[0].time = 1;
    inputs.samples[1].time = 3;
    inputs.samples[1].paused = true;
    inputs.samples[2].time = 4;
    SaveHistory<InputSample>(&inputs);
    const auto text = readReport("vr_diagnostics/input-tracking.csv");
    assert(std::count(text.begin(),text.end(),'\n') == 2);
    assert(!Recording());
}
