#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

//定义结构体 CursorMapping，用于对应鼠标文件和状态关系 
typedef struct {
    const wchar_t* role;
    DWORD cursorId;
} CursorMapping;

int main(void) {
	
    HKEY hKey;
    LONG status = RegOpenKeyExW(HKEY_CURRENT_USER, L"Control Panel\\Cursors", 0, KEY_READ, &hKey);
    //查找注册表项目 
    if (status != ERROR_SUCCESS) {
        fwprintf(stderr, L"Failed to open registry key. Error: %ld\n", status);
        return 1;
    }
	//定义鼠标状态和状态码 
    CursorMapping mappings[] = {
        { L"Arrow", 32512 },
        { L"IBeam", 32513 },
        { L"Wait", 32514 },
        { L"Crosshair", 32515 },
        { L"UpArrow", 32516 },
        { L"SizeNWSE", 32642 },
        { L"SizeNESW", 32643 },
        { L"SizeWE", 32644 },
        { L"SizeNS", 32645 },
        { L"SizeAll", 32646 },
        { L"No", 32648 },
        { L"Hand", 32649 },
        { L"AppStarting", 32650 }
    };

    for (int i = 0; i < 13; i++) {
    	bool REG_VAILD = TRUE;  //设置检测注册表和文件是否存在的注册表项目，如果无效则不执行光标设置 
        WCHAR configuredPath[MAX_PATH];
        DWORD dataSize = sizeof(configuredPath);
        LONG regStatus = RegQueryValueExW(hKey, mappings[i].role, NULL, NULL, (LPBYTE)configuredPath, &dataSize);

        if (regStatus != ERROR_SUCCESS || configuredPath[0] == L'\0') {
            fwprintf(stderr, L"The %s cursor path is empty or missing.\n", mappings[i].role);
            REG_VAILD = FALSE;
        }

        WCHAR expandedPath[MAX_PATH];
        if (!ExpandEnvironmentStringsW(configuredPath, expandedPath, MAX_PATH)) {
            fwprintf(stderr, L"Failed to expand environment variables for %s.\n", mappings[i].role);
            REG_VAILD = FALSE;
        }

        DWORD attribs = GetFileAttributesW(expandedPath);
        if (attribs == INVALID_FILE_ATTRIBUTES || (attribs & FILE_ATTRIBUTE_DIRECTORY)) {
            fwprintf(stderr, L"The %s cursor file does not exist: %s\n", mappings[i].role, expandedPath);
            REG_VAILD = FALSE;
        }
		
		//注册表有效才开始执行 
        if (REG_VAILD) {
	        	HCURSOR cursorHandle = LoadCursorFromFileW(expandedPath); //设置光标句柄 
	        if (cursorHandle == NULL) {
	            DWORD errorCode = GetLastError();
	            fwprintf(stderr, L"LoadCursorFromFile failed for %s. Win32 error: %lu\n", expandedPath, errorCode);
	            RegCloseKey(hKey);
	            return 1;
	        	}
			
	        HCURSOR cursorCopy = CopyCursor(cursorHandle); //应用光标句柄 
	        if (cursorCopy == NULL) {
	            DWORD errorCode = GetLastError();
	            DestroyCursor(cursorHandle);
	            fwprintf(stderr, L"CopyCursor failed for %s. Win32 error: %lu\n", mappings[i].role, errorCode);
	            RegCloseKey(hKey);
	            return 1;
	        }
	
	        if (!SetSystemCursor(cursorCopy, mappings[i].cursorId)) {
	            DWORD errorCode = GetLastError();
	            DestroyCursor(cursorHandle);
	            fwprintf(stderr, L"SetSystemCursor failed for %s. Win32 error: %lu\n", mappings[i].role, errorCode);
	            RegCloseKey(hKey);
	            return 1;
	        }
	
	        // 清理原始光标句柄 
	        DestroyCursor(cursorHandle);
	
	        wprintf(L"Applied %s: %s\n", mappings[i].role, expandedPath);
    	}
    }

    RegCloseKey(hKey);
    wprintf(L"The current cursors config are active.\n");
    return 0;
}
