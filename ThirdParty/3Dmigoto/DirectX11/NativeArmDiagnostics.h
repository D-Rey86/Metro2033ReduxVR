#pragma once
// Private qualification builds expose bounded read-only counters through PDBs.
// Shipping builds have no counter writes, capture probes, or formatted logging.
#if defined(METRO_IK_DIAGNOSTICS)
#define ARM_DIAGNOSTIC(...) do { __VA_ARGS__; } while (false)
#else
#define ARM_DIAGNOSTIC(...) do { } while (false)
#endif
