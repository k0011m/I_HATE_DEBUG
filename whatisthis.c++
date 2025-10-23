#define MY_DLL_TESTH_EXPORTS
#include <stdio.h>
#include <windows.h>
#include <Dbghelp.h>
#pragma comment(lib, "Dbghelp")


typedef FARPROC (WINAPI* HookTargetFunc)();

bool iathook(LPCSTR modulename, LPCSTR dllname, LPCSTR funcname, HookTargetFunc hooktargetfunc, FARPROC* pOriginalOut){
    TCHAR szMypath[MAX_PATH];
    ULONG cbsize = 0;

    GetModuleFileName(NULL, szMypath, _countof(szMypath));
    HANDLE hModule = GetModuleHandle(modulename);
    if (modulename == NULL) GetModuleHandle((LPCSTR)szMypath);

    FARPROC originaldebug = GetProcAddress(GetModuleHandle(dllname), funcname);
    *pOriginalOut = originaldebug;
    if (originaldebug == NULL) return false;

    PIMAGE_IMPORT_DESCRIPTOR pimage_import_descriptor = (PIMAGE_IMPORT_DESCRIPTOR)ImageDirectoryEntryToData(hModule, TRUE, IMAGE_DIRECTORY_ENTRY_IMPORT, &cbsize);

    for(; pimage_import_descriptor->Name; pimage_import_descriptor++){

        LPCSTR pModuleName = (LPCSTR)((PBYTE)hModule + pimage_import_descriptor->Name);
        PIMAGE_THUNK_DATA pFirstThunk = (PIMAGE_THUNK_DATA)((PBYTE)hModule + pimage_import_descriptor->FirstThunk);
        PIMAGE_THUNK_DATA pOriginalFirstThunk = (PIMAGE_THUNK_DATA)((PBYTE)hModule + pimage_import_descriptor->OriginalFirstThunk);

        for (; pFirstThunk->u1.Function; pFirstThunk++, pOriginalFirstThunk++){
            FARPROC pfnImportedFunc = (FARPROC)(pFirstThunk->u1.Function);
            PIMAGE_IMPORT_BY_NAME pimage_import_by_name = (PIMAGE_IMPORT_BY_NAME)((PBYTE)hModule + pOriginalFirstThunk->u1.AddressOfData);

            if (pfnImportedFunc == (FARPROC)originaldebug){
                
                MEMORY_BASIC_INFORMATION mbi;
                DWORD dwJunk;
                VirtualQuery(pFirstThunk, &mbi, sizeof(MEMORY_BASIC_INFORMATION));

                if(!VirtualProtect(mbi.BaseAddress, mbi.RegionSize, PAGE_EXECUTE_READWRITE, &mbi.Protect)){
                    MessageBox(NULL, "This is an error. If you did not trigger this intentionally, please re-download or report it.", "Error", MB_ICONERROR);
                    return false;
                }
                pFirstThunk->u1.Function = (ULONGLONG)(DWORD_PTR)hooktargetfunc;
                if(VirtualProtect(mbi.BaseAddress, mbi.RegionSize, mbi.Protect, &dwJunk)) return true;
            }
        }
    }
    return false;
}
