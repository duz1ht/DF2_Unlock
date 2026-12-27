#include <windows.h>
#include <cstdint>
#include <cstring>
#include "camera_rotation.h"
#include "camera_math.h"

extern "C" {
struct CameraStats {
    DWORD version, frames, eligibleFrames, rawMessages, adjustedFrames;
    LONG dx, dy;
    DWORD nativeYaw, visualYaw;
    LONG nativePitch, visualPitch;
    DWORD rawVerified, status;
};
// Debug-only readout; no external caller or additional input registration.
CameraStats DF2UnlockCameraStats={1};
}
namespace {
constexpr uintptr_t kFrameCall=0x00465E85;
constexpr uintptr_t kNativeRender=0x00465F90;
constexpr uintptr_t kLocalPlayer=0x0079A2C0;
constexpr uintptr_t kGameLoop=0x004CD180;
constexpr BYTE kCallBytes[]={0xE8,0x06,0x01,0x00,0x00};
constexpr BYTE kFrameContext[]={0xEB,0x05,0xE8,0x06,0x01,0x00,0x00,0x8B,0x0D,0xA4,0x10,0xC3,0x00};
uintptr_t rawModule=0;
bool rawChecked=false;

template<class T> T Read(uintptr_t at){return *reinterpret_cast<const volatile T*>(at);}
template<class T> void Write(uintptr_t at,T value){*reinterpret_cast<volatile T*>(at)=value;}
bool Readable(uintptr_t p,size_t bytes) {
    MEMORY_BASIC_INFORMATION m{};
    return p && VirtualQuery(reinterpret_cast<void*>(p),&m,sizeof(m))==sizeof(m)
        && m.State==MEM_COMMIT && !(m.Protect&(PAGE_NOACCESS|PAGE_GUARD))
        && p>=reinterpret_cast<uintptr_t>(m.BaseAddress)
        && bytes<=m.RegionSize-(p-reinterpret_cast<uintptr_t>(m.BaseAddress));
}
bool VerifyRawModule() {
    if(rawChecked) return rawModule!=0;
    auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(L"netsock.dll"));
    if(!base) return false;
    rawChecked=true;
    auto* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<=0||dos->e_lfanew>4096) return false;
    auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS32*>(base+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE||nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_I386||
       nt->FileHeader.TimeDateStamp!=0x6B24108E||nt->OptionalHeader.SizeOfImage!=0x2D29000) return false;
    // Producer adds relative RAWMOUSE deltas and sets the valid byte.
    const BYTE producer[]={0x03,0x45,0xF0,0x03,0x4D,0xF4,0xA3};
    if(memcmp(reinterpret_cast<const void*>(base+0x6F4B),producer,sizeof(producer))||
       Read<uint32_t>(base+0x6F52)!=base+0xBBB54||
       Read<uint16_t>(base+0x6F56)!=0x0D89||
       Read<uint32_t>(base+0x6F58)!=base+0xBBB58||
       Read<uint16_t>(base+0x6F5C)!=0x05C6||
       Read<uint32_t>(base+0x6F5E)!=base+0xBBB3E) return false;
    // Consumer copies to native variables, then clears both accumulators.
    const BYTE consumer[]={0xA1};
    if(memcmp(reinterpret_cast<const void*>(base+0x7626),consumer,sizeof(consumer))||
       Read<uint32_t>(base+0x7627)!=base+0xBBB54||
       Read<uint16_t>(base+0x762B)!=0x0D8B||
       Read<uint32_t>(base+0x762D)!=base+0xBBB58||
       Read<uint16_t>(base+0x7636)!=0x05C7||
       Read<uint32_t>(base+0x7638)!=base+0xBBB54||
       Read<uint16_t>(base+0x7640)!=0x05C7||
       Read<uint32_t>(base+0x7642)!=base+0xBBB58) return false;
    rawModule=base;
    DF2UnlockCameraStats.rawVerified=1;
    return true;
}
bool ReadyRaw(HWND hwnd) {
    if(!VerifyRawModule()) {DF2UnlockCameraStats.status=2;return false;}
    // Require the exact installed native consumer and successful registration;
    // do not read an unsupported or uninitialized Netsock accumulator.
    if(!Read<DWORD>(rawModule+0x8F300)||!Read<BYTE>(rawModule+0xBBB3D)||
       !Read<DWORD>(rawModule+0xBBB50)||
       Read<BYTE>(0x00479C6D)!=0xE9||
       uint32_t(0x00479C72+Read<uint32_t>(0x00479C6E))!=uint32_t(rawModule+0x6DA0)){
        DF2UnlockCameraStats.status=3;return false;
    }
    // Native window-procedure subclass is the only producer we use.
    if(static_cast<uintptr_t>(GetWindowLongPtrA(hwnd,GWLP_WNDPROC))!=rawModule+0x6EB0){
        DF2UnlockCameraStats.status=4;return false;
    }
    return true;
}
uintptr_t EligiblePlayer() {
    if(Read<DWORD>(0x006772F0)!=kGameLoop||Read<DWORD>(0x006772F4)||
       Read<DWORD>(0x00A6DE88)==0||!Read<DWORD>(0x00E10384)||
       Read<DWORD>(0x0067D39C)||Read<DWORD>(0x0067D38C)||
       Read<DWORD>(0x00C249E4)||Read<DWORD>(0x00C249E8)||Read<DWORD>(0x00AB0588)||
       Read<DWORD>(0x00AAA42C)||Read<DWORD>(0x00AAA428)||
       (Read<DWORD>(0x0067D3E8)&2)||
       (Read<DWORD>(0x0067D3E0)&&Read<DWORD>(0x0067CD2C))||
       Read<DWORD>(0x00BF2B40)||Read<DWORD>(0x0079A6B4)||Read<DWORD>(0x0079A6A8)) return 0;
    auto player=Read<uintptr_t>(kLocalPlayer);
    if(!Readable(player,0x94)||Read<uintptr_t>(0x00BF2B44)!=player||
       (Read<DWORD>(player+0x64)&4)||Read<DWORD>(player+0x8C)) return 0;
    // Original renderer has a special camera path for observers.
    using Query=int(__cdecl*)();
    if(reinterpret_cast<Query>(0x00408370)()) return 0;
    return player;
}
bool PendingAngles(uintptr_t player,int32_t dx,int32_t dy,uint32_t& yaw,int32_t& pitch) {
    // Avoid ambiguous overflow/custom devices; native simulation still handles them.
    if(dx < -4096 || dx > 4096 || dy < -4096 || dy > 4096) return false;
    const int32_t vertical=Read<int32_t>(0x0067CCF4)?dy:-dy;
    int32_t scale=camera_math::NormalScale(Read<int32_t>(0x0067CCF8));
    using Query=int(__cdecl*)();
    if(reinterpret_cast<Query>(0x00455790)() &&
       !camera_math::ScopeScale(dx,vertical,Read<int32_t>(0x0067F428),
           Read<int32_t>(0x0067F42C),Read<int32_t>(0x0067CCFC),scale)) return false;
    yaw=Read<uint32_t>(player+0x30)-uint32_t(camera_math::Delta(dx,scale));
    pitch=camera_math::ClampPitch(Read<int32_t>(player+0x34),camera_math::Delta(vertical,scale));
    return true;
}
void RenderNative(){reinterpret_cast<void(__cdecl*)()>(kNativeRender)();}

void __cdecl Frame() {
    ++DF2UnlockCameraStats.frames;
    DF2UnlockCameraStats.status=1;
    auto player=EligiblePlayer();
    auto hwnd=Read<HWND>(0x00E1037C);
    if(!player||!hwnd||GetForegroundWindow()!=hwnd||
       GetWindowThreadProcessId(hwnd,nullptr)!=GetCurrentThreadId()||!ReadyRaw(hwnd)){
        RenderNative();return;
    }
    // Dispatch only queued WM_INPUT messages, through the original Netsock
    // subclass. No second RegisterRawInputDevices/GetRawInputData call.
    MSG msg{};
    for(unsigned i=0;i<512 && PeekMessageA(&msg,hwnd,WM_INPUT,WM_INPUT,PM_REMOVE);++i) {
        if(msg.message!=WM_INPUT) {if(msg.message==WM_QUIT) PostQuitMessage(static_cast<int>(msg.wParam)); break;}
        DispatchMessageA(&msg);
        ++DF2UnlockCameraStats.rawMessages;
    }
    // PeekMessage may dispatch sent messages. Recheck identity and focus.
    if(player!=EligiblePlayer()||GetForegroundWindow()!=hwnd||!ReadyRaw(hwnd)){
        RenderNative();return;
    }
    ++DF2UnlockCameraStats.eligibleFrames;
    DF2UnlockCameraStats.status=5;
    if(!Read<BYTE>(rawModule+0xBBB3E)){RenderNative();return;}
    const auto dx=Read<int32_t>(rawModule+0xBBB54),dy=Read<int32_t>(rawModule+0xBBB58);
    if(!dx&&!dy){RenderNative();return;}
    uint32_t yaw=0;int32_t pitch=0;
    if(!PendingAngles(player,dx,dy,yaw,pitch)){RenderNative();return;}
    const auto nativeYaw=Read<uint32_t>(player+0x30);
    const auto nativePitch=Read<int32_t>(player+0x34);
    DF2UnlockCameraStats.dx=dx;DF2UnlockCameraStats.dy=dy;
    DF2UnlockCameraStats.nativeYaw=nativeYaw;DF2UnlockCameraStats.visualYaw=yaw;
    DF2UnlockCameraStats.nativePitch=nativePitch;DF2UnlockCameraStats.visualPitch=pitch;
    ++DF2UnlockCameraStats.adjustedFrames;
    // The renderer and scope both read actor angles. Provide a temporary
    // presentation pose only for this native render call. Never consume
    // the buffer: the native tick commits the same pending movement once.
    Write<uint32_t>(player+0x30,yaw);Write<int32_t>(player+0x34,pitch);
    __try {RenderNative();}
    __finally {
        if(Read<uintptr_t>(kLocalPlayer)==player && Readable(player,0x38)){
            Write<uint32_t>(player+0x30,nativeYaw);Write<int32_t>(player+0x34,nativePitch);
        }
    }
}
}
bool camera_rotation::Install() {
    // Check original call and adjacent instructions. Render function may have
    // other EVO patches, so the call target is validated before replacing it.
    if(memcmp(reinterpret_cast<const void*>(kFrameCall),kCallBytes,sizeof(kCallBytes))||
       memcmp(reinterpret_cast<const void*>(kFrameCall-2),kFrameContext,sizeof(kFrameContext))) return false;
    BYTE patch[5]={0xE8};const uint32_t displacement=uint32_t(reinterpret_cast<uintptr_t>(&Frame)-(kFrameCall+5));
    memcpy(patch+1,&displacement,4);
    DWORD old=0;auto* p=reinterpret_cast<BYTE*>(kFrameCall);
    if(!VirtualProtect(p,sizeof(patch),PAGE_EXECUTE_READWRITE,&old)) return false;
    memcpy(p,patch,sizeof(patch));FlushInstructionCache(GetCurrentProcess(),p,sizeof(patch));
    DWORD ignored=0;VirtualProtect(p,sizeof(patch),old,&ignored);
    return true;
}
