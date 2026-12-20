// Linux stand-in for the few Windows calls REUI's core makes, so core/ builds natively for the screenshot harness.
// Paths: backslashes become slashes in every call here, and fopen is wrapped to do the same.
#pragma once
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <fnmatch.h>
#include <time.h>
#include <strings.h>
#define _stricmp strcasecmp
#define _strnicmp strncasecmp

typedef uint32_t DWORD; typedef int BOOL; typedef void* HANDLE; typedef void* HWND; typedef void* HINSTANCE;
typedef const char* LPCSTR; typedef char CHAR; typedef unsigned char BYTE; typedef uint16_t WORD; typedef long LONG;
#define WINAPI
#define TRUE 1
#define FALSE 0
#define MAX_PATH 260
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#define FILE_ATTRIBUTE_DIRECTORY 0x10
#define FILE_ATTRIBUTE_NORMAL 0x80
#define MOVEFILE_REPLACE_EXISTING 1
#define MOVEFILE_WRITE_THROUGH 8
#define SW_SHOWNORMAL 1
#define SW_SHOW 5

namespace reui_compat {
inline std::string P(const char* p) { std::string s = p ? p : ""; for (char& c : s) if (c == '\\') c = '/'; return s; }
}
inline FILE* reui_fopen(const char* p, const char* m) { return std::fopen(reui_compat::P(p).c_str(), m); }
#define fopen reui_fopen

inline DWORD GetTickCount() { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (DWORD)(t.tv_sec * 1000 + t.tv_nsec / 1000000); }
inline BOOL CreateDirectoryA(const char* p, void*) { return mkdir(reui_compat::P(p).c_str(), 0755) == 0; }
inline DWORD GetFileAttributesA(const char* p) {
    struct stat st; if (stat(reui_compat::P(p).c_str(), &st) != 0) return INVALID_FILE_ATTRIBUTES;
    return S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
}
inline BOOL DeleteFileA(const char* p) { return unlink(reui_compat::P(p).c_str()) == 0; }
inline BOOL MoveFileExA(const char* a, const char* b, DWORD) { return rename(reui_compat::P(a).c_str(), reui_compat::P(b).c_str()) == 0; }
inline HINSTANCE ShellExecuteA(HWND, const char*, const char*, const char*, const char*, int) { return nullptr; }

struct FILETIME { DWORD dwLowDateTime = 0, dwHighDateTime = 0; };
struct WIN32_FIND_DATAA { DWORD dwFileAttributes = 0; FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime; DWORD nFileSizeHigh = 0, nFileSizeLow = 0; char cFileName[MAX_PATH] = {}; };
struct WIN32_FILE_ATTRIBUTE_DATA { DWORD dwFileAttributes = 0; FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime; DWORD nFileSizeHigh = 0, nFileSizeLow = 0; };
inline LONG CompareFileTime(const FILETIME* a, const FILETIME* b) {
    uint64_t x = (uint64_t)a->dwHighDateTime << 32 | a->dwLowDateTime, y = (uint64_t)b->dwHighDateTime << 32 | b->dwLowDateTime;
    return x < y ? -1 : x > y ? 1 : 0;
}
enum GET_FILEEX_INFO_LEVELS { GetFileExInfoStandard };
inline void reui_fill(const std::string& path, DWORD& attr, FILETIME& wt, DWORD& lo) {
    struct stat st; if (stat(path.c_str(), &st) != 0) return;
    attr = S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
    uint64_t t = ((uint64_t)st.st_mtime + 11644473600ull) * 10000000ull; wt.dwLowDateTime = (DWORD)t; wt.dwHighDateTime = (DWORD)(t >> 32);
    lo = (DWORD)st.st_size;
}
inline BOOL GetFileAttributesExA(const char* p, GET_FILEEX_INFO_LEVELS, void* out) {
    auto* d = (WIN32_FILE_ATTRIBUTE_DATA*)out; std::string s = reui_compat::P(p);
    struct stat st; if (stat(s.c_str(), &st) != 0) return FALSE;
    reui_fill(s, d->dwFileAttributes, d->ftLastWriteTime, d->nFileSizeLow); return TRUE;
}
struct reui_find { DIR* d; std::string dir, pat; };
inline BOOL FindNextFileA(HANDLE h, WIN32_FIND_DATAA* fd) {
    auto* f = (reui_find*)h;
    while (dirent* e = readdir(f->d)) {
        if (fnmatch(f->pat.c_str(), e->d_name, FNM_CASEFOLD) != 0) continue;
        *fd = WIN32_FIND_DATAA(); snprintf(fd->cFileName, MAX_PATH, "%s", e->d_name);
        reui_fill(f->dir + "/" + e->d_name, fd->dwFileAttributes, fd->ftLastWriteTime, fd->nFileSizeLow);
        return TRUE;
    }
    return FALSE;
}
inline HANDLE FindFirstFileA(const char* p, WIN32_FIND_DATAA* fd) {
    std::string s = reui_compat::P(p); size_t k = s.rfind('/');
    std::string dir = k == std::string::npos ? "." : s.substr(0, k), pat = k == std::string::npos ? s : s.substr(k + 1);
    DIR* d = opendir(dir.c_str()); if (!d) return INVALID_HANDLE_VALUE;
    auto* f = new reui_find{d, dir, pat};
    if (!FindNextFileA(f, fd)) { closedir(d); delete f; return INVALID_HANDLE_VALUE; }
    return f;
}
inline BOOL FindClose(HANDLE h) { if (h && h != INVALID_HANDLE_VALUE) { closedir(((reui_find*)h)->d); delete (reui_find*)h; } return TRUE; }
