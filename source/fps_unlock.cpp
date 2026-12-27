#include "fps_unlock.h"
#include "camera_rotation.h"
#include <windows.h>
#include <cstring>
#include <cstdint>

namespace {
constexpr uintptr_t kBase = 0x00400000;
constexpr uintptr_t kPatch = 0x00468B06;
constexpr uintptr_t kGameLoop = 0x004CD180;
constexpr BYTE kExpected[] = {0x6A,0x00,0xFF,0x15,0xA4,0xC0,0x4A,0x00,0xEB,0x58};
constexpr BYTE kBefore[] = {0x83,0xFF,0x10,0x73,0x0A};
constexpr BYTE kAfter[] = {0x83,0xFF,0x0F,0x76,0x17,0x8B,0x0D,0xF0,0x72,0x67,0x00,0xFF,0x51,0x24,0x8B,0xD8,0x85,0xDB,0x75,0x08,0x83,0xEF,0x10,0x83,0xFF,0x0F,0x77,0xE9};
constexpr BYTE kRender[] = {0x8B,0x15,0xF0,0x72,0x67,0x00,0x8B,0x42,0x28,0x85,0xC0,0x74,0x06,0x85,0xDB,0x75,0x02,0xFF,0xD0};
volatile LONG g_once = 0;
DWORD g_render = 0x00468B10;
DWORD g_resume = 0x00468B68;

// Enter only through the sub-16ms path. For gameplay, reuse the native
// simulation guard (which skips updates) and native frame callback.
// All other states retain the original Sleep(0) and loop continuation.
// The frame-completed flag avoids rendering ahead of the first native frame.
__declspec(naked) void ExtraFrameGate() {
    __asm {
        pushfd
        cmp dword ptr ds:[006772F0h], 004CD180h
        jne stock
        cmp dword ptr ds:[006772F4h], 0
        jne stock
        cmp dword ptr ds:[0067D410h], 1
        jne stock
        popfd
        jmp dword ptr [g_render]
    stock:
        popfd
        push 0
        call dword ptr ds:[004AC0A4h]
        jmp dword ptr [g_resume]
    }
}

void Log(const wchar_t* dir, const char* msg) {
    wchar_t path[MAX_PATH]{};
    if (lstrlenW(dir) + 24 >= MAX_PATH) return;
    lstrcpyW(path, dir);
    lstrcatW(path, L"df2_fps_unlock.log");
    HANDLE file = CreateFileW(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                              nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    DWORD written;
    WriteFile(file, msg, static_cast<DWORD>(strlen(msg)), &written, nullptr);
    WriteFile(file, "\r\n", 2, &written, nullptr);
    CloseHandle(file);
}

bool ReadOption(const wchar_t* path, const char* key, bool defaultValue) {
    // Only kernel32 file I/O at process attach. A missing INI defaults to enabled.
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE) return defaultValue;
    char buf[4096]{}; DWORD n=0;
    BOOL ok=ReadFile(file,buf,sizeof(buf)-1,&n,nullptr);
    CloseHandle(file);
    if(!ok) return false;
    const char* pos=buf;
    while(*pos) {
        while(*pos==' '||*pos=='\t'||*pos=='\r'||*pos=='\n') ++pos;
        const size_t keyLen=strlen(key);
        if(_strnicmp(pos,key,keyLen)==0) {
            const char* v=pos+keyLen;
            while(*v==' '||*v=='\t') ++v;
            if(*v=='=') {
                ++v; while(*v==' '||*v=='\t') ++v;
                return *v!='0';
            }
        }
        while(*pos&&*pos!='\n') ++pos;
    }
    return defaultValue;
}
bool MatchesImage(HMODULE module) {
    if (reinterpret_cast<uintptr_t>(module) != kBase) return false;
    auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(module);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 || dos->e_lfanew > 4096) return false;
    auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(kBase + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_I386 ||
        nt->FileHeader.TimeDateStamp != 0x38C42B6E || nt->OptionalHeader.SizeOfImage != 0xA13000 ||
        nt->OptionalHeader.AddressOfEntryPoint != 0x861BB) return false;
    if (memcmp(reinterpret_cast<const void*>(kPatch - sizeof(kBefore)), kBefore, sizeof(kBefore)) ||
        memcmp(reinterpret_cast<const void*>(kPatch), kExpected, sizeof(kExpected)) ||
        memcmp(reinterpret_cast<const void*>(kPatch + sizeof(kExpected)), kAfter, sizeof(kAfter)) ||
        memcmp(reinterpret_cast<const void*>(0x00468B2C), kRender, sizeof(kRender))) return false;
    auto* state = reinterpret_cast<const DWORD*>(kGameLoop + 0x20);
    return state[0] == 0x00465320 && state[1] == 0x00464CE0 &&
           state[2] == 0x00465E40 && state[3] == 0x00464190;
}

bool Install() {
    BYTE replacement[sizeof(kExpected)] = {0xE9};
    auto rel = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&ExtraFrameGate) - (kPatch + 5));
    memcpy(replacement + 1, &rel, 4);
    memset(replacement + 5, 0x90, sizeof(replacement) - 5);
    auto* p = reinterpret_cast<BYTE*>(kPatch);
    DWORD old = 0;
    if (!VirtualProtect(p, sizeof(replacement), PAGE_EXECUTE_READWRITE, &old)) return false;
    memcpy(p, replacement, sizeof(replacement));
    FlushInstructionCache(GetCurrentProcess(), p, sizeof(replacement));
    DWORD ignored = 0;
    VirtualProtect(p, sizeof(replacement), old, &ignored);
    return true;
}
}

void fps_unlock::InitializeAtLoad() {
    const auto module = GetModuleHandleW(nullptr);
    // A call from a dependency or test executable must never trigger the patch.
    if (reinterpret_cast<uintptr_t>(module) != kBase) return;
    wchar_t path[MAX_PATH]{};
    const DWORD length = GetModuleFileNameW(module, path, MAX_PATH);
    if (!length || length >= MAX_PATH) return;
    wchar_t* slash = wcsrchr(path, L'\\');
    if (!slash || lstrcmpiW(slash + 1, L"Df2.exe") != 0) return;
    if (InterlockedCompareExchange(&g_once, 1, 0) != 0) return;
    slash[1] = 0;
    wchar_t ini[MAX_PATH]{};
    if (lstrlenW(path) + 24 >= MAX_PATH) return;
    lstrcpyW(ini, path);
    lstrcatW(ini, L"df2_fps_unlock.ini");
    Log(path, "DPLAYX proxy loaded.");
    const bool unlock = ReadOption(ini, "UnlockFPS", true);
    const bool camera = ReadOption(ini, "IndependentCameraRotation", false);
    if (!MatchesImage(module)) {
        Log(path, "DF2 Unlock NOT installed: unsupported image or modified scheduler/state signatures.");
        return;
    }
    if (unlock) {
        Log(path, Install() ? "UnlockFPS installed: gameplay render gate; stock 16ms simulation unchanged."
                            : "UnlockFPS NOT installed: memory protection failed.");
    } else Log(path, "UnlockFPS disabled; native game loop retained.");
    if (camera) {
        Log(path, camera_rotation::Install() ? "IndependentCameraRotation hook installed; raw input verified at runtime."
                                             : "IndependentCameraRotation NOT installed: frame call signature mismatch.");
    } else Log(path, "IndependentCameraRotation disabled.");
}
