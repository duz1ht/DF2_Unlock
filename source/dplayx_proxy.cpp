#include <windows.h>
#include "fps_unlock.h"

static_assert(sizeof(void*) == 4, "x86 required");
namespace {
PVOID volatile module = nullptr;
PVOID volatile targets[11]{};
HMODULE SystemDplayx() {
    auto existing=static_cast<HMODULE>(InterlockedCompareExchangePointer(&module,nullptr,nullptr));
    if(existing) return existing;
    wchar_t path[MAX_PATH]{};
    UINT n=GetSystemDirectoryW(path,MAX_PATH);
    if(!n||n+12>=MAX_PATH) return nullptr;
    lstrcatW(path,L"\\dplayx.dll");
    HMODULE loaded=LoadLibraryW(path);
    if(!loaded) return nullptr;
    auto winner=static_cast<HMODULE>(InterlockedCompareExchangePointer(&module,loaded,nullptr));
    if(winner){ FreeLibrary(loaded); return winner; }
    return loaded;
}
}
extern "C" FARPROC __cdecl ResolveDplayx(unsigned ordinal) {
    DWORD err=GetLastError();
    if(ordinal>=1 && ordinal<=10) {
        FARPROC target=reinterpret_cast<FARPROC>(InterlockedCompareExchangePointer(&targets[ordinal],nullptr,nullptr));
        if(!target) {
            HMODULE sys=SystemDplayx();
            if(sys) target=GetProcAddress(sys,MAKEINTRESOURCEA(ordinal));
            if(target) InterlockedExchangePointer(&targets[ordinal],reinterpret_cast<PVOID>(target));
        }
        if(target) { SetLastError(err); return target; }
    }
    RaiseException(0xC0000139,EXCEPTION_NONCONTINUABLE,0,nullptr);
    TerminateProcess(GetCurrentProcess(),0xC0000139);
    return nullptr;
}
extern "C" __declspec(naked) void DplayxDispatch() {
    __asm { pushfd }
    __asm { pushad }
    __asm { mov eax,[esp+36] }
    __asm { push eax }
    __asm { call ResolveDplayx }
    __asm { add esp,4 }
    __asm { mov [esp+36],eax }
    __asm { popad }
    __asm { popfd }
    __asm { lea esp,[esp+4] }
    __asm { jmp dword ptr [esp-4] }
}
#define DP_EXPORT(n) extern "C" __declspec(naked) void Proxy##n(){__asm{push n} __asm{jmp DplayxDispatch}}
DP_EXPORT(1) DP_EXPORT(2) DP_EXPORT(3) DP_EXPORT(4) DP_EXPORT(5)
DP_EXPORT(6) DP_EXPORT(7) DP_EXPORT(8) DP_EXPORT(9) DP_EXPORT(10)

BOOL APIENTRY DllMain(HMODULE self, DWORD reason, LPVOID) {
    if(reason==DLL_PROCESS_ATTACH){
        DisableThreadLibraryCalls(self);
        fps_unlock::InitializeAtLoad();
    }
    return TRUE;
}
