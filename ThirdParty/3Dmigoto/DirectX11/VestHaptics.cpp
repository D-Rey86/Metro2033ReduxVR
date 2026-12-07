#include "VestHaptics.h"

#include <windows.h>
#include <winhttp.h>
#include <array>
#include <atomic>
#include <string>

#pragma comment(lib, "winhttp.lib")

namespace VestHaptics {
namespace {
constexpr unsigned ImpactSlots = 16;
constexpr unsigned SlotCount = ImpactSlots + unsigned(Channel::Count) - 1;
constexpr DWORD MaxAgeMs = 250;
constexpr DWORD RetryMs = 5000;

struct Request {
    Frame frame;
    ULONGLONG time;
    unsigned generation, slot;
};

SRWLOCK lock = SRWLOCK_INIT;
std::array<Request, 32> queue{};
unsigned readIndex = 0, count = 0, generation = 0, impactSlot = 0;
unsigned strength = 100;
bool stopPending = false;
std::atomic<bool> enabled{false}, connected{false};
HANDLE wake = nullptr;

void CancelQueue()
{
    readIndex = count = 0;
    ++generation;
    stopPending = true;
    if (wake) SetEvent(wake);
}

struct InternetHandle {
    HINTERNET value;
    explicit InternetHandle(HINTERNET handle) : value(handle) {}
    ~InternetHandle() { if (value) WinHttpCloseHandle(value); }
    InternetHandle(const InternetHandle&) = delete;
    InternetHandle& operator=(const InternetHandle&) = delete;
};

enum Signal : unsigned { Sent = 1, Headers = 2, Read = 4, Written = 8, Failed = 16, Closed = 32 };

struct Io {
    const HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    std::atomic<unsigned> signals{0};
    SRWLOCK callbackLock = SRWLOCK_INIT;

    ~Io() { if (event) CloseHandle(event); }

    void Notify(Signal signal)
    {
        AcquireSRWLockExclusive(&callbackLock);
        signals.fetch_or(signal, std::memory_order_release);
        SetEvent(event);
        ReleaseSRWLockExclusive(&callbackLock);
    }

    bool Take(Signal signal)
    {
        AcquireSRWLockExclusive(&callbackLock);
        const bool ready = (signals.fetch_and(~unsigned(signal), std::memory_order_acq_rel) & signal) != 0;
        ReleaseSRWLockExclusive(&callbackLock);
        return ready;
    }

    bool Wait(Signal signal, DWORD timeout = 1000)
    {
        const auto start = GetTickCount64();
        while (!Take(signal)) {
            if (signal != Closed && (signals.load(std::memory_order_acquire) & Failed)) return false;
            const auto elapsed = GetTickCount64() - start;
            if (timeout != INFINITE && elapsed >= timeout) return false;
            if (WaitForSingleObject(event, timeout == INFINITE ? INFINITE : timeout - DWORD(elapsed)) != WAIT_OBJECT_0)
                return false;
        }
        return true;
    }

    void Close(HINTERNET handle)
    {
        // The last callback releases the reference to this context and the
        // caller's async buffers. This wait runs on the vest worker only.
        WinHttpCloseHandle(handle);
        Wait(Closed, INFINITE);
    }
};

void CALLBACK OnIo(HINTERNET, DWORD_PTR context, DWORD status, void* info, DWORD size)
{
    if (!context) return;
    auto& io = *reinterpret_cast<Io*>(context);
    switch (status) {
    case WINHTTP_CALLBACK_STATUS_SENDREQUEST_COMPLETE: io.Notify(Sent); break;
    case WINHTTP_CALLBACK_STATUS_HEADERS_AVAILABLE: io.Notify(Headers); break;
    case WINHTTP_CALLBACK_STATUS_WRITE_COMPLETE: io.Notify(Written); break;
    case WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING: io.Notify(Closed); break;
    case WINHTTP_CALLBACK_STATUS_REQUEST_ERROR: io.Notify(Failed); break;
    case WINHTTP_CALLBACK_STATUS_READ_COMPLETE:
        if (size == sizeof(WINHTTP_WEB_SOCKET_STATUS) &&
            static_cast<const WINHTTP_WEB_SOCKET_STATUS*>(info)->eBufferType == WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE)
            io.Notify(Failed);
        else io.Notify(Read);
        break;
    }
}

HINTERNET OpenSocket(HINTERNET connection, Io& socketIo)
{
    Io requestIo;
    if (!requestIo.event) return nullptr;
    const auto request = WinHttpOpenRequest(connection, L"GET",
        L"/v2/feedbacks?app_id=metro2033reduxvr&app_name=Metro%202033%20Redux%20VR",
        nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0);
    if (!request) return nullptr;
    DWORD_PTR context = reinterpret_cast<DWORD_PTR>(&requestIo);
    DWORD redirect = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    if (!WinHttpSetOption(request, WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET, nullptr, 0) ||
        !WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &redirect, sizeof(redirect)) ||
        !WinHttpSetOption(request, WINHTTP_OPTION_CONTEXT_VALUE, &context, sizeof(context)) ||
        WinHttpSetStatusCallback(request, OnIo, WINHTTP_CALLBACK_FLAG_ALL_NOTIFICATIONS, 0) == WINHTTP_INVALID_STATUS_CALLBACK) {
        WinHttpCloseHandle(request);
        return nullptr;
    }
    HINTERNET socket = nullptr;
    if (WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
            WINHTTP_NO_REQUEST_DATA, 0, 0, context) && requestIo.Wait(Sent) &&
        WinHttpReceiveResponse(request, nullptr) && requestIo.Wait(Headers)) {
        DWORD code = 0, size = sizeof(code);
        if (WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                WINHTTP_HEADER_NAME_BY_INDEX, &code, &size, WINHTTP_NO_HEADER_INDEX) && code == 101)
            socket = WinHttpWebSocketCompleteUpgrade(request, reinterpret_cast<DWORD_PTR>(&socketIo));
    }
    requestIo.Close(request);
    return socket;
}

std::string Key(unsigned slot, bool back)
{
    return "metro2033reduxvr_" + std::to_string(slot) + (back ? "_b" : "_f");
}

std::string FramePacket(const Request& request)
{
    std::string packet = "{\"Register\":[],\"Submit\":[";
    bool panelAdded = false;
    for (const bool back : {false, true}) {
        const auto mask = back ? request.frame.back : request.frame.front;
        if (!mask) continue;
        if (panelAdded) packet += ',';
        panelAdded = true;
        packet += "{\"Type\":\"frame\",\"Key\":\"" + Key(request.slot, back)
            + "\",\"Frame\":{\"DurationMillis\":" + std::to_string(request.frame.duration)
            + ",\"Position\":" + (back ? "202" : "201") + ",\"Texture\":0,\"DotPoints\":[";
        bool dotAdded = false;
        for (unsigned motor = 0; motor < 20; ++motor) {
            if (!(mask & (1u << motor))) continue;
            if (dotAdded) packet += ',';
            dotAdded = true;
            packet += "{\"Index\":" + std::to_string(motor)
                + ",\"Intensity\":" + std::to_string(request.frame.intensity) + "}";
        }
        packet += "],\"PathPoints\":[]}}";
    }
    return packet + "]}";
}

std::string StopPacket()
{
    std::string packet = "{\"Register\":[],\"Submit\":[";
    for (unsigned slot = 0; slot < SlotCount; ++slot) {
        if (slot) packet += ',';
        packet += "{\"Type\":\"turnOff\",\"Key\":\"" + Key(slot, false)
            + "\"},{\"Type\":\"turnOff\",\"Key\":\"" + Key(slot, true) + "\"}";
    }
    return packet + "]}";
}

bool Session(HINTERNET connection, HANDLE attention)
{
    Io io;
    if (!io.event) return false;
    const auto socket = OpenSocket(connection, io);
    if (!socket) return false;

    std::array<char, 4096> incoming{};
    std::string outgoing;
    const auto send = [&]() {
        return WinHttpWebSocketSend(socket, WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE,
            &outgoing[0], DWORD(outgoing.size())) == NO_ERROR && io.Wait(Written);
    };
    connected.store(true, std::memory_order_release);
    const HANDLE events[] = {attention, io.event};
    bool awaitingRead = false, played = false;
    while (!(io.signals.load(std::memory_order_acquire) & Failed)) {
        if (io.Take(Read)) awaitingRead = false;
        if (!awaitingRead) {
            if (WinHttpWebSocketReceive(socket, incoming.data(), DWORD(incoming.size()), nullptr, nullptr) != NO_ERROR)
                break;
            awaitingRead = true;
        }

        Request request{};
        AcquireSRWLockExclusive(&lock);
        const bool active = Enabled();
        const bool stop = stopPending;
        stopPending = false;
        if (active && count) {
            request = queue[readIndex];
            readIndex = (readIndex + 1) % queue.size();
            --count;
        }
        ReleaseSRWLockExclusive(&lock);

        if ((stop || !active) && played) {
            outgoing = StopPacket();
            if (!send()) break;
            played = false;
        }
        if (!active) break;
        if (request.frame.duration) {
            const auto age = GetTickCount64() - request.time;
            AcquireSRWLockShared(&lock);
            const bool current = Enabled() && request.generation == generation;
            ReleaseSRWLockShared(&lock);
            const auto channel = request.frame.channel;
            const auto maxAge = channel == Channel::Heartbeat || channel == Channel::RailRide || channel == Channel::RailRoll
                || channel == Channel::MachineryRide
                || channel == Channel::Wind || channel == Channel::RailAnomaly
                || channel == Channel::RailSpark || channel == Channel::ChasePursuit
                || channel == Channel::ChaseFlame ? 100 : MaxAgeMs;
            if (age <= maxAge && current) {
                outgoing = FramePacket(request);
                if (!send()) break;
                played = true;
            }
            continue;
        }
        if (WaitForMultipleObjects(2, events, FALSE, INFINITE) == WAIT_FAILED) break;
    }
    connected.store(false, std::memory_order_release);
    io.Close(socket);
    return true;
}

DWORD WINAPI Worker(void* owner)
{
    {
        InternetHandle agent(WinHttpOpen(L"Metro 2033 Redux VR", WINHTTP_ACCESS_TYPE_NO_PROXY,
            WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, WINHTTP_FLAG_ASYNC));
        InternetHandle connection(agent.value ? WinHttpConnect(agent.value, L"127.0.0.1", 15881, 0) : nullptr);
        if (agent.value) WinHttpSetTimeouts(agent.value, 1000, 1000, 1000, 1000);
        for (;;) {
            AcquireSRWLockExclusive(&lock);
            if (!Enabled() || !connection.value) {
                CloseHandle(wake);
                wake = nullptr;
                ReleaseSRWLockExclusive(&lock);
                break;
            }
            const auto attention = wake;
            readIndex = count = 0;
            ReleaseSRWLockExclusive(&lock);

            Session(connection.value, attention);
            const auto start = GetTickCount64();
            while (Enabled()) {
                const auto elapsed = GetTickCount64() - start;
                if (elapsed >= RetryMs ||
                    WaitForSingleObject(attention, RetryMs - DWORD(elapsed)) != WAIT_OBJECT_0) break;
            }
        }
    }
    FreeLibraryAndExitThread(static_cast<HMODULE>(owner), 0);
}
}

void Configure(bool enable, unsigned percent)
{
    AcquireSRWLockExclusive(&lock);
    strength = percent > 100 ? 100 : percent;
    const bool changed = enabled.exchange(enable, std::memory_order_relaxed) != enable;
    if (changed) CancelQueue();
    if (enable && !wake) {
        wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        HMODULE owner = nullptr;
        if (wake && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                reinterpret_cast<LPCWSTR>(&Worker), &owner)) {
            if (const auto thread = CreateThread(nullptr, 0, Worker, owner, 0, nullptr))
                CloseHandle(thread);
            else {
                FreeLibrary(owner);
                CloseHandle(wake);
                wake = nullptr;
            }
        } else if (wake) {
            CloseHandle(wake);
            wake = nullptr;
        }
    }
    ReleaseSRWLockExclusive(&lock);
}

bool Enabled() { return enabled.load(std::memory_order_relaxed); }
bool Connected() { return connected.load(std::memory_order_acquire); }

void Stop()
{
    if (!Enabled()) return;
    AcquireSRWLockExclusive(&lock);
    CancelQueue();
    ReleaseSRWLockExclusive(&lock);
}

void Submit(Frame frame)
{
    if (!Connected() || !frame.intensity || !frame.duration || !(frame.front | frame.back)) return;
    AcquireSRWLockExclusive(&lock);
    frame.intensity = frame.intensity * strength / 100;
    if (wake && Enabled() && Connected() && frame.intensity) {
        const unsigned slot = frame.channel == Channel::Impact
            ? impactSlot++ % ImpactSlots : ImpactSlots + unsigned(frame.channel) - 1;
        if (count == queue.size()) {
            readIndex = (readIndex + 1) % queue.size();
            --count;
        }
        queue[(readIndex + count) % queue.size()] = {frame, GetTickCount64(), generation, slot};
        ++count;
        SetEvent(wake);
    }
    ReleaseSRWLockExclusive(&lock);
}
}
