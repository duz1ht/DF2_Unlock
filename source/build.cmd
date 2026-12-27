@echo off
setlocal
cd /d "%~dp0"
cl /nologo /LD /O2 /MT /EHsc /W4 dplayx_proxy.cpp fps_unlock.cpp camera_rotation.cpp user32.lib /link /DEF:dplayx.def /MACHINE:X86 /OUT:..\dplayx.dll
exit /b %errorlevel%
