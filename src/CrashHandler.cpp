#pragma warning(disable : 4668)

#include <signal.h>
#include <eh.h>
#include <shellapi.h>
#include <Windows.h>
#include <string>
#include <DbgHelp.h>
#include <tlhelp32.h>
#include <cstdio>
#include <processthreadsapi.h>
#include <process.h>
#include "Core/Core.hpp"
#include "CrimsonVersion.hpp"

#define USE_THREAD 1

static bool s_crashHandlerInstalled { false };

#pragma warning(push)
#pragma warning(disable : 6011)
inline void CrashMeDaddy() {
    char* p = nullptr;
    *p = 0; // NOLINT
}
#pragma warning(pop)

static char gCrashMemory[2 * 1024 * 1024] {0};
static size_t crashMemoryOffset { 0 };

char* gCrashFilePath = nullptr;
static HANDLE gDumpEvent = nullptr;
static HANDLE gDumpThread = nullptr;

//static HANDLE gDumpEvent = nullptr;
// not working in DLL_PROCESS_ATTACH :(
//static HANDLE gDumpThread = nullptr;
static bool gCrashed = false;
static HANDLE gDumpDone = nullptr;
static volatile LONG gStopDumpThread = 0;
static size_t gCrashMemoryBase = 0;
static DWORD gLastDumpCode = 0;
static DWORD64 gLastDumpAddress = 0;
static DWORD gLastFaultCode = 0;
static DWORD64 gLastFaultAddress = 0;
static EXCEPTION_RECORD gLastFaultRecord{};
static CONTEXT gLastFaultContext{};
static EXCEPTION_POINTERS gLastFaultPointers{};
static DWORD gLastFaultThreadId = 0;
static ULONGLONG gLastFaultTick = 0;

static MINIDUMP_EXCEPTION_INFORMATION gMei{};
static LPTOP_LEVEL_EXCEPTION_FILTER gPrevExceptionFilter = nullptr;
static PVOID gVehHandle = nullptr;
static void* gSetUefAddress = nullptr;
static BYTE gSetUefOriginal[3] = {};
static BYTE* gNtRaiseAddress = nullptr;
static BYTE gNtRaiseOriginal[14] = {};
static BYTE* gNtRaiseSyscall = nullptr;
using NtRaiseException_t = LONG(NTAPI*)(PEXCEPTION_RECORD, PCONTEXT, BOOLEAN);

#define MSGBOX_TITLE "Crimson Crash Handler"

template <typename... Args> void Append(const char* format, Args... args) {
    if (crashMemoryOffset >= sizeof(gCrashMemory) - 1) {
        return;
    }
    int ret = snprintf(gCrashMemory + crashMemoryOffset, sizeof(gCrashMemory) - crashMemoryOffset, format, args...);
    if (ret == -1) {
        MessageBoxA(NULL, "Bro... we crashed... in a crash handler :facepalm:", MSGBOX_TITLE, MB_ICONERROR);
        return;
    }
    size_t room = sizeof(gCrashMemory) - crashMemoryOffset - 1;
    crashMemoryOffset += ((size_t)ret < room) ? (size_t)ret : room;
}

static const char* ExceptionFromCode(UINT code) {
    switch (code) {
    case EXCEPTION_ACCESS_VIOLATION:
        return "The thread tried to read from or write to a virtual address for which it does not have the appropriate access.";
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:
        return "The thread tried to access an array element that is out of bounds and the underlying hardware supports bounds checking.";
    case EXCEPTION_BREAKPOINT:
        return "A breakpoint was encountered.";
    case EXCEPTION_DATATYPE_MISALIGNMENT:
        return "The thread tried to read or write data that is misaligned on hardware that does not provide alignment. For example, 16-bit "
            "values must be aligned on 2-byte boundaries; 32-bit values on 4-byte boundaries, and so on.";
    case EXCEPTION_FLT_DENORMAL_OPERAND:
        return "One of the operands in a floating-point operation is denormal. A denormal value is one that is too small to represent as a "
            "standard floating-point value.";
    case EXCEPTION_FLT_DIVIDE_BY_ZERO:
        return "The thread tried to divide a floating-point value by a floating-point divisor of zero.";
    case EXCEPTION_FLT_INEXACT_RESULT:
        return "The result of a floating-point operation cannot be represented exactly as a decimal fraction.";
    case EXCEPTION_FLT_INVALID_OPERATION:
        return "This exception represents any floating-point exception not included in this list.";
    case EXCEPTION_FLT_OVERFLOW:
        return "The exponent of a floating-point operation is greater than the magnitude allowed by the corresponding type.";
    case EXCEPTION_FLT_STACK_CHECK:
        return "The stack overflowed or underflowed as the result of a floating-point operation.";
    case EXCEPTION_FLT_UNDERFLOW:
        return "The exponent of a floating-point operation is less than the magnitude allowed by the corresponding type.";
    case EXCEPTION_ILLEGAL_INSTRUCTION:
        return "The thread tried to execute an invalid instruction.";
    case EXCEPTION_IN_PAGE_ERROR:
        return "The thread tried to access a page that was not present, and the system was unable to load the page. For example, this "
            "exception might occur if a network connection is lost while running a program over the network.";
    case EXCEPTION_INT_DIVIDE_BY_ZERO:
        return "The thread tried to divide an integer value by an integer divisor of zero.";
    case EXCEPTION_INT_OVERFLOW:
        return "The result of an integer operation caused a carry out of the most significant bit of the result.";
    case EXCEPTION_INVALID_DISPOSITION:
        return "An exception handler returned an invalid disposition to the exception dispatcher. Programmers using a high-level language "
            "such as C should never encounter this exception.";
    case EXCEPTION_NONCONTINUABLE_EXCEPTION:
        return "The thread tried to continue execution after a noncontinuable exception occurred.";
    case EXCEPTION_PRIV_INSTRUCTION:
        return "The thread tried to execute an instruction whose operation is not allowed in the current machine mode.";
    case EXCEPTION_SINGLE_STEP:
        return "A trace trap or other single-instruction mechanism signaled that one instruction has been executed.";
    case EXCEPTION_STACK_OVERFLOW:
        return "The thread used up its stack.";
    default:
        return "Unknown exception";
    }
}

// Exceptions that are never expected during normal play. A handled C++ exception
// or a debugger breakpoint must not produce a dump.
static bool IsFatalExceptionCode(DWORD code) {
    switch (code) {
    case EXCEPTION_ACCESS_VIOLATION:
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:
    case EXCEPTION_DATATYPE_MISALIGNMENT:
    case EXCEPTION_ILLEGAL_INSTRUCTION:
    case EXCEPTION_PRIV_INSTRUCTION:
    case EXCEPTION_INT_DIVIDE_BY_ZERO:
    case EXCEPTION_INT_OVERFLOW:
    case EXCEPTION_STACK_OVERFLOW:
    case EXCEPTION_INVALID_HANDLE:
    case EXCEPTION_IN_PAGE_ERROR:
    case EXCEPTION_NONCONTINUABLE_EXCEPTION:
    case STATUS_HEAP_CORRUPTION:
    case STATUS_STACK_BUFFER_OVERRUN:
    case STATUS_FATAL_APP_EXIT:
    case 0xC000000D: // STATUS_INVALID_PARAMETER, raised by ntdll heap checks
    case 0xC0000417: // STATUS_INVALID_CRUNTIME_PARAMETER
    case 0xC0000602: // STATUS_FAIL_FAST_EXCEPTION
        return true;
    default:
        return false;
    }
}

struct ModuleRange {
    DWORD64 base;
    DWORD64 size;
    char name[MAX_MODULE_NAME32 + 1];
};

static ModuleRange gModuleRanges[512];
static size_t gModuleRangeCount = 0;

static void SnapshotModuleRanges() {
    gModuleRangeCount = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
    if (snap == INVALID_HANDLE_VALUE) {
        return;
    }
    MODULEENTRY32 mod;
    mod.dwSize = sizeof(mod);
    BOOL cont = Module32First(snap, &mod);
    while (cont && gModuleRangeCount < (sizeof(gModuleRanges) / sizeof(gModuleRanges[0]))) {
        auto& entry = gModuleRanges[gModuleRangeCount++];
        entry.base = (DWORD64)mod.modBaseAddr;
        entry.size = mod.modBaseSize;
        strncpy_s(entry.name, mod.szModule, _TRUNCATE);
        cont = Module32Next(snap, &mod);
    }
    CloseHandle(snap);
}

static const char* ModuleNameForAddress(DWORD64 address, DWORD64* offsetOut) {
    if (gModuleRangeCount == 0) {
        SnapshotModuleRanges();
    }
    for (size_t i = 0; i < gModuleRangeCount; i++) {
        if (address >= gModuleRanges[i].base && address < gModuleRanges[i].base + gModuleRanges[i].size) {
            if (offsetOut) {
                *offsetOut = address - gModuleRanges[i].base;
            }
            return gModuleRanges[i].name;
        }
    }
    return nullptr;
}

// Return addresses left on the stack, so the call chain is visible without a debugger.
static void AppendStackScan(DWORD64 stackPointer) {
    Append("\n-------- Stack scan start ----------\n\n");
    for (int i = 0; i < 0x400; i++) {
        DWORD64 address = stackPointer + (DWORD64)i * sizeof(DWORD64);
        MEMORY_BASIC_INFORMATION mbi{};
        if (VirtualQuery((LPCVOID)address, &mbi, sizeof(mbi)) != sizeof(mbi)) {
            break;
        }
        if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS))) {
            break;
        }
        // rsp can be misaligned under our thunks, don't let the read run off the end of the region
        if (address + sizeof(DWORD64) > (DWORD64)mbi.BaseAddress + mbi.RegionSize) {
            break;
        }
        DWORD64 value = *(const DWORD64*)address;
        DWORD64 offset = 0;
        const char* module = ModuleNameForAddress(value, &offset);
        if (module) {
            Append("  [%02d] rsp+0x%03X = %s+0x%I64X\n", i, i * 8, module, offset);
        }
    }
    Append("\n-------- Stack scan end ----------\n\n");
}

void GetExceptionInfo(EXCEPTION_POINTERS* excPointers) {
    if (!excPointers) {
        return;
    }
    Append("\n-------- Exception information start ----------\n\n");

    EXCEPTION_RECORD* excRecord = excPointers->ExceptionRecord;
    DWORD excCode = excRecord->ExceptionCode;
    Append("Exception: %08X %s\n", (int)excCode, ExceptionFromCode(excCode));

    DWORD64 faultOffset = 0;
    const char* faultModule = ModuleNameForAddress((DWORD64)excRecord->ExceptionAddress, &faultOffset);
    if (faultModule) {
        Append("Faulting IP: %016I64X (%s+0x%I64X)", (DWORD64)excRecord->ExceptionAddress, faultModule, faultOffset);
    } else {
        Append("Faulting IP: %016I64X", (DWORD64)excRecord->ExceptionAddress);
    }
    if ((EXCEPTION_ACCESS_VIOLATION == excCode) || (EXCEPTION_IN_PAGE_ERROR == excCode)) {
        int readWriteFlag = (int)excRecord->ExceptionInformation[0];
        DWORD64 dataVirtAddr = (DWORD64)excRecord->ExceptionInformation[1];
        if (0 == readWriteFlag) {
            Append("Fault reading address %08X", dataVirtAddr);
        } else if (1 == readWriteFlag) {
            Append("Fault writing address %08X", dataVirtAddr);
        } else if (8 == readWriteFlag) {
            Append("DEP violation at address ", dataVirtAddr);
        } else {
            Append("unknown readWriteFlag: %d", readWriteFlag);
        }
        Append("\n");
    }

    PCONTEXT ctx = excPointers->ContextRecord;
    Append("\nRegisters:\n");

    Append(
        "RAX:%016I64X  RBX:%016I64X  RCX:%016I64X\nRDX:%016I64X  RSI:%016I64X  RDI:%016I64X\n"
        "R8: %016I64X\nR9: "
        "%016I64X\nR10:%016I64X\nR11:%016I64X\nR12:%016I64X\nR13:%016I64X\nR14:%016I64X\nR15:%016I64X\n",
        ctx->Rax, ctx->Rbx, ctx->Rcx, ctx->Rdx, ctx->Rsi, ctx->Rdi, ctx->R8, ctx->R9, ctx->R10, ctx->R11, ctx->R12,
        ctx->R13, ctx->R14, ctx->R15);
    Append("CS:RIP:%04X:%016I64X\n", ctx->SegCs, ctx->Rip);
    Append("SS:RSP:%04X:%016X  RBP:%08X\n", ctx->SegSs, (unsigned int)ctx->Rsp, (unsigned int)ctx->Rbp);
    Append("DS:%04X  ES:%04X  FS:%04X  GS:%04X\n", ctx->SegDs, ctx->SegEs, ctx->SegFs, ctx->SegGs);
    Append("Flags:%08X\n", ctx->EFlags);

    Append("\nCrashed thread: %08X\n", GetCurrentThread());

    AppendStackScan(ctx->Rsp);

    Append("\n-------- Exception information end ----------\n\n");
}

// returns true if running on wine (winex11.drv is present)
// it's not a logical, but convenient place to do it
static bool GetModules() {
    bool isWine = false;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
    if (snap == INVALID_HANDLE_VALUE) {
        return false;
    }

    MODULEENTRY32 mod;
    mod.dwSize = sizeof(mod);
    BOOL cont = Module32First(snap, &mod);
    while (cont) {
        auto nameA = mod.szModule;
        isWine = std::strncmp(nameA, "winex11.drv", sizeof(mod.szModule)) == 0;
        auto pathA = mod.szExePath;
        Append("Module: %p %06X %-16s %s\n", mod.modBaseAddr, mod.modBaseSize, nameA, pathA);
        cont = Module32Next(snap, &mod);
    }
    CloseHandle(snap);

    return isWine;
}

static void BuildCrashInfoText() {

    if (gMei.ExceptionPointers) {
        // those are only set when we capture exception
        GetExceptionInfo(gMei.ExceptionPointers);
        Append("\n");
    }

    Append("\n-------- Modules during crash start ----------\n\n");
    GetModules();
    Append("\n-------- Modules after crash end    ----------\n\n");

}

void ShowCrashHandlerMessage() {
    Log("ShowCrashHandlerMessage()\n");

    const char* msg = "We're sorry, DMC3 Crimson has crashed.\n\nPress 'Ok' to open log folder\nSend CrimsonCrash.dmp and Crash.txt files to the developers and describe what you were doing!";
    UINT flags = MB_ICONERROR | MB_OK | MB_OKCANCEL | MB_SETFOREGROUND | MB_TOPMOST;

    int res = MessageBoxA(NULL, msg, MSGBOX_TITLE, flags);
    if (IDOK != res) {
        return;
    }
    if (!gCrashFilePath) {
        Log("ShowCrashHandlerMessage: !gCrashFilePath\n");
        return;
    }
    ShellExecuteA(NULL, "open", "explorer.exe", ".\\logs\\", NULL, SW_SHOWNORMAL);
}

decltype(&MiniDumpWriteDump) minidump_write_dump = nullptr;

bool InitializeDbgHelp() {

    auto dbghelp = LoadLibrary("dbghelp.dll");
    if(!dbghelp) {
        return false;
    }

    minidump_write_dump = (decltype(MiniDumpWriteDump)*)GetProcAddress(dbghelp, "MiniDumpWriteDump");
    if (!minidump_write_dump) {
        return false;
    }

    return true;
}

static bool gDumpOnlyReferencedModules = false;

static BOOL CALLBACK OpenMiniDumpCallback(void*, PMINIDUMP_CALLBACK_INPUT input, PMINIDUMP_CALLBACK_OUTPUT output) {
    if (!input || !output) {
        return FALSE;
    }

    switch (input->CallbackType) {
    case ModuleCallback:
        // Only the memory scan marks modules as referenced; without it the whole list is needed
        // to resolve stack frames.
        if (gDumpOnlyReferencedModules && !(output->ModuleWriteFlags & ModuleReferencedByMemory)) {
            output->ModuleWriteFlags &= ~ModuleWriteModule;
        }
        return TRUE;
    case IncludeModuleCallback:
    case IncludeThreadCallback:
    case ThreadCallback:
    case ThreadExCallback:
        return TRUE;
    default:
        return FALSE;
    }
}

static void WriteCrashDump() {
    if (!gCrashed) {
        return;
    }

    if (gMei.ExceptionPointers) {
        gLastDumpCode = gMei.ExceptionPointers->ExceptionRecord->ExceptionCode;
        gLastDumpAddress = (DWORD64)gMei.ExceptionPointers->ExceptionRecord->ExceptionAddress;
    }

    crashMemoryOffset = gCrashMemoryBase;
    gCrashMemory[crashMemoryOffset] = 0;
    BuildCrashInfoText();

    Log("WriteCrashDump\n");

    if (!minidump_write_dump) {
        InitializeDbgHelp();
    }
    if (!minidump_write_dump) {
        Log("WriteCrashDump: MiniDumpWriteDump unavailable\n");
    } else {
        DWORD n = GetEnvironmentVariableA("CRIMSON_FULLDUMP", nullptr, 0);
        bool fullDump = (0 != n);

        HANDLE hFile = CreateFile(gCrashFilePath, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, nullptr);
        if (INVALID_HANDLE_VALUE == hFile) {
            Log("WriteCrashDump: CreateFile failed %u\n", GetLastError());
        } else {
            // Walking the whole address space and the handle table takes seconds, so only the
            // opt-in dump pays for it.
            MINIDUMP_TYPE type = MiniDumpNormal;
            if (fullDump) {
                type = (MINIDUMP_TYPE)(type | MiniDumpWithIndirectlyReferencedMemory | MiniDumpScanMemory |
                    MiniDumpWithDataSegs | MiniDumpWithCodeSegs | MiniDumpWithHandleData);
            }
            MINIDUMP_CALLBACK_INFORMATION mci = {OpenMiniDumpCallback, nullptr};
            gDumpOnlyReferencedModules = fullDump;

            BOOL ok = minidump_write_dump(GetCurrentProcess(), GetCurrentProcessId(), hFile, type, &gMei, nullptr, &mci);
            Log("WriteCrashDump: MiniDumpWriteDump %s (%08X)\n", ok ? "ok" : "failed", ok ? 0 : (unsigned int)GetLastError());
            CloseHandle(hFile);
        }
    }

    // Crash report next to the dump, independent of the log file.
    char textPath[MAX_PATH];
    snprintf(textPath, sizeof(textPath), "%s.txt", gCrashFilePath);
    HANDLE hText = CreateFile(textPath, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (INVALID_HANDLE_VALUE != hText) {
        DWORD written = 0;
        WriteFile(hText, gCrashMemory, (DWORD)::strlen(gCrashMemory), &written, nullptr);
        CloseHandle(hText);
    }

    // Log function cuts off symbolls if string exceeds 2048 chars... sigh
    size_t length = ::strlen(gCrashMemory);
    for (size_t i = 0; i < length; i += 2048) {
        Log<false>(gCrashMemory + i);
    }
}

static DWORD WINAPI CrashDumpThread(LPVOID) {
    for (;;) {
        WaitForSingleObject(gDumpEvent, INFINITE);
        if (gStopDumpThread) {
            return 0;
        }
        WriteCrashDump();
        SetEvent(gDumpDone);
    }
}

// per msdn, MiniDumpWriteDump() doesn't write the callstack of the calling
// thread correctly, so the dump is written from a helper thread.
static void RunCrashDump(DWORD timeoutMs) {
    if (!gDumpThread || WaitForSingleObject(gDumpThread, 0) == WAIT_OBJECT_0) {
        WriteCrashDump();
        return;
    }
    ResetEvent(gDumpDone);
    SetEvent(gDumpEvent);
    if (WaitForSingleObject(gDumpDone, timeoutMs) != WAIT_OBJECT_0) {
        Log("RunCrashDump: dump thread did not finish\n");
    }
}

static LONG WINAPI CrashFaultVectoredExceptionHandler(EXCEPTION_POINTERS* exceptionInfo) {
    if (!exceptionInfo || !exceptionInfo->ExceptionRecord) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    if (!IsFatalExceptionCode(exceptionInfo->ExceptionRecord->ExceptionCode)) {
        return EXCEPTION_CONTINUE_SEARCH;
    }

    DWORD code = exceptionInfo->ExceptionRecord->ExceptionCode;
    DWORD64 address = (DWORD64)exceptionInfo->ExceptionRecord->ExceptionAddress;
    // Kept in case something below swallows the exception and takes the process down on its own.
    CopyMemory(&gLastFaultRecord, exceptionInfo->ExceptionRecord, sizeof(gLastFaultRecord));
    if (exceptionInfo->ContextRecord) {
        CopyMemory(&gLastFaultContext, exceptionInfo->ContextRecord, sizeof(gLastFaultContext));
    }
    gLastFaultThreadId = GetCurrentThreadId();
    gLastFaultTick = GetTickCount64();

    // First chance only: the game may recover from this fault, and dumping here stalls the
    // faulting thread for seconds. A fault that really kills the game is dumped by the
    // unhandled filter.
    if (gLastFaultCode == code && gLastFaultAddress == address) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    gLastFaultCode = code;
    gLastFaultAddress = address;

    DWORD64 offset = 0;
    const char* module = ModuleNameForAddress(address, &offset);
    Log("CrashFaultVectoredExceptionHandler: code %08X at %s+0x%I64X\n", (unsigned int)code, module ? module : "?", offset);

    return EXCEPTION_CONTINUE_SEARCH;
}

static void HandleFatalException(EXCEPTION_POINTERS* exceptionInfo) {
    static bool wasHere = false;
    if (wasHere) {
        Log("HandleFatalException: wasHere set\n");
        return;
    }

    wasHere = true;

    bool alreadyDumped = gLastDumpCode == exceptionInfo->ExceptionRecord->ExceptionCode
        && gLastDumpAddress == (DWORD64)exceptionInfo->ExceptionRecord->ExceptionAddress;
    if (!alreadyDumped) {
        gCrashed = true;
        gMei.ThreadId = GetCurrentThreadId();
        gMei.ExceptionPointers = exceptionInfo;
        RunCrashDump(INFINITE);
    }

    ShowCrashHandlerMessage();
    TerminateProcess(GetCurrentProcess(), 1);
}

static LONG WINAPI CrashDumpExceptionHandler(EXCEPTION_POINTERS* exceptionInfo) {
    if (!exceptionInfo || (EXCEPTION_BREAKPOINT == exceptionInfo->ExceptionRecord->ExceptionCode)) {
        return EXCEPTION_CONTINUE_SEARCH;
    }

    Log("CrashDumpExceptionHandler\n");

    HandleFatalException(exceptionInfo);

    return EXCEPTION_CONTINUE_SEARCH;
}

static LONG NTAPI NtRaiseExceptionHook(PEXCEPTION_RECORD record, PCONTEXT context, BOOLEAN firstChance) {
    if (!firstChance && record && context && (EXCEPTION_BREAKPOINT != record->ExceptionCode)) {
        DWORD64 offset = 0;
        const char* module = ModuleNameForAddress((DWORD64)record->ExceptionAddress, &offset);
        Log("NtRaiseException: second chance %08X at %s+0x%I64X\n", (unsigned int)record->ExceptionCode, module ? module : "?", offset);
        EXCEPTION_POINTERS pointers = {record, context};
        HandleFatalException(&pointers);
    }

    return reinterpret_cast<NtRaiseException_t>(gNtRaiseSyscall)(record, context, firstChance);
}


static void GetOsVersion() {
    OSVERSIONINFOEX ver{};
    ZeroMemory(&ver, sizeof(ver));
    ver.dwOSVersionInfoSize = sizeof(ver);
    BOOL ok = GetVersionEx((OSVERSIONINFO*)&ver);
    if (!ok) {
        return;
    }

    const char* os_ver = "unk";
    if (VER_PLATFORM_WIN32_NT != ver.dwPlatformId) {
        os_ver = "9x";
    }
    if (ver.dwMajorVersion == 6 && ver.dwMinorVersion == 3) {
        os_ver = "8.1"; // or Server 2012 R2
    }
    if (ver.dwMajorVersion == 6 && ver.dwMinorVersion == 2) {
        os_ver = "8"; // or Server 2012
    }
    if (ver.dwMajorVersion == 6 && ver.dwMinorVersion == 1) {
        os_ver = "7"; // or Server 2008 R2
    }
    if (ver.dwMajorVersion == 6 && ver.dwMinorVersion == 0) {
        os_ver = "Vista"; // or Server 2008
    }
    if (ver.dwMajorVersion == 5 && ver.dwMinorVersion == 2) {
        os_ver = "Server 2003";
    }
    if (ver.dwMajorVersion == 5 && ver.dwMinorVersion == 1) {
        os_ver = "XP";
    }
    if (ver.dwMajorVersion == 5 && ver.dwMinorVersion == 0) {
        os_ver = "2000";
    }
    if (ver.dwMajorVersion == 10) {
        os_ver = "10";
    }
    int servicePackMajor = ver.wServicePackMajor;
    int servicePackMinor = ver.wServicePackMinor;
    int buildNumber = ver.dwBuildNumber & 0xFFFF;
    if (0 == servicePackMajor) {
        Append("OS: Windows %s build %d\n", os_ver, buildNumber);
    } else if (0 == servicePackMinor) {
        Append("OS: Windows %s SP%d build %d\n", os_ver, servicePackMajor, buildNumber);
    } else {
        Append("OS: Windows %s %d.%d build %d\n", os_ver, servicePackMajor, servicePackMinor, buildNumber);
    }
}

static void GetProcessorName() {
    HKEY hKey;
    const char* keyPath = "HARDWARE\\DESCRIPTION\\System\\CentralProcessor";
    const char* valueName = "ProcessorNameString";

    // Try the base key first
    LONG result = RegOpenKeyExA(HKEY_LOCAL_MACHINE, keyPath, 0, KEY_READ, &hKey);

    if (result != ERROR_SUCCESS) {
        // If that fails, try with "\\0" suffix
        keyPath = "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0";
        result = RegOpenKeyExA(HKEY_LOCAL_MACHINE, keyPath, 0, KEY_READ, &hKey);
    }

    if (result == ERROR_SUCCESS) {
        DWORD type = 0;
        DWORD size = 0;

        // First call to get required buffer size
        result = RegQueryValueExA(hKey, valueName, nullptr, &type, nullptr, &size);
        if (result == ERROR_SUCCESS && type == REG_SZ) {
            char buffer[MAX_PATH] = {0};
            result = RegQueryValueExA(hKey, valueName, nullptr, nullptr,
                (LPBYTE)buffer, &size);
            if (result == ERROR_SUCCESS) {
                Append("Processor: %s\n", buffer);
            }
        }

        RegCloseKey(hKey);
    }
}

#define GFX_DRIVER_KEY_FMT "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\%04d"

static void GetGraphicsDriverInfo() {
    char buffer[512] = {0};
    size_t bufferSize = 512;
    const char* baseKey = "SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}";
    const DWORD MAX_INSTANCE = 16; // Arbitrary limit on number of GPU drivers to read
    const DWORD VALUE_BUF_SIZE = 256;

    for (DWORD i = 0; i < MAX_INSTANCE; ++i) {
        char keyPath[256] = {0};
        _snprintf(keyPath, sizeof(keyPath), "%s\\%04lu", baseKey, i);

        HKEY hKey{};
        LONG result = RegOpenKeyExA(HKEY_LOCAL_MACHINE, keyPath, 0, KEY_READ, &hKey);
        if (result != ERROR_SUCCESS) {
            break; // No more devices
        }

        char valueBuf[VALUE_BUF_SIZE] = {0};

        // Read DriverDesc
        DWORD valueType;
        DWORD valueSize = sizeof(valueBuf);
        result = RegQueryValueExA(hKey, "DriverDesc", nullptr, &valueType, reinterpret_cast<LPBYTE>(valueBuf), &valueSize);
        if (result == ERROR_SUCCESS && valueType == REG_SZ) {
            _snprintf(buffer + strlen(buffer), bufferSize - strlen(buffer),
                "Graphics driver %lu\n  DriverDesc:         %s\n", i, valueBuf);
        }

        // Read DriverVersion
        valueSize = sizeof(valueBuf);
        result = RegQueryValueExA(hKey, "DriverVersion", nullptr, &valueType, reinterpret_cast<LPBYTE>(valueBuf), &valueSize);
        if (result == ERROR_SUCCESS && valueType == REG_SZ) {
            _snprintf(buffer + strlen(buffer), bufferSize - strlen(buffer),
                "  DriverVersion:      %s\n", valueBuf);
        }

        // Read UserModeDriverName
        valueSize = sizeof(valueBuf);
        result = RegQueryValueExA(hKey, "UserModeDriverName", nullptr, &valueType, reinterpret_cast<LPBYTE>(valueBuf), &valueSize);
        if (result == ERROR_SUCCESS && valueType == REG_MULTI_SZ) {
            // Just print first string in MULTI_SZ
            if (valueBuf[0] != '\0') {
                snprintf(buffer + strlen(buffer), bufferSize - strlen(buffer),
                    "  UserModeDriverName: %s\n", valueBuf);
            }
        }

        RegCloseKey(hKey);
        Append(buffer);
    }
}

static void GetSystemInfo() {
    Append("-------- System info start ----------");
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    Append("Number Of Processors: %d\n", si.dwNumberOfProcessors);
    GetProcessorName();

    {
        MEMORYSTATUSEX ms;
        ms.dwLength = sizeof(ms);
        GlobalMemoryStatusEx(&ms);

        float physMemGB = (float)ms.ullTotalPhys / (float)(1024 * 1024 * 1024);
        float totalPageGB = (float)ms.ullTotalPageFile / (float)(1024 * 1024 * 1024);
        DWORD usedPerc = ms.dwMemoryLoad;
        Append("Physical Memory: %.2f GB\nCommit Charge Limit: %.2f GB\nMemory Used: %d%%\n", physMemGB,
            totalPageGB, usedPerc);
    }
    {
        // get language
        char country[32] = {}, lang[32]{};
        GetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_SISO3166CTRYNAME, country, sizeof(country) - 1);
        GetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_SISO639LANGNAME, lang, sizeof(lang) - 1);
        Append("Lang: %s %s\n", lang, country);
    }
    GetGraphicsDriverInfo();

    Append("-------- System info end ----------");
}

// returns true if running on wine
static bool BuildModulesInfo() {
    Append("-------- Modules during startup ----------");
    bool isWine = GetModules();
    Append("-------- Modules during startup ----------");
    return isWine;
}

static void BuildSystemInfo() {
    GetOsVersion();
    GetSystemInfo();
}

void __cdecl onSignalAbort(int) {
    // put the signal back because can be called many times
    // (from multiple threads) and raise() resets the handler
    signal(SIGABRT, onSignalAbort);
    CrashMeDaddy();
}

void onTerminate() {
    CrashMeDaddy();
}

void onUnexpected() {
    CrashMeDaddy();
}

// shadow crt's _purecall() so that we're called instead of CRT
int __cdecl _purecall() {
    CrashMeDaddy();
    return 0;
}

// The game and the modules it loads install their own filter later, which drops ours.
static void PinUnhandledExceptionFilter() {
    HMODULE kernel = GetModuleHandleA("kernelbase.dll");
    if (!kernel) {
        kernel = GetModuleHandleA("kernel32.dll");
    }
    void* address = kernel ? (void*)GetProcAddress(kernel, "SetUnhandledExceptionFilter") : nullptr;
    if (!address) {
        Log("PinUnhandledExceptionFilter: lookup failed\n");
        return;
    }

    CopyMemory(gSetUefOriginal, address, sizeof(gSetUefOriginal));
    DWORD oldProtect = 0;
    if (!VirtualProtect(address, sizeof(gSetUefOriginal), PAGE_EXECUTE_READWRITE, &oldProtect)) {
        Log("PinUnhandledExceptionFilter: VirtualProtect failed %u\n", GetLastError());
        return;
    }
    const BYTE stub[3] = {0x31, 0xC0, 0xC3}; // xor eax, eax / ret
    CopyMemory(address, stub, sizeof(stub));
    VirtualProtect(address, sizeof(gSetUefOriginal), oldProtect, &oldProtect);
    FlushInstructionCache(GetCurrentProcess(), address, sizeof(gSetUefOriginal));
    gSetUefAddress = address;
    Log("PinUnhandledExceptionFilter: pinned\n");
}

static void UnpinUnhandledExceptionFilter() {
    if (!gSetUefAddress) {
        return;
    }
    DWORD oldProtect = 0;
    if (VirtualProtect(gSetUefAddress, sizeof(gSetUefOriginal), PAGE_EXECUTE_READWRITE, &oldProtect)) {
        CopyMemory(gSetUefAddress, gSetUefOriginal, sizeof(gSetUefOriginal));
        VirtualProtect(gSetUefAddress, sizeof(gSetUefOriginal), oldProtect, &oldProtect);
        FlushInstructionCache(GetCurrentProcess(), gSetUefAddress, sizeof(gSetUefOriginal));
    } else {
        Log("UnpinUnhandledExceptionFilter: VirtualProtect failed %u\n", GetLastError());
    }
    gSetUefAddress = nullptr;
}

// Crashes under our thunks (no unwind info) never reach the unhandled filter, the kernel goes straight to second chance and WER. Catch that here.
static void HookSecondChanceExceptions() {
    BYTE* address = (BYTE*)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtRaiseException");
    if (!address) {
        Log("HookSecondChanceExceptions: lookup failed\n");
        return;
    }

    // syscall stubs all start the same, mov r10, rcx / mov eax, ssn
    if ((0x4C != address[0]) || (0x8B != address[1]) || (0xD1 != address[2]) || (0xB8 != address[3])) {
        Log("HookSecondChanceExceptions: unexpected stub %02X %02X %02X %02X\n", address[0], address[1], address[2], address[3]);
        return;
    }
    DWORD ssn = *(DWORD*)(address + 4);

    BYTE* syscall = (BYTE*)VirtualAlloc(nullptr, 16, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!syscall) {
        Log("HookSecondChanceExceptions: VirtualAlloc failed %u\n", GetLastError());
        return;
    }
    // mov r10, rcx / mov eax, ssn / syscall / ret
    syscall[0] = 0x4C;
    syscall[1] = 0x8B;
    syscall[2] = 0xD1;
    syscall[3] = 0xB8;
    CopyMemory(syscall + 4, &ssn, sizeof(ssn));
    syscall[8] = 0x0F;
    syscall[9] = 0x05;
    syscall[10] = 0xC3;
    gNtRaiseSyscall = syscall;

    CopyMemory(gNtRaiseOriginal, address, sizeof(gNtRaiseOriginal));
    DWORD oldProtect = 0;
    if (!VirtualProtect(address, sizeof(gNtRaiseOriginal), PAGE_EXECUTE_READWRITE, &oldProtect)) {
        Log("HookSecondChanceExceptions: VirtualProtect failed %u\n", GetLastError());
        return;
    }
    const BYTE jump[6] = {0xFF, 0x25, 0x00, 0x00, 0x00, 0x00}; // jmp qword ptr [rip+0]
    void* hook = (void*)&NtRaiseExceptionHook;
    CopyMemory(address, jump, sizeof(jump));
    CopyMemory(address + sizeof(jump), &hook, sizeof(hook));
    VirtualProtect(address, sizeof(gNtRaiseOriginal), oldProtect, &oldProtect);
    FlushInstructionCache(GetCurrentProcess(), address, sizeof(gNtRaiseOriginal));
    gNtRaiseAddress = address;
    Log("HookSecondChanceExceptions: hooked\n");
}

static void UnhookSecondChanceExceptions() {
    if (!gNtRaiseAddress) {
        return;
    }
    DWORD oldProtect = 0;
    if (VirtualProtect(gNtRaiseAddress, sizeof(gNtRaiseOriginal), PAGE_EXECUTE_READWRITE, &oldProtect)) {
        CopyMemory(gNtRaiseAddress, gNtRaiseOriginal, sizeof(gNtRaiseOriginal));
        VirtualProtect(gNtRaiseAddress, sizeof(gNtRaiseOriginal), oldProtect, &oldProtect);
        FlushInstructionCache(GetCurrentProcess(), gNtRaiseAddress, sizeof(gNtRaiseOriginal));
    } else {
        Log("UnhookSecondChanceExceptions: VirtualProtect failed %u\n", GetLastError());
    }
    // the syscall thunk stays allocated, another thread may be inside it
    gNtRaiseAddress = nullptr;
}

void InstallCrashHandler(const char* crashFilePath) {
    if (s_crashHandlerInstalled == true) {
        return;
    }

    // Both the injector and Crimson.dll install this; only the first one does.
    HANDLE singleton = CreateEventA(nullptr, TRUE, FALSE, "Local\\CrimsonCrashHandlerInstalled");
    if (singleton && GetLastError() == ERROR_ALREADY_EXISTS) {
        Log("InstallCrashHandler: another handler is already installed, skipping\n");
        CloseHandle(singleton);
        return;
    }

    gCrashFilePath = (char*)crashFilePath;

    Log("InstallCrashHandler:\n  crashFilePath: '%s'\n", crashFilePath );
    Append("Crimson version: %s\n", CrimsonVersion::Text());

    // don't bother sending crash reports when running under Wine
    // as they're not helpful
    bool isWine = BuildModulesInfo();
    if (isWine) {
        return;
    }

    BuildSystemInfo();
    gCrashMemoryBase = crashMemoryOffset;

    gDumpEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    gDumpDone = CreateEvent(nullptr, TRUE, FALSE, nullptr);
    if (!gDumpEvent || !gDumpDone) {
        Log("InstallCrashHandler: skipping because !gDumpEvent\n");
        return;
    }
    gDumpThread = CreateThread(nullptr, 0, CrashDumpThread, nullptr, 0, nullptr);
    if (!gDumpThread) {
        Log("InstallCrashHandler: skipping because !gDumpThread\n");
        return;
    }
    gPrevExceptionFilter = SetUnhandledExceptionFilter(CrashDumpExceptionHandler);
    PinUnhandledExceptionFilter();
    HookSecondChanceExceptions();
    // 1 means that our handler will be called first, 0 would be: last
    gVehHandle = AddVectoredExceptionHandler(1, CrashFaultVectoredExceptionHandler);

    signal(SIGABRT, onSignalAbort);
    ::set_terminate(onTerminate);
    // TODO: breaks starting in 17.3. Requires _HAS_EXCEPTION
    // but it is disabled by _HAS_CXX17 because P0003R5
    // https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2016/p0003r5.html
    ::set_unexpected(onUnexpected);

    s_crashHandlerInstalled = true;
    Log("InstallCrashHandler: installed\n");
}

void UninstallCrashHandler() {
    if (!gDumpEvent || !gDumpThread) {
        return;
    }

    if (gVehHandle) {
        RemoveVectoredExceptionHandler(gVehHandle);
        gVehHandle = nullptr;
    }

    // Something swallowed the exception and took the process down, dump the last fault we saw.
    if (!gCrashed && gLastFaultTick != 0 && GetTickCount64() - gLastFaultTick < 3000) {
        gLastFaultPointers.ExceptionRecord = &gLastFaultRecord;
        gLastFaultPointers.ContextRecord = &gLastFaultContext;
        gMei.ThreadId = gLastFaultThreadId;
        gMei.ExceptionPointers = &gLastFaultPointers;
        gMei.ClientPointers = FALSE;
        gCrashed = true;
        Log("UninstallCrashHandler: dumping the last fault on detach\n");
        // The dump thread is already dead here, so write it on this thread.
        WriteCrashDump();
    }

    UnpinUnhandledExceptionFilter();
    UnhookSecondChanceExceptions();

    if (gPrevExceptionFilter) {
        SetUnhandledExceptionFilter(gPrevExceptionFilter);
    }

    gStopDumpThread = 1;
    SetEvent(gDumpEvent);
    WaitForSingleObject(gDumpThread, 1000); // 1 sec

    CloseHandle(gDumpThread);
    CloseHandle(gDumpEvent);

    gDumpThread = nullptr;
    gDumpEvent = nullptr;
}


// Tests that various ways to crash will generate crash report.
// Commented-out because they are ad-hoc. Left in code because
// I don't want to write them again if I ever need to test crash reporting
#if 0
#include <signal.h>
static void TestCrashAbort()
{
    raise(SIGABRT);
}

struct Base;
void foo(Base* b);

struct Base {
    Base() {
        foo(this);
    }
    virtual ~Base() = 0;
    virtual void pure() = 0;
};
struct Derived : public Base {
    void pure() { }
};

void foo(Base* b) {
    b->pure();
}

static void TestCrashPureCall()
{
    Derived d; // should crash
}

// tests that making a big allocation with new raises an exception
static int TestBigNew()
{
    size_t size = 1024*1024*1024*1;  // 1 GB should be out of reach
    char *mem = (char*)1;
    while (mem) {
        mem = new char[size];
    }
    // just some code so that compiler doesn't optimize this code to null
    for (size_t i = 0; i < 1024; i++) {
        mem[i] = i & 0xff;
    }
    int res = 0;
    for (size_t i = 0; i < 1024; i++) {
        res += mem[i];
    }
    return res;
}
#endif
