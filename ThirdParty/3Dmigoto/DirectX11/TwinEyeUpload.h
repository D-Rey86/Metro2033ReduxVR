#pragma once

#include <cstring>

// One entry per private True Stereo constant buffer. The other CPU copies
// can be pending an upload or patched for a custom VS, so neither proves
// what the pixel shader actually has. Compare all bytes, including padding.
class TwinEyeUpload {
	ID3D11DeviceContext1 *owner = nullptr;
	ID3D11Buffer *target = nullptr;
	unsigned char uploaded[352];
	UINT size = 0;
	bool valid = false;

public:
	void Reset() {
		owner = nullptr;
		target = nullptr;
		valid = false;
	}

	void Created(ID3D11DeviceContext1 *ctx, ID3D11Buffer *buffer, UINT slot, UINT width) {
		Reset(); // A replacement can reuse the same address.
		if ((slot == 0 && width == 208) || (slot == 1 && width == 352)) {
			owner = ctx;
			size = width;
			target = buffer;
		}
	}

	void Invalidate() { valid = false; }

	bool Write(ID3D11DeviceContext1 *ctx, ID3D11Buffer *buffer, UINT width, const void *bytes) {
		if (ctx != owner || buffer != target || width != size) {
			Invalidate();
		} else {
			if (valid && std::memcmp(uploaded, bytes, width) == 0)
				return false;
			std::memcpy(uploaded, bytes, width);
			valid = true;
		}
		ctx->UpdateSubresource(buffer, 0, nullptr, bytes, 0, 0);
		return true;
	}
};
