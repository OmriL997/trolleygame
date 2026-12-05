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
#include <mmsystem.h>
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
std::unique_ptr<Gdiplus::Bitmap> backgroundSprite;
using Steady = std::chrono::steady_clock;
Steady::time_point lastUpdate;
constexpr auto kIntroDuration = std::chrono::milliseconds(7000);
bool introActive = true;
Steady::time_point introStarted;
HDC backDC = nullptr;
HBITMAP backBitmap = nullptr;
HGDIOBJ originalBitmap = nullptr;
int backWidth = 0;
int backHeight = 0;
constexpr int WIDTH = 760;
constexpr int HEIGHT = 450;
constexpr int TRACK_Y[3] = {189,269,349};
constexpr COLORREF kBackgroundColor = RGB(228,228,224);
constexpr COLORREF kHeaderColor = RGB(41,41,41);
constexpr wchar_t kGameFontPath[] = L"assets/fonts/LuckiestGuy-Regular.ttf";
bool gameFontLoaded = false;
bool soundEnabled = true;
void playEffect(const wchar_t* path, bool lowPriority = false) {
    if (!soundEnabled)
        return;
    DWORD flags = SND_FILENAME | SND_ASYNC | SND_NODEFAULT;
    if (lowPriority) {
        flags |= SND_NOSTOP;
    }
    if (!PlaySoundW(path, nullptr, flags)) {
        OutputDebugStringW(L"Audio playback failed.\n");
    }
}
void stopEffect() {
    PlaySoundW(nullptr, nullptr, 0);
}
void finishIntro() {
    if (!introActive)
        return;
    introActive = false;
    stopEffect();
    clock_.reset();
    lastUpdate = Steady::now();
}


void fill(HDC dc, RECT r, COLORREF color) {
    HBRUSH b = CreateSolidBrush(color); FillRect(dc, &r, b); DeleteObject(b);
}
std::unique_ptr<Gdiplus::Bitmap> loadScaledSprite(
    const wchar_t* path,
    int targetWidth,
    int targetHeight = 0
) {
    Gdiplus::Bitmap original(path);
    if (original.GetLastStatus() != Gdiplus::Ok ||
        original.GetWidth() == 0 ||
        original.GetHeight() == 0 ||
        targetWidth <= 0) {
        return nullptr;
    }
    if (targetHeight == 0) {
        targetHeight = std::max(
            1,
            static_cast<int>(
                targetWidth * original.GetHeight() /
                static_cast<double>(original.GetWidth())
            )
        );
    }
    if (targetHeight <= 0)
        return nullptr;
    auto scaled = std::make_unique<Gdiplus::Bitmap>(
        targetWidth,
        targetHeight,
        PixelFormat32bppARGB
    );
    if (scaled->GetLastStatus() != Gdiplus::Ok)
        return nullptr;

    {
        Gdiplus::Graphics graphics(scaled.get());
        if (graphics.GetLastStatus() != Gdiplus::Ok)
            return nullptr;

        graphics.Clear(Gdiplus::Color(0, 0, 0, 0));
        auto status = graphics.DrawImage(
            &original,
            Gdiplus::Rect(0, 0, targetWidth, targetHeight),
            0,
            0,
            original.GetWidth(),
            original.GetHeight(),
            Gdiplus::UnitPixel
        );
        if (status != Gdiplus::Ok)
            return nullptr;
    }
    return scaled;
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
    HFONT f = CreateFontW(-size,0,0,0,bold ? FW_BOLD : FW_NORMAL,FALSE, FALSE, FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Luckiest Guy");
    HGDIOBJ old=SelectObject(dc,f); SetBkMode(dc,TRANSPARENT); SetTextColor(dc,color);
    TextOutW(dc,x,y,str.c_str(),static_cast<int>(str.size()));
    SelectObject(dc,old); DeleteObject(f);
}
void paintScene(HDC dc, int w, int h) {
    const auto snap=game.snapshot();
    drawSprite(dc, backgroundSprite.get(), 0, 0, w, h);
    // Header text
    label(dc,30,12,L"TROLLEY TROUBLES",30,RGB(245,245,240),false);
    label(dc,30,75,L"SCORE " + std::to_wstring(snap.score),20,RGB(49,49,40),true);
    constexpr int kMaxLives = 3;
    int remainingLives = std::clamp(kMaxLives - snap.misses, 0, kMaxLives);
    constexpr int kLifeStartX = 170;
    constexpr int kLifeY = 77;
    constexpr int kLifeWidth = 36;
    int kLifeHeight = static_cast<int>(lifeSprite->GetHeight());
    constexpr int kLifeSpacing = 40;
    constexpr int kCowWidth = 75;
    constexpr int kCowYOffset = 5;
    const int cowHeight = static_cast<int>(cowSprite->GetHeight());
    for (int i = 0; i < remainingLives; ++i) {
        drawSprite(dc,lifeSprite.get(),kLifeStartX+i*kLifeSpacing,kLifeY,kLifeWidth,kLifeHeight);
    }
    for(int t=0;t<trolley::kTracks;++t) {
        const int y=TRACK_Y[t];
        for (int pos = 0; pos < trolley::kObstaclePositions; ++pos) {
            if (snap.obstacles[t][pos]) {
                drawSprite(dc,cowSprite.get(),624-90*pos,y-cowHeight+kCowYOffset,kCowWidth,cowHeight);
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
                int collisionHeight = static_cast<int>(collisionSprite->GetHeight());
                int collisionY = y-collisionHeight+kCollisionYOffset;
                drawSprite(dc,collisionSprite.get(),165,collisionY,kCollisionWidth,collisionHeight);
                // The collision X position is offset to the right on purpose to make the collision look more as if the trolley is moving into the cow.
                // This might be reworked in a future G&W console port
            }
            else if (display.game_over_visible()) {
                constexpr int kGameOverWidth = 100;
                constexpr int kGameOverYOffset = 5;
                int gameoverHeight = static_cast<int>(gameOverSprite->GetHeight());
                int gameoverY = y + kGameOverYOffset - gameoverHeight;
                drawSprite(dc,gameOverSprite.get(),134,gameoverY,kGameOverWidth,gameoverHeight);
            }
        }
    }
    // label(dc,31,426,L"Tick: "+std::to_wstring(clock_.interval().count())+L" ms"+L" | Ticks per junction: "+std::to_wstring(trolley::kStartingTicks)+L" | Junction: "+std::to_wstring(clock_.interval().count()*trolley::kStartingTicks/1000.0)+L" s",13,RGB(60,75,59));
}
bool ensureBackBuffer(HDC screenDC, int width, int height) {
    if (width <= 0 || height <= 0)
        return false;
    if (!backDC) {
        backDC = CreateCompatibleDC(screenDC);
        if (!backDC)
            return false;
    }
    if (backBitmap &&
        backWidth == width &&
        backHeight == height) {
        return true;
    }
    HBITMAP newBitmap =
        CreateCompatibleBitmap(screenDC, width, height);
    if (!newBitmap)
        return false;
    HGDIOBJ previous = SelectObject(backDC, newBitmap);
    if (!previous || previous == HGDI_ERROR) {
        DeleteObject(newBitmap);
        return false;
    }
    if (!originalBitmap)
        originalBitmap = previous;
    if (backBitmap)
        DeleteObject(backBitmap);
    backBitmap = newBitmap;
    backWidth = width;
    backHeight = height;
    return true;
}
LRESULT CALLBACK WindowProc(HWND window,UINT message,WPARAM wparam,LPARAM lparam) {
    switch(message) {
    case WM_CREATE:
        lastUpdate = Steady::now();
        introStarted = lastUpdate;
        introActive = true;
        SetTimer(window, 1, 100, nullptr);
        playEffect(L"assets/audio/trolley_intro.wav");
        return 0;
    case WM_TIMER: {
        auto now=Steady::now();
        auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(now-lastUpdate);
        lastUpdate=now;
        if (introActive) {
            if (now - introStarted >= kIntroDuration) {
                finishIntro();
            }
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        }
        // Clamp long inactive periods so a debugger break or system sleep does not instantly end the game.
        elapsed=std::min(elapsed,std::chrono::milliseconds(250));
        if (display.state() == trolley::DisplayState::Collision || display.state() == trolley::DisplayState::GameOverBlink) {
            const auto previousState = display.state();
            const bool wasVisible = display.game_over_visible();
            display.advance(elapsed);
            if (previousState == trolley::DisplayState::Collision && display.state() == trolley::DisplayState::Playing) {
                clock_.reset();
                if (game.snapshot().phase == trolley::Phase::GameOver) {
                    display.start_game_over();
                    playEffect(L"assets/audio/gameover.wav");
                }
            }
            if (previousState == trolley::DisplayState::GameOverBlink && display.state() == trolley::DisplayState::GameOverBlink) {
                const bool isVisible = display.game_over_visible();
                if (wasVisible && !isVisible) {
                    stopEffect();
                }
                else if (!wasVisible && isVisible) {
                    playEffect(L"assets/audio/gameover.wav");
                }
            }
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        }
        const auto before = game.snapshot();
        const int ticksAdvanced = clock_.advance(elapsed, game);
        const auto after = game.snapshot();
        InvalidateRect(window, nullptr, FALSE);
        // Priority: collision > point > tick.
        if (after.misses > before.misses) {
            playEffect(L"assets/audio/collision.wav");
            display.start_collision();
        }
        else if (after.score > before.score) {
            playEffect(L"assets/audio/point.wav");
        }
        else if (ticksAdvanced > 0) {
            playEffect(L"assets/audio/tick.wav", true);
        }
        if (after.completed_junctions > before.completed_junctions) {
            const int newIntervalMs = trolley::calculate_tick_ms(after.score,after.score_per_junction);
            clock_.set_interval(std::chrono::milliseconds(newIntervalMs)
            );
        }
        return 0;
    }
    case WM_KEYDOWN:
        if (introActive) {
            if (wparam == VK_ESCAPE) {
                DestroyWindow(window);
            }
            else if (wparam == VK_SPACE || wparam == VK_RETURN || wparam == 'R') {
                finishIntro();
                InvalidateRect(window, nullptr, FALSE);
            }
            else if (wparam == 'M') {
                soundEnabled = !soundEnabled;
                if (!soundEnabled) {
                    stopEffect();
                }
            }
            return 0;
        }
        if(wparam=='A'||wparam==VK_UP||wparam==VK_LEFT)game.move_left();
        else if(wparam=='D'||wparam==VK_DOWN||wparam==VK_RIGHT)game.move_right();
        else if (wparam == 'M') { soundEnabled = !soundEnabled; if (!soundEnabled) {stopEffect();}}
        else if(wparam=='R') { game.reset(); clock_.reset(); lastUpdate=Steady::now(); clock_.set_interval(std::chrono::milliseconds(1000)); display.reset(); stopEffect();}
        else if(wparam==VK_ESCAPE) DestroyWindow(window);
        InvalidateRect(window,nullptr,FALSE);
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(window, &ps);
        RECT rc;
        GetClientRect(window, &rc);
        const int w = rc.right - rc.left;
        const int h = rc.bottom - rc.top;
        if (ensureBackBuffer(dc, w, h)) {
            paintScene(backDC, w, h);
            BitBlt(dc,0,0,w,h,backDC,0,0,SRCCOPY);
        } else if (w > 0 && h > 0) { // Fallback if the back buffer cannot be created.
            paintScene(dc, w, h);
        }
        EndPaint(window, &ps);
        return 0;
    }
    case WM_DESTROY:
        KillTimer(window, 1);
        stopEffect();
        if (backDC) {
            if (originalBitmap)
                SelectObject(backDC, originalBitmap);
            if (backBitmap)
                DeleteObject(backBitmap);
            DeleteDC(backDC);
        }
        backDC = nullptr;
        backBitmap = nullptr;
        originalBitmap = nullptr;
        backWidth = 0;
        backHeight = 0;
        PostQuitMessage(0);
        return 0;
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
    if (AddFontResourceExW(kGameFontPath,FR_PRIVATE,nullptr) > 0) {
        gameFontLoaded = true;
    } else {
        MessageBoxW(nullptr,L"Failed to load the game font.",L"Trolley Troubles",MB_OK | MB_ICONWARNING);
    }
    backgroundSprite = loadScaledSprite(L"assets/background.png", 760, 450);
    trolleySprite = loadScaledSprite(L"assets/trolley_moving.png", 110, 85);
    cowSprite = loadScaledSprite(L"assets/cow_obstacle.png", 75);
    lifeSprite = loadScaledSprite(L"assets/lifeicon.png", 36);
    collisionSprite = loadScaledSprite(L"assets/collision.png", 95);
    gameOverSprite = loadScaledSprite(L"assets/gameover.png", 100);    
    if (!backgroundSprite || !trolleySprite || !cowSprite || !lifeSprite || !collisionSprite || !gameOverSprite) {
        MessageBoxW(
            nullptr,
            L"Failed to load game assets.\n"
            L"Please check that the assets folder exists "
            L"beside the executable.",
            L"Trolley Troubles - Error",
            MB_OK | MB_ICONERROR
        );
        backgroundSprite.reset();
        trolleySprite.reset();
        cowSprite.reset();
        lifeSprite.reset();
        collisionSprite.reset();
        gameOverSprite.reset();
        if (gameFontLoaded) {
            RemoveFontResourceExW(kGameFontPath,FR_PRIVATE,nullptr);
            gameFontLoaded = false;
        }
        Gdiplus::GdiplusShutdown(gdiplusToken);
        return 1;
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
    trolleySprite.reset(); cowSprite.reset(); lifeSprite.reset(); collisionSprite.reset(); gameOverSprite.reset();
    backgroundSprite.reset();
    Gdiplus::GdiplusShutdown(gdiplusToken);
    return exitCode;
}
