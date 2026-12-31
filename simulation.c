/* Linux-only deterministic Win32 test doubles. These are never linked into the app.
   Build the driver with -mabi=ms and the very same app.s used by cross.py. */
#include "win.h"
extern __attribute__((sysv_abi,noreturn)) void exit(int);
extern __attribute__((sysv_abi)) int puts(const char*);
#define CHECK(x) do{if(!(x)){puts("Failed: " #x);exit(1);}}while(0)
__asm__(".section .rodata\n.balign 16\nartBegin:\n.incbin \"art.bin\"\nartEnd:\n.text");
extern U8 artBegin[],artEnd[];
extern void entry(void);
static WindowProc proc,overlay;
static int visible[3],nc,frames,painted,hot,tray,alive,closed,fullscreen,settings,cmd;
static int storedCoat=-1,ctrl;
static Point mouse={1500,410},last,dim;
static Rect client={0,0,PANEL_W,PANEL_H};

static U64 clockMs=300000;
static U32 dib[2][1400*1900];
static Handle mainWin=(Handle)1,layer=(Handle)2;
static void send(U32 id,U64 w,I64 l){proc(mainWin,id,w,l);}
static void click(int i){
    int lp=(hits[i][0]+5)+((hits[i][1]+5)<<16);
    send(0x200,0,lp);send(0x201,1,lp);send(0x202,0,lp);send(0xf,0,0);
}
static void interval(int n){
    while(n--){clockMs+=16;send(0x113,1,0);}
}
static void input(int flags,int wheel){
    Input raw={0};raw.bytes=48;raw.buttons=flags;raw.wheel=wheel;
    send(WM_INPUT,1,(I64)&raw);
}
static U16 clipboard[64];
static int clipOpen,clipBusy,copies,failCursor,failDraw,failMonitor,failRaise;
static int savedLanguage,titleEnglish,titleAbout,covered,gapMode,expectedLang;
static int same(Str a,Str b){
    while(*a&&*a==*b){a++;b++;}
    return *a==*b;
}
/* In-memory test double. These tests never change a real startup setting. */
#define TEST_EXE W("C:\\我的应用\\Sprout Paw\\SproutPaw-4.3.exe")
#define TEST_COMMAND W("\"C:\\我的应用\\Sprout Paw\\SproutPaw-4.3.exe\" --sproutpaw-startup")
#define OLD_COMMAND W("\"D:\\old folder\\SproutPaw.exe\" --sproutpaw-startup")
static int byLogin,regExists,regHandles,regWrites,regDeletes,regDenied;
static int regFail,regConflict,regReadFail,regMoved,longPath,reported,marked;
static U16 regCommand[261];
static int length16(Str p){int n=0;while(p[n])n++;return n;}
static void copy16(U16 *d,Str s){while((*d++=*s++)!=0){}}
Str GetCommandLineW(void){return byLogin?TEST_COMMAND:TEST_EXE;}
U32 GetModuleFileNameW(Handle h,U16 *out,U32 cap){
    CHECK(!h&&cap>50);
    if(longPath)return cap;
    copy16(out,TEST_EXE);return (U32)length16(out);
}
int lstrcmpiW(Str a,Str b){return !same(a,b);}
int RegOpenKeyExW(Handle root,Str path,U32 opts,U32 rights,Handle *key){
    CHECK((U64)root==0xffffffff80000001ULL&&opts==0&&(rights==1||rights==3));
    CHECK(same(path,W("Software\\Microsoft\\Windows\\CurrentVersion\\Run")));
    if(regReadFail||(rights==3&&regDenied))return 5;
    if(!regExists)return 2;
    *key=(Handle)(U64)(100+rights);regHandles++;return 0;
}
int RegCreateKeyExW(Handle root,Str path,U32 a,U16 *b,U32 c,U32 rights,void *e,Handle *key,U32 *f){
    CHECK(!regExists&&rights==3);regExists=1;
    return RegOpenKeyExW(root,path,0,rights,key);
}
int RegQueryValueExW(Handle key,Str name,U32 *a,U32 *type,U8 *buf,U32 *bytes){
    CHECK(regHandles==1&&same(name,W("SproutPaw")));
    Str value=regConflict?W("unrelated.exe"):regMoved?OLD_COMMAND:regCommand;
    if(!value[0])return 2;
    U32 size=(U32)(length16(value)+1)*2;
    CHECK(*bytes>=size);*type=1;*bytes=size;copy16((U16*)buf,value);return 0;
}
int RegSetValueExW(Handle key,Str name,U32 a,U32 type,const U8 *buf,U32 bytes){
    CHECK(key==(Handle)103&&same(name,W("SproutPaw"))&&type==1);
    CHECK(bytes==2*(length16(TEST_COMMAND)+1)&&same((Str)buf,TEST_COMMAND));
    if(regFail)return 5;
    copy16(regCommand,(Str)buf);regWrites++;return 0;
}
int RegDeleteValueW(Handle key,Str name){
    CHECK(key==(Handle)103&&same(name,W("SproutPaw"))&&!regConflict);
    if(regFail)return 5;
    regCommand[0]=0;regMoved=0;regDeletes++;return 0;
}
int RegCloseKey(Handle key){CHECK(regHandles==1);regHandles--;return 0;}
static void startupTest(void){
    CHECK(!regWrites&&!regDeletes&&!regExists);
    cmd=0;send(WM_TRAY,NOTIFY_ID,0x205);CHECK(!marked);
    click(START_BTN);
    CHECK(regWrites==1&&same(regCommand,TEST_COMMAND));
    send(0x10,0,0);send(WM_OPEN,0,0);send(15,0,0);
    cmd=8;send(WM_TRAY,NOTIFY_ID,0x205);
    CHECK(marked&&regDeletes==1&&!regCommand[0]);
    send(WM_TRAY,NOTIFY_ID,0x205);
    CHECK(!marked&&regWrites==2&&regCommand[0]);
    regFail=1;click(START_BTN);CHECK(reported==1&&regCommand[0]);
    regFail=0;click(START_BTN);CHECK(regDeletes==2&&!regCommand[0]);
    regDenied=1;click(START_BTN);CHECK(reported==2&&!regCommand[0]);regDenied=0;
    longPath=1;click(START_BTN);CHECK(reported==3&&!regCommand[0]);longPath=0;
    regConflict=1;send(6,1,0);click(START_BTN);CHECK(reported==4&&regDeletes==2);regConflict=0;
    regReadFail=1;send(6,1,0);click(START_BTN);CHECK(reported==5);regReadFail=0;
    regMoved=1;send(6,1,0);click(START_BTN);CHECK(!regMoved&&regDeletes==3);
    regFail=1;click(START_BTN);CHECK(reported==6&&!regCommand[0]);regFail=0;
    CHECK(regWrites==2&&regHandles==0);cmd=0;
    puts("Passed opt-in, tray and panel sync, Unicode path, disable, access errors, conflicts, moved and long paths");
}
static void controlsTest(void){
    int original=settings;
    click(ABOUT_BTN);CHECK(titleAbout&&titleEnglish==expectedLang);
    click(0);CHECK(settings==original); /* no hidden breed controls */
    click(WECHAT_BTN);CHECK(copies==1&&same(clipboard,W("景同志"))&&!clipOpen);
    click(LANG_BTN);CHECK(titleAbout&&titleEnglish!=expectedLang&&savedLanguage==!expectedLang);
    click(REDNOTE_BTN);CHECK(copies==2&&same(clipboard,W("景同学"))&&!clipOpen);
    clipBusy=1;click(WECHAT_BTN);CHECK(copies==2);clipBusy=0;
    send(0x100,27,0);CHECK(!titleAbout&&visible[1]);
    click(ABOUT_BTN);click(BACK_BTN);CHECK(!titleAbout);
    click(LANG_BTN);CHECK(savedLanguage==expectedLang&&titleEnglish==expectedLang);
    cmd=6;send(WM_TRAY,NOTIFY_ID,0x205);CHECK(titleAbout);
    cmd=7;send(WM_TRAY,NOTIFY_ID,0x205);CHECK(titleAbout&&titleEnglish!=expectedLang);
    send(WM_TRAY,NOTIFY_ID,0x205);CHECK(titleAbout&&titleEnglish==expectedLang);
    send(0x100,27,0);cmd=0;
    puts("Passed About, both languages, copy names, error path, Esc and tray commands");
}
/* Exercise both input paths using the actual application message loop.
   A visible style alone is insufficient if the window is minimized, below
   another window, or the render buffer is empty. */
static int buttons,menuFlags,minimized,topmost,checkPixels,pollOnly;
static void button(int flags){
    if(flags&1)buttons|=1;
    if(flags&2)buttons&=~1;
    if(flags&4)buttons|=2;
    if(flags&8)buttons&=~2;
    if(!pollOnly)input(flags,0);
}
static void visibleFrames(int n){
    while(n--){
        int before=frames;
        interval(1);
        CHECK(visible[2]&&!minimized&&topmost&&frames==before+1);
    }
}
static void rightThenLeft(void){
    checkPixels=1;
    /* Ordinary clicks, overlapping buttons, and long drag after menu dismissal. */
    button(4);visibleFrames(3);button(8);visibleFrames(14);
    button(1);visibleFrames(1);button(2);visibleFrames(36);
    button(4);visibleFrames(1);button(1);visibleFrames(1);button(8);
    mouse.x+=64;visibleFrames(30);button(2);visibleFrames(4);
    puts("Passed right then left, overlapping buttons, drag and per-frame alpha");
    /* A brief foreground transition can start only after the final click. */
    button(4);visibleFrames(2);button(8);visibleFrames(38);
    button(1);visibleFrames(1);button(2);fullscreen=1;
    visibleFrames(29);fullscreen=0;visibleFrames(12);
    puts("Passed full-size temporary host after left release");
    /* Active menu on a borderless, screen-sized host, followed by a short
       full-size surface during dismissal. Neither should hide the kitten. */
    button(4);visibleFrames(1);button(8);menuFlags=0x14;fullscreen=1;
    visibleFrames(68);
    button(1);menuFlags=0;visibleFrames(2);button(2);visibleFrames(21);
    fullscreen=0;visibleFrames(12);
    puts("Passed menu mode and transient foreground during left-click dismissal");
    /* A menu window and a non-activating tool layer can outlive menu mode. */
    for(int i=6;i<=7;i++){
        fullscreen=i;button(4);visibleFrames(1);button(8);visibleFrames(4);
        button(1);visibleFrames(1);button(2);visibleFrames(70);
    }
    fullscreen=0;
    /* Losing z-order and minimizing are distinct from SW_HIDE. */
    button(4);visibleFrames(1);button(8);visibleFrames(5);
    button(1);topmost=0;visibleFrames(1);button(2);visibleFrames(3);
    minimized=1;visibleFrames(2);
    button(4);button(8);button(1);button(2);visibleFrames(4);
    for(int i=0;i<6;i++){
        button(4);visibleFrames(1);button(8);visibleFrames(1);
        button(1);visibleFrames(1);button(2);visibleFrames(1);
    }
    /* Explicit hide and real fullscreen must win, even during clicks. */
    send(0x312,1,0);CHECK(!visible[2]);
    button(4);interval(1);button(8);interval(2);button(1);interval(1);button(2);
    interval(5);CHECK(!visible[2]);send(0x312,1,0);visibleFrames(3);
    fullscreen=1;interval(60);CHECK(!visible[2]);
    button(4);interval(1);button(8);interval(4);button(1);interval(1);button(2);
    interval(6);CHECK(!visible[2]);
    fullscreen=0;interval(8);visibleFrames(1);
    checkPixels=0;
    puts("Passed menu class, tool layer, z-order, minimized window, bursts and intentional hiding");
}
static void visibilityTest(void){
    int count=frames;
    for(int i=0;i<4;i++){
        /* Window larger than monitor, ordinary maximized window, shell and
           captioned window must never trigger a fullscreen pause. */
        fullscreen=i+2;interval(31);CHECK(visible[2]);
    }
    fullscreen=1;interval(6);CHECK(visible[2]);
    fullscreen=0;interval(26);CHECK(visible[2]);
    fullscreen=1;interval(34);CHECK(!visible[2]);
    fullscreen=0;interval(8);CHECK(visible[2]);
    failCursor=1;interval(1);CHECK(visible[2]);failCursor=0;
    failDraw=1;interval(4);CHECK(visible[2]);failDraw=0;
    failMonitor=1;send(0x7e,0,0);interval(1);CHECK(visible[2]);failMonitor=0;
    interval(1);CHECK(visible[2]);
    visible[2]=0;failRaise=1;interval(1);CHECK(visible[2]);failRaise=0;
    interval(1);CHECK(visible[2]&&frames>count);
    /* Non-contiguous monitors, negative coordinates, mixed DPI.
       Each transition must land on the correct monitor in ONE tick. */
    gapMode=1;
    for(int j=0;j<8;j++){
        mouse.x=j%2?6:-3611;mouse.y=j%2?1070:-380;
        interval(1);
        CHECK(visible[2]);
        if(mouse.x<0)CHECK(last.x>=-3720&&last.x+dim.x<=-1800&&last.y>=-400&&last.y+dim.y<=640&&dim.x==204);
        else CHECK(last.x>=0&&last.x+dim.x<=1920&&last.y>=0&&last.y+dim.y<=1040&&dim.x==136);
    }
    gapMode=0;
    mouse.x=-1100;mouse.y=410;interval(1);CHECK(dim.x==204&&last.x<0);
    send(WM_TRAY,NOTIFY_ID,0x202);send(15,0,0);CHECK(visible[1]);
    mouse.x=-900;mouse.y=500;interval(1);CHECK(visible[2]&&(last.x+dim.x<=-1250||last.x>=-600));
    covered=1;interval(80);CHECK(visible[2]&&last.x>-1250&&last.x<-600);
    covered=0;interval(1);CHECK(visible[2]&&(last.x+dim.x<=-1250||last.x>=-600));
    send(0x10,0,0);interval(10);CHECK(visible[2]);
    puts("Passed covered panel, display gaps, transient failures, maximize, fullscreen and automatic recovery");
}
static void checkMessages(void){
    CHECK(proc&&overlay&&hot&&tray&&alive);
    CHECK(overlay(layer,0x84,0,0)==-1&&overlay(layer,0x21,0,0)==3);
    if(byLogin){
        CHECK(!visible[1]&&visible[2]&&frames&&!regWrites&&!regDeletes);
        cmd=0;send(WM_TRAY,NOTIFY_ID,0x205);CHECK(marked);
        send(WM_OPEN,0,0);CHECK(visible[1]);click(START_BTN);
        CHECK(regDeletes==1&&!regCommand[0]&&!regHandles);
        puts("Passed sign-in launch with visible kitten, tray and closed panel");
        closed=1;return;
    }
    CHECK(visible[1]&&visible[2]&&frames&&dim.x==136);
    send(15,0,0);CHECK(painted);
    if(pollOnly){
        send(0x10,0,0);rightThenLeft();closed=1;return;
    }
    startupTest();controlsTest();
    for(int i=0;i<=PLAY_BTN;i++)if(i!=START_BTN)click(i);
    CHECK(!regCommand[0]&&regWrites==2);
    interval(20);CHECK(dim.x==212&&settings>=100&&storedCoat==11);
    click(HIDE_BTN);CHECK(!visible[2]);
    send(0x312,1,0);interval(2);CHECK(visible[2]);
    click(QUIET_BTN);click(SIZE_BTN+1);
    send(0x10,0,0);CHECK(!visible[1]&&!closed);
    mouse.x=300;interval(95);CHECK(last.x<500);
    int before=frames;
    input(1,0);interval(10);input(2,0);
    input(4,0);interval(30);input(16,0);interval(35);
    interval(186);
    ctrl=1;input(0x400,120);int y=last.y;interval(64);CHECK(mag(last.y-y)<2);ctrl=0;
    input(0x400,-120);interval(97);CHECK(last.y>y+25);
    input(0x400,120);interval(80);CHECK(mag(last.y-y)<3);interval(35);
    CHECK(frames>before+36);
    rightThenLeft();visibilityTest();
    cmd=2;send(WM_TRAY,NOTIFY_ID,0x205);CHECK(!visible[2]);
    cmd=1;send(WM_TRAY,NOTIFY_ID,0x205);CHECK(visible[1]);
    cmd=5;send(WM_TRAY,NOTIFY_ID,0x205);CHECK(closed);
}
Handle GetModuleHandleW(Str s){return (Handle)8;}
int QueryPerformanceFrequency(I64 *x){*x=10000000;return 1;}
int QueryPerformanceCounter(I64 *x){*x=(I64)clockMs*10000;return 1;}
U64 GetTickCount64(void){return clockMs;}
Handle CreateMutexW(void *a,int b,Str s){CHECK(s[0]=='L');return (Handle)9;}
U32 GetLastError(void){return 0;}
int CloseHandle(Handle h){return 1;}
void ExitProcess(U32 result){
    CHECK(result==0&&!alive&&!tray&&!hot&&closed);
    puts("Passed Microsoft x64 ABI simulation: startup, settings, tray, input, overlay, monitors, fullscreen, shutdown");
    exit(0);
}
U32 GetEnvironmentVariableW(Str k,U16 *out,U32 n){out[0]='C';out[1]=':';out[2]=0;return 2;}
int CreateDirectoryW(Str s,void *v){CHECK(s[2]==92);return 1;}
U32 GetPrivateProfileIntW(Str s,Str k,int d,Str path){
    if(same(s,W("kitten4"))&&same(k,W("language")))return savedLanguage;
    return d;
}
int WritePrivateProfileStringW(Str s,Str k,Str v,Str path){CHECK(k[0]&&v[0]>='0'&&v[0]<='9'&&path[2]==92&&s[6]=='4');
    if(same(k,W("language")))savedLanguage=v[0]-'0';
    if(k[0]=='c')storedCoat=v[1]?(v[0]-'0')*10+v[1]-'0':v[0]-'0';
    settings++;return 1;}
Handle FindResourceW(Handle h,Str n,Str t){CHECK(n==ID(101)&&t==ID(10));return (Handle)artBegin;}
Handle LoadResource(Handle h,Handle r){return r;}
void *LockResource(Handle r){return r;}
U32 SizeofResource(Handle h,Handle r){return (U32)((U64)artEnd-(U64)artBegin);}
U16 RegisterClassW(const Class *c){if(!nc++)proc=c->proc;else overlay=c->proc;return 1;}
Handle CreateWindowExW(U32 ex,Str name,Str title,U32 s,int x,int y,int w,int h,Handle a,Handle b,Handle inst,void *more){
    CHECK(inst==(Handle)8&&name[0]=='S'&&(title[0]==0x82bd||title[0]=='S'));
    if(!ex)CHECK((title[0]=='S')==expectedLang);
    if(ex){CHECK(ex==OVERLAY_EX&&s==0x80000000u&&w==1);return layer;}
    CHECK(s==PANEL_STYLE);return mainWin;
}
int DestroyWindow(Handle h){visible[(U64)h]=0;return 1;}
int GetMessageW(Message *msg,Handle h,U32 a,U32 b){checkMessages();return 0;}
I64 DispatchMessageW(const Message *m){return 0;}
int TranslateMessage(const Message *m){return 1;}
I64 DefWindowProcW(Handle h,U32 msg,U64 wp,I64 lp){return 0;}
void PostQuitMessage(int code){closed=1;}
int PostMessageW(Handle h,U32 id,U64 w,I64 l){if(id)send(id,w,l);return 1;}
int ShowWindow(Handle h,int show){
    if(h==layer&&show==4)minimized=0;
    visible[(U64)h]=!!show;return 1;}
int SetWindowPos(Handle h,Handle z,int x,int y,int w,int ht,U32 flags){
    if(h==layer){CHECK(flags==0x53&&z==TOPMOST);if(failRaise)return 0;visible[2]=1;topmost=1;}
    else {client.r=w;client.b=ht;}
    return 1;
}
int UpdateLayeredWindow(Handle h,Handle a,const Point *p,const Point *sz,Handle dc,const Point *q,U32 col,const Blend *blend,U32 flags){
    CHECK(h==layer&&blend->opacity==255&&blend->format==1&&flags==2);
    CHECK(sz->x==sz->y&&sz->x>0&&sz->x<=420);
    if(failDraw)return 0;
    if(checkPixels){
        int opaque=0;
        for(int j=0;j<sz->x*sz->y;j++)opaque+=(dib[0][j]>>24)>192;
        CHECK(opaque>sz->x*sz->y/25);
        CHECK(p->x>=0&&p->x+sz->x<=1920&&p->y>=0&&p->y+sz->y<=1040);
    }
    last=*p;dim=*sz;frames++;return 1;
}
int IsWindowVisible(Handle h){return (h==(Handle)3)?1:visible[(U64)h];}
int IsZoomed(Handle h){return fullscreen==3;}
int GetWindowLongW(Handle h,int key){
    if(key==-20)return h==layer?(topmost?8:0):fullscreen==7?0x08000080:0;
    CHECK(key==-16);return fullscreen==5?0x00c00000:0;
}
int ClientToScreen(Handle h,Point *p){p->x=fullscreen==2?-8:0;p->y=p->x;return 1;}
Handle WindowFromPoint(Point p){return covered?(Handle)3:mainWin;}
int SetWindowTextW(Handle h,Str s){
    if(h==mainWin){titleEnglish=s[0]=='S'||s[0]=='A';titleAbout=s[0]=='A'||s[0]==0x5173;}
    return 1;
}
static U16 allocated[64];
Handle GlobalAlloc(U32 f,U64 n){CHECK(f==2&&n<=sizeof(allocated));return allocated;}
void *GlobalLock(Handle h){return h;}
int GlobalUnlock(Handle h){return 0;}
Handle GlobalFree(Handle h){return 0;}
int OpenClipboard(Handle h){CHECK(!clipOpen);return clipOpen=!clipBusy;}
int EmptyClipboard(void){CHECK(clipOpen);clipboard[0]=0;return 1;}
Handle SetClipboardData(U32 f,Handle h){
    CHECK(f==13&&clipOpen&&h==allocated);copies++;
    for(int i=0;i<64;i++){clipboard[i]=allocated[i];if(!allocated[i])break;}
    return h;
}
int CloseClipboard(void){CHECK(clipOpen);clipOpen=0;return 1;}
int IsIconic(Handle h){return h==layer&&minimized;}
int GetGUIThreadInfo(U32 thread,GuiThread *gui){
    CHECK(!thread&&gui->size==72);
    gui->flags=menuFlags;gui->menuOwner=menuFlags?(Handle)3:0;
    return 1;
}
int GetCursorPos(Point *p){*p=mouse;return !failCursor;}
Handle GetForegroundWindow(void){return fullscreen?(Handle)3:mainWin;}
int GetWindowRect(Handle h,Rect *r){
    if(h==mainWin)*r=(Rect){-1250,450,-600,950};
    else *r=fullscreen==2?(Rect){-8,-8,1928,1088}:(Rect){0,0,1920,1080};
    return 1;
}
int GetClientRect(Handle h,Rect *r){
    if(h==mainWin)*r=client;
    else *r=fullscreen==2?(Rect){0,0,1936,1096}:(Rect){0,0,1920,1080};
    return 1;
}
int GetClassNameW(Handle h,U16 *s,int n){
    Str c=fullscreen==6?W("#32768"):fullscreen==4?W("WorkerW"):W("Game");int i=0;
    while(c[i]&&i+1<n){s[i]=c[i];i++;}s[i]=0;return i;
}
Handle MonitorFromPoint(Point p,U32 flags){return (Handle)(U64)(1+(p.x<0));}
int GetMonitorInfoW(Handle h,Monitor *m){
    CHECK(m->size==40);
    if(failMonitor)return 0;
    if(gapMode&&h==(Handle)2){
        m->screen=(Rect){-3720,-400,-1800,680};m->work=m->screen;m->work.b=640;return 1;
    }
    int x=h==(Handle)2?-1920:0;
    m->screen=(Rect){x,0,x+1920,1080};m->work=m->screen;m->work.b=1040;return 1;
}
int MessageBoxW(Handle h,Str t,Str s,U32 f){CHECK(f==0x30);
    if(!clipBusy){CHECK(regFail||regDenied||regReadFail||regConflict||longPath);reported++;}
    return 1;}
Handle FindWindowW(Str a,Str b){return 0;}
int SetForegroundWindow(Handle h){return 1;}
U64 SetTimer(Handle h,U64 id,U32 ms,void *v){alive=1;return id;}
int KillTimer(Handle h,U64 id){alive=0;return 1;}
U32 RegisterWindowMessageW(Str s){return 0xc099;}
int RegisterHotKey(Handle h,int id,U32 mods,U32 key){CHECK(key=='M');hot=1;return 1;}
int UnregisterHotKey(Handle h,int id){hot=0;return 1;}
Handle LoadImageW(Handle h,Str name,U32 t,int w,int ht,U32 f){return (Handle)5;}
Handle LoadCursorW(Handle h,Str s){return (Handle)s;}
Handle SetCursor(Handle c){return c;}
Handle BeginPaint(Handle h,Paint *p){return (Handle)3;}
int EndPaint(Handle h,const Paint *p){return 1;}
int InvalidateRect(Handle h,const Rect *r,int b){return 1;}
int AdjustWindowRectEx(Rect *r,U32 s,int m,U32 ex){return 1;}
int TrackMouseEvent(Tracker *t){return 1;}
Handle SetCapture(Handle h){return h;}
int ReleaseCapture(void){return 1;}
Handle CreatePopupMenu(void){return (Handle)4;}
int AppendMenuW(Handle h,U32 flags,U64 i,Str s){if(i==8)marked=(flags&8)!=0;return 1;}
int DestroyMenu(Handle h){return 1;}
int TrackPopupMenu(Handle h,U32 f,int x,int y,int n,Handle w,const Rect *r){return cmd;}
int RegisterRawInputDevices(const InputDevice *d,U32 n,U32 sz){CHECK(sz==16&&d->usage==2&&d->flags==256);return !pollOnly;}
U32 GetRawInputData(Handle h,U32 cmd,void *out,U32 *n,U32 header){CHECK(*n==48&&header==24);*(Input*)out=*(Input*)h;return 48;}
short GetAsyncKeyState(int key){return (key==VK_CTRL?ctrl:(buttons&key))?(short)0x8000:0;}
Handle CreateCompatibleDC(Handle h){return (Handle)9;}
Handle CreateDIBSection(Handle h,const BitmapInfo *bm,U32 u,void **out,Handle m,U32 k){
    CHECK(bm->size==40&&bm->height<0&&bm->bpp==32);
    CHECK(bm->width*(-bm->height)<=1400*1900);
    *out=dib[bm->width>=384];return *out;
}
Handle SelectObject(Handle dc,Handle bmp){return (Handle)8;}
int DeleteObject(Handle h){return 1;}
int DeleteDC(Handle h){return 1;}
int BitBlt(Handle dest,int x,int y,int w,int h,Handle src,int sx,int sy,U32 rop){
    CHECK(rop==0xcc0020&&w>=PANEL_W&&h>=PANEL_H);CHECK(dib[1][0]>>24==255);painted++;return 1;
}
int Shell_NotifyIconW(U32 op,const Tray *t){CHECK(t->size==976&&t->id==7);tray=op!=2;return 1;}
int GetDpiForMonitor(Handle h,int t,U32 *x,U32 *y){*x=*y=h==(Handle)2?144:96;return 0;}
__attribute__((sysv_abi)) int main(int argc,char **argv){
    pollOnly=argc==2&&argv[1][0]=='p';
    byLogin=argc>2;
    if(byLogin){regExists=1;copy16(regCommand,TEST_COMMAND);}
    expectedLang=savedLanguage=argc>1;entry();return 1;
}
