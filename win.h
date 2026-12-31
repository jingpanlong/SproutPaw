/* Minimal Win32 x64 ABI. Keep the program freestanding and CRT independent. */
#pragma once
#include "core.h"
typedef void *Handle;
typedef const U16 *Str;
typedef I64 (*WindowProc)(Handle,U32,U64,I64);
typedef struct {
    U32 style;WindowProc proc;int classExtra,windowExtra;Handle module,icon,cursor,brush;
    Str menu,name;
} Class;
typedef struct { Handle win; U32 id; U64 wp; I64 lp; U32 time; Point point; U32 privatePart; } Message;
typedef struct { U32 size;Rect screen,work;U32 flags; } Monitor;
typedef struct { Handle dc;int erase;Rect dirty;int restore,update;U8 pad[32]; } Paint;
typedef struct { U32 size; int width,height;U16 planes,bpp; U32 compression,bytes;int xppm,yppm;U32 used,important,palette; } BitmapInfo;
typedef struct { U8 operation,flags,opacity,format; } Blend;
typedef struct {
    U32 size; Handle win; U32 id,flags,callback; Handle icon; U16 tip[128];
    U32 state,mask;U16 info[256];U32 timeout;U16 title[64];U32 infoFlags;U8 guid[16];Handle balloon;
} Tray;
typedef struct { U16 page,usage;U32 flags;Handle target; } InputDevice;
typedef struct {
    U32 type,bytes;Handle device;U64 code;
    U16 flags,pad,buttons;short wheel; U32 raw; int dx,dy; U32 extra;
} Input;
typedef struct { U32 size,flags;Handle win;U32 time; } Tracker;
#define ID(n) ((Str)(U64)(n))
#define TOPMOST ((Handle)(I64)-1)
#define W(s) ((Str)L##s)
#define WM_TRAY 0x805a
#define WM_OPEN 0x805b
#define OVERLAY_EX 0x080800a8u  /* no activate, layered, tool window, transparent, topmost */
#define PANEL_STYLE 0x00ca0000u /* caption, system menu, minimize */
#define WM_INPUT 255
#define VK_CTRL 17
#define VK_LEFT_BUTTON 1
#define VK_RIGHT_BUTTON 2
#define NOTIFY_ID 7
#define CHECK_SIZE(type,value) typedef char check_##type[sizeof(type)==(value)?1:-1]
CHECK_SIZE(Class,72); CHECK_SIZE(Message,48); CHECK_SIZE(Monitor,40);
CHECK_SIZE(Paint,72); CHECK_SIZE(Tray,976); CHECK_SIZE(Tracker,24);
CHECK_SIZE(InputDevice,16); CHECK_SIZE(Input,48); CHECK_SIZE(Point,8);
CHECK_SIZE(Handle,8); CHECK_SIZE(U16,2); CHECK_SIZE(U32,4); CHECK_SIZE(U64,8);
#ifdef _MSC_VER
#define API __declspec(dllimport)
#else
#define API extern
#endif
typedef struct {
    U32 size,flags;
    Handle active,focus,capture,menuOwner,moveSize,caret;
    Rect caretRect;
} GuiThread;
CHECK_SIZE(GuiThread,72);
/* KERNEL32 */
API Handle GetModuleHandleW(Str);
API U32 GetModuleFileNameW(Handle,U16*,U32);
API Str GetCommandLineW(void);
API int lstrcmpiW(Str,Str);
API U64 GetTickCount64(void);
API int QueryPerformanceFrequency(I64*);
API int QueryPerformanceCounter(I64*);
API Handle CreateMutexW(void*,int,Str);
API U32 GetLastError(void);
API Handle GlobalAlloc(U32,U64);
API void *GlobalLock(Handle);
API int GlobalUnlock(Handle);
API Handle GlobalFree(Handle);
API int CloseHandle(Handle);
API void ExitProcess(U32);
API U32 GetEnvironmentVariableW(Str,U16*,U32);
API int CreateDirectoryW(Str,void*);
API U32 GetPrivateProfileIntW(Str,Str,int,Str);
API int WritePrivateProfileStringW(Str,Str,Str,Str);
API Handle FindResourceW(Handle,Str,Str);
API Handle LoadResource(Handle,Handle);
API void *LockResource(Handle);
API U32 SizeofResource(Handle,Handle);
/* USER32 */
API U16 RegisterClassW(const Class*);
API Handle CreateWindowExW(U32,Str,Str,U32,int,int,int,int,Handle,Handle,Handle,void*);
API int DestroyWindow(Handle);
API int GetMessageW(Message*,Handle,U32,U32);
API I64 DispatchMessageW(const Message*);
API int TranslateMessage(const Message*);
API I64 DefWindowProcW(Handle,U32,U64,I64);
API void PostQuitMessage(int);
API int PostMessageW(Handle,U32,U64,I64);
API int ShowWindow(Handle,int);
API int SetWindowPos(Handle,Handle,int,int,int,int,U32);
API int UpdateLayeredWindow(Handle,Handle,const Point*,const Point*,Handle,const Point*,U32,const Blend*,U32);
API int IsWindowVisible(Handle);
API int IsIconic(Handle);
API int IsZoomed(Handle);
API int GetWindowLongW(Handle,int);
API Handle WindowFromPoint(Point);
API int ClientToScreen(Handle,Point*);
API int SetWindowTextW(Handle,Str);
API int OpenClipboard(Handle);
API int EmptyClipboard(void);
API Handle SetClipboardData(U32,Handle);
API int CloseClipboard(void);
API int GetCursorPos(Point*);
API Handle GetForegroundWindow(void);
API int GetGUIThreadInfo(U32,GuiThread*);
API int GetWindowRect(Handle,Rect*);
API int GetClientRect(Handle,Rect*);
API int GetClassNameW(Handle,U16*,int);
API Handle MonitorFromPoint(Point,U32);
API int GetMonitorInfoW(Handle,Monitor*);
API int MessageBoxW(Handle,Str,Str,U32);
API Handle FindWindowW(Str,Str);
API int SetForegroundWindow(Handle);
API U64 SetTimer(Handle,U64,U32,void*);
API int KillTimer(Handle,U64);
API U32 RegisterWindowMessageW(Str);
API int RegisterHotKey(Handle,int,U32,U32);
API int UnregisterHotKey(Handle,int);
API Handle LoadImageW(Handle,Str,U32,int,int,U32);
API Handle LoadCursorW(Handle,Str);
API Handle SetCursor(Handle);
API Handle BeginPaint(Handle,Paint*);
API int EndPaint(Handle,const Paint*);
API int InvalidateRect(Handle,const Rect*,int);
API int AdjustWindowRectEx( Rect*,U32,int,U32);
API int ScreenToClient(Handle,Point*);
API int TrackMouseEvent(Tracker*);
API Handle SetCapture(Handle);
API int ReleaseCapture(void);
API Handle CreatePopupMenu(void);
API int AppendMenuW(Handle,U32,U64,Str);
API int DestroyMenu(Handle);
API int TrackPopupMenu(Handle,U32,int,int,int,Handle,const Rect*);
API int RegisterRawInputDevices(const InputDevice*,U32,U32);
API U32 GetRawInputData(Handle,U32,void*,U32*,U32);
API short GetAsyncKeyState(int);
/* GDI32 */
API Handle CreateCompatibleDC(Handle);
API Handle CreateDIBSection(Handle,const BitmapInfo*,U32,void**,Handle,U32);
API Handle SelectObject(Handle,Handle);
API int DeleteObject(Handle);
API int DeleteDC(Handle);
API int BitBlt(Handle,int,int,int,int,Handle,int,int,U32);
/* SHELL32 */
API int Shell_NotifyIconW(U32,const Tray*);
/* SHCORE */
API int GetDpiForMonitor(Handle,int,U32*,U32*);

/* ADVAPI32 */
API int RegOpenKeyExW(Handle,Str,U32,U32,Handle*);
API int RegCreateKeyExW(Handle,Str,U32,U16*,U32,U32,void*,Handle*,U32*);
API int RegQueryValueExW(Handle,Str,U32*,U32*,U8*,U32*);
API int RegSetValueExW(Handle,Str,U32,U32,const U8*,U32);
API int RegDeleteValueW(Handle,Str);
API int RegCloseKey(Handle);
