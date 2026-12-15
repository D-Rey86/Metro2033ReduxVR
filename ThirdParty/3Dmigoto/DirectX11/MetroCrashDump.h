#pragma once

#include <windows.h>
#include <cwchar>
#include <cstdio>
#include <dbghelp.h>

// Included only by VRPose.cpp. No frame callbacks, first-chance exception
// hooks, registry changes, or DbgHelp calls while the game is running.
namespace MetroCrashDump {
namespace {
struct Capture {
	HANDLE request, done;
	LPTOP_LEVEL_EXCEPTION_FILTER previous;
	LONG started;
	DWORD threadId;
	EXCEPTION_RECORD record;
	CONTEXT context;
	wchar_t file[MAX_PATH], temporary[MAX_PATH];
};
static Capture capture = {};

static BOOL CALLBACK LimitDump(PVOID, const PMINIDUMP_CALLBACK_INPUT input, PMINIDUMP_CALLBACK_OUTPUT output)
{
	switch (input->CallbackType) {
	case IncludeThreadCallback:
		return input->IncludeThread.ThreadId == capture.threadId;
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
		constexpr ULONG limit = 4u << 20;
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

static void Save()
{
	auto library = LoadLibraryExW(L"dbghelp.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
	if (!library)
		return;
	auto writeDump = reinterpret_cast<decltype(&MiniDumpWriteDump)>(GetProcAddress(library, "MiniDumpWriteDump"));
	if (!writeDump)
		return;
	// Never open an existing file for writing. Only replace the last dump
	// after a successful write. A partial dump is never eligible for sharing.
	DeleteFileW(capture.temporary);
	HANDLE file = CreateFileW(capture.temporary, GENERIC_WRITE, 0, nullptr,
		CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE)
		return;

	EXCEPTION_POINTERS pointers = { &capture.record, &capture.context };
	MINIDUMP_EXCEPTION_INFORMATION fault = { capture.threadId, &pointers, FALSE };
	MINIDUMP_CALLBACK_INFORMATION callback = { LimitDump, nullptr };
	char marker[] = "MetroVR-1";
	MINIDUMP_USER_STREAM stream = { 0x4D565201, sizeof(marker), marker };
	MINIDUMP_USER_STREAM_INFORMATION streams = { 1, &stream };
	const auto flags = static_cast<MINIDUMP_TYPE>(MiniDumpFilterModulePaths | MiniDumpWithoutOptionalData);
	const bool saved = writeDump(GetCurrentProcess(), GetCurrentProcessId(), file, flags, &fault, &streams, &callback) != FALSE;
	CloseHandle(file);
	if (!saved || !MoveFileExW(capture.temporary, capture.file, MOVEFILE_REPLACE_EXISTING))
		DeleteFileW(capture.temporary);
}

static DWORD WINAPI Worker(void *)
{
	if (WaitForSingleObject(capture.request, INFINITE) == WAIT_OBJECT_0) {
		Save();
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
	if (name - path + 1 + sizeof(L"MetroVR-last.dmp.tmp") / sizeof(wchar_t) > MAX_PATH)
		return false;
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
