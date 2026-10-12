#include "../ThirdParty/3Dmigoto/DirectX11/ControllerGripPose.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

static void rotation(unsigned axis, float angle, float m[12]) {
    std::memset(m, 0, 12 * sizeof(float)); m[0] = m[5] = m[10] = 1;
    const unsigned a = (axis + 1) % 3, b = (axis + 2) % 3;
    m[a * 4 + a] = m[b * 4 + b] = std::cos(angle);
    m[a * 4 + b] = -std::sin(angle); m[b * 4 + a] = std::sin(angle);
}
static void require(bool condition) { if (!condition) std::abort(); }
int main(int argc, char** argv) {
    using namespace ControllerGripPose;
    using namespace NativeVisualReplay;
    require(argc == 2);
    FILE* file = nullptr; require(!fopen_s(&file, argv[1], "rb"));
    unsigned count = 0; require(std::fread(&count, sizeof(count), 1, file) == 1 && count && count < 4096);
    unsigned cases = 0;
    for (unsigned fixture = 0; fixture < count; ++fixture) {
        unsigned kind = 0; float measured[12];
        require(std::fread(&kind, sizeof(kind), 1, file) == 1);
        require(std::fread(measured, sizeof(measured), 1, file) == 1);
        const auto space = static_cast<Space>(kind);
        Component component; require(component.Store(space, measured, true));
        for (unsigned axis = 0; axis < 3; ++axis) for (int angle = -12; angle <= 12; ++angle) {
            float device[12], inverseDevice[12], recovered[12]; rotation(axis, angle * .25f, device);
            device[3] = .4f; device[7] = 1.3f; device[11] = -.6f;
            Sample sample; require(sample.Store(component, device, true, true, 2, 100, 4));
            require(MountInverse(device, inverseDevice));
            MountMultiply(inverseDevice, sample.trackingFromSpace, recovered);
            for (unsigned i = 0; i < 12; ++i) require(std::fabs(recovered[i] - measured[i]) < 2e-6f);
            float local[12]; rotation(1, .4f, local); local[3] = .017f; local[7] = -.032f; local[11] = .055f;
            // Model-chart reflection must survive exactly once.
            for (unsigned r = 0; r < 3; ++r) local[r * 4 + 2] *= -1;
            float attached[12], inverseGrip[12]; require(Attach(sample, space, local, attached));
            require(MountInverse(sample.trackingFromSpace, inverseGrip));
            MountMultiply(inverseGrip, attached, recovered);
            for (unsigned i = 0; i < 12; ++i) require(std::fabs(recovered[i] - local[i]) < 2e-6f);
            require(sample.Get(100, 4, space, recovered)); require(sample.Get(101, 4, space, recovered));
            require(!sample.Get(102, 4, space, recovered)); require(!sample.Get(99, 4, space, recovered));
            require(!sample.Get(100, 5, space, recovered)); require(!sample.Get(100, 4, Space::None, recovered));
            require(!Attach(sample, Space::None, local, attached));
            // Earlier startup poses never define the attachment's final basis.
            Sample other; float startup[12]; rotation((axis + 1) % 3, -.92f, startup);
            require(other.Store(component, startup, true, true, 2, 1, 4));
            require(other.Store(component, device, true, true, 2, 100, 4));
            for (unsigned i = 0; i < 12; ++i) require(other.trackingFromSpace[i] == sample.trackingFromSpace[i]);
            require(!other.Store(component, device, true, false, 2, 100, 4));
            require(!other.Get(100, 4, space, recovered));
            require(!other.Store(component, device, false, true, 2, 100, 4));
            require(!other.Store(component, device, true, true, ~0u, 100, 4));
            ++cases;
        }
        Component invalid; require(!invalid.Store(space, measured, false));
        require(!invalid.Store(Space::None, measured, true));
        float bad[12]; std::memcpy(bad, measured, sizeof(bad)); bad[0] = std::numeric_limits<float>::quiet_NaN();
        require(!invalid.Store(space, bad, true));
        std::memcpy(bad, measured, sizeof(bad)); for (unsigned r = 0; r < 3; ++r) bad[r * 4] *= -1;
        require(!invalid.Store(space, bad, true));
        require(!invalid.Store(space, nullptr, true));
    }
    require(std::fgetc(file) == EOF); std::fclose(file);
    std::printf("PASS %u attachment/startup/tracking/frame/chart cases over %u measured runtime component fixtures\n", cases, count);
}
