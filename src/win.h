// Minimale Win32-Deklarationen (kein SDK verfuegbar)
#pragma once
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64;
typedef signed char i8; typedef short i16; typedef int i32; typedef long long i64;
typedef unsigned long DWORD; typedef int BOOL; typedef unsigned char BYTE; typedef unsigned short WORD;
typedef void* HANDLE; typedef void* HMODULE; typedef void* HWND; typedef void* HINSTANCE; typedef void* HICON; typedef void* HCURSOR; typedef void* HBRUSH; typedef void* HMENU;
typedef unsigned short wchar; typedef long LONG; typedef unsigned long ULONG; typedef long HRESULT;
typedef u64 size_t; typedef i64 intptr_t; typedef u64 uintptr_t; typedef u64 WPARAM; typedef i64 LPARAM; typedef i64 LRESULT;
typedef unsigned int UINT;
#define NULL ((void*)0)
#define TRUE 1
#define FALSE 0
#define WINAPI __stdcall
#define DECLIMP __declspec(dllimport)
#define INVALID_HANDLE_VALUE ((HANDLE)(i64)-1)

typedef struct { DWORD nLength; void* lpSecurityDescriptor; BOOL bInheritHandle; } SECURITY_ATTRIBUTES;
typedef struct { DWORD cb; wchar* lpReserved; wchar* lpDesktop; wchar* lpTitle; DWORD dwX, dwY, dwXSize, dwYSize, dwXCountChars, dwYCountChars, dwFillAttribute, dwFlags; WORD wShowWindow, cbReserved2; BYTE* lpReserved2; HANDLE hStdInput, hStdOutput, hStdError; } STARTUPINFOW;
typedef struct { HANDLE hProcess, hThread; DWORD dwProcessId, dwThreadId; } PROCESS_INFORMATION;
typedef struct { WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds; } SYSTEMTIME;
typedef struct { void* DebugInfo; LONG LockCount; LONG RecursionCount; HANDLE OwningThread; HANDLE LockSemaphore; u64 SpinCount; } CRITICAL_SECTION;
typedef struct { void* BaseAddress; void* AllocationBase; DWORD AllocationProtect; WORD PartitionId; size_t RegionSize; DWORD State; DWORD Protect; DWORD Type; } MEMORY_BASIC_INFORMATION;
typedef struct { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; LONG ptx, pty; DWORD lPrivate; } MSG;
typedef LRESULT (WINAPI *WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef struct { UINT cbSize; UINT style; WNDPROC lpfnWndProc; int cbClsExtra; int cbWndExtra; HINSTANCE hInstance; HICON hIcon; HCURSOR hCursor; HBRUSH hbrBackground; const wchar* lpszMenuName; const wchar* lpszClassName; HICON hIconSm; } WNDCLASSEXW;
typedef struct { DWORD ExceptionCode; DWORD ExceptionFlags; void* ExceptionRecord; void* ExceptionAddress; DWORD NumberParameters; u64 ExceptionInformation[15]; } EXCEPTION_RECORD;
typedef struct { EXCEPTION_RECORD* ExceptionRecord; u8* ContextRecord; } EXCEPTION_POINTERS;
typedef LONG (WINAPI *PVECTORED_EXCEPTION_HANDLER)(EXCEPTION_POINTERS*);
typedef DWORD (WINAPI *LPTHREAD_START_ROUTINE)(void*);
typedef struct { u16 wButtons; u8 bLeftTrigger, bRightTrigger; i16 sThumbLX, sThumbLY, sThumbRX, sThumbRY; } XINPUT_GAMEPAD;
typedef struct { DWORD dwPacketNumber; XINPUT_GAMEPAD Gamepad; } XINPUT_STATE;
typedef struct { i64 QuadPart; } LARGE_INTEGER;
typedef struct { u32 Data1; u16 Data2, Data3; u8 Data4[8]; } GUID;

// kernel32
DECLIMP HMODULE WINAPI GetModuleHandleW(const wchar*);
DECLIMP DWORD WINAPI GetModuleFileNameW(HMODULE, wchar*, DWORD);
DECLIMP void* WINAPI GetProcAddress(HMODULE, const char*);
DECLIMP HMODULE WINAPI LoadLibraryW(const wchar*);
DECLIMP BOOL WINAPI VirtualProtect(void*, size_t, DWORD, DWORD*);
DECLIMP void* WINAPI VirtualAlloc(void*, size_t, DWORD, DWORD);
DECLIMP size_t WINAPI VirtualQuery(const void*, MEMORY_BASIC_INFORMATION*, size_t);
DECLIMP BOOL WINAPI FlushInstructionCache(HANDLE, const void*, size_t);
DECLIMP HANDLE WINAPI GetCurrentProcess(void);
DECLIMP DWORD WINAPI GetCurrentProcessId(void);
DECLIMP DWORD WINAPI GetCurrentThreadId(void);
DECLIMP HANDLE WINAPI CreateThread(void*, size_t, LPTHREAD_START_ROUTINE, void*, DWORD, DWORD*);
DECLIMP void WINAPI Sleep(DWORD);
DECLIMP u64 WINAPI GetTickCount64(void);
DECLIMP BOOL WINAPI QueryPerformanceCounter(LARGE_INTEGER*);
DECLIMP BOOL WINAPI QueryPerformanceFrequency(LARGE_INTEGER*);
DECLIMP HANDLE WINAPI CreateFileW(const wchar*, DWORD, DWORD, void*, DWORD, DWORD, HANDLE);
DECLIMP BOOL WINAPI WriteFile(HANDLE, const void*, DWORD, DWORD*, void*);
DECLIMP BOOL WINAPI ReadFile(HANDLE, void*, DWORD, DWORD*, void*);
DECLIMP BOOL WINAPI CloseHandle(HANDLE);
DECLIMP DWORD WINAPI GetFileSize(HANDLE, DWORD*);
DECLIMP BOOL WINAPI CreateDirectoryW(const wchar*, void*);
DECLIMP DWORD WINAPI GetFileAttributesW(const wchar*);
DECLIMP BOOL WINAPI DeleteFileW(const wchar*);
DECLIMP BOOL WINAPI CreatePipe(HANDLE*, HANDLE*, SECURITY_ATTRIBUTES*, DWORD);
DECLIMP BOOL WINAPI SetHandleInformation(HANDLE, DWORD, DWORD);
DECLIMP BOOL WINAPI CreateProcessW(const wchar*, wchar*, void*, void*, BOOL, DWORD, void*, const wchar*, STARTUPINFOW*, PROCESS_INFORMATION*);
DECLIMP BOOL WINAPI TerminateProcess(HANDLE, UINT);
DECLIMP DWORD WINAPI WaitForSingleObject(HANDLE, DWORD);
DECLIMP BOOL WINAPI GetExitCodeProcess(HANDLE, DWORD*);
DECLIMP void WINAPI InitializeCriticalSection(CRITICAL_SECTION*);
DECLIMP void WINAPI EnterCriticalSection(CRITICAL_SECTION*);
DECLIMP void WINAPI LeaveCriticalSection(CRITICAL_SECTION*);
DECLIMP void* WINAPI HeapAlloc(HANDLE, DWORD, size_t);
DECLIMP BOOL WINAPI HeapFree(HANDLE, DWORD, void*);
DECLIMP void* WINAPI HeapReAlloc(HANDLE, DWORD, void*, size_t);
DECLIMP HANDLE WINAPI GetProcessHeap(void);
DECLIMP void WINAPI GetLocalTime(SYSTEMTIME*);
DECLIMP int WINAPI MultiByteToWideChar(UINT, DWORD, const char*, int, wchar*, int);
DECLIMP int WINAPI WideCharToMultiByte(UINT, DWORD, const wchar*, int, char*, int, const char*, BOOL*);
DECLIMP DWORD WINAPI GetEnvironmentVariableW(const wchar*, wchar*, DWORD);
DECLIMP void* WINAPI AddVectoredExceptionHandler(ULONG, PVECTORED_EXCEPTION_HANDLER);
DECLIMP UINT WINAPI GetSystemDirectoryW(wchar*, UINT);
DECLIMP WORD WINAPI GetUserDefaultUILanguage(void);
DECLIMP DWORD WINAPI GetLastError(void);
DECLIMP DWORD WINAPI GetPrivateProfileStringW(const wchar*, const wchar*, const wchar*, wchar*, DWORD, const wchar*);
DECLIMP BOOL WINAPI WritePrivateProfileStringW(const wchar*, const wchar*, const wchar*, const wchar*);
DECLIMP BOOL WINAPI DisableThreadLibraryCalls(HMODULE);
DECLIMP BOOL WINAPI GetModuleHandleExW(DWORD, const wchar*, HMODULE*);
DECLIMP HANDLE WINAPI CreateEventW(void*, BOOL, BOOL, const wchar*);
DECLIMP BOOL WINAPI SetEvent(HANDLE);
DECLIMP BOOL WINAPI CopyFileW(const wchar*, const wchar*, BOOL);
DECLIMP DWORD WINAPI SetFilePointer(HANDLE, LONG, LONG*, DWORD);

// user32
DECLIMP short WINAPI GetAsyncKeyState(int);
DECLIMP HWND WINAPI GetForegroundWindow(void);
DECLIMP DWORD WINAPI GetWindowThreadProcessId(HWND, DWORD*);
DECLIMP BOOL WINAPI SetForegroundWindow(HWND);
DECLIMP BOOL WINAPI ShowWindow(HWND, int);
DECLIMP HWND WINAPI CreateWindowExW(DWORD, const wchar*, const wchar*, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, void*);
DECLIMP WORD WINAPI RegisterClassExW(const WNDCLASSEXW*);
DECLIMP LRESULT WINAPI DefWindowProcW(HWND, UINT, WPARAM, LPARAM);
DECLIMP BOOL WINAPI PeekMessageW(MSG*, HWND, UINT, UINT, UINT);
DECLIMP BOOL WINAPI TranslateMessage(const MSG*);
DECLIMP LRESULT WINAPI DispatchMessageW(const MSG*);
DECLIMP BOOL WINAPI DestroyWindow(HWND);
DECLIMP BOOL WINAPI SetWindowTextW(HWND, const wchar*);
DECLIMP void WINAPI keybd_event(BYTE, BYTE, DWORD, u64);
DECLIMP BOOL WINAPI AttachThreadInput(DWORD, DWORD, BOOL);
DECLIMP BOOL WINAPI BringWindowToTop(HWND);
DECLIMP HWND WINAPI SetFocus(HWND);
DECLIMP HWND WINAPI SetActiveWindow(HWND);
DECLIMP HCURSOR WINAPI LoadCursorW(HINSTANCE, const wchar*);
DECLIMP BOOL WINAPI UpdateWindow(HWND);
DECLIMP BOOL WINAPI IsWindow(HWND);
DECLIMP int WINAPI GetClassNameW(HWND, wchar*, int);
DECLIMP BOOL WINAPI SetWindowPos(HWND, HWND, int, int, int, int, UINT);
DECLIMP int WINAPI GetSystemMetrics(int);
DECLIMP HWND WINAPI GetParent(HWND);

// shell32
DECLIMP HINSTANCE WINAPI ShellExecuteW(HWND, const wchar*, const wchar*, const wchar*, const wchar*, int);

// ole32
DECLIMP HRESULT WINAPI CoInitializeEx(void*, DWORD);
DECLIMP HRESULT WINAPI CoCreateInstance(const GUID*, void*, DWORD, const GUID*, void**);

#define GENERIC_READ 0x80000000
#define GENERIC_WRITE 0x40000000
#define FILE_SHARE_READ 1
#define FILE_SHARE_WRITE 2
#define CREATE_ALWAYS 2
#define OPEN_EXISTING 3
#define OPEN_ALWAYS 4
#define FILE_ATTRIBUTE_NORMAL 0x80
#define FILE_END 2
#define MEM_COMMIT 0x1000
#define MEM_RESERVE 0x2000
#define PAGE_EXECUTE_READWRITE 0x40
#define PAGE_READWRITE 0x04
#define PM_REMOVE 1
#define WM_NULL 0
#define WM_KEYDOWN 0x100
#define WM_KEYUP 0x101
#define WM_CHAR 0x102
#define WM_SYSKEYDOWN 0x104
#define WM_SYSKEYUP 0x105
#define WM_SYSCHAR 0x106
#define WM_INPUT 0x00FF
#define WM_SYSCOMMAND 0x0112
#define WM_CLOSE 0x0010
#define SC_KEYMENU 0xF100
#define CP_UTF8 65001
#define STARTF_USESTDHANDLES 0x100
#define CREATE_NO_WINDOW 0x08000000
#define HANDLE_FLAG_INHERIT 1
#define INVALID_FILE_ATTRIBUTES 0xFFFFFFFF
#define WS_OVERLAPPEDWINDOW 0x00CF0000
#define WS_VISIBLE 0x10000000
#define WS_POPUP 0x80000000
#define WS_EX_TOPMOST 0x8
#define SW_SHOW 5
#define SW_SHOWMAXIMIZED 3
#define KEYEVENTF_KEYUP 2
#define VK_MENU 0x12
#define HWND_TOPMOST ((HWND)(i64)-1)
#define SWP_NOSIZE 1
#define SWP_NOMOVE 2
#define SWP_SHOWWINDOW 0x40

#define VK_BACK 0x08
#define VK_TAB 0x09
#define VK_RETURN 0x0D
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_ESCAPE 0x1B
#define VK_SPACE 0x20
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_F1 0x70
#define VK_LCONTROL 0xA2
#define VK_RCONTROL 0xA3

#define XINPUT_GAMEPAD_DPAD_UP 0x0001
#define XINPUT_GAMEPAD_DPAD_DOWN 0x0002
#define XINPUT_GAMEPAD_DPAD_LEFT 0x0004
#define XINPUT_GAMEPAD_DPAD_RIGHT 0x0008
#define XINPUT_GAMEPAD_START 0x0010
#define XINPUT_GAMEPAD_BACK 0x0020
#define XINPUT_GAMEPAD_LEFT_THUMB 0x0040
#define XINPUT_GAMEPAD_RIGHT_THUMB 0x0080
#define XINPUT_GAMEPAD_LEFT_SHOULDER 0x0100
#define XINPUT_GAMEPAD_RIGHT_SHOULDER 0x0200
#define XINPUT_GAMEPAD_A 0x1000
#define XINPUT_GAMEPAD_B 0x2000
#define XINPUT_GAMEPAD_X 0x4000
#define XINPUT_GAMEPAD_Y 0x8000

// CONTEXT (x64) Feld-Offsets
#define CTX_RAX 0x78
#define CTX_RSP 0x98
#define CTX_RIP 0xF8
