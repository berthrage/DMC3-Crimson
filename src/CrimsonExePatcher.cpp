#include "CrimsonExePatcher.hpp"

#include "Core/Core.hpp"
#include "CrimsonExeBuilds.hpp"
#include "CrimsonSha256.hpp"

#include <cstring>
#include <cwchar>
#include <string>
#include <vector>

namespace CrimsonExePatcher {

// Runs from Crimson's DllMain under the loader lock, so no CreateProcess or
// ExitProcess in here. Run() hashes the exes, picks the targets and checks the
// patch files. The actual patching runs later from the exe entry point (or a
// worker thread for the other exes), where we can launch xdelta3.
namespace {

namespace Builds = CrimsonExeBuilds;

struct CrimsonOffset {
    uint32_t offset;
    uint8_t bytes[10];
    uint8_t size;
};

static constexpr CrimsonOffset s_CrimsonOffsets[] = {
    { 0x1E0BB2, { 0xF3, 0x0F, 0x58, 0x89, 0xB8, 0x3E, 0x00, 0x00 }, 8 },
    { 0x1E0B8E, { 0x80, 0xB9, 0x9B, 0x3E, 0x00, 0x00, 0x01 }, 7 },
    { 0x215DE7, { 0x44, 0x0F, 0x2F, 0xC1 }, 4 },
    { 0x215DEB, { 0x0F, 0x86, 0x95, 0x01, 0x00, 0x00 }, 6 },
    { 0x215DF1, { 0x8B, 0x8F, 0x38, 0x63, 0x00, 0x00 }, 6 },
    { 0x215E3E, { 0x44, 0x0F, 0x2F, 0xC0 }, 4 },
    { 0x215EAA, { 0x74, 0x20 }, 2 },
    { 0x2BB194, { 0x0F, 0x85, 0x18, 0x02, 0x00, 0x00 }, 6 },
    { 0x1EC467, { 0x0F, 0x8E, 0x1E, 0x01, 0x00, 0x00 }, 6 },
    { 0x1FC5D5, { 0xE8, 0xD6, 0x13, 0x13, 0x00 }, 5 },
    { 0x1FC5DA, { 0x44, 0x0F, 0xB7, 0x0F }, 4 },
    { 0x1FC5DE, { 0x44, 0x0F, 0xB7, 0xD0 }, 4 },
    { 0x1FA509, { 0x66, 0x41, 0x03, 0xCB }, 4 },
    { 0x1FA50D, { 0x66, 0x41, 0x89, 0x88, 0xC0, 0x00, 0x00, 0x00 }, 8 },
    { 0x1EBF42, { 0x66, 0x89, 0x83, 0x0C, 0x75, 0x00, 0x00 }, 7 },
    { 0x20BCF8, { 0xC6, 0x83, 0x10, 0x3E, 0x00, 0x00, 0x01 }, 7 },
    { 0x20BD57, { 0xC7, 0x83, 0x84, 0x63, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }, 10 },
    { 0x881F1, { 0xF3, 0x44, 0x0F, 0x10, 0x4A, 0x0C }, 6 },
    { 0x10B7B6, { 0xF3, 0x0F, 0x10, 0x7A, 0x0C }, 5 },
    { 0x27E850, { 0x66, 0x89, 0x86, 0x3C, 0x69, 0x00, 0x00 }, 7 },
    { 0x27E85C, { 0x66, 0x89, 0x9E, 0x3C, 0x69, 0x00, 0x00 }, 7 },
    { 0x27E874, { 0x66, 0x89, 0x86, 0x3C, 0x69, 0x00, 0x00 }, 7 },
    { 0x27E830, { 0x0F, 0xB7, 0x86, 0x3C, 0x69, 0x00, 0x00 }, 7 },
};

struct PatchJob {
    Builds::File file;
    std::wstring path;
    int known = -1;
    int wanted;
    std::vector<uint16_t> edges;
};

struct WorkerArgs {
    std::wstring gameDir;
    std::vector<PatchJob> jobs;
};

std::wstring s_ExePath;
std::wstring s_GameDir;
std::vector<PatchJob> s_Jobs;

std::wstring ModulePath() {
    std::wstring path(MAX_PATH, L'\0');
    for (;;) {
        DWORD len = GetModuleFileNameW(nullptr, path.data(), (DWORD)path.size());
        if (len == 0) {
            return {};
        }
        if (len < path.size() || path.size() >= 0x8000) {
            path.resize(len);
            return path;
        }
        path.resize(path.size() * 2);
    }
}

bool HasEnv(const wchar_t* name) {
    return GetEnvironmentVariableW(name, nullptr, 0) != 0;
}

std::string Hex(const uint8_t* data, size_t size) {
    static constexpr char digits[] = "0123456789abcdef";
    std::string out;
    out.reserve(size * 2);
    for (size_t i = 0; i < size; i++) {
        out.push_back(digits[data[i] >> 4]);
        out.push_back(digits[data[i] & 0xF]);
    }
    return out;
}

std::wstring Widen(const char* text) {
    if (!text || !*text) {
        return {};
    }
    int len = MultiByteToWideChar(CP_UTF8, 0, text, -1, nullptr, 0);
    if (len <= 0) {
        return {};
    }
    std::wstring out((size_t)len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text, -1, out.data(), len);
    out.resize((size_t)len - 1);
    return out;
}

bool ReadWholeFile(const std::wstring& path, std::vector<uint8_t>& out, DWORD& error) {
    HANDLE handle = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle == INVALID_HANDLE_VALUE) {
        error = GetLastError();
        return false;
    }
    LARGE_INTEGER size = {};
    if (!GetFileSizeEx(handle, &size) || size.QuadPart < 0) {
        error = GetLastError();
        CloseHandle(handle);
        return false;
    }
    out.resize((size_t)size.QuadPart);
    size_t offset = 0;
    while (offset < out.size()) {
        size_t remaining = out.size() - offset;
        DWORD chunk = remaining > 0x10000000 ? 0x10000000 : (DWORD)remaining;
        DWORD read = 0;
        if (!ReadFile(handle, out.data() + offset, chunk, &read, nullptr) || read == 0) {
            error = GetLastError();
            if (error == 0) {
                error = ERROR_READ_FAULT;
            }
            CloseHandle(handle);
            return false;
        }
        offset += read;
    }
    CloseHandle(handle);
    return true;
}

int FindKnown(Builds::File file, uint64_t size, const uint8_t sha256[32]) {
    for (size_t i = 0; i < countof(Builds::knowns); i++) {
        if (Builds::knowns[i].file == file && Builds::knowns[i].size == size && memcmp(Builds::knowns[i].sha256, sha256, 32) == 0) {
            return (int)i;
        }
    }
    return -1;
}

int FindWantedKnown(Builds::File file, Builds::Variant variant) {
    for (size_t i = 0; i < countof(Builds::targets); i++) {
        if (Builds::targets[i].file == file && Builds::targets[i].variant == variant) {
            return (int)Builds::targets[i].known;
        }
    }
    return -1;
}

bool IsDmc3TargetKnown(int known) {
    if (known < 0) {
        return false;
    }
    for (size_t i = 0; i < countof(Builds::targets); i++) {
        if (Builds::targets[i].file == Builds::File::Dmc3 && Builds::targets[i].known == known) {
            return true;
        }
    }
    return false;
}

bool ScanVariant(const std::wstring& folder, Builds::Variant& variant, bool& mixed, DWORD& error) {
    mixed = false;
    std::wstring search = folder + L"\\*";
    WIN32_FIND_DATAW data = {};
    HANDLE find = FindFirstFileW(search.c_str(), &data);
    if (find == INVALID_HANDLE_VALUE) {
        DWORD err = GetLastError();
        if (err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND) {
            variant = Builds::Variant::Webm;
            return true;
        }
        error = err;
        return false;
    }
    bool webm = false;
    bool wmv = false;
    for (;;) {
        if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
            const wchar_t* dot = wcsrchr(data.cFileName, L'.');
            if (dot) {
                if (_wcsicmp(dot, L".webm") == 0) {
                    webm = true;
                }
                else if (_wcsicmp(dot, L".wmv") == 0) {
                    wmv = true;
                }
            }
        }
        if (!FindNextFileW(find, &data)) {
            DWORD err = GetLastError();
            if (err != ERROR_NO_MORE_FILES) {
                FindClose(find);
                error = err;
                return false;
            }
            break;
        }
    }
    FindClose(find);
    mixed = webm && wmv;
    variant = (webm || !wmv) ? Builds::Variant::Webm : Builds::Variant::Wmv;
    return true;
}

bool FindEdgePath(uint16_t from, uint16_t to, std::vector<uint16_t>& outEdges) {
    outEdges.clear();
    if (from == to) {
        return true;
    }
    const size_t nodeCount = countof(Builds::knowns);
    const uint64_t inf = UINT64_MAX;
    std::vector<uint64_t> cost(nodeCount, inf);
    std::vector<int> via(nodeCount, -1);
    std::vector<bool> done(nodeCount, false);
    cost[from] = 0;
    for (;;) {
        int current = -1;
        for (size_t i = 0; i < nodeCount; i++) {
            if (!done[i] && cost[i] != inf && (current < 0 || cost[i] < cost[current])) {
                current = (int)i;
            }
        }
        if (current < 0 || current == to) {
            break;
        }
        done[current] = true;
        for (size_t e = 0; e < countof(Builds::edges); e++) {
            if (Builds::edges[e].from != current) {
                continue;
            }
            uint16_t next = Builds::edges[e].to;
            uint64_t nextCost = cost[current] + Builds::edges[e].deltaSize;
            if (nextCost < cost[next]) {
                cost[next] = nextCost;
                via[next] = (int)e;
            }
        }
    }
    if (cost[to] == inf) {
        return false;
    }
    std::vector<uint16_t> reversed;
    int node = to;
    while (node != from) {
        int e = via[node];
        if (e < 0) {
            return false;
        }
        reversed.push_back((uint16_t)e);
        node = Builds::edges[e].from;
    }
    outEdges.assign(reversed.rbegin(), reversed.rend());
    return true;
}

bool ValidatePlan(const std::vector<uint16_t>& pathEdges, const std::wstring& gameDir) {
    std::wstring xdeltaPath = gameDir + L"\\Crimson\\xdelta3.exe";
    DWORD attributes = GetFileAttributesW(xdeltaPath.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
        Log("%ls: missing", xdeltaPath.c_str());
        return false;
    }
    std::wstring patchesDir = gameDir + L"\\Crimson\\patches";
    for (uint16_t edgeIndex : pathEdges) {
        const Builds::Edge& edge = Builds::edges[edgeIndex];
        std::wstring deltaPath = patchesDir + L"\\" + Widen(edge.delta);
        std::vector<uint8_t> delta;
        DWORD error = 0;
        if (!ReadWholeFile(deltaPath, delta, error)) {
            Log("%ls: can't read patch (error %lu)", deltaPath.c_str(), error);
            return false;
        }
        if (delta.size() != edge.deltaSize) {
            Log("%ls: patch size is %llu, expected %u", deltaPath.c_str(), (unsigned long long)delta.size(), edge.deltaSize);
            return false;
        }
        uint8_t hash[32];
        CrimsonSha256::Hash(delta.data(), delta.size(), hash);
        if (memcmp(hash, edge.deltaSha256, 32) != 0) {
            Log("%ls: patch sha256 mismatch", deltaPath.c_str());
            return false;
        }
    }
    return true;
}

void DeleteStepFiles(const std::wstring& path) {
    size_t slash = path.find_last_of(L"\\/");
    std::wstring folder = (slash == std::wstring::npos) ? std::wstring() : path.substr(0, slash + 1);
    WIN32_FIND_DATAW data = {};
    HANDLE find = FindFirstFileW((path + L".crimson_step*").c_str(), &data);
    if (find == INVALID_HANDLE_VALUE) {
        return;
    }
    do {
        if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
            DeleteFileW((folder + data.cFileName).c_str());
        }
    } while (FindNextFileW(find, &data));
    FindClose(find);
}

void DeleteTempOutputs(const std::wstring& path) {
    DeleteFileW((path + L".crimson_new").c_str());
    DeleteStepFiles(path);
}

bool RunXdelta(const std::wstring& gameDir, const std::wstring& inputPath, const std::wstring& deltaPath, const std::wstring& outputPath) {
    std::wstring xdeltaPath = gameDir + L"\\Crimson\\xdelta3.exe";
    std::wstring commandLine = L"\"" + xdeltaPath + L"\" -d -f -s \"" + inputPath + L"\" \"" + deltaPath + L"\" \"" + outputPath + L"\"";
    std::vector<wchar_t> command(commandLine.begin(), commandLine.end());
    command.push_back(L'\0');

    STARTUPINFOW startup = {};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process = {};
    if (!CreateProcessW(xdeltaPath.c_str(), command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, gameDir.c_str(), &startup, &process)) {
        Log("Couldn't launch %ls (error %lu)", xdeltaPath.c_str(), GetLastError());
        return false;
    }

    bool ok = false;
    DWORD wait = WaitForSingleObject(process.hProcess, 120000);
    if (wait == WAIT_OBJECT_0) {
        DWORD exitCode = 0;
        if (GetExitCodeProcess(process.hProcess, &exitCode) && exitCode == 0) {
            ok = true;
        } else {
            Log("%ls: xdelta3 failed (exit code %lu)", outputPath.c_str(), exitCode);
        }
    } else if (wait == WAIT_TIMEOUT) {
        Log("%ls: xdelta3 timed out", outputPath.c_str());
        TerminateProcess(process.hProcess, 1);
    } else {
        Log("%ls: xdelta3 wait failed (error %lu)", outputPath.c_str(), GetLastError());
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return ok;
}

bool ApplyPlan(const PatchJob& job, const std::wstring& gameDir) {
    std::wstring patchesDir = gameDir + L"\\Crimson\\patches";
    std::wstring newPath = job.path + L".crimson_new";
    std::wstring input = job.path;
    for (size_t i = 0; i < job.edges.size(); i++) {
        const Builds::Edge& edge = Builds::edges[job.edges[i]];
        std::wstring output = (i + 1 == job.edges.size()) ? newPath : job.path + L".crimson_step" + std::to_wstring(i);
        std::wstring deltaPath = patchesDir + L"\\" + Widen(edge.delta);
        if (!RunXdelta(gameDir, input, deltaPath, output)) {
            DeleteTempOutputs(job.path);
            return false;
        }
        std::vector<uint8_t> data;
        DWORD error = 0;
        if (!ReadWholeFile(output, data, error)) {
            Log("%ls: couldn't read patch output (error %lu)", output.c_str(), error);
            DeleteTempOutputs(job.path);
            return false;
        }
        const Builds::Known& target = Builds::knowns[edge.to];
        uint8_t hash[32];
        CrimsonSha256::Hash(data.data(), data.size(), hash);
        if (data.size() != target.size || memcmp(hash, target.sha256, 32) != 0) {
            Log("%ls: patch output doesn't match target %s", output.c_str(), target.id);
            DeleteTempOutputs(job.path);
            return false;
        }
        input = output;
    }
    DeleteStepFiles(job.path);
    HANDLE handle = CreateFileW(newPath.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle != INVALID_HANDLE_VALUE) {
        FlushFileBuffers(handle);
        CloseHandle(handle);
    }
    return true;
}

enum class SwapResult {
    Ok,
    FirstRenameFailed,
    SecondRenameFailed,
};

SwapResult SwapStaged(const std::wstring& path, DWORD& error) {
    std::wstring newPath = path + L".crimson_new";
    std::wstring backupPath = path + L".crimson_backup";
    if (!MoveFileExW(path.c_str(), backupPath.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        error = GetLastError();
        return SwapResult::FirstRenameFailed;
    }
    if (!MoveFileExW(newPath.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        error = GetLastError();
        Log("%ls: couldn't move staged file into place (error %lu), rolling back", path.c_str(), error);
        if (!MoveFileExW(backupPath.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) {
            Log("%ls: rollback failed (error %lu)", path.c_str(), GetLastError());
        }
        return SwapResult::SecondRenameFailed;
    }
    return SwapResult::Ok;
}

void PatchFile(const PatchJob& job, const std::wstring& gameDir) {
    if (!ApplyPlan(job, gameDir)) {
        return;
    }
    DWORD error = 0;
    SwapResult swapped = SwapStaged(job.path, error);
    if (swapped == SwapResult::Ok) {
        Log("%ls: patched to %s", job.path.c_str(), Builds::knowns[job.wanted].label);
    } else if (swapped == SwapResult::FirstRenameFailed) {
        Log("%ls: can't rename to backup (error %lu), skipping", job.path.c_str(), error);
        DeleteTempOutputs(job.path);
    } else {
        DeleteTempOutputs(job.path);
    }
}

DWORD WINAPI PatchWorker(void* param) {
    WorkerArgs* args = (WorkerArgs*)param;
    for (const PatchJob& job : args->jobs) {
        PatchFile(job, args->gameDir);
    }
    delete args;
    return 0;
}

bool LaunchProcess(const std::wstring& exePath, const std::wstring& commandLine) {
    std::vector<wchar_t> command(commandLine.begin(), commandLine.end());
    command.push_back(L'\0');
    STARTUPINFOW startup = {};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process = {};
    if (!CreateProcessW(exePath.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process)) {
        return false;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

void RelaunchPatched() {
    SetEnvironmentVariableW(L"CRIMSON_PATCHED_RELAUNCH", L"1");
    std::wstring commandLine = GetCommandLineW();
    if (!LaunchProcess(s_ExePath, commandLine)) {
        DWORD error = GetLastError();
        Log("Couldn't relaunch %ls (error %lu)", s_ExePath.c_str(), error);
        MessageBoxW(nullptr, L"Crimson couldn't relaunch dmc3.exe. Start the game again. Check logs\\Crimson.txt.", L"DMC3 Crimson", MB_OK | MB_ICONWARNING);
    }
    TerminateProcess(GetCurrentProcess(), 0);
}

void Dmc3PatchFailed() {
    DeleteTempOutputs(s_ExePath);
    MessageBoxW(nullptr, L"Crimson couldn't patch dmc3.exe. The game will run without Crimson. Check logs\\Crimson.txt.", L"DMC3 Crimson", MB_OK | MB_ICONWARNING);
    SetEnvironmentVariableW(L"CRIMSON_PATCH_FAILED", L"1");
    std::wstring commandLine = GetCommandLineW();
    if (!LaunchProcess(s_ExePath, commandLine)) {
        DWORD error = GetLastError();
        Log("Couldn't relaunch %ls (error %lu)", s_ExePath.c_str(), error);
        MessageBoxW(nullptr, L"Crimson couldn't relaunch dmc3.exe. Start the game again. Check logs\\Crimson.txt.", L"DMC3 Crimson", MB_OK | MB_ICONWARNING);
    }
    TerminateProcess(GetCurrentProcess(), 0);
}

static DWORD WINAPI RelaunchEntry(void*) {
    for (const PatchJob& job : s_Jobs) {
        if (job.file != Builds::File::Dmc3) {
            PatchFile(job, s_GameDir);
            continue;
        }
        if (!ApplyPlan(job, s_GameDir)) {
            Dmc3PatchFailed();
            return 0;
        }
        if (job.known >= 0) {
            SetEnvironmentVariableW(L"CRIMSON_PATCHED_FROM", Widen(Builds::knowns[job.known].label).c_str());
        }
        DWORD error = 0;
        SwapResult swapped = SwapStaged(job.path, error);
        if (swapped == SwapResult::Ok) {
            Log("%ls: patched to %s", job.path.c_str(), Builds::knowns[job.wanted].label);
            RelaunchPatched();
            return 0;
        }
        if (swapped == SwapResult::FirstRenameFailed) {
            Log("%ls: can't rename running exe (error %lu), leaving staged for helper", job.path.c_str(), error);
            std::wstring helperPath = s_GameDir + L"\\Crimson\\CrimsonExeSwap.exe";
            std::wstring helperCommand = L"\"" + helperPath + L"\" " + std::to_wstring(GetCurrentProcessId()) + L" \"" + s_ExePath + L"\" " + Widen(Hex(Builds::knowns[job.wanted].sha256, 32).c_str());
            SetEnvironmentVariableW(L"CRIMSON_SWAP_HELPER", L"1");
            if (LaunchProcess(helperPath, helperCommand)) {
                TerminateProcess(GetCurrentProcess(), 0);
                return 0;
            }
            DWORD helperError = GetLastError();
            Log("Couldn't launch %ls (error %lu)", helperPath.c_str(), helperError);
            Dmc3PatchFailed();
            return 0;
        }
        Dmc3PatchFailed();
        return 0;
    }
    TerminateProcess(GetCurrentProcess(), 0);
    return 0;
}

bool InstallRelaunch(const std::wstring& exePath, const std::wstring& gameDir, std::vector<PatchJob>&& jobs) {
    uintptr_t base = (uintptr_t)GetModuleHandleW(nullptr);
    if (!base) {
        Log("GetModuleHandleW failed");
        return false;
    }
    auto* dos = (IMAGE_DOS_HEADER*)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) {
        Log("Main module has a bad DOS header");
        return false;
    }
    auto* nt = (IMAGE_NT_HEADERS64*)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) {
        Log("Main module has a bad NT header");
        return false;
    }
    uint8_t* entry = (uint8_t*)(base + nt->OptionalHeader.AddressOfEntryPoint);

    // We can't CreateProcess under the loader lock, so we take over the exe entry point and relaunch from there.
    DWORD oldProtect = 0;
    if (!VirtualProtect(entry, 14, PAGE_EXECUTE_READWRITE, &oldProtect)) {
        Log("VirtualProtect failed on the entry point (error %lu)", GetLastError());
        return false;
    }
    uint8_t patch[14] = { 0xFF, 0x25, 0x00, 0x00, 0x00, 0x00 };
    uintptr_t target = (uintptr_t)&RelaunchEntry;
    memcpy(patch + 6, &target, sizeof(target));
    memcpy(entry, patch, sizeof(patch));
    DWORD restored = 0;
    VirtualProtect(entry, 14, oldProtect, &restored);
    FlushInstructionCache(GetCurrentProcess(), entry, sizeof(patch));

    s_ExePath = exePath;
    s_GameDir = gameDir;
    s_Jobs = std::move(jobs);
    return true;
}

bool LayoutMatches() {
    uintptr_t base = (uintptr_t)GetModuleHandleW(nullptr);
    if (!base) {
        return false;
    }
    auto* dos = (IMAGE_DOS_HEADER*)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) {
        return false;
    }
    auto* nt = (IMAGE_NT_HEADERS64*)(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) {
        return false;
    }
    auto* section = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; i++, section++) {
        if (strncmp((const char*)section->Name, ".bind", 8) == 0) {
            return false;
        }
    }
    for (const auto& check : s_CrimsonOffsets) {
        if (memcmp((const void*)(base + check.offset), check.bytes, check.size) != 0) {
            return false;
        }
    }
    return true;
}

Result HandleUnknownDmc3(bool boxShown, bool patchFailed) {
    if (LayoutMatches()) {
        Log("dmc3.exe isn't a known build but its layout matches, continuing");
        return Result::Continue;
    }
    if (!patchFailed && !boxShown) {
        MessageBoxW(nullptr, L"This dmc3.exe isn't supported by Crimson and couldn't be patched. The game will run without Crimson. Check logs\\Crimson.txt.", L"DMC3 Crimson", MB_OK | MB_ICONWARNING);
    }
    return Result::Unsupported;
}

} // namespace

Result Run() {
    std::wstring exePath = ModulePath();
    if (exePath.empty()) {
        Log("GetModuleFileNameW failed");
        return Result::Unsupported;
    }

    size_t slash = exePath.find_last_of(L"\\/");
    std::wstring gameDir = (slash == std::wstring::npos) ? std::wstring() : exePath.substr(0, slash);

    bool patchedRelaunch = HasEnv(L"CRIMSON_PATCHED_RELAUNCH");
    bool patchFailed = HasEnv(L"CRIMSON_PATCH_FAILED");
    if (patchFailed) {
        Log("previous patch failed, skipping patching this session");
    }

    bool helper = HasEnv(L"CRIMSON_SWAP_HELPER");
    if (patchedRelaunch || (patchFailed && helper)) {
        const wchar_t* name = exePath.c_str() + (slash == std::wstring::npos ? 0 : slash + 1);
        wchar_t from[256] = L"unknown build";
        DWORD fromLen = GetEnvironmentVariableW(L"CRIMSON_PATCHED_FROM", from, 256);
        if (fromLen == 0 || fromLen >= 256) {
            wcscpy(from, L"unknown build");
        }
        if (patchedRelaunch) {
            Log("%ls was patched from %ls, swapped by %s", name, from, helper ? "CrimsonExeSwap.exe (running exe couldn't be renamed)" : "Crimson (renamed in-process)");
        } else {
            Log("%ls: CrimsonExeSwap.exe was used but the swap failed (was %ls)", name, from);
        }
    }

    bool boxShown = false;
    bool dmc3Relaunch = false;
    PatchJob dmc3Job;
    int dmc3Known = -1;
    int dmc3Wanted = -1;
    bool dmc3VariantOk = false;
    bool dmc3LoopGuarded = false;
    std::vector<PatchJob> otherJobs;

    const Builds::File order[] = { Builds::File::Dmc1, Builds::File::Dmc2, Builds::File::DmcLauncher, Builds::File::Dmc3 };

    if (!patchFailed) {
        for (Builds::File file : order) {
            std::wstring path = (file == Builds::File::Dmc3) ? exePath : gameDir + L"\\" + Builds::fileNames[(size_t)file];
            DeleteFileW((path + L".crimson_new").c_str());
            DeleteStepFiles(path);
        }

        for (Builds::File file : order) {
            std::wstring path = (file == Builds::File::Dmc3) ? exePath : gameDir + L"\\" + Builds::fileNames[(size_t)file];

            DWORD attributes = GetFileAttributesW(path.c_str());
            if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
                continue;
            }

            std::vector<uint8_t> data;
            DWORD readError = 0;
            if (!ReadWholeFile(path, data, readError)) {
                Log("%ls: couldn't read file (error %lu)", path.c_str(), readError);
                continue;
            }

            uint8_t hash[32];
            CrimsonSha256::Hash(data.data(), data.size(), hash);
            int known = FindKnown(file, data.size(), hash);
            if (known >= 0) {
                Log("%ls: %s [%s] sha256 %s", path.c_str(), Builds::knowns[known].label, Builds::knowns[known].id, Hex(hash, 6).c_str());
            } else {
                Log("%ls: unknown build, size %llu sha256 %s", path.c_str(), (unsigned long long)data.size(), Hex(hash, 6).c_str());
            }
            if (file == Builds::File::Dmc3) {
                dmc3Known = known;
            }

            std::wstring videoDir = gameDir + L"\\" + Builds::videoFolders[(size_t)file];
            Builds::Variant variant = Builds::Variant::Webm;
            bool mixed = false;
            DWORD scanError = 0;
            if (!ScanVariant(videoDir, variant, mixed, scanError)) {
                Log("%ls: couldn't list %ls (error %lu), skipping", path.c_str(), videoDir.c_str(), scanError);
                continue;
            }
            if (mixed) {
                Log("%ls: both .webm and .wmv movies found, using Webm", path.c_str());
            }
            Log("%ls: using %s movies", path.c_str(), variant == Builds::Variant::Webm ? "Webm" : "Wmv");
            if (file == Builds::File::Dmc3) {
                dmc3VariantOk = true;
            }

            int wanted = FindWantedKnown(file, variant);
            if (file == Builds::File::Dmc3) {
                dmc3Wanted = wanted;
            }
            if (wanted < 0) {
                Log("%ls: no target for the %s variant, skipping", path.c_str(), variant == Builds::Variant::Webm ? "Webm" : "Wmv");
                continue;
            }

            if (known == wanted) {
                continue;
            }

            if (file == Builds::File::Dmc3 && patchedRelaunch) {
                Log("%ls: still not the wanted build after relaunch, not patching again", path.c_str());
                MessageBoxW(nullptr, L"dmc3.exe was patched but still isn't a supported build. The game will run without Crimson. Check logs\\Crimson.txt.", L"DMC3 Crimson", MB_OK | MB_ICONERROR);
                boxShown = true;
                dmc3LoopGuarded = true;
                continue;
            }

            if (known < 0) {
                continue;
            }

            std::vector<uint16_t> edges;
            if (!FindEdgePath((uint16_t)known, (uint16_t)wanted, edges)) {
                Log("%ls: no delta path from %s to %s, skipping", path.c_str(), Builds::knowns[known].id, Builds::knowns[wanted].id);
                continue;
            }

            if (!ValidatePlan(edges, gameDir)) {
                if (file == Builds::File::Dmc3) {
                    MessageBoxW(nullptr, L"Crimson couldn't patch dmc3.exe (missing or damaged file in Crimson\\patches). Check logs\\Crimson.txt.", L"DMC3 Crimson", MB_OK | MB_ICONWARNING);
                    boxShown = true;
                }
                continue;
            }

            PatchJob job = { file, path, -1, wanted, std::move(edges) };
            job.known = known;
            if (file == Builds::File::Dmc3) {
                dmc3Job = std::move(job);
                dmc3Relaunch = true;
            } else {
                otherJobs.push_back(std::move(job));
            }
        }
    }

    if (dmc3Relaunch) {
        std::vector<PatchJob> jobs = otherJobs;
        jobs.push_back(dmc3Job);
        if (InstallRelaunch(exePath, gameDir, std::move(jobs))) {
            return Result::Relaunching;
        }
        Log("Couldn't install the relaunch hook, skipping dmc3.exe patching");
        MessageBoxW(nullptr, L"Crimson couldn't patch dmc3.exe. The game will run without Crimson. Check logs\\Crimson.txt.", L"DMC3 Crimson", MB_OK | MB_ICONWARNING);
        boxShown = true;
    }

    if (!otherJobs.empty()) {
        WorkerArgs* args = new WorkerArgs{ gameDir, std::move(otherJobs) };
        HANDLE thread = CreateThread(nullptr, 0, PatchWorker, args, 0, nullptr);
        if (thread) {
            CloseHandle(thread);
        } else {
            Log("CreateThread failed (error %lu)", GetLastError());
            delete args;
        }
    }

    if (dmc3LoopGuarded) {
        return HandleUnknownDmc3(true, false);
    }
    if (!patchFailed) {
        if (dmc3VariantOk && dmc3Wanted >= 0 && dmc3Known == dmc3Wanted) {
            return Result::Continue;
        }
        if (IsDmc3TargetKnown(dmc3Known)) {
            return Result::Continue;
        }
    }
    return HandleUnknownDmc3(boxShown, patchFailed);
}

}
