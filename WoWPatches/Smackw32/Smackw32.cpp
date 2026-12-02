#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <mfapi.h>
#include <mfplay.h>
#include <mferror.h>
#include <cstdio>
#include <cstdint>
#include <string>
#include <algorithm>
#include <mfidl.h>
#include <atomic>
#include "../Common/GameCommon.h"
#include "../Common/IniStore.h"

#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")
using namespace Gdiplus;

#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "strmiids.lib")
#pragma comment(lib, "mf.lib")
#pragma comment(lib, "mfplay.lib")
#pragma comment(lib, "mfplat.lib")

// ============================================================
//  Globals
// ============================================================

FILE*               logFile = nullptr;
bool                debug = false; // also switched on by "Debug Log=1" in the [Revived] section of WoWRevived.ini
int                 regWidth = 640;
int                 regHeight = 480;
int                 offsetY = 0;
// written by the Media Foundation callback thread, read by the game and credits threads
std::atomic<bool>   videoFinished{ false };
std::atomic<bool>   victoryMovieFinished{ false };
bool                isFullscreen = false;
HWND                overlayWindow = NULL;
ULONG_PTR           gdiplusToken = 0;
IMFPMediaPlayer*    pMediaPlayer = NULL;
// Human.cd's presence means a Human game (the game's own check, 0x402630, and WoWLauncher's "Start Human Game", which
// renames MARTIAN.cd to Human.cd), so the Martian FMV folder is used when Human.cd is NOT there. _inmm.dll uses the
// same rule. (This was the wrong way round for a while: Human.cd picked the Martian folder.)
// Looked for each time it is asked, next to the game's exe (not once as the DLL loads, and not in whatever the
// working folder happens to be): the launcher renames the marker just before it starts the game, and a value
// taken at load time, or from another folder, would be the wrong side's.
static bool HumanCdPresent()
{
    char path[MAX_PATH];
    DWORD n = GetModuleFileNameA(NULL, path, MAX_PATH);
    while (n > 0 && path[n - 1] != '\\' && path[n - 1] != '/') n--;
    path[n] = 0;
    lstrcatA(path, "Human.cd");
    if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) return true;
    return GetFileAttributesA("Human.cd") != INVALID_FILE_ATTRIBUTES;
}
inline bool         UseMartianAssets() { return !HumanCdPresent(); }
wow::GameBuild      gameBuild = wow::BUILD_UNKNOWN;
std::atomic<bool>   focusThreadRunning{ false };

// GDI+ and Media Foundation must not be started from DllMain (they load DLLs and create threads while the
// loader lock is held), so they are started on first use instead, from whichever thread gets there first.
INIT_ONCE           mediaInitOnce = INIT_ONCE_STATIC_INIT;
BOOL CALLBACK InitMedia(PINIT_ONCE, PVOID, PVOID*)
{
    Gdiplus::GdiplusStartupInput gdiplusInput;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusInput, NULL);
    MFStartup(MF_VERSION);
    return TRUE;
}
void EnsureMediaInit() { InitOnceExecuteOnce(&mediaInitOnce, InitMedia, NULL, NULL); }

// Credits scroll state
Image*              creditsImage = nullptr;
float               creditsScrollY = 0.0f;   // current scroll position in image pixels
float               creditsScrollPx = 0.0f;   // pixels per second, set after image loads

// ============================================================
//  Logging
// ============================================================

void Log(const char* fmt, ...)
{
    if (!debug) return;
    if (!logFile) logFile = fopen("Smackw32_log.txt", "a");
    if (!logFile) return;
    va_list args;
    va_start(args, fmt);
    vfprintf(logFile, fmt, args);
    fprintf(logFile, "\n");
    fflush(logFile);
    va_end(args);
}

// ============================================================
//  Credits interception
//
//  No hook on sub_4041B0 - credits init runs fully so audio plays.
//
//  Two patches at startup:
//    0x405470 -> RET  (disables tile renderer: no crash, no broken visual)
//
//  Detection:
//    Menu path:        0x4D1490 == 0x80CA  (set when Credits button clicked)
//                      0x4D255C == 0x90    (menu idle state)
//    Post-victory:     0x4D255C == 0x80CA  (set when entering credits state)
//                      0x4D1490 == 0x80FE  (brief transitional - use as trigger)
//                      0x4D1490 == 0x90    (stable post-victory credits state)
//
//  End detection:
//    Menu:             0x4D1490 changes away from 0x80CA
//    Post-victory:     0x4D1490 changes away from settled value (0x90)
//                      Write 0x80C9 to 0x4D255C after destroy to reset state
//                      otherwise menu credits won't trigger after post-victory
// ============================================================

#define ADDR_STATE_255C  ((volatile DWORD*)0x4D255C)
#define ADDR_STATE_1490  ((volatile DWORD*)0x4D1490)

HWND   creditsOverlay = NULL;
HANDLE creditsThread = NULL;
std::atomic<bool> creditsShutdown{ false };

void CreateOverlayWindow();
void CloseOverlayWindow();

bool InstallCreditsHook()
{
    // Patch sub_405470 to return immediately.
    // This prevents the tile renderer from being created (no crash at any resolution).
    // Audio is set up in sub_4052B0 which runs before sub_405470 is ever called.
    // Vanilla only: in WoW_network.exe 0x405470 is the middle of an unrelated function, so the
    // prologue is verified first and nothing is written if it doesn't match.
    static const BYTE expected[] = { 0x6A, 0xFF, 0x68, 0x2B, 0x4C, 0x4A, 0x00 }; // push -1; push 0x4A4C2B
    static const BYTE ret[] = { 0xC3 };
    if (!wow::PatchIfMatches(0x405470, expected, sizeof(expected), ret, sizeof(ret))) {
        Log("sub_405470 not patched: bytes don't match the vanilla build");
        return false;
    }
    Log("sub_405470 patched to RET (tile renderer disabled)");
    return true;
}

// ============================================================
//  Credits overlay window
// ============================================================

#define WM_CLOSE_CREDITS (WM_USER + 2)

LRESULT CALLBACK CreditsWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_DESTROY) { creditsOverlay = NULL; }
    if (msg == WM_CLOSE_CREDITS) { DestroyWindow(hwnd); }
    if (msg == WM_KEYDOWN || msg == WM_KEYUP || msg == WM_SYSKEYDOWN || msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN) {
        HWND gameWnd = FindWindowA(NULL, "The War Of The Worlds");
        if (gameWnd) PostMessage(gameWnd, msg, wParam, lParam);
        return 0;
    }
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc; GetClientRect(hwnd, &rc);
        int w = rc.right, h = rc.bottom;

        // Double-buffer to avoid flicker
        HDC memDC = CreateCompatibleDC(hdc);
        HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
        HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, memBmp);

        // Fill black
        HBRUSH black = (HBRUSH)GetStockObject(BLACK_BRUSH);
        FillRect(memDC, &rc, black);

        if (creditsImage) {
            Graphics g(memDC);
            g.SetInterpolationMode(InterpolationModeHighQualityBicubic);

            int imgW = (int)creditsImage->GetWidth();
            int imgH = (int)creditsImage->GetHeight();

            // Centre image horizontally, scroll vertically
            int destX = (w - imgW) / 2;
            int srcY = (int)creditsScrollY;
            int srcH = min(h, imgH - srcY);
            if (srcH > 0) {
                g.DrawImage(creditsImage,
                    destX, 0,           // dest top-left
                    0, srcY, imgW, srcH, // src rect
                    UnitPixel);
            }
        }

        BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
        SelectObject(memDC, oldBmp);
        DeleteObject(memBmp);
        DeleteDC(memDC);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

DWORD WINAPI FocusWatchThread(LPVOID) {
  for (;;) {
    while (overlayWindow || creditsOverlay) {
        HWND foreground = GetForegroundWindow();
        HWND gameWnd = FindWindowA(NULL, "The War Of The Worlds");
        bool gameFocused = (foreground == gameWnd ||
            foreground == overlayWindow ||
            foreground == creditsOverlay);

        if (overlayWindow) {
            if (!gameFocused) ShowWindow(overlayWindow, SW_HIDE);
            else ShowWindow(overlayWindow, SW_SHOWNA);
        }
        if (creditsOverlay) {
            if (!gameFocused) ShowWindow(creditsOverlay, SW_HIDE);
            else ShowWindow(creditsOverlay, SW_SHOWNA);
        }
        Sleep(100);
    }
    // stand down, unless an overlay appeared while we were leaving and nobody else has taken over
    focusThreadRunning = false;
    bool expected = false;
    if (!(overlayWindow || creditsOverlay) || !focusThreadRunning.compare_exchange_strong(expected, true)) return 0;
  }
}

// one watcher serves both overlays
void StartFocusWatch()
{
    bool expected = false;
    if (!focusThreadRunning.compare_exchange_strong(expected, true)) return;
    HANDLE thread = CreateThread(NULL, 0, FocusWatchThread, NULL, 0, NULL);
    if (thread) CloseHandle(thread);
    else focusThreadRunning = false;
}

void CreateCreditsOverlay()
{
    EnsureMediaInit(); // GDI+ is needed to load credits.png
    WNDCLASSEXA wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = CreditsWndProc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = "WoWCreditsOverlay";
    RegisterClassExA(&wc);

    HWND gameWnd = FindWindowA(NULL, "The War Of The Worlds");
    POINT clientPos = { 0, 0 };
    if (gameWnd) ClientToScreen(gameWnd, &clientPos);
    creditsOverlay = CreateWindowExA(
        (isFullscreen ? (WS_EX_TOPMOST | WS_EX_NOACTIVATE) : WS_EX_NOACTIVATE) | WS_EX_TRANSPARENT | WS_EX_LAYERED,
        "WoWCreditsOverlay", NULL, WS_POPUP,
        clientPos.x, clientPos.y, regWidth, regHeight,
        isFullscreen ? NULL : gameWnd,
        NULL, GetModuleHandleA(NULL), NULL
    );

    if (creditsOverlay) {
        SetLayeredWindowAttributes(creditsOverlay, 0, 255, LWA_ALPHA);  // fully opaque but input-transparent
        ShowWindow(creditsOverlay, SW_SHOWNA);
        StartFocusWatch();
        // Load credits.png from the same directory as the exe
        char exePath[MAX_PATH];
        GetModuleFileNameA(NULL, exePath, MAX_PATH);
        // Replace filename with credits.png
        char* lastSlash = strrchr(exePath, '\\');
        if (lastSlash) *(lastSlash + 1) = '\0';
        strcat(exePath, "credits.png");

        wchar_t wPath[MAX_PATH];
        MultiByteToWideChar(CP_ACP, 0, exePath, -1, wPath, MAX_PATH);
        creditsImage = Image::FromFile(wPath);

        if (creditsImage && creditsImage->GetLastStatus() == Ok) {
            // Scroll the full image height plus one screen height over the window lifetime.
            // Speed is set here as pixels/second - adjust to taste or measure audio later.
            // Default: scroll full image in ~60 seconds (tune per language).
            creditsScrollY = 0.0f;

            Log("human.cd present: %s", HumanCdPresent() ? "yes" : "no");

            // Timing table per language (same order as wow::Language): { humanDur (s), martianDur (s) }
            struct CreditsInfo { float humanDur; float martianDur; };
            static const CreditsInfo kTiming[] = {
                { 103.0f, 136.0f },  // English
                { 106.0f, 143.0f },  // French
                { 106.0f, 143.0f },  // German
                { 109.0f, 145.0f },  // Italian
                { 107.0f, 144.0f },  // Spanish
            };
            wow::Language language = wow::DetectLanguage(); // language.txt, then the size of credits.png
            // (Human.cd present: a Human game, the Human duration; the same rule as UseMartianAssets)
            float dur = UseMartianAssets() ? kTiming[language].martianDur : kTiming[language].humanDur;
            Log("Language %d, dur=%.1fs", (int)language, dur);

            creditsScrollPx = (float)creditsImage->GetHeight() / dur;
            Log("Scroll speed: %.2f px/s over %.1fs", creditsScrollPx, dur);


            Log("credits.png loaded %dx%d scroll=%.1f px/s",
                creditsImage->GetWidth(), creditsImage->GetHeight(), creditsScrollPx);
        }
        else {
            Log("credits.png failed to load from %s", exePath);
            if (creditsImage) { delete creditsImage; creditsImage = nullptr; }
        }
        Log("Credits overlay created %dx%d", regWidth, regHeight);
    }
    else {
        Log("Credits overlay FAILED err=%d", GetLastError());
    }
}

void DestroyCreditsOverlay()
{
    if (creditsImage) { delete creditsImage; creditsImage = nullptr; }
    if (creditsOverlay) { PostMessage(creditsOverlay, WM_CLOSE_CREDITS, 0, 0); }
    Log("Credits overlay destroyed");
}

// ============================================================
//  Watch thread
// ============================================================

// Forward declaration
void CreateCreditsOverlay();
void DestroyCreditsOverlay();

DWORD WINAPI CreditsWatchThread(LPVOID)
{
    Log("CreditsWatchThread started");

    // Track the last value of 4D1490 we acted on so we don't re-trigger
    // after returning to menu (where 4D1490 stays 0x80CA until next click).
    DWORD last1490Handled = 0;
    float creditsHoldRemaining = 2.0f;  // seconds to hold before scrolling
    DWORD lastTick = GetTickCount();

    while (!creditsShutdown)
    {
        DWORD s255C = *ADDR_STATE_255C;
        DWORD s1490 = *ADDR_STATE_1490;
        Log("State: 255C=0x%X 1490=0x%X", s255C, s1490);

        bool postVictory = (s255C == 0x80CA && s1490 == 0x80FE);
        bool fromMenu = (s1490 == 0x80CA && s255C != 0x80CA && s1490 != last1490Handled);

        if (!postVictory && !fromMenu) { Sleep(10); continue; }

        last1490Handled = s1490;  // prevent re-entry after return

        Log("Credits detected (postVictory=%d s255C=0x%X s1490=0x%X)", postVictory ? 1 : 0, s255C, s1490);

        if (postVictory) {
            victoryMovieFinished = false; // reset before waiting
            Log("Post-victory: waiting for victory movie to finish");
            while (!creditsShutdown && !victoryMovieFinished) {
                Sleep(100);
            }
            Sleep(100);
            Log("Post-victory: movie finished, spawning credits");
        }

        CreateCreditsOverlay();
        DWORD settled1490 = *ADDR_STATE_1490; // should be 0x90
        // Wait for end: the watched variable changes away from 0x80CA.
        // Post-victory: 4D255C changes from 0x80CA to 0x80C9 when music ends.
        // Menu:         4D1490 changes when the next menu button is clicked,
        //               OR when sub_4048F0 fires (state machine rebuild).
        //               Also catch 4D255C going to 0 (sub_4048F0 clears it).
        while (!creditsShutdown)
        {
            DWORD cur255C = *ADDR_STATE_255C;
            DWORD cur1490 = *ADDR_STATE_1490;
            bool ended = postVictory ? cur1490 != settled1490 : cur1490 != 0x80CA;

            Log("Watching: 255C=0x%X 1490=0x%X ended=%d", cur255C, cur1490, ended ? 1 : 0);

            if (ended) {
                Log("Credits ended (255C=0x%X 1490=0x%X)", cur255C, cur1490);
                break;
            }

            DWORD now = GetTickCount();
            float dt = min((now - lastTick) / 1000.0f, 0.1f);  // cap dt to avoid jump after sleep
            lastTick = now;

            if (creditsHoldRemaining > 0.0f) {
                creditsHoldRemaining -= dt;
            }
            else if (creditsImage) {
                creditsScrollY += creditsScrollPx * dt;
                InvalidateRect(creditsOverlay, NULL, FALSE);
                if (creditsScrollY > (float)creditsImage->GetHeight()) {
                    creditsScrollY = (float)creditsImage->GetHeight();
                    Sleep(500);
                    // Send ESC to the game to trigger its own credits exit
                    HWND gameWnd = FindWindowA(NULL, "The War Of The Worlds");
                    if (gameWnd) PostMessage(gameWnd, WM_KEYDOWN, VK_ESCAPE, 0);
                    break;
                }
            }

            MSG msg;
            while (PeekMessageA(&msg, creditsOverlay, 0, 0, PM_REMOVE)) {
                TranslateMessage(&msg);
                DispatchMessageA(&msg);
            }
            Sleep(16);
        }

        DestroyCreditsOverlay();
        if (postVictory) {
            *ADDR_STATE_255C = 0x80C9; // clear post-victory state
        }
        Log("Credits destroyed (postVictory=%d s255C=0x%X s1490=0x%X)", postVictory ? 1 : 0, s255C, s1490);
        for (int i = 0; i < 20 && creditsOverlay != NULL; i++) { Sleep(10); }
        last1490Handled = 0;
        creditsScrollY = 0.0f;
        creditsHoldRemaining = 2.0f;
        lastTick = GetTickCount();

        // Drain leftover messages
        MSG msg;
        while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    Log("CreditsWatchThread exiting");
    return 0;
}

// ============================================================
//  Media Foundation callback
// ============================================================

class MediaPlayerCallback : public IMFPMediaPlayerCallback {
    LONG refCount = 1;
public:
    void STDMETHODCALLTYPE OnMediaPlayerEvent(MFP_EVENT_HEADER* pEventHeader) override {
        if (pEventHeader->eEventType == MFP_EVENT_TYPE_MEDIAITEM_CREATED) {
            MFP_MEDIAITEM_CREATED_EVENT* pEvent = MFP_GET_MEDIAITEM_CREATED_EVENT(pEventHeader);
            if (SUCCEEDED(pEventHeader->hrEvent)) {
                pMediaPlayer->SetMediaItem(pEvent->pMediaItem);
                //Log("MFP_EVENT_TYPE_MEDIAITEM_CREATED SUCCEEDED"); logged
            }
        }
        else if (pEventHeader->eEventType == MFP_EVENT_TYPE_MEDIAITEM_SET) {
            pMediaPlayer->Play();
            Log("Playback started");
        }
        else if (pEventHeader->eEventType == MFP_EVENT_TYPE_PLAYBACK_ENDED) {
            videoFinished = true;
            victoryMovieFinished = true;
            Log("Video playback ended");
        }
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (riid == IID_IUnknown || riid == __uuidof(IMFPMediaPlayerCallback)) {
            *ppv = this;
            AddRef();
            Log("AddRef Called"); // this hasn't been logged yet
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&refCount); }
    ULONG STDMETHODCALLTYPE Release() override {
        ULONG count = InterlockedDecrement(&refCount);
        //Log("Release Happens"); // logged
        if (count == 0) delete this;
        return count;
    }
};

MediaPlayerCallback* pCallback = nullptr;

// ============================================================
//  SMK movie overlay
// ============================================================

#define WM_CLOSE_OVERLAY (WM_USER + 1)

LRESULT CALLBACK OverlayWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_DESTROY) { overlayWindow = NULL; }
    if (msg == WM_CLOSE_OVERLAY) { DestroyWindow(hwnd); }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

void CloseOverlayWindow() {
    if (pMediaPlayer) {
        pMediaPlayer->Stop();
        pMediaPlayer->Shutdown();
        pMediaPlayer->Release();
        pMediaPlayer = NULL;
    }
    if (pCallback) {
        pCallback->Release();
        pCallback = NULL;
    }
    if (overlayWindow) {
        PostMessage(overlayWindow, WM_CLOSE_OVERLAY, 0, 0);
        overlayWindow = NULL;
    }
}

WNDPROC origGameProc = NULL;

LRESULT CALLBACK GameWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (wow::HideSystemCursorInClient(hwnd, msg, lParam)) return TRUE; // see GameCommon.h, _inmm.dll does the same
    if (msg == WM_MOVE) {
        POINT clientPos = { 0, 0 };
        ClientToScreen(hwnd, &clientPos);
        if (overlayWindow) {
            SetWindowPos(overlayWindow, HWND_TOP, clientPos.x, clientPos.y + offsetY, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
        }
        if (creditsOverlay) {
            SetWindowPos(creditsOverlay, HWND_TOP, clientPos.x, clientPos.y, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE);
        }
    }
    return CallWindowProc(origGameProc, hwnd, msg, wParam, lParam);
}

void CreateOverlayWindow() {
    WNDCLASSEXA wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = OverlayWndProc;
    wc.hInstance = GetModuleHandleA(NULL);
    wc.lpszClassName = "SmackOverlay";
    RegisterClassExA(&wc);

    // Get game window position
    HWND gameWnd = FindWindowA(NULL, "The War Of The Worlds");
    RECT gameRect = {};
    RECT clientRect = {};
    POINT clientPos = { 0, 0 };
    if (gameWnd) {
        GetClientRect(gameWnd, &clientRect);
        ClientToScreen(gameWnd, &clientPos);
    }
    // Video display area: full width, half height (540 for 1080p source), offset by letterbox
    int videoHeight = regHeight - (offsetY * 2);

    overlayWindow = CreateWindowExA(
        (isFullscreen ? (WS_EX_TOPMOST | WS_EX_NOACTIVATE) : WS_EX_NOACTIVATE) | WS_EX_TRANSPARENT | WS_EX_LAYERED,
        "SmackOverlay", NULL,
        WS_POPUP,
        clientPos.x, clientPos.y + offsetY,
        regWidth, videoHeight,
        isFullscreen ? NULL : gameWnd,
        NULL,
        GetModuleHandleA(NULL), NULL
    );
    ShowWindow(overlayWindow, SW_SHOWNA);
    StartFocusWatch();
    if (gameWnd && !origGameProc) {
        origGameProc = (WNDPROC)SetWindowLongPtr(gameWnd, GWLP_WNDPROC, (LONG_PTR)GameWndProc);
    }
    Log("Overlay window created: %dx%d at x=%d y=%d", regWidth, videoHeight, gameRect.left, gameRect.top + offsetY); // logged
}

// ============================================================
//  Smacker stubs
// ============================================================

struct FakeSmack { uint32_t Width = 0, Height = 0; int OffsetY = 0; };
FakeSmack dummy;
bool movieHidCursor = false; // game thread only

// ============================================================
//  (WoW Engine round 413) the disc's own Smacker library, for a movie with no .mp4
// ============================================================
// WoWLauncher installs the game with the discs' .smk movies only (FMV, FMV-Human, FMV-Martian), and keeps the disc's
// SMACKW32.DLL beside this one as smackw32_original.dll when it puts this one in. A movie with no .mp4 is played by
// that library: SmackOpen hands it the .smk (where the installer laid it out, else the name the game gave), and each
// call on the handle it returns goes to it. The calls made before a movie is opened (MMX, DirectSound, the blitter,
// the surface type) go to it too whenever it's there, so it's set up as the game expects. With no original library,
// or with the .mp4 there, nothing changes.
namespace original {
    HMODULE module = nullptr;
    bool tried = false;
    void* handles[8] = {};
    FARPROC Get(const char* name) {
        if (!tried) {
            tried = true;
            module = LoadLibraryA("smackw32_original.dll");
            Log(module ? "The disc's Smacker library loaded (smackw32_original.dll)" : "No smackw32_original.dll: .mp4 movies only");
        }
        return module ? GetProcAddress(module, name) : nullptr;
    }
    bool Mine(void* smk) {
        if (!smk) return false;
        for (void* h : handles) if (h == smk) return true;
        return false;
    }
    void Keep(void* smk) { for (void*& h : handles) if (!h) { h = smk; return; } }
    void Drop(void* smk) { for (void*& h : handles) if (h == smk) h = nullptr; }
    bool Exists(const std::string& path) { return GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES; }
}

extern "C" {
    void WINAPI SmackClose(void* smk) {
        if (original::Mine(smk)) {
            original::Drop(smk);
            if (auto f = (void(WINAPI*)(void*))original::Get("_SmackClose@4")) f(smk);
            Log("SmackClose (the disc's library)");
            return;
        }
        uint32_t* smkData = (uint32_t*)smk;
        if (smkData) {
            smkData[2] = 1;
            smkData[3] = 0;
        }
        victoryMovieFinished = true; // if skipped
        Log("SmackClose");
        if (movieHidCursor) {
            ShowCursor(TRUE); // undo SmackOpen's single ShowCursor(FALSE), leaving the game's own count as it was
            movieHidCursor = false;
        }
        CloseOverlayWindow();
    }
    // (round 413: each returns what the disc's library returns when it's there; the .mp4 path's stubs return 0)
    DWORD WINAPI SmackBlitClose(void* blit) {
        if (auto f = (DWORD(WINAPI*)(void*))original::Get("_SmackBlitClose@4")) return f(blit);
        Sleep(1); return 0;
    }
    DWORD WINAPI SmackWait(void* smk) {
        if (original::Mine(smk)) if (auto f = (DWORD(WINAPI*)(void*))original::Get("_SmackWait@4")) return f(smk);
        Sleep(1); return 0;
    }
    void* WINAPI SmackBlitOpen(DWORD flags) {
        if (auto f = (void*(WINAPI*)(DWORD))original::Get("_SmackBlitOpen@4")) return f(flags);
        Sleep(1); return nullptr;
    }
    DWORD WINAPI SmackDDSurfaceType(void* lpDDS) {
        if (auto f = (DWORD(WINAPI*)(void*))original::Get("_SmackDDSurfaceType@4")) return f(lpDDS);
        Sleep(1); return 0;
    }
    void* WINAPI SmackOpen(const char* name, DWORD flags, DWORD extra) {
        Log("SmackOpen: %s", name ? name : "(null)");
        EnsureMediaInit();
        // a previous movie that was never closed must not leak its player or overlay
        if (pMediaPlayer || overlayWindow) CloseOverlayWindow();
        // Hide the cursor once per movie and show it once in SmackClose. This used to be ShowCursor(FALSE) on every frame
        // with a single ShowCursor(TRUE) at the end, which left the count hundreds below where the game expected it.
        if (!movieHidCursor) {
            ShowCursor(FALSE);
            movieHidCursor = true;
        }
        // reset before the new movie starts, a late PLAYBACK_ENDED from the previous movie must not end this one
        // (this was why RAGELOGO used to be skipped on the human launch)
        videoFinished = false;
        victoryMovieFinished = false;
        //fix incoming name string .SMK = .mp4
        std::string movie = name ? name : "";
        if (movie.length() < 3) {
            Log("SmackOpen: unexpected movie name");
            dummy.Width = regWidth; dummy.Height = regHeight; dummy.OffsetY = offsetY;
            return &dummy;
        }
        movie.resize(movie.length() - 3);
        // get file name
        size_t slash = movie.find_last_of("\\/");
        std::string fileName = (slash != std::string::npos) ? movie.substr(slash + 1) : movie;
        std::transform(fileName.begin(), fileName.end(), fileName.begin(), ::toupper);
        // TITLE and RAGELOGO remain in the standard \FMV\ folder
        if (fileName != "TITLE." && fileName != "RAGELOGO.") {
            std::string newFolder = UseMartianAssets() ? "-Martian" : "-Human";
            size_t pos = movie.find("FMV");
            if (pos != std::string::npos) {
                movie.insert(pos + 3, newFolder);
            }
        }
        const std::string base = movie;
        movie.append("mp4");
        Log("Updated String: %s (Human.cd %s)", movie.c_str(), HumanCdPresent() ? "found: Human game" : "not found: Martian game");
        // (round 413) no .mp4: the disc's own library plays the .smk, where WoWLauncher laid it out or as named
        if (!original::Exists(movie)) {
            auto open = (void*(WINAPI*)(const char*, DWORD, DWORD))original::Get("_SmackOpen@12");
            if (open) {
                const std::string smk = original::Exists(base + "smk") ? base + "smk" : std::string(name);
                if (movieHidCursor) { ShowCursor(TRUE); movieHidCursor = false; }
                void* handle = open(smk.c_str(), flags, extra);
                if (handle) {
                    original::Keep(handle);
                    Log("SmackOpen: %s by the disc's library", smk.c_str());
                    return handle;
                }
                Log("SmackOpen: the disc's library couldn't open %s", smk.c_str());
            }
        }

        CreateOverlayWindow();

        if (overlayWindow) {
            pCallback = new MediaPlayerCallback();
            HRESULT hr = MFPCreateMediaPlayer(nullptr, FALSE, 0, pCallback, overlayWindow, &pMediaPlayer);
            if (SUCCEEDED(hr)) {
                // Convert to wide string for MFPlay
                int len = MultiByteToWideChar(CP_ACP, 0, movie.c_str(), -1, NULL, 0);
                std::wstring wMovie(len, 0);
                MultiByteToWideChar(CP_ACP, 0, movie.c_str(), -1, &wMovie[0], len);

                hr = pMediaPlayer->CreateMediaItemFromURL(wMovie.c_str(), FALSE, 0, NULL);
                Log(SUCCEEDED(hr) ? "Media item created" : "Failed to create media item"); // logged
            }
            else {
                Log("MFPCreateMediaPlayer failed: %08X", hr); // hasn't been logged happening yet
            }
        }

        dummy.Width = regWidth;
        dummy.Height = regHeight;
        dummy.OffsetY = offsetY;

        return &dummy;
    }
    DWORD WINAPI SmackUseMMX(DWORD flag) {
        if (auto f = (DWORD(WINAPI*)(DWORD))original::Get("_SmackUseMMX@4")) return f(flag);
        Sleep(1); return 0;
    }
    DWORD WINAPI SmackSoundUseDirectSound(void* ds) {
        if (auto f = (DWORD(WINAPI*)(void*))original::Get("_SmackSoundUseDirectSound@4")) return f(ds);
        Sleep(1); return 0;
    }
    void WINAPI SmackNextFrame(void* smk) {
        if (original::Mine(smk)) { if (auto f = (void(WINAPI*)(void*))original::Get("_SmackNextFrame@4")) f(smk); return; }
        if (videoFinished) {
            // force finish movie with dud frame count
            uint32_t* smkData = (uint32_t*)smk;
            if (smkData) {
                smkData[2] = 1;     // Total Frames = 1
                smkData[3] = 1;     // Current Frame = 1
                videoFinished = false;
            }
        }
        SetCursor(NULL); // no cursor shape while the movie plays (ShowCursor is only called once per movie, in SmackOpen)
        // pump messages so the overlay window stays responsive
        //Log("NEXT FRAME"); // logged
        MSG msg;
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
    int WINAPI SmackDoFrame(void* smk) {
        if (original::Mine(smk)) if (auto f = (int(WINAPI*)(void*))original::Get("_SmackDoFrame@4")) return f(smk);
        return 0; /* //Log("SmackDoFrame"); // logged */
    }
    void WINAPI SmackToBuffer(void* smk, DWORD l, DWORD t, DWORD p, DWORD h, void* buf, DWORD f) {
        if (original::Mine(smk)) {
            if (auto g = (void(WINAPI*)(void*, DWORD, DWORD, DWORD, DWORD, void*, DWORD))original::Get("_SmackToBuffer@28")) g(smk, l, t, p, h, buf, f);
            return;
        }
        Sleep(1); /*Log("SmackToBuffer"); // logged */
    }
}

// ============================================================
//  DllMain
// ============================================================

BOOL APIENTRY DllMain(HMODULE, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        if (debug) DeleteFileA("Smackw32_log.txt");
        // Full Screen and Screen\Size come from WoWRevived.ini when it exists (the portable settings _inmm.dll
        // redirects the game to), otherwise from the registry.
        char settingsPath[MAX_PATH];
        wow::GamePath(wow::IniStore::FileName(), settingsPath, sizeof(settingsPath));
        wow::IniStore settings;
        if (settings.Load(settingsPath)) {
            std::string value;
            if (settings.Get("Revived", "Debug Log", value) && atoi(value.c_str()) != 0 && !debug) {
                debug = true; // [Revived] Debug Log=1 in WoWRevived.ini writes Smackw32_log.txt
                DeleteFileA("Smackw32_log.txt");
            }
            if (settings.Get("Main", "Full Screen", value)) isFullscreen = (atoi(value.c_str()) == 1);
            if (settings.Get("Screen", "Size", value)) sscanf(value.c_str(), "%d,%d", &regWidth, &regHeight);
        }
        else {
            // Since this DLL is 32-bit, Windows automatically handles the WOW6432Node redirection.
            HKEY hKey;
            if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Rage\\Jeff Wayne's 'The War Of The Worlds'\\1.00.000", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
                char buffer[256] = {};
                DWORD bufferSize = sizeof(buffer) - 1;
                DWORD type = 0;
                if (RegQueryValueExA(hKey, "Full Screen", NULL, &type, (LPBYTE)buffer, &bufferSize) == ERROR_SUCCESS) {
                    if (type == REG_DWORD) {
                        isFullscreen = (*(DWORD*)buffer == 1); // dword in networked executable
                    }
                    else {
                        isFullscreen = (strcmp(buffer, "1") == 0); // string in regular executable
                    }
                }
                bufferSize = sizeof(buffer) - 1;
                HKEY screenKey;
                if (RegOpenKeyExA(hKey, "Screen", 0, KEY_READ, &screenKey) == ERROR_SUCCESS) {
                    if (RegQueryValueExA(screenKey, "Size", NULL, NULL, (LPBYTE)buffer, &bufferSize) == ERROR_SUCCESS) {
                        sscanf(buffer, "%d,%d", &regWidth, &regHeight);
                    }
                    RegCloseKey(screenKey);
                }
                RegCloseKey(hKey);
            }
        }
        // Read cnc-ddraw target resolution from ddraw.ini
        if (GetFileAttributesA("ddraw.dll") != INVALID_FILE_ATTRIBUTES) // only parse if ddraw is enabled
        {
            if (regWidth > 1920 || regHeight > 1080) // only parse .ini if resolution is being scaled
            {
                char iniPath[MAX_PATH];
                GetModuleFileNameA(NULL, iniPath, MAX_PATH);
                char* lastSlash = strrchr(iniPath, '\\');
                if (lastSlash) *(lastSlash + 1) = '\0';
                strcat(iniPath, "ddraw.ini");
                regWidth = GetPrivateProfileIntA("ddraw", "width", 0, iniPath);     // update regWidth
                regHeight = GetPrivateProfileIntA("ddraw", "height", 0, iniPath);   // update regHeight
            }
        }

        if (regWidth <= 0 || regHeight <= 0) { regWidth = 640; regHeight = 480; } // missing or broken ddraw.ini / registry values
        // Calculate the Aspect Ratio of the screen
        double screenAspect = (double)regWidth / regHeight;
        double videoAspect = 1920.0 / 1080.0; // 1.777...

        if (screenAspect < videoAspect) {
            double targetVideoHeight = (regWidth * 1080.0) / 1920.0;
            offsetY = (int)((regHeight - targetVideoHeight) / 2.0);
        }

        // GDI+ and Media Foundation are started lazily (EnsureMediaInit), never from DllMain.
        gameBuild = wow::DetectGameBuild();
        Log("Detected %s build", wow::GameBuildName(gameBuild));
        // The credits fix uses vanilla addresses only. Starting a thread here is allowed: it begins
        // running once the loader lock has been released.
        if (gameBuild == wow::BUILD_VANILLA && InstallCreditsHook()) {
            creditsThread = CreateThread(NULL, 0, CreditsWatchThread, NULL, 0, NULL);
        }
    }
    else if (reason == DLL_PROCESS_DETACH)
    {
        // Don't wait for threads or shut down Media Foundation / GDI+ here: inside DllMain the loader lock is
        // held, so a thread can never finish exiting and those shutdowns may deadlock. The game only unloads
        // this DLL when the process exits, at which point Windows releases everything anyway.
        creditsShutdown = true;
    }
    return TRUE;
}
