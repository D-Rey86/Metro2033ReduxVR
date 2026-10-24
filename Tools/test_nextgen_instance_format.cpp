#include "../ThirdParty/3Dmigoto/DirectX11/NextGenInstanceFormat.h"
#include <array>
#include <cassert>
#include <limits>
#include <cstdio>
struct Element {
	const char *SemanticName;
	unsigned SemanticIndex, Format, InputSlot, AlignedByteOffset, InputSlotClass, InstanceDataStepRate;
};
int main()
{
	using namespace NextGenInstanceFormat;
	std::array<Element, 8> elements{};
	for (unsigned i = 0; i < 7; ++i) elements[i] = { "xform", i, 2, 1, i * 16, 1, 1 };
	assert(Classify(elements.data(), 7) == Kind::FloatMetadata);
	for (auto &e : elements) e.SemanticName = "INST";
	elements[6].Format = 3;
	assert(Classify(elements.data(), 7) == Kind::UintMetadata);
	// The measured rigid layout is not the legacy eight-element particle format.
	elements[7] = { "inst", 7, 2, 1, 112, 1, 1 };
	assert(Classify(elements.data(), 8) == Kind::None);
	assert(Classify(elements.data(), 6) == Kind::None);
	elements[6].SemanticIndex = 5;
	assert(Classify(elements.data(), 7) == Kind::None);
	elements[6].SemanticIndex = 6; elements[6].AlignedByteOffset = 80;
	assert(Classify(elements.data(), 7) == Kind::None);
	elements[6].AlignedByteOffset = 96; elements[6].InstanceDataStepRate = 0;
	assert(Classify(elements.data(), 7) == Kind::None);
	elements[6].InstanceDataStepRate = 1; elements[0].SemanticName = "xform";
	assert(Classify(elements.data(), 7) == Kind::None);
	Payload native{};
	native.metadata[0] = 0x7fc00001; native.metadata[1] = 0xffffffff;
	native.metadata[2] = 0x80000000; native.metadata[3] = 0x12345678;
	assert(FiniteTransforms(native)); // Metadata is opaque, including float-NaN bit patterns.
	float current[12]{}, previous[12]{};
	for (unsigned i = 0; i < 12; ++i) { current[i] = float(i + 1); previous[i] = float(i + 21); }
	const auto merged = WithTransforms(native, current, previous);
	assert(!std::memcmp(merged.metadata, native.metadata, 16));
	assert(!std::memcmp(merged.current, current, 48));
	assert(!std::memcmp(merged.previous, previous, 48));
	native.previous[4] = std::numeric_limits<float>::quiet_NaN();
	assert(!FiniteTransforms(native));
	std::array<unsigned char, 3856> submitted{};
	std::array<unsigned char, 3888> old{}, output{};
	for (unsigned i = 0; i < submitted.size(); ++i) submitted[i] = (i * 7) & 255;
	for (unsigned i = 0; i < old.size(); ++i) old[i] = (i * 3 + 1) & 255;
	// Captured normal-hand bone indices are row0,3,...105: exactly108 used rows.
	assert(PreviousBones(output.data(), output.size(), old.data(), old.size(), submitted.data(), submitted.size(), 108));
	assert(!std::memcmp(output.data(), old.data(), 48));
	assert(!std::memcmp(output.data() + 48, submitted.data() + 16, 108 * 16));
	assert(!std::memcmp(output.data() + 48 + 108 * 16, old.data() + 48 + 108 * 16, old.size() - 48 - 108 * 16));
	const auto before = output;
	assert(!PreviousBones(output.data(), output.size(), old.data(), old.size(), submitted.data(), submitted.size(), 241));
	assert(!PreviousBones(output.data(), output.size(), old.data(), old.size(), submitted.data(), submitted.size(), 107));
	assert(!PreviousBones(output.data(), output.size(), old.data(), old.size(), output.data(), 3856, 108));
	assert(output == before);
	puts("NextGen instance format and bounded bone-history tests passed.");
}
