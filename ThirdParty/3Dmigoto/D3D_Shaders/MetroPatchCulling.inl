// Only for Legacy's 417FAF80A8D0F9D5 hull shader paired with the qualified
// domain shader. Prepend a per-eye rejection test to its patch constants.
// Preserve the native factor program byte for byte, including shared edges.
vector<DWORD> CullOffscreenMetroPatches(const void* bytecode, size_t length)
{
    if (length != 3040) return {};
    vector<DWORD> shader(length / sizeof(DWORD));
    memcpy(shader.data(), bytecode, length);
    if (shader[0] != 0x43425844 || shader[6] != length || shader[7] != 6
        || shader[12] != 740 || shader[13] != 2884
        || shader[185] != 0x58454853 || shader[186] != 2136 || shader[188] != 534
        || shader[198] != 0x01000073 || shader[223] != 0x02000068 || shader[224] != 6
        || shader[225] != 0x09000000) return {};

    // b0 = domain projection (rows 6..9), b1 = cb_surface. The control
    // points are already in view space. Use the same origin and pose as DS.
    vector<DWORD> prefix;
    auto emit = [&](const string& line) {
        const auto words = assembleIns(line);
        if (words.empty() || (words.front() >> 24) != words.size())
            throw runtime_error("Invalid hull instruction");
        prefix.insert(prefix.end(), words.begin(), words.end());
    };
    try {
        emit("dcl_constantbuffer CB0[10], immediateIndexed");
        emit("dcl_constantbuffer CB1[3], immediateIndexed");
        shader.insert(shader.begin() + 198, prefix.begin(), prefix.end());
        const auto body = 225 + prefix.size();
        prefix.clear();
        for (unsigned i = 0; i < 3; ++i) {
            string index = to_string(i);
            emit("mov r" + index + ".xyz, vicp[" + index + "][2].xyzx");
            emit("mov r" + index + ".w, l(1.000000)");
            emit("add r3." + string(1, "xyz"[i]) + ", -vicp[" + index + "][3].w, l(1.000000)");
        }
        // DS 0981A1BAE722A32B blends the barycentric point halfway
        // towards its projections on the three vertex tangent planes.
        // For weights a_i and longest edge L, its movement is bounded by
        // L * (1 - sum(a_i^2)) / 2 <= L/3. Include rounding slack.
        emit("add r4.xyz, r0.xyzx, -r1.xyzx");
        emit("dp3 r4.w, r4.xyzx, r4.xyzx");
        emit("add r4.xyz, r0.xyzx, -r2.xyzx");
        emit("dp3 r5.x, r4.xyzx, r4.xyzx");
        emit("max r4.w, r4.w, r5.x");
        emit("add r4.xyz, r1.xyzx, -r2.xyzx");
        emit("dp3 r5.x, r4.xyzx, r4.xyzx");
        emit("max r4.w, r4.w, r5.x");
        emit("sqrt r4.w, r4.w");
        emit("dp3 r5.x, r0.xyzx, r0.xyzx");
        emit("sqrt r5.x, r5.x");
        emit("mad r5.y, r5.x, l(0.001000), l(0.001000)");
        emit("mad r5.y, r4.w, l(0.335000), r5.y");

        // The DS displaces along a normalized vector. With UNORM samples
        // the height is (2*t0-1) + 7*(t1-0.5), scaled by 0.9 * cb5[2].w
        // and interpolated 1-vicp[3].w. Its distance fade cannot exceed
        // saturate(1 - max(0, length(p0)-L-smoothing)/28).
        emit("max r3.x, |r3.x|, |r3.y|");
        emit("max r3.x, r3.x, |r3.z|");
        emit("mad r3.x, r3.x, l(4.100000), l(0.001000)");
        emit("mul r3.x, r3.x, |cb1[2].w|");
        emit("add r5.z, r4.w, r5.y");
        emit("add r5.z, r5.z, -r5.x");
        emit("mad_sat r5.z, r5.z, l(0.035700), l(1.001000)");
        emit("mad r3.w, r3.x, r5.z, r5.y");

        // Reject only when all corners are beyond the SAME homogeneous
        // side plane by more than the bound, in that plane's own units.
        // Ignore near/far so reverse Z and depth-clamp state do not matter.
        emit("mov r5.w, l(0)");
        for (const char* row : {"cb0[6]", "-cb0[6]", "cb0[7]", "-cb0[7]"}) {
            emit(string("add r4.xyzw, cb0[9].xyzw, ") + row + ".xyzw");
            emit("dp4 r5.x, r4.xyzw, r0.xyzw");
            emit("dp4 r5.y, r4.xyzw, r1.xyzw");
            emit("dp4 r5.z, r4.xyzw, r2.xyzw");
            emit("max r5.x, r5.x, r5.y");
            emit("max r5.x, r5.x, r5.z");
            emit("dp3 r5.y, r4.xyzx, r4.xyzx");
            emit("sqrt r5.y, r5.y");
            emit("mad r5.x, r5.y, r3.w, r5.x");
            emit("lt r5.x, r5.x, l(-0.001000)");
            emit("or r5.w, r5.w, r5.x");
        }
        emit("if_nz r5.w");
        emit("mov o0.x, l(0)");
        emit("mov o1.x, l(0)");
        emit("mov o2.x, l(0)");
        emit("mov o3.x, l(0)");
        emit("ret");
        emit("endif");
        shader.insert(shader.begin() + body, prefix.begin(), prefix.end());
    } catch (const exception&) {
        return {};
    }
    const DWORD extra = static_cast<DWORD>(shader.size() * sizeof(DWORD) - length);
    shader[6] += extra;
    shader[13] += extra;
    shader[186] += extra;
    shader[188] += extra / sizeof(DWORD);
    const auto hash = ComputeHash(reinterpret_cast<const byte*>(shader.data() + 5), shader[6] - 20);
    memcpy(shader.data() + 1, hash.data(), 4 * sizeof(DWORD));
    return shader;
}
