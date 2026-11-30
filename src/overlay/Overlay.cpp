#include "overlay/Overlay.hpp"

#include <d3d11.h>
#include <dwmapi.h>
#include <dxgi.h>
#include <wrl/client.h>

#include "backends/imgui_impl_dx11.h"
#include "backends/imgui_impl_win32.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace cs2::overlay {
using Microsoft::WRL::ComPtr;

namespace {
constexpr wchar_t kClassName[] = L"KSNexusOverlayWnd";

LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (ImGui_ImplWin32_WndProcHandler(h, m, w, l)) return TRUE;
    if (m == WM_DESTROY) return 0;
    return DefWindowProcW(h, m, w, l);
}
}  // namespace

struct Overlay::Impl {
    HWND hwnd{};
    HINSTANCE inst{};
    ATOM cls{};
    ComPtr<ID3D11Device> dev;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<IDXGISwapChain> swap;
    ComPtr<ID3D11RenderTargetView> rtv;
    UINT w = 0, h = 0;
    bool imguiWin32 = false, imguiDx11 = false, imguiCtx = false;
    bool clickable = false;
    bool visible = false;

    bool CreateRtv() {
        ComPtr<ID3D11Texture2D> back;
        if (FAILED(swap->GetBuffer(0, IID_PPV_ARGS(&back)))) return false;
        return SUCCEEDED(dev->CreateRenderTargetView(back.Get(), nullptr, &rtv));
    }
    void Teardown() {
        if (imguiDx11) ImGui_ImplDX11_Shutdown();
        if (imguiWin32) ImGui_ImplWin32_Shutdown();
        if (imguiCtx) ImGui::DestroyContext();
        imguiDx11 = imguiWin32 = imguiCtx = false;
        rtv.Reset(); swap.Reset(); ctx.Reset(); dev.Reset();
        if (hwnd) DestroyWindow(hwnd);
        hwnd = nullptr;
        if (cls) UnregisterClassW(kClassName, inst);
        cls = 0;
    }
};

Overlay::Overlay() : impl_(std::make_unique<Impl>()) {}
Overlay::~Overlay() { if (impl_) impl_->Teardown(); }

std::unique_ptr<Overlay> Overlay::Create() {
    std::unique_ptr<Overlay> o(new Overlay());
    Impl& i = *o->impl_;
    i.inst = GetModuleHandleW(nullptr);
    WNDCLASSEXW wc{sizeof(wc)};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = i.inst;
    wc.lpszClassName = kClassName;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    i.cls = RegisterClassExW(&wc);
    if (!i.cls) return nullptr;
    i.hwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kClassName,
                             L"KS NEXUS Overlay", WS_POPUP, 0, 0, 640, 480, nullptr, nullptr, i.inst, nullptr);
    if (!i.hwnd) return nullptr;
    SetLayeredWindowAttributes(i.hwnd, 0, 255, LWA_ALPHA);
    const MARGINS m{-1, -1, -1, -1};
    DwmExtendFrameIntoClientArea(i.hwnd, &m);

    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 640;
    sd.BufferDesc.Height = 480;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = i.hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    const D3D_FEATURE_LEVEL fl[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
    D3D_FEATURE_LEVEL got{};
    if (FAILED(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, fl, 2, D3D11_SDK_VERSION, &sd,
                                             &i.swap, &i.dev, &got, &i.ctx)))
        return nullptr;
    i.w = 640; i.h = 480;
    if (!i.CreateRtv()) return nullptr;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    i.imguiCtx = true;
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::StyleColorsDark();
    // Segoe UI (regular + bold) se existir no sistema; senao fica a fonte padrao do ImGui. A bold precisa ser a segunda (ui/Menu.cpp).
    {
        constexpr wchar_t kRegular[] = L"C:\\Windows\\Fonts\\segoeui.ttf";
        constexpr wchar_t kBold[] = L"C:\\Windows\\Fonts\\segoeuib.ttf";
        ImGuiIO& io = ImGui::GetIO();
        if (GetFileAttributesW(kRegular) != INVALID_FILE_ATTRIBUTES && GetFileAttributesW(kBold) != INVALID_FILE_ATTRIBUTES &&
            io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 16.0f))
            io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeuib.ttf", 20.0f);
    }
    if (!ImGui_ImplWin32_Init(i.hwnd)) return nullptr;
    i.imguiWin32 = true;
    if (!ImGui_ImplDX11_Init(i.dev.Get(), i.ctx.Get())) return nullptr;
    i.imguiDx11 = true;
    return o;
}

bool Overlay::PumpMessages() {
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) return false;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return true;
}

void Overlay::Follow(HWND game, bool menuOpen) {
    Impl& i = *impl_;
    RECT rc{};
    const bool gameOk = game && IsWindow(game) && !IsIconic(game) && GetClientRect(game, &rc);
    const bool gameFocused = gameOk && GetForegroundWindow() == game;
    const bool overlayFocused = GetForegroundWindow() == i.hwnd;
    const bool show = gameOk && (gameFocused || (menuOpen && overlayFocused));
    if (show != i.visible) {
        ShowWindow(i.hwnd, show ? SW_SHOWNOACTIVATE : SW_HIDE);
        i.visible = show;
    }
    if (!gameOk) return;
    POINT tl{0, 0};
    ClientToScreen(game, &tl);
    const int w = rc.right - rc.left, h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;
    SetWindowPos(i.hwnd, HWND_TOPMOST, tl.x, tl.y, w, h, SWP_NOACTIVATE);

    if (menuOpen != i.clickable) {
        LONG_PTR ex = GetWindowLongPtrW(i.hwnd, GWL_EXSTYLE);
        ex = menuOpen ? (ex & ~static_cast<LONG_PTR>(WS_EX_TRANSPARENT | WS_EX_NOACTIVATE)) : (ex | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE);
        SetWindowLongPtrW(i.hwnd, GWL_EXSTYLE, ex);
        SetWindowPos(i.hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        i.clickable = menuOpen;
    }
    if (static_cast<UINT>(w) != i.w || static_cast<UINT>(h) != i.h) {
        i.rtv.Reset();
        ID3D11RenderTargetView* none = nullptr;
        i.ctx->OMSetRenderTargets(1, &none, nullptr);
        if (SUCCEEDED(i.swap->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN, 0)) && i.CreateRtv()) { i.w = w; i.h = h; }
    }
}

bool Overlay::BeginFrame() {
    Impl& i = *impl_;
    if (!i.visible || !i.rtv) return false;
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    return true;
}

bool Overlay::EndFrame() {
    Impl& i = *impl_;
    ImGui::Render();
    const float clear[4] = {0, 0, 0, 0};
    ID3D11RenderTargetView* rtv = i.rtv.Get();
    i.ctx->OMSetRenderTargets(1, &rtv, nullptr);
    i.ctx->ClearRenderTargetView(rtv, clear);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    const HRESULT hr = i.swap->Present(1, 0);
    return hr != DXGI_ERROR_DEVICE_REMOVED && hr != DXGI_ERROR_DEVICE_RESET;
}

ImVec2 Overlay::size() const { return {static_cast<float>(impl_->w), static_cast<float>(impl_->h)}; }

}  // namespace cs2::overlay
