#include <windows.h>

// Imported so the loader maps ModernWoWRenderer.dll before this DllMain runs.
// Do not call LoadLibrary here: DllMain still holds the loader lock.
extern "C" __declspec(dllimport) int __cdecl mwr_loader_anchor();

namespace
{
using GetFileVersionInfoAFn = BOOL(WINAPI*)(LPCSTR, DWORD, DWORD, LPVOID);
using GetFileVersionInfoWFn = BOOL(WINAPI*)(LPCWSTR, DWORD, DWORD, LPVOID);
using GetFileVersionInfoByHandleFn = BOOL(WINAPI*)(DWORD, HANDLE, LPVOID*, PDWORD);
using GetFileVersionInfoExAFn = BOOL(WINAPI*)(DWORD, LPCSTR, DWORD, DWORD, LPVOID);
using GetFileVersionInfoExWFn = BOOL(WINAPI*)(DWORD, LPCWSTR, DWORD, DWORD, LPVOID);
using GetFileVersionInfoSizeAFn = DWORD(WINAPI*)(LPCSTR, LPDWORD);
using GetFileVersionInfoSizeWFn = DWORD(WINAPI*)(LPCWSTR, LPDWORD);
using GetFileVersionInfoSizeExAFn = DWORD(WINAPI*)(DWORD, LPCSTR, LPDWORD);
using GetFileVersionInfoSizeExWFn = DWORD(WINAPI*)(DWORD, LPCWSTR, LPDWORD);
using VerFindFileAFn = DWORD(WINAPI*)(DWORD, LPCSTR, LPCSTR, LPCSTR, LPSTR, PUINT, LPSTR, PUINT);
using VerFindFileWFn = DWORD(WINAPI*)(DWORD, LPCWSTR, LPCWSTR, LPCWSTR, LPWSTR, PUINT, LPWSTR, PUINT);
using VerInstallFileAFn = DWORD(WINAPI*)(DWORD, LPCSTR, LPCSTR, LPCSTR, LPCSTR, LPCSTR, LPSTR, PUINT);
using VerInstallFileWFn = DWORD(WINAPI*)(DWORD, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, LPWSTR, PUINT);
using VerLanguageNameAFn = DWORD(WINAPI*)(DWORD, LPSTR, DWORD);
using VerLanguageNameWFn = DWORD(WINAPI*)(DWORD, LPWSTR, DWORD);
using VerQueryValueAFn = BOOL(WINAPI*)(LPCVOID, LPCSTR, LPVOID*, PUINT);
using VerQueryValueWFn = BOOL(WINAPI*)(LPCVOID, LPCWSTR, LPVOID*, PUINT);

struct VersionApi
{
    HMODULE module = nullptr;
    GetFileVersionInfoAFn GetFileVersionInfoA = nullptr;
    GetFileVersionInfoWFn GetFileVersionInfoW = nullptr;
    GetFileVersionInfoByHandleFn GetFileVersionInfoByHandle = nullptr;
    GetFileVersionInfoExAFn GetFileVersionInfoExA = nullptr;
    GetFileVersionInfoExWFn GetFileVersionInfoExW = nullptr;
    GetFileVersionInfoSizeAFn GetFileVersionInfoSizeA = nullptr;
    GetFileVersionInfoSizeWFn GetFileVersionInfoSizeW = nullptr;
    GetFileVersionInfoSizeExAFn GetFileVersionInfoSizeExA = nullptr;
    GetFileVersionInfoSizeExWFn GetFileVersionInfoSizeExW = nullptr;
    VerFindFileAFn VerFindFileA = nullptr;
    VerFindFileWFn VerFindFileW = nullptr;
    VerInstallFileAFn VerInstallFileA = nullptr;
    VerInstallFileWFn VerInstallFileW = nullptr;
    VerLanguageNameAFn VerLanguageNameA = nullptr;
    VerLanguageNameWFn VerLanguageNameW = nullptr;
    VerQueryValueAFn VerQueryValueA = nullptr;
    VerQueryValueWFn VerQueryValueW = nullptr;
};

VersionApi g_api;
INIT_ONCE g_once = INIT_ONCE_STATIC_INIT;

BOOL CALLBACK ResolveVersionApi(PINIT_ONCE, PVOID, PVOID*)
{
    wchar_t path[MAX_PATH]{};
    const UINT n = GetSystemDirectoryW(path, MAX_PATH);
    const wchar_t suffix[] = L"\\version.dll";
    if (n == 0 || n + sizeof(suffix) / sizeof(wchar_t) > MAX_PATH)
        return FALSE;
    lstrcpyW(path + n, suffix);
    g_api.module = LoadLibraryW(path);
    if (!g_api.module)
        return FALSE;
    auto bind = [](char const* name) { return GetProcAddress(g_api.module, name); };
    g_api.GetFileVersionInfoA = reinterpret_cast<GetFileVersionInfoAFn>(bind("GetFileVersionInfoA"));
    g_api.GetFileVersionInfoW = reinterpret_cast<GetFileVersionInfoWFn>(bind("GetFileVersionInfoW"));
    g_api.GetFileVersionInfoByHandle = reinterpret_cast<GetFileVersionInfoByHandleFn>(bind("GetFileVersionInfoByHandle"));
    g_api.GetFileVersionInfoExA = reinterpret_cast<GetFileVersionInfoExAFn>(bind("GetFileVersionInfoExA"));
    g_api.GetFileVersionInfoExW = reinterpret_cast<GetFileVersionInfoExWFn>(bind("GetFileVersionInfoExW"));
    g_api.GetFileVersionInfoSizeA = reinterpret_cast<GetFileVersionInfoSizeAFn>(bind("GetFileVersionInfoSizeA"));
    g_api.GetFileVersionInfoSizeW = reinterpret_cast<GetFileVersionInfoSizeWFn>(bind("GetFileVersionInfoSizeW"));
    g_api.GetFileVersionInfoSizeExA = reinterpret_cast<GetFileVersionInfoSizeExAFn>(bind("GetFileVersionInfoSizeExA"));
    g_api.GetFileVersionInfoSizeExW = reinterpret_cast<GetFileVersionInfoSizeExWFn>(bind("GetFileVersionInfoSizeExW"));
    g_api.VerFindFileA = reinterpret_cast<VerFindFileAFn>(bind("VerFindFileA"));
    g_api.VerFindFileW = reinterpret_cast<VerFindFileWFn>(bind("VerFindFileW"));
    g_api.VerInstallFileA = reinterpret_cast<VerInstallFileAFn>(bind("VerInstallFileA"));
    g_api.VerInstallFileW = reinterpret_cast<VerInstallFileWFn>(bind("VerInstallFileW"));
    g_api.VerLanguageNameA = reinterpret_cast<VerLanguageNameAFn>(bind("VerLanguageNameA"));
    g_api.VerLanguageNameW = reinterpret_cast<VerLanguageNameWFn>(bind("VerLanguageNameW"));
    g_api.VerQueryValueA = reinterpret_cast<VerQueryValueAFn>(bind("VerQueryValueA"));
    g_api.VerQueryValueW = reinterpret_cast<VerQueryValueWFn>(bind("VerQueryValueW"));
    return g_api.GetFileVersionInfoA && g_api.GetFileVersionInfoSizeA && g_api.VerQueryValueA ? TRUE : FALSE;
}

bool Ready()
{
    return InitOnceExecuteOnce(&g_once, ResolveVersionApi, nullptr, nullptr) == TRUE;
}
}

extern "C" BOOL WINAPI GetFileVersionInfoA(LPCSTR file, DWORD handle, DWORD length, LPVOID data)
{
    return Ready() && g_api.GetFileVersionInfoA ? g_api.GetFileVersionInfoA(file, handle, length, data) : FALSE;
}
extern "C" BOOL WINAPI GetFileVersionInfoW(LPCWSTR file, DWORD handle, DWORD length, LPVOID data)
{
    return Ready() && g_api.GetFileVersionInfoW ? g_api.GetFileVersionInfoW(file, handle, length, data) : FALSE;
}
extern "C" BOOL WINAPI GetFileVersionInfoByHandle(DWORD flags, HANDLE file, LPVOID* data, PDWORD length)
{
    return Ready() && g_api.GetFileVersionInfoByHandle ? g_api.GetFileVersionInfoByHandle(flags, file, data, length) : FALSE;
}
extern "C" BOOL WINAPI GetFileVersionInfoExA(DWORD flags, LPCSTR file, DWORD handle, DWORD length, LPVOID data)
{
    return Ready() && g_api.GetFileVersionInfoExA ? g_api.GetFileVersionInfoExA(flags, file, handle, length, data) : FALSE;
}
extern "C" BOOL WINAPI GetFileVersionInfoExW(DWORD flags, LPCWSTR file, DWORD handle, DWORD length, LPVOID data)
{
    return Ready() && g_api.GetFileVersionInfoExW ? g_api.GetFileVersionInfoExW(flags, file, handle, length, data) : FALSE;
}
extern "C" DWORD WINAPI GetFileVersionInfoSizeA(LPCSTR file, LPDWORD handle)
{
    return Ready() && g_api.GetFileVersionInfoSizeA ? g_api.GetFileVersionInfoSizeA(file, handle) : 0;
}
extern "C" DWORD WINAPI GetFileVersionInfoSizeW(LPCWSTR file, LPDWORD handle)
{
    return Ready() && g_api.GetFileVersionInfoSizeW ? g_api.GetFileVersionInfoSizeW(file, handle) : 0;
}
extern "C" DWORD WINAPI GetFileVersionInfoSizeExA(DWORD flags, LPCSTR file, LPDWORD handle)
{
    return Ready() && g_api.GetFileVersionInfoSizeExA ? g_api.GetFileVersionInfoSizeExA(flags, file, handle) : 0;
}
extern "C" DWORD WINAPI GetFileVersionInfoSizeExW(DWORD flags, LPCWSTR file, LPDWORD handle)
{
    return Ready() && g_api.GetFileVersionInfoSizeExW ? g_api.GetFileVersionInfoSizeExW(flags, file, handle) : 0;
}
extern "C" DWORD WINAPI VerFindFileA(DWORD flags, LPCSTR file, LPCSTR winDir, LPCSTR appDir, LPSTR cur, PUINT curLen, LPSTR dest, PUINT destLen)
{
    return Ready() && g_api.VerFindFileA ? g_api.VerFindFileA(flags, file, winDir, appDir, cur, curLen, dest, destLen) : 0;
}
extern "C" DWORD WINAPI VerFindFileW(DWORD flags, LPCWSTR file, LPCWSTR winDir, LPCWSTR appDir, LPWSTR cur, PUINT curLen, LPWSTR dest, PUINT destLen)
{
    return Ready() && g_api.VerFindFileW ? g_api.VerFindFileW(flags, file, winDir, appDir, cur, curLen, dest, destLen) : 0;
}
extern "C" DWORD WINAPI VerInstallFileA(DWORD flags, LPCSTR src, LPCSTR dest, LPCSTR srcDir, LPCSTR destDir, LPCSTR cur, LPSTR tmp, PUINT tmpLen)
{
    return Ready() && g_api.VerInstallFileA ? g_api.VerInstallFileA(flags, src, dest, srcDir, destDir, cur, tmp, tmpLen) : 0;
}
extern "C" DWORD WINAPI VerInstallFileW(DWORD flags, LPCWSTR src, LPCWSTR dest, LPCWSTR srcDir, LPCWSTR destDir, LPCWSTR cur, LPWSTR tmp, PUINT tmpLen)
{
    return Ready() && g_api.VerInstallFileW ? g_api.VerInstallFileW(flags, src, dest, srcDir, destDir, cur, tmp, tmpLen) : 0;
}
extern "C" DWORD WINAPI VerLanguageNameA(DWORD lang, LPSTR buffer, DWORD chars)
{
    return Ready() && g_api.VerLanguageNameA ? g_api.VerLanguageNameA(lang, buffer, chars) : 0;
}
extern "C" DWORD WINAPI VerLanguageNameW(DWORD lang, LPWSTR buffer, DWORD chars)
{
    return Ready() && g_api.VerLanguageNameW ? g_api.VerLanguageNameW(lang, buffer, chars) : 0;
}
extern "C" BOOL WINAPI VerQueryValueA(LPCVOID block, LPCSTR sub, LPVOID* buffer, PUINT length)
{
    return Ready() && g_api.VerQueryValueA ? g_api.VerQueryValueA(block, sub, buffer, length) : FALSE;
}
extern "C" BOOL WINAPI VerQueryValueW(LPCVOID block, LPCWSTR sub, LPVOID* buffer, PUINT length)
{
    return Ready() && g_api.VerQueryValueW ? g_api.VerQueryValueW(block, sub, buffer, length) : FALSE;
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(instance);
        mwr_loader_anchor();
    }
    return TRUE;
}
