#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cmath>

// Measured NextGen layouts. Keep these separate from the legacy 64-byte
// registry until the complete submission and bone-history paths are ported.
namespace NextGenInstanceFormat {
enum class Kind : unsigned char { None, FloatMetadata, UintMetadata };

inline bool SemanticEquals(const char *name, const char *expected)
{
	if (!name) return false;
	for (; *name && *expected; ++name, ++expected) {
		const unsigned char c = static_cast<unsigned char>(*name);
		if ((c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c) != *expected)
			return false;
	}
	return !*name && !*expected;
}

// Descriptor is D3D11_INPUT_ELEMENT_DESC in the wrapper. The template keeps
// the format contract testable without a graphics device or Windows headers.
template<class Descriptor>
Kind Classify(const Descriptor *elements, unsigned count)
{
	if (!elements || count < 7 || count > 32) return Kind::None;
	unsigned mask = 0;
	Kind result = Kind::None;
	for (unsigned i = 0; i < count; ++i) {
		const auto &e = elements[i];
		if (e.InputSlot != 1) continue;
		const Kind kind = SemanticEquals(e.SemanticName, "xform") ? Kind::FloatMetadata
			: SemanticEquals(e.SemanticName, "inst") ? Kind::UintMetadata : Kind::None;
		if (kind == Kind::None || (result != Kind::None && kind != result) ||
			e.SemanticIndex >= 7 || (mask & (1u << e.SemanticIndex)) ||
			e.AlignedByteOffset != e.SemanticIndex * 16 ||
			unsigned(e.InputSlotClass) != 1 || e.InstanceDataStepRate != 1)
			return Kind::None;
		const unsigned format = e.SemanticIndex < 6 || kind == Kind::FloatMetadata ? 2u : 3u;
		if (unsigned(e.Format) != format) return Kind::None;
		result = kind;
		mask |= 1u << e.SemanticIndex;
	}
	return mask == 0x7fu ? result : Kind::None;
}

struct Payload {
	float current[12];
	float previous[12];
	std::uint32_t metadata[4];
};
static_assert(sizeof(Payload) == 112, "Native NextGen instance stride");
static_assert(offsetof(Payload, previous) == 48, "Native previous transform offset");
static_assert(offsetof(Payload, metadata) == 96, "Native opaque metadata offset");

inline bool FiniteTransforms(const Payload &p)
{
	for (unsigned i = 0; i < 12; ++i)
		if (!std::isfinite(p.current[i]) || !std::isfinite(p.previous[i])) return false;
	return true;
}

inline Payload WithTransforms(const Payload &native,
	const float (&current)[12], const float (&previous)[12])
{
	Payload result = native;
	std::memcpy(result.current, current, sizeof(result.current));
	std::memcpy(result.previous, previous, sizeof(result.previous));
	return result;
}

// Only the rows actually consumed by identified geometry may be replaced.
// Native current bones start at row1, previous bones at row3. Preserve the
// previous prefix and unused tail. The source must be the actual submitted
// previous-frame palette, qualified by the caller's object/epoch history.
inline bool PreviousBones(void *output, std::size_t outputBytes,
	const void *nativePrevious, std::size_t previousBytes,
	const void *submittedPreviousCurrent, std::size_t currentBytes,
	unsigned usedRows)
{
	if (!output || !nativePrevious || !submittedPreviousCurrent ||
		outputBytes != 3888 || previousBytes != 3888 || currentBytes != 3856 ||
		!usedRows || usedRows > 240 || usedRows % 3) return false;
	const auto destination = reinterpret_cast<std::uintptr_t>(output);
	const auto source = reinterpret_cast<std::uintptr_t>(submittedPreviousCurrent);
	// The native-prefix copy must not overwrite the retained current palette.
	if (destination <= source ? source - destination < outputBytes
		: destination - source < currentBytes) return false;
	std::memmove(output, nativePrevious, previousBytes);
	std::memmove(static_cast<unsigned char *>(output) + 48,
		static_cast<const unsigned char *>(submittedPreviousCurrent) + 16, usedRows * 16);
	return true;
}
}
