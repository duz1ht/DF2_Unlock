@echo off
cd /d "%~dp0"
cl /nologo /LD /O2 /MT /EHsc /W4 dplayx_proxy.cpp fps_unlock.cpp /link /DEF:dplayx.def /MACHINE:X86 /OUT:..\dplayx.dll
exit /b %errorlevel%
