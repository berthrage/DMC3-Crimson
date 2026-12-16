#include <windows.h>
#include <cstdio>
#include <string>
#include "CrimsonSha256.hpp"

namespace {

bool NextArg(const wchar_t*& cursor, std::wstring& out) {
    while (*cursor == L' ' || *cursor == L'\t') {
        cursor++;
    }
    if (!*cursor) {
        return false;
    }
    out.clear();
    if (*cursor == L'"') {
        cursor++;
        while (*cursor && *cursor != L'"') {
            out.push_back(*cursor++);
        }
        if (*cursor == L'"') {
            cursor++;
        }
    }
    else {
        while (*cursor && *cursor != L' ' && *cursor != L'\t') {
            out.push_back(*cursor++);
        }
    }
    return true;
}

bool ParseNumber(const std::wstring& text, DWORD& out) {
    if (text.empty()) {
        return false;
    }
    uint64_t value = 0;
    for (wchar_t c : text) {
        if (c < L'0' || c > L'9') {
            return false;
        }
        value = value * 10 + (uint64_t)(c - L'0');
        if (value > 0xFFFFFFFFull) {
            return false;
        }
    }
    out = (DWORD)value;
    return true;
}

int HexDigit(wchar_t c) {
    if (c >= L'0' && c <= L'9') {
        return (int)(c - L'0');
    }
    if (c >= L'a' && c <= L'f') {
        return (int)(c - L'a') + 10;
    }
    if (c >= L'A' && c <= L'F') {
        return (int)(c - L'A') + 10;
    }
    return -1;
}

bool ParseHash(const std::wstring& text, uint8_t out[32]) {
    if (text.size() != 64) {
        return false;
    }
    for (size_t i = 0; i < 32; i++) {
        int high = HexDigit(text[i * 2]);
        int low = HexDigit(text[i * 2 + 1]);
        if (high < 0 || low < 0) {
            return false;
        }
        out[i] = (uint8_t)((high << 4) | low);
    }
    return true;
}

void WaitForProcess(DWORD pid) {
    HANDLE process = OpenProcess(SYNCHRONIZE, FALSE, pid);
    if (!process) {
        return;
    }
    WaitForSingleObject(process, 15000);
    CloseHandle(process);
}

bool VerifyFileHash(const std::wstring& path, const uint8_t expected[32], DWORD& error) {
    HANDLE handle = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle == INVALID_HANDLE_VALUE) {
        error = GetLastError();
        return false;
    }
    LARGE_INTEGER size = {};
    if (!GetFileSizeEx(handle, &size) || size.QuadPart < 0 || size.HighPart != 0) {
        error = GetLastError();
        if (error == 0) {
            error = ERROR_FILE_INVALID;
        }
        CloseHandle(handle);
        return false;
    }
    std::string data;
    data.resize((size_t)size.QuadPart);
    size_t offset = 0;
    while (offset < data.size()) {
        size_t remaining = data.size() - offset;
        DWORD chunk = remaining > 0x100000 ? 0x100000 : (DWORD)remaining;
        DWORD read = 0;
        if (!ReadFile(handle, &data[offset], chunk, &read, nullptr) || read == 0) {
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
    uint8_t actual[32];
    CrimsonSha256::Hash(data.data(), data.size(), actual);
    for (int i = 0; i < 32; i++) {
        if (actual[i] != expected[i]) {
            error = ERROR_FILE_CORRUPT;
            return false;
        }
    }
    return true;
}

bool Relaunch(const std::wstring& exePath) {
    size_t slash = exePath.find_last_of(L"\\/");
    std::wstring folder = (slash == std::wstring::npos) ? std::wstring() : exePath.substr(0, slash);
    std::wstring commandLine = L"\"" + exePath + L"\"";
    STARTUPINFOW startup = {};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process = {};
    if (!CreateProcessW(exePath.c_str(), commandLine.data(), nullptr, nullptr, FALSE, 0, nullptr, folder.empty() ? nullptr : folder.c_str(), &startup, &process)) {
        return false;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

int Fail(const std::wstring& exePath, const std::wstring& newPath, DWORD error) {
    DeleteFileW(newPath.c_str());
    wchar_t message[512];
    wsprintfW(message, L"Crimson couldn't replace dmc3.exe (error %lu). The game will run without Crimson. Check logs\\Crimson.txt.", (unsigned long)error);
    MessageBoxW(nullptr, message, L"DMC3 Crimson", MB_OK | MB_ICONWARNING);
    SetEnvironmentVariableW(L"CRIMSON_PATCH_FAILED", L"1");
    Relaunch(exePath);
    return 1;
}

}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR cmdLine, int) {
    const wchar_t* cursor = cmdLine ? cmdLine : L"";
    std::wstring pidText;
    std::wstring exePath;
    std::wstring hashText;
    DWORD pid = 0;
    uint8_t expected[32] = {};
    if (!NextArg(cursor, pidText) || !NextArg(cursor, exePath) || !NextArg(cursor, hashText) || !ParseNumber(pidText, pid) || !ParseHash(hashText, expected)) {
        MessageBoxW(nullptr, L"CrimsonExeSwap was given bad arguments.", L"DMC3 Crimson", MB_OK | MB_ICONERROR);
        return 1;
    }

    WaitForProcess(pid);

    std::wstring newPath = exePath + L".crimson_new";
    std::wstring backupPath = exePath + L".crimson_backup";

    DWORD error = 0;
    if (!VerifyFileHash(newPath, expected, error)) {
        return Fail(exePath, newPath, error);
    }

    bool swapped = false;
    error = 0;
    for (int attempt = 0; attempt < 40; attempt++) {
        if (MoveFileExW(exePath.c_str(), backupPath.c_str(), MOVEFILE_REPLACE_EXISTING)) {
            if (MoveFileExW(newPath.c_str(), exePath.c_str(), MOVEFILE_REPLACE_EXISTING)) {
                swapped = true;
                break;
            }
            error = GetLastError();
            MoveFileExW(backupPath.c_str(), exePath.c_str(), MOVEFILE_REPLACE_EXISTING);
        }
        else {
            error = GetLastError();
        }
        Sleep(250);
    }
    if (!swapped) {
        return Fail(exePath, newPath, error ? error : ERROR_GEN_FAILURE);
    }

    SetEnvironmentVariableW(L"CRIMSON_PATCHED_RELAUNCH", L"1");
    if (!Relaunch(exePath)) {
        error = GetLastError();
        wchar_t message[512];
        wsprintfW(message, L"Crimson patched dmc3.exe but couldn't start it (error %lu). Start the game again.", (unsigned long)error);
        MessageBoxW(nullptr, message, L"DMC3 Crimson", MB_OK | MB_ICONWARNING);
        return 1;
    }
    return 0;
}
