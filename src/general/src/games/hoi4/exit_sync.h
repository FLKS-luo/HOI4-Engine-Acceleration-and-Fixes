#pragma once
#include <windows.h>
#include <wincrypt.h>
#include <cwchar>
#include <cstring>
#include "sync_pin.h"

namespace heaf::workshop {
// The Workshop is a data source, never a process target. Hold the local
// helper open without write/delete sharing through CreateProcess.
inline bool pinned(HANDLE file) noexcept {
    HCRYPTPROV prov{};
    HCRYPTHASH hash{};
    BYTE block[4096], digest[32];
    DWORD n = 0, size = sizeof(digest);
    LARGE_INTEGER length{};
    if (!GetFileSizeEx(file, &length) || length.QuadPart > 1048576 ||
        !CryptAcquireContextW(&prov, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT))
        return false;
    bool ok = !!CryptCreateHash(prov, CALG_SHA_256, 0, 0, &hash);
    while (ok) {
        ok = !!ReadFile(file, block, sizeof(block), &n, nullptr);
        if (!n || !ok) break;
        ok = !!CryptHashData(hash, block, n, 0);
    }
    ok = ok && CryptGetHashParam(hash, HP_HASHVAL, digest, &size, 0) && size == 32;
    if (hash) CryptDestroyHash(hash);
    CryptReleaseContext(prov, 0);
    if (!ok) return false;
    const char hex[] = "0123456789ABCDEF";
    char actual[65]{};
    for (int i=0; i<32; ++i) {
        actual[2*i] = hex[digest[i] >> 4];
        actual[2*i+1] = hex[digest[i] & 15];
    }
    static const char identity[] = "HEAF-ExitSync-1:" HEAF_EXIT_PIN;
    return !std::memcmp(actual, identity + sizeof("HEAF-ExitSync-1:") - 1, 64);
}

inline bool firstPresent() noexcept {
    wchar_t dir[MAX_PATH], exe[MAX_PATH], args[MAX_PATH+64];
    auto n = GetModuleFileNameW(nullptr, dir, MAX_PATH);
    if (!n || n >= MAX_PATH) return false;
    auto slash = std::wcsrchr(dir, L'\\');
    if (!slash) return false;
    slash[1] = 0;
    if (wcslen(dir) + 40 >= MAX_PATH) return false;
    wcscat_s(dir, L"HEAF.ExitSync");
    auto flags = GetFileAttributesW(dir);
    if (flags == INVALID_FILE_ATTRIBUTES || (flags & FILE_ATTRIBUTE_REPARSE_POINT)) return false;
    swprintf_s(exe, L"%s\\consent.txt", dir);
    flags = GetFileAttributesW(exe);
    if (flags == INVALID_FILE_ATTRIBUTES || (flags & (FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))) return false;
    swprintf_s(exe, L"%s\\HEAF.ExitSync.exe", dir);
    HANDLE file = CreateFileW(exe, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                              FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    bool started = false;
    BY_HANDLE_FILE_INFORMATION info{};
    if (GetFileInformationByHandle(file, &info) && !(info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) && pinned(file)) {
        swprintf_s(args, L"\"%s\" --wait %lu", exe, GetCurrentProcessId());
        STARTUPINFOW si{};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi{};
        if (CreateProcessW(exe, args, nullptr, nullptr, FALSE, 0, nullptr, dir, &si, &pi)) {
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
            started = true;
        }
    }
    CloseHandle(file);
    return started;
}
}
