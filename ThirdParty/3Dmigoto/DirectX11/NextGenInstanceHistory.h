#pragma once
#include "NextGenInstanceFormat.h"

namespace NextGenInstanceHistory {
using NextGenInstanceFormat::Payload;
// One caller-qualified geometry/object/pass key. Native ring offsets are not
// identities. Retain the exact current rows actually submitted, including native
// fallback frames, rather than reconstructing an earlier controller transform.
struct History {
    Payload native = {}, submitted = {};
    std::uint64_t epoch = 0;
    unsigned frame = 0;
    bool valid = false;

    Payload Submit(const Payload &source, const float *desiredCurrent,
        unsigned now, std::uint64_t currentEpoch)
    {
        if (valid && epoch == currentEpoch && frame == now) {
            if (!std::memcmp(&source, &native, sizeof(source))) return submitted;
            valid = false; // Multiple different instances under one key: refuse.
            return source;
        }
        Payload result = source;
        const bool continuous = valid && epoch == currentEpoch && now - frame == 1
            && !std::memcmp(source.previous, native.current, sizeof(source.previous));
        if (continuous) {
            std::memcpy(result.previous, submitted.current, sizeof(result.previous));
            if (desiredCurrent)
                std::memcpy(result.current, desiredCurrent, sizeof(result.current));
        }
        native = source; submitted = result;
        frame = now; epoch = currentEpoch; valid = currentEpoch != 0;
        return result;
    }
};
}
