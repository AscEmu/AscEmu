/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "LauncherApp.hpp"
#include "Resources.hpp"

#include <algorithm>
#include <cwchar>
#include <memory>

#include <windows.h>
#include <d3d11.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <wrl/client.h>

#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

namespace
{
    using AscEmu::Launcher::LauncherApp;
    using Microsoft::WRL::ComPtr;

    constexpr wchar_t WindowClassName[] = L"AscEmuLauncherWindow";
    constexpr wchar_t WindowTitle[] = L"AscEmu Launcher";

    // window size in device independent pixels
    constexpr int DefaultWidth = 1240;
    constexpr int DefaultHeight = 700;
    constexpr int MinimumWidth = 1040;
    constexpr int MinimumHeight = 620;

    // posted by worker threads when the window has something new to show
    constexpr UINT RedrawMessage = WM_APP + 1;
    // frames drawn after the last message, hover and click effects need more than one
    constexpr int FramesAfterInput = 3;
    constexpr DWORD IdleWaitMs = 250;
    // wait between two frames while the background moves
    constexpr DWORD AnimationWaitMs = 12;

    constexpr float ClearColor[4] = { 0.027f, 0.051f, 0.071f, 1.0f };

    class LauncherWindow
    {
    public:
        ~LauncherWindow();

        bool create(HINSTANCE instance);
        int run();

    private:
        static LRESULT CALLBACK windowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
        LRESULT handleMessage(UINT message, WPARAM wParam, LPARAM lParam);

        bool createDevice();
        void createRenderTarget();
        void placeWindow() const;
        void readAnimationSetting();
        bool isAnimated() const;
        void renderFrame();

        int scaled(int value) const { return MulDiv(value, static_cast<int>(m_dpi), USER_DEFAULT_SCREEN_DPI); }

        HWND m_window = nullptr;
        UINT m_dpi = USER_DEFAULT_SCREEN_DPI;
        UINT m_pendingWidth = 0;
        UINT m_pendingHeight = 0;
        int m_framesPending = FramesAfterInput;
        bool m_interfaceReady = false;
        bool m_animationsEnabled = true;

        ComPtr<ID3D11Device> m_device;
        ComPtr<ID3D11DeviceContext> m_deviceContext;
        ComPtr<IDXGISwapChain> m_swapChain;
        ComPtr<ID3D11RenderTargetView> m_renderTarget;

        std::unique_ptr<LauncherApp> m_app;
    };

    LauncherWindow::~LauncherWindow()
    {
        m_app.reset();

        if (m_interfaceReady)
        {
            ImGui_ImplDX11_Shutdown();
            ImGui_ImplWin32_Shutdown();
            ImGui::DestroyContext();
        }

        if (m_window != nullptr)
            DestroyWindow(m_window);
    }

    bool LauncherWindow::create(HINSTANCE instance)
    {
        WNDCLASSEXW windowClass{};
        windowClass.cbSize = sizeof(windowClass);
        windowClass.style = CS_HREDRAW | CS_VREDRAW;
        windowClass.lpfnWndProc = windowProcedure;
        windowClass.hInstance = instance;
        windowClass.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(IDI_APPICON));
        windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        windowClass.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
        windowClass.lpszClassName = WindowClassName;
        if (RegisterClassExW(&windowClass) == 0)
            return false;

        m_window = CreateWindowExW(0, WindowClassName, WindowTitle, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, DefaultWidth, DefaultHeight,
            nullptr, nullptr, instance, this);
        if (m_window == nullptr)
            return false;

        // dark title bar
        const BOOL darkTitle = TRUE;
        DwmSetWindowAttribute(m_window, DWMWA_USE_IMMERSIVE_DARK_MODE, &darkTitle, sizeof(darkTitle));

        m_dpi = GetDpiForWindow(m_window);
        placeWindow();
        readAnimationSetting();

        if (!createDevice())
            return false;

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        ImGui::StyleColorsDark();

        ImGui_ImplWin32_Init(m_window);
        ImGui_ImplDX11_Init(m_device.Get(), m_deviceContext.Get());
        m_interfaceReady = true;

        const HWND window = m_window;
        m_app = std::make_unique<LauncherApp>(m_window, [window] { PostMessageW(window, RedrawMessage, 0, 0); });
        m_app->loadFonts();

        ShowWindow(m_window, SW_SHOWDEFAULT);
        UpdateWindow(m_window);

        m_app->start();
        return true;
    }

    // default size for the DPI of the window, centered on the work area of its monitor
    void LauncherWindow::placeWindow() const
    {
        MONITORINFO monitor{};
        monitor.cbSize = sizeof(monitor);
        if (!GetMonitorInfoW(MonitorFromWindow(m_window, MONITOR_DEFAULTTONEAREST), &monitor))
            return;

        const int workWidth = monitor.rcWork.right - monitor.rcWork.left;
        const int workHeight = monitor.rcWork.bottom - monitor.rcWork.top;
        const int width = std::min(scaled(DefaultWidth), workWidth);
        const int height = std::min(scaled(DefaultHeight), workHeight);

        SetWindowPos(m_window, nullptr, monitor.rcWork.left + (workWidth - width) / 2, monitor.rcWork.top + (workHeight - height) / 2, width, height,
            SWP_NOZORDER | SWP_NOACTIVATE);
    }

    // follows the Windows setting for animations inside of windows
    void LauncherWindow::readAnimationSetting()
    {
        BOOL enabled = TRUE;
        if (SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0))
            m_animationsEnabled = enabled != FALSE;
    }

    // the background only moves while the launcher is the window in front
    bool LauncherWindow::isAnimated() const
    {
        return m_animationsEnabled && GetForegroundWindow() == m_window;
    }

    bool LauncherWindow::createDevice()
    {
        DXGI_SWAP_CHAIN_DESC description{};
        description.BufferCount = 2;
        description.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        description.OutputWindow = m_window;
        description.SampleDesc.Count = 1;
        description.Windowed = TRUE;
        description.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

        // the software renderer takes over on machines without a usable graphics driver
        for (const D3D_DRIVER_TYPE driver : { D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP })
        {
            D3D_FEATURE_LEVEL level{};
            if (SUCCEEDED(D3D11CreateDeviceAndSwapChain(nullptr, driver, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &description,
                &m_swapChain, &m_device, &level, &m_deviceContext)))
            {
                createRenderTarget();
                return true;
            }
        }

        return false;
    }

    void LauncherWindow::createRenderTarget()
    {
        ComPtr<ID3D11Texture2D> backBuffer;
        if (SUCCEEDED(m_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer))))
            m_device->CreateRenderTargetView(backBuffer.Get(), nullptr, &m_renderTarget);
    }

    void LauncherWindow::renderFrame()
    {
        if (m_pendingWidth != 0 && m_pendingHeight != 0)
        {
            m_renderTarget.Reset();
            m_swapChain->ResizeBuffers(0, m_pendingWidth, m_pendingHeight, DXGI_FORMAT_UNKNOWN, 0);
            m_pendingWidth = 0;
            m_pendingHeight = 0;
            createRenderTarget();
        }

        if (!m_renderTarget)
            return;

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        m_app->draw(static_cast<float>(m_dpi) / static_cast<float>(USER_DEFAULT_SCREEN_DPI), isAnimated());

        ImGui::Render();

        ID3D11RenderTargetView* const target = m_renderTarget.Get();
        m_deviceContext->OMSetRenderTargets(1, &target, nullptr);
        m_deviceContext->ClearRenderTargetView(target, ClearColor);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        m_swapChain->Present(1, 0);

        m_app->processRequests();
    }

    int LauncherWindow::run()
    {
        for (;;)
        {
            if (m_framesPending == 0)
                MsgWaitForMultipleObjects(0, nullptr, FALSE, isAnimated() ? AnimationWaitMs : IdleWaitMs, QS_ALLINPUT);

            MSG message{};
            while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
            {
                if (message.message == WM_QUIT)
                    return static_cast<int>(message.wParam);

                TranslateMessage(&message);
                DispatchMessageW(&message);
                m_framesPending = FramesAfterInput;
            }

            if (IsIconic(m_window))
            {
                m_framesPending = 0;
                continue;
            }

            renderFrame();
            if (m_framesPending > 0)
                --m_framesPending;
        }
    }

    LRESULT CALLBACK LauncherWindow::windowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
    {
        if (message == WM_NCCREATE)
        {
            const CREATESTRUCTW* creation = reinterpret_cast<const CREATESTRUCTW*>(lParam);
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(creation->lpCreateParams));
            static_cast<LauncherWindow*>(creation->lpCreateParams)->m_window = window;
        }

        if (ImGui::GetCurrentContext() != nullptr && ImGui_ImplWin32_WndProcHandler(window, message, wParam, lParam))
            return 1;

        if (LauncherWindow* self = reinterpret_cast<LauncherWindow*>(GetWindowLongPtrW(window, GWLP_USERDATA)))
            return self->handleMessage(message, wParam, lParam);

        return DefWindowProcW(window, message, wParam, lParam);
    }

    LRESULT LauncherWindow::handleMessage(UINT message, WPARAM wParam, LPARAM lParam)
    {
        switch (message)
        {
            case WM_SIZE:
                if (wParam != SIZE_MINIMIZED)
                {
                    m_pendingWidth = LOWORD(lParam);
                    m_pendingHeight = HIWORD(lParam);
                }
                return 0;
            case WM_GETMINMAXINFO:
            {
                MINMAXINFO* limits = reinterpret_cast<MINMAXINFO*>(lParam);
                limits->ptMinTrackSize.x = scaled(MinimumWidth);
                limits->ptMinTrackSize.y = scaled(MinimumHeight);
                return 0;
            }
            case WM_DPICHANGED:
            {
                m_dpi = HIWORD(wParam);
                const RECT* suggested = reinterpret_cast<const RECT*>(lParam);
                SetWindowPos(m_window, nullptr, suggested->left, suggested->top, suggested->right - suggested->left, suggested->bottom - suggested->top,
                    SWP_NOZORDER | SWP_NOACTIVATE);
                return 0;
            }
            case WM_SETTINGCHANGE:
                readAnimationSetting();
                break;
            case WM_SYSCOMMAND:
                // no window menu on ALT
                if ((wParam & 0xFFF0) == SC_KEYMENU)
                    return 0;
                break;
            case WM_DESTROY:
                m_window = nullptr;
                PostQuitMessage(0);
                return 0;
            default:
                break;
        }

        return DefWindowProcW(m_window, message, wParam, lParam);
    }

    // "--forever-test none" of the old development launcher is still accepted, any other mode is refused
    bool hasValidArguments()
    {
        int count = 0;
        wchar_t** arguments = CommandLineToArgvW(GetCommandLineW(), &count);
        if (arguments == nullptr)
            return true;

        bool valid = true;
        for (int index = 1; index < count; ++index)
        {
            if (_wcsicmp(arguments[index], L"--forever-test") != 0)
                continue;

            if (index + 1 >= count || _wcsicmp(arguments[index + 1], L"none") != 0)
            {
                valid = false;
                break;
            }
            ++index;
        }

        LocalFree(arguments);
        return valid;
    }
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE /*previousInstance*/, PWSTR /*commandLine*/, int /*showCommand*/)
{
    if (!hasValidArguments())
    {
        MessageBoxW(nullptr, L"Only '--forever-test none' is currently supported.", WindowTitle, MB_OK | MB_ICONERROR);
        return 2;
    }

    LauncherWindow window;
    if (!window.create(instance))
    {
        MessageBoxW(nullptr, L"The launcher window could not be created.", WindowTitle, MB_OK | MB_ICONERROR);
        return 1;
    }

    return window.run();
}
