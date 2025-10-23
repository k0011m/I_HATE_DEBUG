#include <stdio.h>
#include <windows.h>
#include <winternl.h>
#include <string.h>
#include "whatisthis.h"

int filetxt[256] = {};
char memory[256] = {122, -54, -71, -79, -125, -87, -54, 18, -16, -7, -26, -127, 17, -79, 41, -127, 81, -15, 41, -23, 81, -80, 81, 17, 41, -23, -16, 121, -32, 35, 83, -37, -71, 40, -112, 83, 107, 96, -104, 83, -37, -127};
bool f = false;

typedef int (WINAPI* OriginalCreateFileW)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);

FARPROC originaldebug;

int decodeflag(FILE *file){
    char fakeflag[256] = {};
    if (fgets(fakeflag, sizeof(fakeflag), file) != NULL)
    for (int i = 0; i<7; i++){
        filetxt[i] = fakeflag[i];
    }
    for (int i = 7; i < 49; i++){
        unsigned char v = (unsigned char)memory[i-6];
        v = (v >> 3) | (v << 5);
        v = (v ^ 0x5A);
        filetxt[i] = v;
    }
    filetxt[48] = '}';
    filetxt[49] = '\0';
    return 0;
}

int WINAPI newopen(LPCWSTR filename, DWORD dwAccess, DWORD dwShareMode, LPSECURITY_ATTRIBUTES lpsecurity, DWORD dwCreatePosition, DWORD dwFlag, HANDLE hTemplateFile){

    if (IsDebuggerPresent()) {
        Sleep(1000);
        return 0;
    }
    int a = 1;
    if (a ==1){
        OriginalCreateFileW original = (OriginalCreateFileW)originaldebug;
        return original(filename, dwAccess, dwShareMode, lpsecurity, dwCreatePosition, dwFlag, hTemplateFile);
    }
    for (int i = 0; i <50; i++){
        memory[i] = filetxt[i];
    }
    for (int i = 35; i < 48; i++) {
        if (i % 3 == 0) memory[i] = filetxt[i];
        else memory[i] = (filetxt[i] ^ 13) + 4;
    }
    for (int i = 7; i < 14; i++) {
        memory[i] = filetxt[i] ^ 92;
    }
    for (int i = 14; i < 35; i++) {
        if (i % 2 == 0) memory[i] = (filetxt[i]-17);
        else memory[i] = filetxt[i] - 3;
    }
    for (int i = 49; i > 6; i--){
        memory[i+1] = memory[i];
    }
    memory[7] = 'I';
    OriginalCreateFileW original = (OriginalCreateFileW)originaldebug;
    if (memory == NULL) return original(filename, dwAccess, dwShareMode, lpsecurity, dwCreatePosition, dwFlag, hTemplateFile);
    return original(filename, dwAccess, dwShareMode, lpsecurity, dwCreatePosition, dwFlag, hTemplateFile);
}


uintptr_t fa1 = (uintptr_t)newopen ^ 0xDEADBEEF;
HookTargetFunc fb1 = (HookTargetFunc)(fa1 ^ 0xDEADBEEF);



int hook(){
    bool hookcheck = false;
    int dir1[25] = {195, 213, 196, 194, 212, 215, 197, 211, 152, 210, 218, 218};
    int dir2[25] = {253, 243, 228, 248, 243, 250, 244, 247, 229, 243, 152, 210, 218, 218};
    int dir3[25] = {245, 196, 211, 215, 194, 211, 240, 223, 218, 211, 225};
    char pdir1[25];
    char pdir2[25];
    char pdir3[25];
    int ai = 1;
    int b1 = 1;
    int c1 = 1;
    int count = 0;
    while (!hookcheck){
        for (int i = 0; i < 12; i++){
            pdir1[i] = dir1[i]^count;
        }
        for (int i = 0; i < 14; i++){
            pdir2[i] = dir2[i]^count;
        }
        for (int i = 0; i < 11; i++){
            pdir3[i] = dir3[i]^count;
        }
        pdir1[12] = '\0';
        pdir2[14] = '\0';
        pdir3[11] = '\0';
        if (iathook((LPCSTR)pdir1, (LPCSTR)pdir2, (LPCSTR)pdir3, (HookTargetFunc)fb1, &originaldebug)){
            return count;
        }
        count++;
    }
    return 1;
}


int main(){
    if (IsDebuggerPresent() != 0){
        MessageBox(NULL, "DON'T USE DEBUG :)", "Error", MB_ICONERROR);
        return 0;
    }
    hook();
    FILE *readfile = fopen("fakeflag.txt", "r");
    decodeflag(readfile);
    fclose(readfile);
    FILE *writefile = fopen("flag.txt", "a");
    fprintf(writefile, memory);
    fclose(writefile);

    return 0;
}
