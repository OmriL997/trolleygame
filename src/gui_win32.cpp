#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <algorithm>
#include <chrono>
#include <string>
#include <memory>
#include "game.hpp"
#include "clock.hpp"
#include "speed.hpp"
#include "display.hpp"

namespace {
trolley::Game game;
trolley::GameClock clock_(std::chrono::milliseconds(1000));
trolley::DisplayController display;
std::unique_ptr<Gdiplus::Bitmap> trolleySprite;
std::unique_ptr<Gdiplus::Bitmap> cowSprite;
std::unique_ptr<Gdiplus::Bitmap> lifeSprite;
std::unique_ptr<Gdiplus::Bitmap> collisionSprite;
std::unique_ptr<Gdiplus::Bitmap> gameOverSprite;
using Steady = std::chrono::steady_clock;
Steady::time_point lastUpdate;
constexpr int WIDTH = 760;
constexpr int HEIGHT = 450;
constexpr int TRACK_Y[3] = {205,285,365};
constexpr COLORREF kBackgroundColor = RGB(228,228,224);
constexpr COLORREF kHeaderColor = RGB(41,41,41);
constexpr COLORREF kTextColor = RGB(48,48,48);
constexpr COLORREF kTrackColor = RGB(96,96,96);
constexpr COLORREF kTieColor = RGB(160,160,160);

void fill(HDC dc, RECT r, COLORREF color) {
    HBRUSH b = CreateSolidBrush(color); FillRect(dc, &r, b); DeleteObject(b);
}
void line(HDC dc, int x1, int y1, int x2, int y2, int width, COLORREF color) {
    HPEN pen = CreatePen(PS_SOLID, width, color);
    HGDIOBJ old = SelectObject(dc, pen);
    MoveToEx(dc,x1,y1,nullptr); LineTo(dc,x2,y2);
    SelectObject(dc,old); DeleteObject(pen);
}
void drawObstacle(HDC dc, int x, int y) {
    // Main rectangle
    fill(dc, {x,y-30,x+56,y+30}, RGB(135,66,48));
    // Diagonal lines
    line(dc,x+8,y-21,x+48,y+21,5,RGB(246,225,193));
    line(dc,x+48,y-21,x+8,y+21,5,RGB(246,225,193));
}
void drawTrolley(HDC dc, Gdiplus::Bitmap* sprite, int x, int y, int width, int height) {
    const COLORREF body = RGB(43,62,53);
    fill(dc, {x,y,x+91,y+40}, body); // Main body
    fill(dc, {x+18,y-20,x+58,y}, body); // Cabin
    fill(dc, {x+62,y-12,x+70,y}, body); // Chimney
    fill(dc, {x+30,y-15,x+49,y-3}, // Window
         RGB(211,213,177));
    // Wheels
    HBRUSH brush = CreateSolidBrush(body);
    HGDIOBJ old = SelectObject(dc, brush);
    Ellipse(dc,x+11,y+35,x+31,y+54);
    Ellipse(dc,x+62,y+35,x+82,y+54);
    SelectObject(dc, old);
    DeleteObject(brush);
}
void drawSprite(HDC dc,Gdiplus::Bitmap* sprite,int x, int y,int width, int height) {
    if (!sprite) {
        return;
    }
    Gdiplus::Graphics graphics(dc);
    graphics.SetInterpolationMode(
        Gdiplus::InterpolationModeHighQualityBicubic
    );
    Gdiplus::Status status = graphics.DrawImage(sprite,Gdiplus::Rect(x, y, width, height));
    if (status != Gdiplus::Ok) {
        OutputDebugStringW(L"Sprite drawing failed!\n");
    }
}
void label(HDC dc, int x, int y, const std::wstring& str, int size, COLORREF color, bool bold=false) {
    HFONT f = CreateFontW(-size,0,0,0,bold ? FW_BOLD : FW_NORMAL,FALSE, FALSE, FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"WickedMouse");
    HGDIOBJ old=SelectObject(dc,f); SetBkMode(dc,TRANSPARENT); SetTextColor(dc,color);
    TextOutW(dc,x,y,str.c_str(),static_cast<int>(str.size()));
    SelectObject(dc,old); DeleteObject(f);
}
void paintScene(HDC dc, int w, int h) {
    const auto snap=game.snapshot();
    fill(dc, {0, 0, w, h}, kBackgroundColor);
    fill(dc, {0, 0, w, 83}, kHeaderColor);
    // Header text
    label(dc,30,18,L"TROLLEY TROUBLES",30,RGB(245,245,240),false);
    label(dc,30,85,L"SCORE " + std::to_wstring(snap.score),20,RGB(49,49,40),true);
    constexpr int kMaxLives = 3;
    int remainingLives = std::clamp(kMaxLives - snap.misses, 0, kMaxLives);
    constexpr int kLifeStartX = 170;
    constexpr int kLifeY = 90;
    constexpr int kLifeWidth = 36;
    int kLifeHeight = static_cast<int>(kLifeWidth * lifeSprite->GetHeight()/static_cast<double>(lifeSprite->GetWidth()));;
    constexpr int kLifeSpacing = 40;
    for (int i = 0; i < remainingLives; ++i) {
        drawSprite(dc,lifeSprite.get(),kLifeStartX+i*kLifeSpacing,kLifeY,kLifeWidth,kLifeHeight);
    }
    for(int t=0;t<trolley::kTracks;++t) {
        const int y=TRACK_Y[t];
        // Decorative ties + track: intentionally fixed shapes, inspired by LCD segments.
        for(int x=28;x<=720;x+=24) line(dc,x,y-10,x,y+10,3,RGB(134,131,100));
        line(dc,20,y-8,735,y-8,4,RGB(65,78,64));
        line(dc,20,y+8,735,y+8,4,RGB(65,78,64));
        for (int pos = 0; pos < trolley::kObstaclePositions; ++pos) {
            constexpr int cowWidth = 75;
            constexpr int cowYOffset = 5;
            int cowHeight = static_cast<int>(cowWidth * cowSprite->GetHeight()/static_cast<double>(cowSprite->GetWidth()));
            if (snap.obstacles[t][pos]) {
                drawSprite(dc,cowSprite.get(),624-90*pos,y-cowHeight+cowYOffset,cowWidth,cowHeight);
            }
        }
        if(snap.trolley[t]) {
            const auto state = display.state();
            if (state == trolley::DisplayState::Playing) {
                constexpr int kTrolleyWidth = 110;
                constexpr int kTrolleyHeight = 85;
                constexpr int kTrolleyYOffset = 5;
                drawSprite(dc,trolleySprite.get(),134,y-kTrolleyHeight+kTrolleyYOffset,kTrolleyWidth,kTrolleyHeight);
            }
            else if (state == trolley::DisplayState::Collision) {
                constexpr int kCollisionWidth = 95;
                constexpr int kCollisionYOffset = 5;
                int collisionHeight = static_cast<int>(kCollisionWidth*collisionSprite->GetHeight()/static_cast<double>(collisionSprite->GetWidth()));
                int collisionY = y-collisionHeight+kCollisionYOffset;
                drawSprite(dc,collisionSprite.get(),165,collisionY,kCollisionWidth,collisionHeight);
                // The collision X position is offset to the right on purpose to make the collision look more as if the trolley is moving into the cow.
                // This might be reworked in a future G&W console port
            }
            else if (display.game_over_visible()) {
                constexpr int kGameOverWidth = 100;
                constexpr int kGameOverYOffset = 5;
                int gameoverHeight = static_cast<int>(kGameOverWidth*gameOverSprite->GetHeight()/static_cast<double>(gameOverSprite->GetWidth()));
                int gameoverY = y + kGameOverYOffset - gameoverHeight;
                drawSprite(dc,gameOverSprite.get(),134,gameoverY,kGameOverWidth,gameoverHeight);
            }
        }
    }
    label(dc,31,426,L"Tick: "+std::to_wstring(clock_.interval().count())+L" ms"+L" | Ticks per junction: "+std::to_wstring(trolley::kStartingTicks)
    +L" | Junction: "+std::to_wstring(clock_.interval().count()*trolley::kStartingTicks/1000.0)+L" s",13,RGB(60,75,59));
}
LRESULT CALLBACK WindowProc(HWND window,UINT message,WPARAM wparam,LPARAM lparam) {
    switch(message) {
    case WM_CREATE:
        lastUpdate=Steady::now();
        SetTimer(window,1,16,nullptr);
        return 0;
    case WM_TIMER: {
        auto now=Steady::now();
        auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(now-lastUpdate);
        lastUpdate=now;
        // Clamp long inactive periods so a debugger break or system sleep does not instantly end the game.
        elapsed=std::min(elapsed,std::chrono::milliseconds(250));
        if (display.state() == trolley::DisplayState::Collision ||
            display.state() == trolley::DisplayState::GameOverBlink) {
            auto previousDisplayState = display.state();
            display.advance(elapsed);
            if (previousDisplayState == trolley::DisplayState::Collision &&
                display.state() == trolley::DisplayState::Playing) {
                clock_.reset();
            }
            if (previousDisplayState == trolley::DisplayState::Collision &&
                display.state() == trolley::DisplayState::Playing &&
                game.snapshot().phase == trolley::Phase::GameOver) {
                display.start_game_over();
            }
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        }
        int previousJunctions = game.snapshot().completed_junctions;
        int previousMisses = game.snapshot().misses;
        clock_.advance(elapsed,game);
        InvalidateRect(window,nullptr,FALSE);
        int currentJunctions = game.snapshot().completed_junctions;
        int currentMisses = game.snapshot().misses;
        if (currentMisses > previousMisses) {
            display.start_collision();
        }
        if (currentJunctions > previousJunctions) {
            int newIntervalMs = trolley::calculate_tick_ms(game.snapshot().score,game.snapshot().score_per_junction);
            clock_.set_interval(std::chrono::milliseconds(newIntervalMs));
        }
        return 0;
    }
    case WM_KEYDOWN:
        if(wparam=='A'||wparam==VK_UP||wparam==VK_LEFT)game.move_left();
        else if(wparam=='D'||wparam==VK_DOWN||wparam==VK_RIGHT)game.move_right();
        else if(wparam=='R') { game.reset(); clock_.reset(); lastUpdate=Steady::now(); clock_.set_interval(std::chrono::milliseconds(1000)); display.reset(); }
        else if(wparam==VK_ESCAPE) DestroyWindow(window);
        InvalidateRect(window,nullptr,FALSE);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc=BeginPaint(window,&ps);
        RECT rc;GetClientRect(window,&rc);
        int w=rc.right, h=rc.bottom;
        HDC mem=CreateCompatibleDC(dc);
        HBITMAP bmp=CreateCompatibleBitmap(dc,w,h);
        HGDIOBJ old=SelectObject(mem,bmp);
        paintScene(mem,w,h);
        BitBlt(dc,0,0,w,h,mem,0,0,SRCCOPY);
        SelectObject(mem,old);DeleteObject(bmp);DeleteDC(mem);
        EndPaint(window,&ps);
        return 0;
    }
    case WM_DESTROY: KillTimer(window,1);PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(window,message,wparam,lparam);
}
} // namespace
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int show) {
    Gdiplus::GdiplusStartupInput startupInput;
    ULONG_PTR gdiplusToken = 0;
    if (Gdiplus::GdiplusStartup(&gdiplusToken, &startupInput, nullptr) != Gdiplus::Ok) {
        return 1;
    }
    trolleySprite = std::make_unique<Gdiplus::Bitmap>(L"assets/trolley_moving.png");
    cowSprite = std::make_unique<Gdiplus::Bitmap>(L"assets/cow_obstacle.png");
    lifeSprite = std::make_unique<Gdiplus::Bitmap>(L"assets/lifeicon.png");
    collisionSprite = std::make_unique<Gdiplus::Bitmap>(L"assets/collision.png");
    gameOverSprite = std::make_unique<Gdiplus::Bitmap>(L"assets/gameover.png");
    if (trolleySprite->GetLastStatus() != Gdiplus::Ok) {
        MessageBoxW(nullptr, L"Failed to load trolley sprite.", L"Error", MB_OK | MB_ICONERROR);
    }
    if (cowSprite->GetLastStatus() != Gdiplus::Ok) {
        MessageBoxW(nullptr, L"Failed to load cow sprite.", L"Error", MB_OK | MB_ICONERROR);
    }
    if (lifeSprite->GetLastStatus() != Gdiplus::Ok) {
        MessageBoxW(nullptr, L"Failed to load life icon sprite.", L"Error", MB_OK | MB_ICONERROR);
    }
    if (collisionSprite->GetLastStatus() != Gdiplus::Ok) {
    MessageBoxW(nullptr, L"Failed to load collision sprite.",L"Error", MB_OK | MB_ICONERROR);
    }
    if (gameOverSprite->GetLastStatus() != Gdiplus::Ok) {
        MessageBoxW(nullptr, L"Failed to load Game Over sprite.",L"Error", MB_OK | MB_ICONERROR);
    }
    WNDCLASSW wc{};wc.lpfnWndProc=WindowProc;wc.hInstance=instance;
    wc.lpszClassName=L"TrolleyTroublesWindow";
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    if(!RegisterClassW(&wc))return 1;
    RECT r{0,0,WIDTH,HEIGHT};AdjustWindowRect(&r,WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,FALSE);
    HWND wnd=CreateWindowW(wc.lpszClassName,L"Trolley Troubles - LCD prototype",
        WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,
        r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);
    if(!wnd)return 1;
    ShowWindow(wnd,show);UpdateWindow(wnd);
    MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
    int exitCode = static_cast<int>(msg.wParam);
    Gdiplus::GdiplusShutdown(gdiplusToken);
    return exitCode;
}
