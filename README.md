# DF2 Unlock - Stage 2 (experimental)
Baseline: Stage 1 V2, with the x86 dplayx.dll already validated in DF2 EVO.
Target Df2.exe SHA256 A18760D23C229187FB45334E19333BDF738E5030761086BC0EAEC1E3F5669A8C.
Raw Input: Netsock.dll SHA256 059DC3798B1DFCE2429579E00DE218D7E1D51375148990B3EC3EBDEED0CA67B4.

## Installation
Close the game. Back up the Stage 1 dplayx.dll and INI file.
Copy this version's dplayx.dll and df2_fps_unlock.ini to E:\Novalogic\Delta Force 2 EVO.
Do not modify Netsock.dll. Restart the game and enter a single-player mission.
IndependentCameraRotation=0 disables only the camera modification (restart required).
UnlockFPS=0 disables only the scheduling modification (restart required).

## How It Works
The simulation remains at its native frequency of 62.5 Hz. The Stage 1
FPS patch is preserved. The normal rendering wrapper (call at 0x465E85)
processes only pending WM_INPUT messages through Netsock's own WndProc,
reads the actual input delta queue (without clearing or consuming the
input again), and uses temporary angles during rendering. It restores
the actor's angles afterward. The original tick applies the same deltas
exactly once.
It supports native normal sensitivity scaling and the zoom formula,
native pitch limits, and inversion. It does not interpolate, increase
the tick rate, or register an additional Raw Input handler. It does not
modify the EXE file on disk.
As a precaution, native behavior is retained in menus, chat, replays,
unfocused windows, spectator mode, vehicles or mounted states, special
views, or when Netsock is unverified. This initial version focuses on
the local on-foot camera.

## Diagnostics
Log: df2_fps_unlock.log (results of both hooks).
The DF2UnlockCameraStats data export allows the x86 structure to be
read from memory. Fields (DWORD/LONG, in order):
version, frames, eligibleFrames, rawMessages, adjustedFrames, dx, dy,
nativeYaw, visualYaw, nativePitch, visualPitch, rawVerified, status.
Status: 0 not initialized; 1 ineligible state or focus; 2 Netsock
unverified; 3 Raw Input not initialized or incompatible consumer patch;
4 incompatible WndProc; 5 eligible.
Frames are counted during normal rendering. adjustedFrames is counted
only when the actual pending deltas are nonzero. The patch does not
log input to a file or transmit it over the network.

## Verification
MSVC x86: successfully compiled. Proxy: exports 1 and 4 and a call to DllCanUnloadNow.
10,000 tests covering normal sensitivity scaling, zoom, and pitch limits.
Scheduler, render call, and Raw Input producer/consumer signatures
were checked against the installed binaries.
Stage 2 has not been tested in gameplay. Actual Raw Input compatibility,
stability, sensitivity, and zoom still require testing.
