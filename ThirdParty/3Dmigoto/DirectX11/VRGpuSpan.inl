// Only touched by the Present producer. Each completed span is attributed
// to its original sample, never to the later frame that polled it.
struct Span {
    ID3D11Query *clock{}, *begin{}, *end{};
    unsigned index{};
    bool pending{};
    void clear() {
        if (clock) clock->Release();
        if (begin) begin->Release();
        if (end) end->Release();
        *this = {};
    }
};
static Span ring[8], *openSpan = nullptr;
static bool unavailable{};
static History<FrameSample> frames;
static double submitMs = -1, presentMs = -1;
static unsigned submittedW{}, submittedH{};
static LONGLONG threadCpu{};
static double ticksToMs() {
    static const double factor = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return 1000.0 / f.QuadPart;
    }();
    return factor;
}

void Presented(LONGLONG start) { presentMs = (Ticks() - start) * ticksToMs(); }

void FinishRender(ID3D11DeviceContext* context)
{
    if (openSpan) {
        context->End(openSpan->end);
        context->End(openSpan->clock);
        openSpan->pending = true;
        openSpan = nullptr;
    }
    // Give the driver five frames. Never flush or spin, even if it is still busy.
    auto& slot = ring[(frames.next + 3) % ARRAYSIZE(ring)];
    if (!slot.pending) return;
    D3D11_QUERY_DATA_TIMESTAMP_DISJOINT d{};
    UINT64 a{}, b{};
    const UINT flags = D3D11_ASYNC_GETDATA_DONOTFLUSH;
    auto hr = context->GetData(slot.clock, &d, sizeof(d), flags);
    if (hr == S_FALSE) return;
    if (hr == S_OK && !d.Disjoint && d.Frequency) {
        auto first = context->GetData(slot.begin, &a, sizeof(a), flags);
        auto last = context->GetData(slot.end, &b, sizeof(b), flags);
        if (first == S_FALSE || last == S_FALSE) return;
        if (first == S_OK && last == S_OK && b > a && slot.index < frames.count)
            frames.samples[slot.index].span = 1000.0 * (b - a) / d.Frequency;
    }
    slot.pending = false;
}

void StartRender(ID3D11Device* device, ID3D11DeviceContext* context)
{
    if (unavailable || !frames.resumed || openSpan) return;
    auto& slot = ring[frames.next % ARRAYSIZE(ring)];
    if (slot.pending) return;
    if (!slot.clock) {
        D3D11_QUERY_DESC clock{D3D11_QUERY_TIMESTAMP_DISJOINT, 0}, stamp{D3D11_QUERY_TIMESTAMP, 0};
        if (FAILED(device->CreateQuery(&clock, &slot.clock)) ||
            FAILED(device->CreateQuery(&stamp, &slot.begin)) ||
            FAILED(device->CreateQuery(&stamp, &slot.end))) {
            unavailable = true;
            slot.clear();
            return;
        }
    }
    slot.index = frames.next;
    context->Begin(slot.clock);
    context->End(slot.begin);
    openSpan = &slot;
}
