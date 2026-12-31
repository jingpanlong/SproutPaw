#include "win.h"

/* One GUI thread owns both the click-through overlay and its settings panel. */
typedef struct { Surface surface; Handle dc,bmp,old; } Buffer;
static Handle module,panel,petWin,lock,monitor,arrow,hand,appIcon;
static Buffer canvas,petCanvas;
static Options cfg={0,1,1,1};
static Pet pet;
static Action preview;
static Pose previewPose;
static U64 lastPreview,copyUntil;
static PanelView view;
static I64 clockHz;
static U64 nowMillis(void){
    I64 t=0;
    if(clockHz>0&&QueryPerformanceCounter(&t))return (U64)(t/clockHz)*1000+(U64)((t%clockHz)*1000/clockHz);
    return GetTickCount64();
}
static Monitor area;
static U16 configPath[384];
static U32 taskbar;
static int hidden,paused,rawInput,hasTray,hasHotkey,panelDpi=96,dpi=96;
static int hover=-1,pressed=-1,focus=-1,previewIndex,dirty=1;
static int shown,timerDelay,prevLeft,prevRight;
static U64 nextCheck,nextRaise,nextTrayTry;
static U64 contextUntil,settleUntil,raiseAgain;
static int closingMenu;
#define TR(cn,en) (view.english?W(en):W(cn))
#define TITLE TR("芽团  ·  SproutPaw  4.3","SproutPaw 4.3")
#define PET_TITLE TR("芽团","SproutPaw")
#define PANEL_ID W("SproutPaw.Prefs.4")
#define PET_ID W("SproutPaw.Companion.4")

static void append(U16 *target,Str source){
    while(*target)target++;
    while((*target++=*source++)!=0){}
}
static int equals(Str a,Str b){
    while(*a&&*a==*b){a++;b++;}
    return *a==*b;
}
static const Str keys[]={W("coat"),W("size"),W("speed"),W("fullscreen"),W("seenV4"),W("language")};
static int option(Str key,int fallback,int upper){
    int old=clamp((int)GetPrivateProfileIntW(W("kitten3"),key,fallback,configPath),0,upper);
    return clamp((int)GetPrivateProfileIntW(W("kitten4"),key,old,configPath),0,upper);
}
static void saveNumber(Str key,int v){
    U16 s[3];
    int i=0;
    if(v>=10)s[i++]=(U16)('0'+v/10);
    s[i++]=(U16)('0'+v%10);s[i]=0;
    WritePrivateProfileStringW(W("kitten4"),key,s,configPath);
}
static int readSettings(void){
    U32 len=GetEnvironmentVariableW(W("LOCALAPPDATA"),configPath,320);
    if(!len||len>=320){configPath[0]=0;return 1;}
    append(configPath,W("\\SproutPaw"));
    CreateDirectoryW(configPath,0);
    append(configPath,W("\\settings.ini"));
    cfg.coat=option(W("coat"),0,COAT_COUNT-1);cfg.size=option(W("size"),1,3);
    cfg.speed=option(W("speed"),1,2);cfg.quiet=option(W("fullscreen"),1,1);
    view.english=option(W("language"),0,1);
    return !option(W("seenV4"),0,1);
}
static void saveSettings(void){
    if(!configPath[0])return;
    int values[]={cfg.coat,cfg.size,cfg.speed,cfg.quiet,1,view.english};
    for(int i=0;i<6;i++)saveNumber(keys[i],values[i]);
}
static void release(Buffer *b){
    if(b->old)SelectObject(b->dc,b->old);
    if(b->bmp)DeleteObject(b->bmp);
    if(b->dc)DeleteDC(b->dc);
    b->old=b->bmp=b->dc=0;b->surface.bits=0;
}
static int allocate(Buffer *b,int w,int h){
    if(b->surface.bits&&b->surface.w==w&&b->surface.h==h)return 1;
    release(b);
    BitmapInfo info={0};void *bits=0;
    info.size=40;info.width=w;info.height=-h;info.bpp=32;info.planes=1;
    b->dc=CreateCompatibleDC(0);
    if(!b->dc)return 0;
    b->bmp=CreateDIBSection(b->dc,&info,0,&bits,0,0);
    if(!b->bmp||!bits){release(b);return 0;}
    b->old=SelectObject(b->dc,b->bmp);
    if(!b->old){release(b);return 0;}
    b->surface.w=w;b->surface.h=h;b->surface.bits=bits;return 1;
}
static void trayIcon(int add){
    Tray t={0};
    t.size=sizeof(t);t.win=panel;t.id=NOTIFY_ID;
    if(!add){Shell_NotifyIconW(2,&t);hasTray=0;return;}
    t.flags=7;t.callback=WM_TRAY;t.icon=appIcon;
    append(t.tip,TR("芽团 SproutPaw  ·  左键设置，右键菜单","SproutPaw  ·  Click for settings, right-click for menu"));
    hasTray=(hasTray&&Shell_NotifyIconW(1,&t))||Shell_NotifyIconW(0,&t)||Shell_NotifyIconW(1,&t);
    nextTrayTry=nowMillis()+5000;
}
static void repaint(void){
    dirty=1;
    if(panel&&IsWindowVisible(panel))InvalidateRect(panel,0,0);
}
#include "startup.h"
static int hitTest(int x,int y){
    if(!view.about&&x>=PREVIEW_X&&x<PREVIEW_X+PREVIEW_D&&y>=0&&y<PREVIEW_D)return PLAY_BTN;
    for(int i=0;i<HIT_COUNT;i++){
        if(!enabledOnPage(view,i))continue;
        const int *r=hits[i];
        if(x>=r[0]&&x<r[0]+r[2]&&y>=r[1]&&y<r[1]+r[3])return i;
    }
    return -1;
}
static int hit(I64 lp){
    return hitTest((short)lp*96/panelDpi,(short)(lp>>16)*96/panelDpi);
}
static int monitorDpi(Handle h){
    U32 x=96,y=96;
    if(GetDpiForMonitor(h,0,&x,&y)!=0)return 96;
    return clamp((int)x,72,384);
}
static void placePanel(Rect work,int x,int y,int center,int reqDpi){
    int maxH=work.b-work.t-80,maxW=work.r-work.l-32;
    panelDpi=clamp(min(reqDpi,min(maxW*96/PANEL_W,maxH*96/PANEL_H)),60,288);
    Rect r={0,0,scale(PANEL_W,panelDpi),scale(PANEL_H,panelDpi)};
    AdjustWindowRectEx(&r,PANEL_STYLE,0,0);
    int w=r.r-r.l,h=r.b-r.t;
    if(center){x=(work.l+work.r-w)/2;y=(work.t+work.b-h)/2;}
    x=clamp(x,work.l,work.r-w);y=clamp(y,work.t,work.b-h);
    SetWindowPos(panel,0,x,y,w,h,0x14);
    Rect actual;
    if(GetClientRect(panel,&actual)){
        int dw=scale(PANEL_W,panelDpi)-actual.r,dh=scale(PANEL_H,panelDpi)-actual.b;
        if(dw||dh)SetWindowPos(panel,0,x,y,w+dw,h+dh,0x16);
    }
    repaint();
}
static void setPage(int about){
    if(!about)refreshStartup();
    view.about=about;view.copied=0;copyUntil=0;
    hover=pressed=focus=-1;
    SetWindowTextW(panel,about?TR("关于芽团  ·  SproutPaw  4.3","About SproutPaw 4.3"):TITLE);
    repaint();
}
static void changeLanguage(void){
    view.english=!view.english;
    setPage(view.about);
    focus=LANG_BTN;
    SetWindowTextW(petWin,PET_TITLE);
    trayIcon(1);saveSettings();
}
static int copyAccount(Str name){
    U64 n=0;while(name[n])n++;
    Handle mem=GlobalAlloc(2,(n+1)*sizeof(U16)); /* GMEM_MOVEABLE */
    if(!mem)return 0;
    U16 *out=(U16*)GlobalLock(mem);
    if(!out){GlobalFree(mem);return 0;}
    for(U64 j=0;j<=n;j++)out[j]=name[j];
    GlobalUnlock(mem);
    int ok=0;
    if(OpenClipboard(panel)){
        if(EmptyClipboard())ok=SetClipboardData(13,mem)!=0; /* CF_UNICODETEXT */
        CloseClipboard();
    }
    if(!ok)GlobalFree(mem);
    return ok;
}
static void openPanel(void){
    setPage(0);
    Point at={0,0};Monitor m={0};m.size=sizeof(m);GetCursorPos(&at);
    Handle h=MonitorFromPoint(at,2);
    if(IsIconic(panel))ShowWindow(panel,9);
    if(GetMonitorInfoW(h,&m))placePanel(m.work,0,0,1,monitorDpi(h));
    ShowWindow(panel,5);SetForegroundWindow(panel);repaint();
}
static void conceal(void){
    if(shown||IsWindowVisible(petWin))ShowWindow(petWin,0);
    shown=0;pet.initialized=0;pet.left=0;
}
static void toggle(void){
    hidden=!hidden;
    if(hidden)conceal();
    else{nextCheck=0;react(&pet,WAVE,nowMillis(),0);}
    repaint();
}
static void choose(int i){
    if(i==START_BTN){toggleStartup();return;}
    if(!enabledOnPage(view,i)&&i!=PLAY_BTN&&i!=QUIET_BTN)return;
    U64 now=nowMillis();
    if(i==LANG_BTN){changeLanguage();return;}
    if(i==ABOUT_BTN||i==BACK_BTN){setPage(i==ABOUT_BTN);return;}
    if(i==WECHAT_BTN||i==REDNOTE_BTN){
        Str name=i==WECHAT_BTN?W("景同志"):W("景同学");
        if(copyAccount(name)){
            view.copied=i;copyUntil=now+1450;repaint();
        }else{
            view.copied=0;repaint();
            MessageBoxW(panel,TR("剪贴板暂时不可用，请重试。","Clipboard unavailable. Please try again."),TITLE,0x30);
        }
        return;
    }
    if(i<SIZE_BTN){
        cfg.coat=i;play(&preview,LOVE,now,0);
        react(&pet,LOVE,now,0);
    }else if(i<SPEED_BTN){cfg.size=i-SIZE_BTN;pet.initialized=0;}
    else if(i<QUIET_BTN)cfg.speed=i-SPEED_BTN;
    else if(i==QUIET_BTN){cfg.quiet=!cfg.quiet;nextCheck=0;}
    else if(i==PLAY_BTN){
        static const int tricks[]={ROLL,STRETCH,KNEAD,YAWN,PEEK,WAVE,TAP,HOP,LOVE};
        if(performing(&preview,now)&&(preview.pose==HOP||preview.pose==ROLL))return;
        int pose=tricks[previewIndex];
        previewIndex=(previewIndex+1)%(int)(sizeof(tricks)/sizeof(tricks[0]));
        play(&preview,pose,now,0);react(&pet,pose,now,0);
    }else if(i==HIDE_BTN)toggle();
    else if(i==EXIT_BTN){PostQuitMessage(0);return;}
    if(i<=QUIET_BTN)saveSettings();
    repaint();
}
/* The mouse packet can precede the shell's foreground/z-order change.
   Recheck on the next frame and once more after the menu has gone away. */
static void menuClosed(U64 now){
    nextCheck=nextRaise=0;
    raiseAgain=now+120;
    settleUntil=now+420;
}
static void popup(void){
    refreshStartup();
    Handle menu=CreatePopupMenu();
    if(!menu)return;
    Point pt={0,0};GetCursorPos(&pt);
    AppendMenuW(menu,0,1,TR("打开芽团设置","Settings"));
    AppendMenuW(menu,0,2,hidden?TR("显示芽团","Show cat"):TR("隐藏芽团","Hide cat"));
    AppendMenuW(menu,0,3,TR("逗一逗","Play"));
    AppendMenuW(menu,0x800,0,0);
    AppendMenuW(menu,cfg.quiet?8:0,4,TR("全屏时自动隐藏","Hide in full screen"));
    Str launchText=TR("登录 Windows 时自动启动","Start when I sign in to Windows");
    if(view.startup==START_MOVED)launchText=TR("登录时自动启动（旧路径）","Start at sign-in (old path)");
    if(view.startup==START_UNAVAILABLE)launchText=TR("登录时自动启动（暂不可用）","Start at sign-in (unavailable)");
    AppendMenuW(menu,(view.startup==START_ON||view.startup==START_MOVED)?8:0,8,launchText);
    AppendMenuW(menu,0,6,TR("关于芽团","About SproutPaw"));
    AppendMenuW(menu,0,7,TR("English","中文"));
    AppendMenuW(menu,0x800,0,0);AppendMenuW(menu,0,5,TR("退出芽团","Quit SproutPaw"));
    SetForegroundWindow(panel);
    int item=TrackPopupMenu(menu,0x102,pt.x,pt.y,0,panel,0);
    DestroyMenu(menu);PostMessageW(panel,0,0,0);
    menuClosed(nowMillis());
    if(item==1)openPanel();
    if(item==2)toggle();
    if(item==3){if(hidden)toggle();choose(PLAY_BTN);}
    if(item==4)choose(QUIET_BTN);
    if(item==5)PostQuitMessage(0);
    if(item==6){openPanel();setPage(1);}
    if(item==7)changeLanguage();
    if(item==8)choose(START_BTN);
}
/* A maximized window can extend past the monitor by its invisible frame.
   Only a borderless foreground application's *client area* counts. */
static Handle fullScreen(void){
    Handle fg=GetForegroundWindow();
    if(!fg||fg==panel||fg==petWin||!IsWindowVisible(fg)||IsIconic(fg)||IsZoomed(fg))return 0;
    if((GetWindowLongW(fg,-16)&0x00c00000)==0x00c00000)return 0; /* WS_CAPTION */
    /* Tool, click-through and no-activate surfaces are not fullscreen apps. */
    if(GetWindowLongW(fg,-20)&(0x80|0x20|0x08000000))return 0;
    Rect r,m=area.screen;
    Point origin={0,0};
    if(!GetClientRect(fg,&r)||!ClientToScreen(fg,&origin))return 0;
    if(mag(origin.x-m.l)>1||mag(origin.y-m.t)>1||
       mag(origin.x+r.r-m.r)>1||mag(origin.y+r.b-m.b)>1)return 0;
    U16 name[96]={0};
    if(!GetClassNameW(fg,name,96)||equals(name,W("Progman"))||equals(name,W("WorkerW"))||
       equals(name,W("Shell_TrayWnd"))||equals(name,W("Shell_SecondaryTrayWnd"))||
       equals(name,W("#32768"))||equals(name,W("tooltips_class32")))return 0;
    return fg;
}
static Handle candidate;
static U64 candidateAt;
static void checkFullscreen(U64 now,int changed){
    Handle fg=cfg.quiet?fullScreen():0;
    /* A menu can leave its screen-sized owner in the foreground. Never
       start a new pause during menu tracking or dismissal. Keep an existing
       pause for the same fullscreen application on the same monitor. */
    if(fg&&(changed||!paused||fg!=candidate)){
        GuiThread gui={0};gui.size=sizeof(gui);
        if(now<settleUntil||(GetGUIThreadInfo(0,&gui)&&
           ((gui.flags&0x1c)||gui.menuOwner)))fg=0;
    }
    if(changed||fg!=candidate){
        candidate=fg;candidateAt=now;
    }
    /* Ignore transient covers when dragging or switching windows. */
    paused=fg&&now-candidateAt>=180;
    nextCheck=now+(fg?100:200);
}
static int abovePanel(Point pt);
static void trackButtons(U16 flags,U64 now){
    if(flags&12){ /* right down/up, including a missed initial press */
        contextUntil=now+30000;
        settleUntil=now+420;
        nextCheck=0;
    }
    if((flags&3)&&now<contextUntil){
        closingMenu=1;
        contextUntil=0;
        menuClosed(now);
    }
    if(flags&2){
        pet.left=0;
        if(closingMenu){closingMenu=0;menuClosed(now);}
    }
}
static void mouseInput(Handle data){
    Input in;U32 bytes=sizeof(in);
    if(GetRawInputData(data,0x10000003,&in,&bytes,24)!=sizeof(in)||in.type!=0)return;
    U16 flags=in.buttons;
    if(!flags)return;
    U64 now=nowMillis();
    trackButtons(flags,now);
    Point pt;
    int wheel=(flags&0xc00)&&in.wheel!=0&&!(GetAsyncKeyState(VK_CTRL)&0x8000);
    if(GetCursorPos(&pt)&&abovePanel(pt)){
        if(wheel)play(&preview,ROLL,now,in.wheel<0);
        return;
    }
    if(hidden||paused)return;
    if((flags&1)&&GetCursorPos(&pt))press(&pet,pt,now,(GetAsyncKeyState(VK_CTRL)&0x8000)!=0);
    if(flags&4)react(&pet,WAVE,now,0);
    if(flags&16)react(&pet,HOP,now,0);
    if(wheel)react(&pet,ROLL,now,in.wheel<0);
}
static void setDelay(int ms){
    if(ms!=timerDelay&&SetTimer(panel,1,(U32)ms,0))timerDelay=ms;
}
static int abovePanel(Point pt){
    if(!IsWindowVisible(panel)||IsIconic(panel))return 0;
    Rect r;
    if(!GetWindowRect(panel,&r)||pt.x<r.l||pt.x>=r.r||pt.y<r.t||pt.y>=r.b)return 0;
    Handle top=WindowFromPoint(pt);
    return top==panel||(top==petWin&&GetForegroundWindow()==panel);
}
/* Keep following along the near side while the pointer operates the panel.
   A covered panel in the background must have no influence on the cat. */
static int dock;
static Rect followArea(Point pt,int box,int over){
    Rect work=area.work,r;
    if(!over||!GetWindowRect(panel,&r)){dock=0;return work;}
    int gap=scale(5,dpi);
    int left=r.l-gap-work.l>=box,right=work.r-r.r-gap>=box;
    if(!dock||(dock<0&&!left)||(dock>0&&!right)){
        float x=pet.initialized?pet.x:(float)pt.x;
        dock=left&&(!right||x<(r.l+r.r)*.5f)?-1:right?1:0;
    }
    if(dock<0)work.r=r.l-gap;
    else if(dock>0)work.l=r.r+gap;
    else if(r.t-gap-work.t>=box)work.b=r.t-gap;
    else if(work.b-r.b-gap>=box)work.t=r.b+gap;
    return work;
}
static int misses;
static void retryFrame(void){
    /* Keep the most recent successfully presented frame visible. */
    if(++misses>=3){
        release(&petCanvas);
        nextCheck=nextRaise=0;pet.initialized=0;
        misses=0;
    }
    setDelay(32);
}
static void tick(void){
    U64 now=nowMillis();
    int panelOpen=IsWindowVisible(panel)&&!IsIconic(panel);
    int demo=panelOpen&&performing(&preview,now);
    if(view.copied&&now>=copyUntil){view.copied=0;repaint();}
    if(panelOpen&&(demo||now-lastPreview>=32)){
        continueRoll(&preview,now);
        demoPose(&previewPose,&preview,now,low(65.f,(float)(now-lastPreview))*.001f);
        lastPreview=now;
        InvalidateRect(panel,0,0);
    }
    if(!hasTray&&now>=nextTrayTry)trayIcon(1);
    if(hidden){conceal();setDelay(demo?15:panelOpen?32:180);return;}
    Point pt;
    if(!GetCursorPos(&pt)){retryFrame();return;}
    int down=!!(GetAsyncKeyState(VK_LEFT_BUTTON)&0x8000);
    int newPress=down&&!prevLeft;
    if(!rawInput){
        int right=!!(GetAsyncKeyState(VK_RIGHT_BUTTON)&0x8000);
        U16 flags=(right!=prevRight?(right?4:8):0)|(down!=prevLeft?(down?1:2):0);
        trackButtons(flags,now);
        if(right&&!prevRight&&!paused&&!abovePanel(pt))react(&pet,WAVE,now,0);
        prevRight=right;
    }
    prevLeft=down;
    Handle h=MonitorFromPoint(pt,2);
    if(h!=monitor||now>=nextCheck){
        Monitor m={0};m.size=sizeof(m);
        if(!h||!GetMonitorInfoW(h,&m)||m.work.r<=m.work.l||m.work.b<=m.work.t){
            retryFrame();return;
        }
        int newDpi=monitorDpi(h);
        int changed=h!=monitor||dpi!=newDpi;
        if(changed){
            /* Do not integrate a path through an unmapped gap between screens. */
            pet.initialized=0;pet.reversals=pet.pushed=pet.lastDir=0;
            nextRaise=0;dock=0;
        }
        area=m;monitor=h;dpi=newDpi;
        checkFullscreen(now,changed);
    }
    if(paused){conceal();setDelay(demo?15:panelOpen?32:100);return;}
    int over=panelOpen&&abovePanel(pt);
    if(!rawInput&&newPress&&!over)press(&pet,pt,now,(GetAsyncKeyState(VK_CTRL)&0x8000)!=0);
    if(!down&&now-pet.pressed>60)pet.left=0;
    if(!down&&now>=settleUntil)closingMenu=0;
    int box=min(boxSize(cfg.size,dpi),min(area.work.r-area.work.l,area.work.b-area.work.t));
    if(box<8){retryFrame();return;}
    Rect work=followArea(pt,box,over);
    advance(&pet,cfg,pt,work,box,dpi,now);
    if(!allocate(&petCanvas,box,box)){retryFrame();return;}
    drawKitten(petCanvas.surface,cfg.coat,&pet.pose,0,pet.x-nearest(pet.x)-(box&1)*.5f,pet.y-nearest(pet.y)-(box&1)*.5f);
    Point pos={nearest(pet.x)-box/2,nearest(pet.y)-box/2},size={box,box},src={0,0};
    Blend blend={0,0,255,1};
    if(IsIconic(petWin)){
        ShowWindow(petWin,4); /* SW_SHOWNOACTIVATE, before applying the new position */
        nextRaise=0;
    }
    if(!UpdateLayeredWindow(petWin,0,&pos,&size,petCanvas.dc,&src,0,&blend,2)){
        retryFrame();return;
    }
    misses=0;
    if(raiseAgain&&now>=raiseAgain){nextRaise=0;raiseAgain=0;}
    if(!shown||!IsWindowVisible(petWin)||now>=nextRaise||
       !(GetWindowLongW(petWin,-20)&8)){ /* WS_EX_TOPMOST */
        shown=!!SetWindowPos(petWin,TOPMOST,0,0,0,0,0x53);
        if(!shown&&!IsWindowVisible(petWin))ShowWindow(petWin,8); /* SW_SHOWNA */
        nextRaise=now+1000;
    }
    U64 idle=now-pet.active;
    setDelay(demo||pet.running||performing(&pet.action,now)||idle<1350?15:idle<11200||panelOpen?24:60);
}
static I64 overlayProc(Handle win,U32 msg,U64 wp,I64 lp){
    if(msg==0x84)return -1; /* HTTRANSPARENT */
    if(msg==0x21)return 3;  /* MA_NOACTIVATE */
    if(msg==0x14)return 1;
    return DefWindowProcW(win,msg,wp,lp);
}
static I64 settingsProc(Handle win,U32 msg,U64 wp,I64 lp){
    if(taskbar&&msg==taskbar){trayIcon(1);return 0;}
    switch(msg){
    case 0x06:if((wp&65535)&&panel)refreshStartup();break; /* WM_ACTIVATE */
    case 0x10: /* closing the panel leaves the tray companion running */
        if(hasTray)ShowWindow(win,0);
        else PostQuitMessage(0);
        return 0;
    case 0x14:return 1;
    case 0x0f:{
        Paint ps;Handle dc=BeginPaint(win,&ps);
        int w=scale(PANEL_W,panelDpi),h=scale(PANEL_H,panelDpi);
        if(allocate(&canvas,w,h)){
            panelRender(canvas.surface,panelDpi,cfg,hidden,hasHotkey,&previewPose,hover,focus,dirty,view);
            dirty=0;
            BitBlt(dc,0,0,w,h,canvas.dc,0,0,0xcc0020);
        }
        EndPaint(win,&ps);return 0;
    }
    case 0x100:
        if(wp==27){if(view.about)setPage(0);else PostMessageW(win,0x10,0,0);return 0;}
        if(wp==9||wp==37||wp==39||wp==38||wp==40){
            int back=wp==37||wp==38||(wp==9&&(GetAsyncKeyState(16)&0x8000));
            focus=keyboardStep(view,focus,back);
            repaint();return 0;
        }
        if((wp==13||wp==32)&&focus>=0&&!(lp&(1LL<<30)))choose(focus);
        return 0;
    case 0x20a:
        if(!rawInput&&!(wp&8))play(&preview,ROLL,nowMillis(),(short)(wp>>16)<0);
        return 0;
    case 0x200:{
        int i=hit(lp);
        if(hover!=i){
            hover=i;Tracker t={sizeof(t),2,win,0};TrackMouseEvent(&t);
            repaint();
        }
        SetCursor(i>=0?hand:arrow);return 0;
    }
    case 0x20:
        if((lp&65535)==1){SetCursor(hover>=0?hand:arrow);return 1;}
        break;
    case 0x2a3:hover=-1;repaint();return 0;
    case 0x201:focus=-1;pressed=hit(lp);SetCapture(win);repaint();return 0;
    case 0x202:{
        int i=pressed;pressed=-1;ReleaseCapture();
        if(i>=0&&i==hit(lp))choose(i);
        return 0;
    }
    case 0x215:pressed=-1;return 0;
    case 0x2e0:{
        if(!panel)break;
        Rect r=*(Rect*)lp;Monitor m={0};m.size=sizeof(m);
        Point at={(r.l+r.r)/2,(r.t+r.b)/2};
        if(GetMonitorInfoW(MonitorFromPoint(at,2),&m))placePanel(m.work,r.l,r.t,0,(int)(wp&65535));
        return 0;
    }
    case 0x1a:nextCheck=0;if(panel)refreshStartup();return 0; /* work area changed */
    case 0x7e:monitor=0;nextCheck=0;pet.initialized=0;return 0;
    case 0x113:if(wp==1)tick();return 0;
    case 0x312:if(wp==1)toggle();return 0;
    case WM_INPUT:
        mouseInput((Handle)lp);
        break; /* DefWindowProc frees foreground raw input. */
    case WM_TRAY:
        if(wp==NOTIFY_ID){
            if(lp==0x202||lp==0x400||lp==0x401)openPanel();
            else if(lp==0x205||lp==0x7b)popup();
        }
        return 0;
    case WM_OPEN:openPanel();return 0;
    }
    return DefWindowProcW(win,msg,wp,lp);
}
static void shutdown(void){
    if(panel){
        KillTimer(panel,1);
        if(hasTray)trayIcon(0);
        if(hasHotkey)UnregisterHotKey(panel,1);
    }
    if(petWin)DestroyWindow(petWin);
    if(panel)DestroyWindow(panel);
    release(&petCanvas);release(&canvas);
    if(lock)CloseHandle(lock);
}
static int launch(void){
    int byLogin=loginInvocation(GetCommandLineW());
    QueryPerformanceFrequency(&clockHz);
    lock=CreateMutexW(0,0,W("Local\\SproutPaw.Window.4"));
    if(lock&&GetLastError()==183){
        Handle other=FindWindowW(PANEL_ID,0);
        if(other&&!byLogin)PostMessageW(other,WM_OPEN,0,0);
        return 0;
    }
    int first=readSettings();
    module=GetModuleHandleW(0);
    Handle res=FindResourceW(module,ID(101),ID(10));
    if(!res)return 1;
    artSize=SizeofResource(module,res);art=(const U8*)LockResource(LoadResource(module,res));
    if(!unpack(&bg,bgPixels,4*PANEL_W*PANEL_H,BACKGROUND))return 1;
    appIcon=LoadImageW(module,ID(1),1,32,32,0x8000);
    if(!appIcon)appIcon=LoadImageW(0,ID(32512),1,0,0,0x8040);
    arrow=LoadCursorW(0,ID(32512));hand=LoadCursorW(0,ID(32649));
    Class wc={0};wc.module=module;wc.icon=appIcon;wc.cursor=arrow;
    wc.proc=settingsProc;wc.name=PANEL_ID;
    if(!RegisterClassW(&wc))return 2;
    wc.proc=overlayProc;wc.name=PET_ID;
    if(!RegisterClassW(&wc))return 2;
    panel=CreateWindowExW(0,PANEL_ID,TITLE,PANEL_STYLE,0,0,PANEL_W+24,PANEL_H+46,0,0,module,0);
    if(!panel)return 2;
    petWin=CreateWindowExW(OVERLAY_EX,PET_ID,PET_TITLE,0x80000000u,0,0,1,1,0,0,module,0);
    if(!petWin)return 2;
    taskbar=RegisterWindowMessageW(W("TaskbarCreated"));
    trayIcon(1);
    hasHotkey=!!RegisterHotKey(panel,1,0x4003,'M');
    InputDevice input={1,2,0x100,panel};
    rawInput=RegisterRawInputDevices(&input,1,sizeof(input));
    if((first&&!byLogin)||!hasTray)openPanel();
    if(first)saveSettings();
    react(&pet,WAVE,nowMillis(),0);
    setDelay(15);
    if(!timerDelay)return 3;
    tick();
    Message m;
    while(GetMessageW(&m,0,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}
    return 0;
}
static int run(void){
    int status=launch();
    if(status)MessageBoxW(0,status==1?TR("无法读取角色资源，请检查程序文件是否完整。","Cannot read resources. Check the application file."):
      TR("未能创建桌面窗口，请在 Windows 桌面会话中重新打开。","Could not create a window. Start SproutPaw in a Windows desktop session."),TITLE,0x10);
    shutdown();return status;
}
#ifdef _MSC_VER
int __stdcall wWinMain(Handle instance,Handle prev,U16 *args,int show){
    (void)instance;(void)prev;(void)args;(void)show;
    return run();
}
#else
void entry(void){ExitProcess((U32)run());}
#endif
