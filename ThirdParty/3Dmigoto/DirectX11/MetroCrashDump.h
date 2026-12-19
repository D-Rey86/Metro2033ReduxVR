#pragma once

#include <windows.h>
#include <cwchar>
#include <cstdio>
#include <dbghelp.h>

// Included only by VRPose.cpp. No frame callbacks, first-chance exception
// hooks, registry changes, or DbgHelp calls while the game is running.
namespace MetroCrashDump {
namespace {
// State transitions only. The worker never waits on a faulting producer.
struct Entry { DWORD tick, thread, frame, value; const char* name; };
static Entry history[512];
static unsigned cursor, used;
static SRWLOCK historyLock = SRWLOCK_INIT;
static void Record(const char* name, DWORD frame, DWORD value)
{
	if (!TryAcquireSRWLockExclusive(&historyLock)) return;
	history[cursor] = {GetTickCount(), GetCurrentThreadId(), frame, value, name};
	cursor = (cursor + 1) % _countof(history);
	if (used < _countof(history)) ++used;
	ReleaseSRWLockExclusive(&historyLock);
}

struct Capture {
	HANDLE request, done;
	LPTOP_LEVEL_EXCEPTION_FILTER previous;
	LONG started;
	DWORD threadId;
	EXCEPTION_RECORD record;
	CONTEXT context;
	wchar_t file[MAX_PATH], temporary[MAX_PATH], debug[MAX_PATH], events[MAX_PATH];
	DWORD tick;
};
static Capture capture = {};

static BOOL CALLBACK LimitDump(PVOID extended, const PMINIDUMP_CALLBACK_INPUT input, PMINIDUMP_CALLBACK_OUTPUT output)
{
	switch (input->CallbackType) {
	case IncludeThreadCallback:
		return extended || input->IncludeThread.ThreadId == capture.threadId;
	case ModuleCallback:
		output->ModuleWriteFlags &= ModuleWriteModule | ModuleWriteCvRecord;
		break;
	case ThreadCallback:
	case ThreadExCallback:
		output->ThreadWriteFlags &= ThreadWriteThread | ThreadWriteStack | ThreadWriteContext;
		break;
	case MemoryCallback:
	case RemoveMemoryCallback:
		return FALSE;
	case IoStartCallback:
		output->Status = S_FALSE; // Bound every write, including sparse writes.
		break;
	case IoWriteAllCallback: {
		const auto &io = input->Io;
		const ULONG limit = (extended ? 16u : 4u) << 20;
		LARGE_INTEGER position = {};
		position.QuadPart = io.Offset;
		DWORD wrote = 0;
		output->Status = io.Offset <= limit && io.BufferBytes <= limit - io.Offset &&
			SetFilePointerEx(io.Handle, position, nullptr, FILE_BEGIN) &&
			WriteFile(io.Handle, io.Buffer, io.BufferBytes, &wrote, nullptr) &&
			wrote == io.BufferBytes ? S_OK : E_FAIL;
		break;
	}
	case IoFinishCallback:
		output->Status = S_OK;
		break;
	default:
		break;
	}
	return TRUE;
}

static HANDLE Begin()
{
	DeleteFileW(capture.temporary);
	return CreateFileW(capture.temporary, GENERIC_WRITE, 0, nullptr,
		CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
}

static void Finish(HANDLE file, const wchar_t* destination, bool saved)
{
	CloseHandle(file);
	if (!saved || !MoveFileExW(capture.temporary, destination, MOVEFILE_REPLACE_EXISTING))
		DeleteFileW(capture.temporary);
}

static void SaveEvents()
{
	static Entry snapshot[_countof(history)];
	unsigned count = 0;
	const bool available = TryAcquireSRWLockExclusive(&historyLock) != FALSE;
	if (available) {
		for (unsigned i = 0; i < used; ++i) {
			const auto& e = history[(cursor + _countof(history) - used + i) % _countof(history)];
			if (capture.tick - e.tick <= 30000) snapshot[count++] = e;
		}
		ReleaseSRWLockExclusive(&historyLock);
	}
	HANDLE file = Begin();
	if (file == INVALID_HANDLE_VALUE) return;
	static char text[65536];
	int n = sprintf_s(text, "exception=%08lX thread=%lu history=%s entries=%u\r\nage_ms thread frame event value\r\n",
		capture.record.ExceptionCode, capture.threadId, available ? "ok" : "busy", count);
	for (unsigned i = 0; i < count && n > 0; ++i) {
		const auto& e = snapshot[i];
		const int wrote = sprintf_s(text+n, sizeof(text)-n, "%lu %lu %lu %s %lu\r\n",
			capture.tick-e.tick, e.thread, e.frame, e.name, e.value);
		n = wrote > 0 ? n+wrote : -1;
	}
	DWORD bytes = 0;
	Finish(file, capture.events, n > 0 && WriteFile(file, text, DWORD(n), &bytes, nullptr) && bytes == DWORD(n));
}

static void Save(bool extended)
{
	auto library = LoadLibraryExW(L"dbghelp.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
	if (!library)
		return;
	auto writeDump = reinterpret_cast<decltype(&MiniDumpWriteDump)>(GetProcAddress(library, "MiniDumpWriteDump"));
	if (!writeDump)
		return;
	// Never open an existing file for writing. Only replace the last dump
	// after a successful write. A partial dump is never eligible for sharing.
	HANDLE file = Begin();
	if (file == INVALID_HANDLE_VALUE)
		return;

	EXCEPTION_POINTERS pointers = { &capture.record, &capture.context };
	MINIDUMP_EXCEPTION_INFORMATION fault = { capture.threadId, &pointers, FALSE };
	MINIDUMP_CALLBACK_INFORMATION callback = { LimitDump, extended ? &capture : nullptr };
	char marker[] = "MetroVR-1";
	MINIDUMP_USER_STREAM stream = { 0x4D565201, sizeof(marker), marker };
	MINIDUMP_USER_STREAM_INFORMATION streams = { 1, &stream };
	// The private all-thread dump deliberately lacks the launcher marker.
	const auto flags = static_cast<MINIDUMP_TYPE>(MiniDumpFilterModulePaths | MiniDumpWithoutOptionalData |
		(extended ? MiniDumpWithThreadInfo | MiniDumpWithUnloadedModules : 0));
	const bool saved = writeDump(GetCurrentProcess(), GetCurrentProcessId(), file, flags, &fault, extended ? nullptr : &streams, &callback) != FALSE;
	Finish(file, extended ? capture.debug : capture.file, saved);
}

static DWORD WINAPI Worker(void *)
{
	if (WaitForSingleObject(capture.request, INFINITE) == WAIT_OBJECT_0) {
		Save(false);
		SaveEvents();
		Save(true);
		SetEvent(capture.done);
	}
	return 0;
}

static LONG WINAPI OnFatal(EXCEPTION_POINTERS *error)
{
	const DWORD lastError = GetLastError();
	if (error && error->ExceptionRecord && error->ContextRecord &&
		InterlockedCompareExchange(&capture.started, 1, 0) == 0) {
		// No allocation, I/O or loader operations on the faulting thread.
		capture.record = *error->ExceptionRecord;
		capture.record.ExceptionRecord = nullptr;
		capture.context = *error->ContextRecord;
		capture.threadId = GetCurrentThreadId();
		capture.tick = GetTickCount();
		if (SetEvent(capture.request))
			WaitForSingleObject(capture.done, 4000);
	}
	SetLastError(lastError);
	return capture.previous ? capture.previous(error) : EXCEPTION_CONTINUE_SEARCH;
}

// Called once outside DllMain. The worker and exception filter live until
// process exit, so keep their containing module referenced for that lifetime.
static bool Install()
{
	wchar_t path[MAX_PATH];
	const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
	if (!length || length >= MAX_PATH)
		return false;
	auto name = wcsrchr(path, L'\\');
	if (!name || _wcsicmp(name + 1, L"metro.exe") || capture.request)
		return false;
	name[1] = 0;
	if (name - path + 1 + sizeof(L"MetroVR-last-events.txt") / sizeof(wchar_t) > MAX_PATH)
		return false;
	swprintf_s(capture.events, L"%sMetroVR-last-events.txt", path);
	swprintf_s(capture.debug, L"%sMetroVR-debug.dmp", path);
	swprintf_s(capture.file, L"%sMetroVR-last.dmp", path);
	swprintf_s(capture.temporary, L"%sMetroVR-last.dmp.tmp", path);

	HMODULE self = nullptr;
	if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, reinterpret_cast<LPCWSTR>(&Worker), &self))
		return false;
	capture.request = CreateEventW(nullptr, FALSE, FALSE, nullptr);
	capture.done = CreateEventW(nullptr, FALSE, FALSE, nullptr);
	auto worker = capture.request && capture.done ? CreateThread(nullptr, 0, Worker, nullptr, 0, nullptr) : nullptr;
	if (!worker) {
		if (capture.request) CloseHandle(capture.request);
		if (capture.done) CloseHandle(capture.done);
		FreeLibrary(self);
		return false;
	}
	CloseHandle(worker);
	capture.previous = SetUnhandledExceptionFilter(OnFatal);
	return true;
}
}
}
