#include <windows.h>
#include <stdio.h>
int main(){ HMODULE h=LoadLibraryA("xinput1_4.dll"); char p[260]; GetModuleFileNameA(h,p,260); printf("loaded %s\n",p);
 auto f=(DWORD(WINAPI*)(DWORD,void*))GetProcAddress(h,"XInputGetState"); char st[64];
 for(int k=0;k<40;k++){ for(DWORD i=0;i<4;i++){ DWORD r=f(i,st); if(k==0) printf("pad %lu -> %lu\n",i,r);} Sleep(100);} printf("done\n"); fflush(stdout); return 0; }
