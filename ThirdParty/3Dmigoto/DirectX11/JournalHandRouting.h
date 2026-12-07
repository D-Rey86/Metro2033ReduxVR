#pragma once

struct JournalHandRouting {
	bool independentRightHand;
	bool freezeEmptyHand;
};

inline void KeepJournalPrintReadable(float page[16], float centerX, bool reflected) {
    if (!reflected) return;
    for (int row = 0; row < 4; ++row) {
        float* axis = page + row*4;
        axis[3] += 2.f * centerX * axis[0];
        axis[0] = -axis[0];
    }
}

// The journal is equipment, not an empty hand. Retain its native grip pose and
// the same viewmodel parent as the book/text. Charger keeps its existing priority.
inline JournalHandRouting GetJournalHandRouting(bool left, bool handOnly,
	bool charger, bool journal, bool lateVisible, bool articulatedLate = false)
{
	JournalHandRouting routing;
	routing.independentRightHand = !left && (charger || (handOnly && !journal));
	routing.freezeEmptyHand = !left && handOnly && !charger
        && (!lateVisible || articulatedLate) && !journal;
	return routing;
}
