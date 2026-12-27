#include <windows.h>
#include <cstdio>
int main(int argc,char** argv){
 if(argc!=2)return 5;
 HMODULE m=LoadLibraryA(argv[1]); if(!m){printf("LoadLibrary error %lu\n",GetLastError());return 1;}
 auto a=GetProcAddress(m,MAKEINTRESOURCEA(1)); auto b=GetProcAddress(m,MAKEINTRESOURCEA(4)); auto f=reinterpret_cast<HRESULT(WINAPI*)()>(GetProcAddress(m,"DllCanUnloadNow"));
 if(!a||!b||!f)return 2;
 auto hr=f(); printf("Exports 1 and 4 present; DllCanUnloadNow returned 0x%08lX\n",hr);
 return (hr==S_OK||hr==S_FALSE)?0:3;
}
