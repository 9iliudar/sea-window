#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0a00
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "../Engine.h"
#include "Raster.h"
#include "growth.h"

static const WCHAR className[]=L"SeaWindow.Ocean";
static const WCHAR key[]=L"Software\\SeaWindow";
static const GUID displayState={0x6fe69556,0x704a,0x47a0,{0x8f,0x24,0xc2,0x8d,0x93,0x6f,0xda,0x47}};
enum { TRAY=WM_APP+1, REOPEN, ANIMATE=1 };
enum { GIVE=1, NAP, HORSE, PIN, GLASS, PASS, CORNER, NEXT, PAUSE, TOGGLE, QUIT,
       WIDTH=100, HEIGHT=200 };
static const int ratios[]={1,2,3,5,0},heights[]={144,180,240,320,434,560};
typedef struct { int x,y,w,h; } Box;
typedef struct { Box box; DWORD top,glass,pass,progress; } Settings;
static Settings prefs;
static HWND window;
static NOTIFYICONDATAW tray;
static UINT taskbarCreated;
static BOOL hasTray,hidden,paused,asleep,testing;
static HPOWERNOTIFY power;
static ULONGLONG lastTick;
static struct { POINT point; Box box; int edge; BOOL moving,active; } drag;
static struct { HDC dc; HBITMAP bitmap; HGDIOBJ previous; uint32_t *pixels; int w,h; } surface;

static int clamp(int n,int low,int high){return n>high?high:n<low?low:n;}
static RECT workArea(HMONITOR m){
    MONITORINFO info={.cbSize=sizeof(info)};
    if(!GetMonitorInfoW(m,&info))SystemParametersInfoW(SPI_GETWORKAREA,0,&info.rcWork,0);
    RECT r=info.rcWork;
    InflateRect(&r,-4,-4);
    return r;
}
static HMONITOR nearest(Box b){
    POINT center={b.x+b.w/2,b.y+b.h/2};
    return MonitorFromPoint(center,MONITOR_DEFAULTTONEAREST);
}
static Box fit(Box b){
    RECT r=workArea(nearest(b));
    b.h=clamp(b.h,128,min(780,min(r.bottom-r.top,r.right-r.left)));
    b.w=clamp(b.w,b.h,r.right-r.left);
    b.x=clamp(b.x,r.left,r.right-b.w);
    b.y=clamp(b.y,r.top,r.bottom-b.h);
    return b;
}
static Box corner(void){
    RECT r=workArea(MonitorFromPoint((POINT){0,0},MONITOR_DEFAULTTOPRIMARY));
    return fit((Box){r.right-736,r.bottom-256,720,240});
}
static void loadSettings(void){
    Settings saved;
    DWORD bytes=sizeof(saved);
    prefs=(Settings){.box=corner(),.top=1,.progress=ORIGINAL_GROWTH};
    if(testing || RegGetValueW(HKEY_CURRENT_USER,key,L"State1",RRF_RT_REG_BINARY,NULL,&saved,&bytes)
            !=ERROR_SUCCESS || bytes!=sizeof(saved))return;
    if((saved.progress>>24)<=10)prefs.progress=saved.progress;
    prefs.top=!!saved.top; prefs.glass=!!saved.glass; prefs.pass=!!saved.pass;
    Box b=saved.box;
    if(b.w>=128 && b.w<=65536 && b.h>=128 && b.h<=780 &&
       b.x>=-100000 && b.x<=100000 && b.y>=-100000 && b.y<=100000)prefs.box=fit(b);
}
static void saveSettings(void){
    prefs.progress=growth();
    if(!testing)RegSetKeyValueW(HKEY_CURRENT_USER,key,L"State1",REG_BINARY,&prefs,sizeof(prefs));
}

static void freeSurface(void){
    if(surface.previous)SelectObject(surface.dc,surface.previous);
    if(surface.bitmap)DeleteObject(surface.bitmap);
    if(surface.dc)DeleteDC(surface.dc);
    ZeroMemory(&surface,sizeof(surface));
}
static BOOL draw(void){
    Box b=prefs.box;
    if(b.w!=surface.w || b.h!=surface.h){
        freeSurface();
        BITMAPINFO info={.bmiHeader={.biSize=sizeof(BITMAPINFOHEADER),.biWidth=b.w,
            .biHeight=-b.h,.biPlanes=1,.biBitCount=32,.biCompression=BI_RGB}};
        surface.dc=CreateCompatibleDC(NULL);
        surface.bitmap=CreateDIBSection(surface.dc,&info,DIB_RGB_COLORS,(void**)&surface.pixels,NULL,0);
        if(!surface.dc || !surface.bitmap){freeSurface();return FALSE;}
        surface.previous=SelectObject(surface.dc,surface.bitmap);
        if(!surface.previous){freeSurface();return FALSE;}
        surface.w=b.w;surface.h=b.h;
        setOceanAspect((double)b.w/b.h);
    }
    renderFrame(surface.pixels,b.w,b.h,prefs.glass,prefs.pass);
    BLENDFUNCTION blend={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    POINT origin={0,0},pos={b.x,b.y};
    SIZE size={b.w,b.h};
    return UpdateLayeredWindow(window,NULL,&pos,&size,surface.dc,&origin,0,&blend,ULW_ALPHA);
}
static void schedule(void){
    KillTimer(window,ANIMATE);
    if(!hidden && !paused && !asleep && !testing){
        lastTick=GetTickCount64();
        SetTimer(window,ANIMATE,40,NULL);
    }
}
static void updateClickThrough(BOOL trayAvailable){
    if(!trayAvailable)prefs.pass=FALSE;
    LONG_PTR ex=GetWindowLongPtrW(window,GWL_EXSTYLE);
    SetWindowLongPtrW(window,GWL_EXSTYLE,prefs.pass?ex|WS_EX_TRANSPARENT:ex&~WS_EX_TRANSPARENT);
}
static void applyOptions(void){
    updateClickThrough(hasTray);
    SetWindowPos(window,prefs.top?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,
                 SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOMOVE|SWP_FRAMECHANGED);
}
static void show(BOOL visible){
    hidden=!visible && hasTray;
    if(!hidden)draw();
    ShowWindow(window,hidden?SW_HIDE:SW_SHOWNOACTIVATE);
    schedule();
}
static void resize(int w,int h){
    Box b=prefs.box;
    RECT r=workArea(nearest(b));
    int right=b.x+b.w,bottom=b.y+b.h;
    if(r.right-right<24)b.x=right-w;
    else if(b.x-r.left>=24)b.x+=(b.w-w)/2;
    b.y+=r.bottom-bottom<24?b.h-h:(b.h-h)/2;
    b.h=h;
    // Clamp to the original monitor before recomputing the nearest one.
    b.w=clamp(w,h,r.right-r.left);
    b.x=clamp(b.x,r.left,r.right-b.w);
    b.y=clamp(b.y,r.top,r.bottom-h);
    prefs.box=fit(b);
}
typedef struct { HMONITOR first,current,next; BOOL found; } Screens;
static BOOL CALLBACK enumerate(HMONITOR m,HDC dc,LPRECT r,LPARAM data){
    Screens *s=(Screens*)data;
    if(!s->first)s->first=m;
    if(s->found){s->next=m;return FALSE;}
    s->found=(m==s->current);
    return TRUE;
}
static void nextScreen(void){
    Box b=prefs.box;
    Screens screens={.current=nearest(b)};
    EnumDisplayMonitors(NULL,NULL,enumerate,(LPARAM)&screens);
    RECT old=workArea(screens.current),r=workArea(screens.next?screens.next:screens.first);
    if(b.w>=old.right-old.left)b.w=r.right-r.left;
    b.w=min(b.w,r.right-r.left); b.h=min(b.h,r.bottom-r.top);
    b.x=max(r.left,r.right-b.w-16); b.y=max(r.top,r.bottom-b.h-16);
    prefs.box=fit(b);
}

// The engine uses a 217-unit-high ocean; zero is reserved for menu feeding.
static unsigned feedPosition(int x,int height){
    return (unsigned)max(1,x*217/height);
}
static void give(unsigned position){
    paused=FALSE;
    feed(position);
    show(TRUE);
}

static void action(UINT cmd){
    Box b=prefs.box;
    if(cmd>=WIDTH && cmd<WIDTH+ARRAYSIZE(ratios)){
        RECT r=workArea(nearest(b));
        int ratio=ratios[cmd-WIDTH];
        resize(ratio?ratio*b.h:r.right-r.left,b.h);
    }else if(cmd>=HEIGHT && cmd<HEIGHT+ARRAYSIZE(heights)){
        int h=heights[cmd-HEIGHT];
        resize(MulDiv(b.w,h,b.h),h);
    }else switch(cmd){
        case GIVE: give(0);return;
        case NAP: case HORSE:
            if(cmd==NAP)request_ambush();
            else call_horse();
            paused=FALSE;show(TRUE);return;
        case PAUSE: paused=!paused;schedule();return;
        case TOGGLE: show(hidden);return;
        case PIN: prefs.top=!prefs.top;break;
        case GLASS: prefs.glass=!prefs.glass;break;
        case PASS: prefs.pass=!prefs.pass;break;
        case NEXT: nextScreen();break;
        case CORNER: prefs.box=corner();prefs.pass=FALSE;hidden=FALSE;break;
        case QUIT: DestroyWindow(window);return;
        default:return;
    }
    applyOptions();show(!hidden);saveSettings();
}

static HMENU visitorsMenu(void){
    HMENU visitors=CreatePopupMenu();
    Sighting list[MAX_SIGHTINGS];
    int count=sightings(list);
    for(int i=0;i<count;i++){
        Sighting s=list[i];
        WCHAR name[64],behavior[96],line[180];
        if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.name,-1,name,ARRAYSIZE(name)) ||
           !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.behavior,-1,behavior,ARRAYSIZE(behavior)))continue;
        if(s.count>1)swprintf(line,ARRAYSIZE(line),L"%ls × %d   ·   %ls",name,s.count,behavior);
        else swprintf(line,ARRAYSIZE(line),L"%ls   ·   %ls",name,behavior);
        AppendMenuW(visitors,MF_GRAYED,0,line);
    }
    if(GetMenuItemCount(visitors)==0)AppendMenuW(visitors,MF_GRAYED,0,L"等待下一位访客");
    return visitors;
}

static const WCHAR *moodText(int mood){
    static const WCHAR *moods[]={L"漫步中",L"装睡中",L"偷看小鱼",L"出钳了",L"抓到了",
        L"扑空了",L"躲避中",L"挥钳中",L"海马点头",L"翻沙觅食",L"清理眼柄",L"试探珍珠贝",
        L"被贝壳吓了一跳",L"伸钳接星星",L"谁抢了我的星星",L"盯着猎物",L"玩泡泡",L"探头张望"};
    return (unsigned)mood<ARRAYSIZE(moods)?moods[mood]:NULL;
}
static void menu(POINT pt){
    HMENU root=CreatePopupMenu(),width=CreatePopupMenu(),height=CreatePopupMenu();
    WCHAR text[96];
    unsigned g=growth();
    Box b=prefs.box;
    RECT r=workArea(nearest(b));
    const WCHAR *mood=moodText(display_mood());
    swprintf(text,96,L"海窗 · %ls   |   %u 顿 · 捕猎经验 %u/10",
             paused||hidden||!mood?L"休息中":mood,g&0xffffff,g>>24);
    AppendMenuW(root,MF_GRAYED,0,text);
    AppendMenuW(root,MF_SEPARATOR,0,NULL);
    AppendMenuW(root,MF_POPUP,(UINT_PTR)visitorsMenu(),L"此刻的海窗");
    AppendMenuW(root,0,GIVE,L"投喂一颗星");
    AppendMenuW(root,0,NAP,L"装睡伏击");
    AppendMenuW(root,0,HORSE,L"唤海马");
    AppendMenuW(root,MF_SEPARATOR,0,NULL);
    for(unsigned i=0;i<ARRAYSIZE(ratios);i++){
        int n=ratios[i],w=n?b.h*n:r.right-r.left;
        swprintf(text,96,L"%d : 1",n);
        AppendMenuW(width,b.w==w?MF_CHECKED:0,WIDTH+i,n?text:L"铺满屏宽");
    }
    for(unsigned i=0;i<ARRAYSIZE(heights);i++){
        swprintf(text,96,L"%d px",heights[i]);
        AppendMenuW(height,b.h==heights[i]?MF_CHECKED:0,HEIGHT+i,text);
    }
    AppendMenuW(root,MF_POPUP,(UINT_PTR)width,L"横向视野");
    AppendMenuW(root,MF_POPUP,(UINT_PTR)height,L"浮窗高度");
    if(GetSystemMetrics(SM_CMONITORS)>1)AppendMenuW(root,0,NEXT,L"移到另一块屏幕");
    AppendMenuW(root,prefs.top?MF_CHECKED:0,PIN,L"保持置顶");
    AppendMenuW(root,prefs.glass?MF_CHECKED:0,GLASS,L"透明背景");
    AppendMenuW(root,!hasTray?MF_GRAYED:prefs.pass?MF_CHECKED:0,PASS,L"鼠标穿透");
    AppendMenuW(root,0,CORNER,L"移回右下角");
    AppendMenuW(root,MF_SEPARATOR,0,NULL);
    if(!hidden)AppendMenuW(root,0,PAUSE,paused?L"继续游动":L"暂停游动");
    if(hasTray)AppendMenuW(root,0,TOGGLE,hidden?L"显示海窗":L"隐藏海窗");
    AppendMenuW(root,MF_SEPARATOR,0,NULL);
    AppendMenuW(root,0,QUIT,L"退出海窗");
    SetForegroundWindow(window);
    UINT cmd=TrackPopupMenu(root,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,window,NULL);
    PostMessageW(window,WM_NULL,0,0);
    DestroyMenu(root);
    action(cmd);
}

static int hit(POINT p){
    Box b=prefs.box;
    if(p.x>=b.w-23 && p.y>=b.h-23)return 2;
    return p.x<12?-1:p.x>=b.w-12?1:0;
}
static void dragTo(POINT pt){
    Box b=drag.box;
    int dx=pt.x-drag.point.x,dy=pt.y-drag.point.y;
    if(!drag.moving && abs(dx)<3 && abs(dy)<3)return;
    drag.moving=TRUE;
    if(drag.edge){
        RECT r=workArea(nearest(b));
        if(drag.edge==2){
            int dh=MulDiv(dx,b.h,b.w);
            int limit=min(780,min(r.bottom-b.y,MulDiv(r.right-b.x,b.h,b.w)));
            int h=clamp(b.h+(abs(dh)>abs(dy)?dh:dy),128,limit);
            b.w=MulDiv(h,b.w,b.h);b.h=h;
        }else{
            int right=b.x+b.w;
            int limit=drag.edge<0?right-r.left:r.right-b.x;
            b.w=clamp(b.w+drag.edge*dx,b.h,limit);
            if(drag.edge<0)b.x=right-b.w;
        }
        prefs.box=fit(b); draw();
    }else{
        b.x+=dx;b.y+=dy;
        prefs.box=b;
        SetWindowPos(window,NULL,b.x,b.y,0,0,SWP_NOZORDER|SWP_NOSIZE|SWP_NOACTIVATE);
    }
}
static void recover(void){
    prefs.pass=FALSE;
    prefs.box=fit(prefs.box);
    applyOptions();show(TRUE);saveSettings();
}
static LRESULT CALLBACK handle(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    if(!window)return DefWindowProcW(hwnd,msg,wp,lp);
    POINT pt;
    switch(msg){
        case WM_TIMER:
            if(wp==ANIMATE && !asleep && !hidden && !paused){
                ULONGLONG now=GetTickCount64();
                int steps=(int)(min(now-lastTick,120)+20)/40;
                lastTick=now;advanceOcean(max(1,steps));
                if(prefs.progress!=growth())saveSettings();
                draw();
            }
            return 0;
        case WM_LBUTTONDOWN:
            GetCursorPos(&drag.point);drag.box=prefs.box;
            drag.edge=hit((POINT){GET_X_LPARAM(lp),GET_Y_LPARAM(lp)});
            drag.active=TRUE;drag.moving=FALSE;
            SetCapture(hwnd);return 0;
        case WM_MOUSEMOVE:
            if(drag.active && GetCursorPos(&pt))dragTo(pt);
            return 0;
        case WM_LBUTTONUP:
            if(drag.active){
                drag.active=FALSE;
                ReleaseCapture();
                if(drag.moving){prefs.box=fit(prefs.box);draw();saveSettings();}
                else if(!drag.edge)give(feedPosition(GET_X_LPARAM(lp),prefs.box.h));
            }
            return 0;
        case WM_CAPTURECHANGED:
            if(drag.active){drag.active=FALSE;prefs.box=fit(prefs.box);draw();}
            return 0;
        case WM_SETCURSOR:{
            GetCursorPos(&pt);ScreenToClient(hwnd,&pt);
            int edge=drag.active?drag.edge:hit(pt);
            SetCursor(LoadCursorW(NULL,edge==2?IDC_SIZENWSE:edge?IDC_SIZEWE:IDC_HAND));
            return TRUE;
        }
        case WM_RBUTTONUP:
            GetCursorPos(&pt);menu(pt);return 0;
        case TRAY:
            if(lp==WM_RBUTTONUP || lp==WM_LBUTTONUP){
                GetCursorPos(&pt);menu(pt);
            }
            return 0;
        case REOPEN: recover();return 0;
        case WM_DISPLAYCHANGE: case WM_DPICHANGED: case WM_SETTINGCHANGE:
            prefs.box=fit(prefs.box);draw();return 0;
        case WM_POWERBROADCAST:
            if(wp==PBT_POWERSETTINGCHANGE){
                POWERBROADCAST_SETTING *s=(POWERBROADCAST_SETTING*)lp;
                if(IsEqualGUID(&s->PowerSetting,&displayState) && s->DataLength==sizeof(DWORD)){
                    asleep=s->Data[0]==0;
                    schedule();
                }
            }
            return TRUE;
        case WM_QUERYENDSESSION: saveSettings();return TRUE;
        case WM_DESTROY:
            KillTimer(hwnd,ANIMATE);
            if(power)UnregisterPowerSettingNotification(power);
            if(hasTray)Shell_NotifyIconW(NIM_DELETE,&tray);
            saveSettings();freeSurface();releaseMasks();
            PostQuitMessage(0);return 0;
    }
    if(taskbarCreated && msg==taskbarCreated){
        hasTray=Shell_NotifyIconW(NIM_ADD,&tray);
        if(!hasTray)recover();
        return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}

// Exercise a real but hidden layered HWND in Windows CI, without touching
// the user's settings, tray icon or an already running instance.
static int smokeTest(void){
    if(!draw() || !surface.pixels)return 2;
    if(feedPosition(0,240)!=1 || feedPosition(600,240)!=542)return 9;
    for(int i=0;i<18;i++)if(!moodText(i))return 10;
    Sighting list[MAX_SIGHTINGS];
    int count=sightings(list);
    HMENU visitors=visitorsMenu();
    WCHAR line[180];
    BOOL menuOK=count>0 && GetMenuItemCount(visitors)==count &&
        GetMenuStringW(visitors,0,line,ARRAYSIZE(line),MF_BYPOSITION)>0 &&
        wcsstr(line,L" · ")!=NULL;
    DestroyMenu(visitors);
    if(!menuOK)return 11;
    prefs.glass=TRUE;
    resize(360,180);
    if(!draw() || surface.w!=360 || surface.h!=180)return 3;
    if(hit((POINT){1,20})!=-1 || hit((POINT){359,179})!=2)return 4;
    prefs.pass=TRUE;
    updateClickThrough(TRUE);
    if(!(GetWindowLongPtrW(window,GWL_EXSTYLE)&WS_EX_TRANSPARENT) || !draw())return 5;
    updateClickThrough(FALSE);
    if(prefs.pass || (GetWindowLongPtrW(window,GWL_EXSTYLE)&WS_EX_TRANSPARENT))return 6;
    drag.box=prefs.box;drag.edge=1;
    dragTo((POINT){-80,0});
    if(prefs.box.w!=280 || surface.w!=280)return 7;
    drag.box=prefs.box;drag.edge=2;
    dragTo((POINT){0,-36});
    if(prefs.box.h!=144 || prefs.box.w!=224)return 8;
    return 0;
}

int WINAPI WinMain(HINSTANCE instance,HINSTANCE previous,LPSTR args,int mode){
    testing=!strcmp(args,"--self-test");
    if(!testing){
        HWND existing=FindWindowW(className,NULL);
        if(existing){PostMessageW(existing,REOPEN,0,0);return 0;}
    }
    loadSettings();
    beginOcean((unsigned)GetTickCount64()^GetCurrentProcessId(),prefs.progress);
    Box b=prefs.box;
    setOceanAspect((double)b.w/b.h);
    advanceOcean(1);
    HICON icon=LoadIconW(instance,MAKEINTRESOURCEW(101));
    WNDCLASSW wc={.lpfnWndProc=handle,.hInstance=instance,.hIcon=icon,
                  .lpszClassName=testing?L"SeaWindow.Test":className};
    if(!icon || !RegisterClassW(&wc))return 1;
    window=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_LAYERED,wc.lpszClassName,L"海窗",
        WS_POPUP,b.x,b.y,b.w,b.h,NULL,NULL,instance,NULL);
    if(!window)return 1;
    if(testing){
        int code=smokeTest();
        DestroyWindow(window);
        return code;
    }
    taskbarCreated=RegisterWindowMessageW(L"TaskbarCreated");
    tray=(NOTIFYICONDATAW){.cbSize=sizeof(tray),.hWnd=window,.uID=1,
        .uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP,.uCallbackMessage=TRAY,.hIcon=icon,
        .szTip=L"海窗 · 点击管理桌面鱼缸"};
    hasTray=Shell_NotifyIconW(NIM_ADD,&tray);
    power=RegisterPowerSettingNotification(window,&displayState,DEVICE_NOTIFY_WINDOW_HANDLE);
    applyOptions();
    if(!draw()){
        MessageBoxW(NULL,L"无法绘制海窗，请检查显示设置后重试。",L"海窗",MB_ICONERROR);
        DestroyWindow(window);return 1;
    }
    ShowWindow(window,SW_SHOWNOACTIVATE);
    schedule();
    MSG msg;
    while(GetMessageW(&msg,NULL,0,0)>0){
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
