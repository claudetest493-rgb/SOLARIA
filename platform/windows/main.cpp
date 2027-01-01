#define UNICODE
#define _UNICODE
#include <windows.h>
#include <string>
#include <cmath>
#include "game_world.hpp"

static solaria::GameWorld world;
static void ellipse(HDC dc,int x,int y,int rx,int ry,COLORREF color){
    HBRUSH b=CreateSolidBrush(color); HGDIOBJ old=SelectObject(dc,b);
    Ellipse(dc,x-rx,y-ry,x+rx,y+ry); SelectObject(dc,old); DeleteObject(b);
}
static LRESULT CALLBACK WindowProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_PAINT:{
        PAINTSTRUCT ps{}; HDC dc=BeginPaint(hwnd,&ps); RECT r{}; GetClientRect(hwnd,&r);
        const float daylight=.5f+.5f*std::sin(world.dayPhase()*6.28318f);
        const int skyBlue=static_cast<int>(105+90*daylight);
        HBRUSH sky=CreateSolidBrush(RGB(45+40*daylight,105+55*daylight,skyBlue)); FillRect(dc,&r,sky); DeleteObject(sky);
        ellipse(dc,r.right-140,110,42,42,RGB(255,220,112));
        RECT ground{0,r.bottom/2,r.right,r.bottom}; HBRUSH grass=CreateSolidBrush(RGB(55,125+int(daylight*35),68)); FillRect(dc,&ground,grass); DeleteObject(grass);
        for(int i=0;i<7;++i){int x=i*r.right/6; ellipse(dc,x,r.bottom/2+25,120,45,RGB(62,139,75));}
        for(const auto& tree:world.trees()){
            const int x=r.right/2+int(tree.position.x*18), y=r.bottom/2+int(tree.position.z*7);
            if(x< -40||x>r.right+40||y<r.bottom/2-20||y>r.bottom+20)continue;
            RECT trunk{x-5,y-32,x+5,y+8}; HBRUSH wood=CreateSolidBrush(RGB(104,67,42));FillRect(dc,&trunk,wood);DeleteObject(wood);
            ellipse(dc,x,y-44,int(24*tree.scale),int(30*tree.scale),RGB(35,105,57));
        }
        for(const auto& c:world.crystals())if(!c.collected){
            int x=r.right/2+int(c.position.x*25),y=r.bottom/2+int(c.position.z*12)-20;
            POINT p[4]={{x,y-13},{x+10,y},{x,y+13},{x-10,y}};
            HBRUSH blue=CreateSolidBrush(RGB(80,225,255));HGDIOBJ old=SelectObject(dc,blue);Polygon(dc,p,4);SelectObject(dc,old);DeleteObject(blue);
        }
        const int px=r.right/2+int(world.player().position.x*18),py=r.bottom/2+int(world.player().position.z*8);
        ellipse(dc,px,py-13,12,12,RGB(255,205,155));
        RECT body{px-10,py,px+10,py+30};HBRUSH coat=CreateSolidBrush(RGB(55,78,190));FillRect(dc,&body,coat);DeleteObject(coat);
        SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(255,255,255));
        const std::wstring title=L"S O L A R I A  |  THE MEADOW";
        TextOutW(dc,28,24,title.c_str(),(int)title.size());
        const std::wstring hint=L"WASD / Arrows: move    Sun Crystals: "+std::to_wstring(world.collectedCount())+L" / 4";
        TextOutW(dc,28,52,hint.c_str(),(int)hint.size());
        const std::wstring quest=world.quest().complete?L"QUEST COMPLETE! The meadow is glowing again.":L"QUEST: Find the four lost sun crystals.";
        TextOutW(dc,28,80,quest.c_str(),(int)quest.size());
        EndPaint(hwnd,&ps);return 0;
    }
    case WM_KEYDOWN:
        if(wp==VK_ESCAPE){DestroyWindow(hwnd);return 0;}
        if(wp=='W'||wp==VK_UP)world.movePlayer(1,0,.12f);
        if(wp=='S'||wp==VK_DOWN)world.movePlayer(-1,0,.12f);
        if(wp=='A'||wp==VK_LEFT)world.movePlayer(0,-1,.12f);
        if(wp=='D'||wp==VK_RIGHT)world.movePlayer(0,1,.12f);
        InvalidateRect(hwnd,nullptr,FALSE);return 0;
    case WM_TIMER: world.update(0.016f); InvalidateRect(hwnd,nullptr,FALSE); return 0;\n    case WM_DESTROY: KillTimer(hwnd,1); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show){
    const wchar_t CLASS_NAME[]=L"SOLARIA_ENGINELESS_WINDOW";
    WNDCLASSW wc{};wc.lpfnWndProc=WindowProc;wc.hInstance=instance;wc.lpszClassName=CLASS_NAME;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    RegisterClassW(&wc);
    HWND hwnd=CreateWindowExW(0,CLASS_NAME,L"SOLARIA ENGINELESS - The Meadow",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1100,700,nullptr,nullptr,instance,nullptr);
    if(!hwnd)return 1; SetTimer(hwnd,1,16,nullptr); ShowWindow(hwnd,show);
    MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
    return (int)msg.wParam;
}
