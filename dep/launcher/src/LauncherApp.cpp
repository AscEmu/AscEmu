/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "LauncherApp.hpp"

#include "BattleNetStatus.hpp"
#include "BuildProfiles.hpp"
#include "ClientLocator.hpp"
#include "GameLauncher.hpp"
#include "SystemTrust.hpp"
#include "Text.hpp"

#include <chrono>
#include <cmath>
#include <condition_variable>
#include <exception>
#include <filesystem>
#include <format>
#include <mutex>
#include <optional>

#include <windows.h>
#include <shlobj.h>

#include <imgui.h>

namespace AscEmu::Launcher
{
    namespace
    {
        constexpr auto ServiceCheckInterval = std::chrono::seconds(10);

        constexpr ImU32 rgb(unsigned int color)
        {
            return IM_COL32((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF, 255);
        }

        constexpr ImU32 BackgroundColor = rgb(0x090D14);
        constexpr ImU32 SidebarColor = rgb(0x0C121C);
        constexpr ImU32 BorderColor = rgb(0x1B2738);
        constexpr ImU32 PanelColor = rgb(0x111824);
        constexpr ImU32 FooterColor = rgb(0x0D141E);
        constexpr ImU32 AccentColor = rgb(0x2F8CFF);
        constexpr ImU32 AccentHoverColor = rgb(0x4FA0FF);
        constexpr ImU32 TextColor = rgb(0xF4F7FB);
        constexpr ImU32 MutedColor = rgb(0x8D9AAF);
        constexpr ImU32 SuccessColor = rgb(0x57D18C);
        constexpr ImU32 DangerColor = rgb(0xFF6B73);
        constexpr ImU32 HeroLabelColor = rgb(0xAFCBEE);
        constexpr ImU32 HeroStartColor = rgb(0x172A46);
        constexpr ImU32 HeroMiddleColor = rgb(0x0F1A29);
        constexpr ImU32 HeroEndColor = rgb(0x0A0E15);

        // layout in device independent pixels
        constexpr float SidebarWidth = 228.0f;
        constexpr float SidebarMargin = 22.0f;
        constexpr float FooterHeight = 92.0f;
        constexpr float ContentMargin = 34.0f;
        constexpr float FooterMargin = 16.0f;
        constexpr float PlayButtonWidth = 225.0f;
        constexpr float PlayButtonHeight = 58.0f;
        constexpr float DisabledOpacity = 0.45f;

        // line height of the interface font for a font size of one
        constexpr float LineHeight = 1.33f;

        // draws in device independent pixels, the scale of the window is applied here
        class Canvas
        {
        public:
            Canvas(ImDrawList* drawList, ImVec2 origin, float scale) : m_drawList(drawList), m_origin(origin), m_scale(scale)
            {
            }

            float scale() const { return m_scale; }

            ImVec2 toScreen(float x, float y) const
            {
                return ImVec2(std::floor(m_origin.x + x * m_scale), std::floor(m_origin.y + y * m_scale));
            }

            void fill(float left, float top, float right, float bottom, ImU32 color, float rounding = 0.0f) const
            {
                m_drawList->AddRectFilled(toScreen(left, top), toScreen(right, bottom), color, rounding * m_scale);
            }

            void fillGradient(float left, float top, float right, float bottom, ImU32 start, ImU32 middle, ImU32 end) const
            {
                m_drawList->AddRectFilledMultiColor(toScreen(left, top), toScreen(right, bottom), start, middle, end, middle);
            }

            static float heightOf(float fontSize)
            {
                return fontSize * LineHeight;
            }

            // height of the text in device independent pixels
            float measure(ImFont* font, float fontSize, const std::string& text, float wrapWidth = 0.0f) const
            {
                const float pixelSize = heightOf(fontSize) * m_scale;
                return font->CalcTextSizeA(pixelSize, FLT_MAX, wrapWidth * m_scale, text.data(), text.data() + text.size()).y / m_scale;
            }

            // draws the text and returns the y below it
            float text(ImFont* font, float fontSize, float x, float y, ImU32 color, const std::string& text, float wrapWidth = 0.0f) const
            {
                const float pixelSize = heightOf(fontSize) * m_scale;
                m_drawList->AddText(font, pixelSize, toScreen(x, y), color, text.data(), text.data() + text.size(), wrapWidth * m_scale);
                return y + (wrapWidth > 0.0f ? measure(font, fontSize, text, wrapWidth) : heightOf(fontSize));
            }

        private:
            ImDrawList* m_drawList;
            ImVec2 m_origin;
            float m_scale;
        };

        std::filesystem::path getFontsDirectory()
        {
            std::filesystem::path directory;

            wchar_t* fonts = nullptr;
            if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Fonts, 0, nullptr, &fonts)))
                directory = fonts;
            CoTaskMemFree(fonts);
            return directory;
        }

        // a font of the system, nothing when the file is missing
        ImFont* loadSystemFont(const wchar_t* fileName)
        {
            const std::filesystem::path path = getFontsDirectory() / fileName;

            std::error_code error;
            if (!std::filesystem::is_regular_file(path, error))
                return nullptr;

            ImFontConfig config;
            config.Flags |= ImFontFlags_NoLoadError;
            return ImGui::GetIO().Fonts->AddFontFromFileTTF(toUtf8(path.native()).c_str(), 16.0f, &config);
        }
    }

    LauncherApp::LauncherApp(void* windowHandle, std::function<void()> requestRedraw)
        : m_windowHandle(windowHandle), m_requestRedraw(std::move(requestRedraw)), m_loadedSettings(loadSettings())
    {
    }

    LauncherApp::~LauncherApp()
    {
        if (m_serviceThread.joinable())
        {
            m_serviceThread.request_stop();
            m_serviceThread.join();
        }

        m_runningGame.reset();
    }

    void LauncherApp::loadFonts()
    {
        m_regularFont = loadSystemFont(L"segoeui.ttf");
        if (m_regularFont == nullptr)
            m_regularFont = ImGui::GetIO().Fonts->AddFontDefault();

        m_boldFont = loadSystemFont(L"segoeuib.ttf");
        if (m_boldFont == nullptr)
            m_boldFont = m_regularFont;

        m_semiboldFont = loadSystemFont(L"seguisb.ttf");
        if (m_semiboldFont == nullptr)
            m_semiboldFont = m_boldFont;
    }

    void LauncherApp::start()
    {
        refreshClient();
        m_serviceThread = std::jthread([this](const std::stop_token& stopToken) { runServices(stopToken); });
    }

    void LauncherApp::runServices(const std::stop_token& stopToken)
    {
        const LauncherSettings& settings = m_loadedSettings.settings;

        if (settings.autoConfigureHosts)
        {
            const PortalAddress portal = parsePortal(settings.portal);
            ensureSystemTrust(portal.host, settings.serverAddress, portal.port, settings.caCertificatePath,
                [this](const std::string& text) { setPatchStatus(text); }, stopToken);
        }

        std::mutex waitLock;
        std::condition_variable_any waitSignal;

        while (!stopToken.stop_requested())
        {
            refreshServer();

            std::unique_lock lock(waitLock);
            waitSignal.wait_for(lock, stopToken, ServiceCheckInterval, [] { return false; });
        }
    }

    void LauncherApp::refreshServer()
    {
        const BattleNetStatus status = checkBattleNet(m_loadedSettings.settings.portal);
        {
            const std::scoped_lock lock(m_stateLock);
            m_server.text = "Battle.net: " + status.text;
            m_server.checked = true;
            m_server.online = status.online;
        }
        m_requestRedraw();
    }

    void LauncherApp::refreshClient()
    {
        const std::optional<ClientInfo> client = locateClient();
        if (!client)
        {
            m_clientReady = false;
            m_buildText = std::format("{} not found", ExpectedBinaryNames);
            m_patchDetails = std::format("Place AscEmu Launcher.exe next to {}", ExpectedBinaryNames);
            return;
        }

        m_clientReady = isSupportedBuild(client->build);
        m_buildText = getBuildLabel(client->build);
        m_patchDetails = m_clientReady
            ? std::format("Supported Forever build · {}", getSupportedBuildRange())
            : std::format("Unsupported build · supported {}", getSupportedBuildRange());
    }

    void LauncherApp::setPatchStatus(const std::string& text)
    {
        {
            const std::scoped_lock lock(m_stateLock);
            m_patchStatus = text;
        }
        m_requestRedraw();
    }

    void LauncherApp::showMessage(const std::string& text, unsigned int icon) const
    {
        MessageBoxW(static_cast<HWND>(m_windowHandle), toWide(text).c_str(), L"AscEmu Launcher", MB_OK | icon);
    }

    void LauncherApp::processRequests()
    {
        if (!m_playRequested)
            return;

        m_playRequested = false;
        play();
    }

    void LauncherApp::play()
    {
        const std::optional<ClientInfo> client = locateClient();
        if (!client)
        {
            m_clientReady = false;
            showMessage(std::format("{} was not found next to AscEmu Launcher.exe.", ExpectedBinaryNames), MB_ICONINFORMATION);
            return;
        }

        if (!isSupportedBuild(client->build))
        {
            m_clientReady = false;
            showMessage(std::format("Unsupported Forever build {}. Supported builds are {} through {}.", client->build, MinSupportedBuild, MaxSupportedBuild), MB_ICONWARNING);
            return;
        }

        try
        {
            m_runningGame.reset();
            m_runningGame = launchGame(*client, m_loadedSettings.settings, [this](const std::string& text) { setPatchStatus(text); });
            setPatchStatus("Game launched - waiting for region keys");
        }
        catch (const std::exception& exception)
        {
            setPatchStatus("Launch failed");
            showMessage(exception.what(), MB_ICONERROR);
        }
    }

    void LauncherApp::draw(float scale)
    {
        std::string patchStatus;
        ServerState server;
        {
            const std::scoped_lock lock(m_stateLock);
            patchStatus = m_patchStatus;
            server = m_server;
        }

        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->Pos);
        ImGui::SetNextWindowSize(viewport->Size);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::Begin("##launcher", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::PopStyleVar(3);

        const Canvas canvas(ImGui::GetWindowDrawList(), viewport->Pos, scale);
        const float width = viewport->Size.x / scale;
        const float height = viewport->Size.y / scale;
        const float footerTop = height - FooterHeight;

        canvas.fill(0.0f, 0.0f, width, height, BackgroundColor);

        // sidebar
        canvas.fill(0.0f, 0.0f, SidebarWidth, height, SidebarColor);
        canvas.fill(SidebarWidth - 1.0f, 0.0f, SidebarWidth, height, BorderColor);

        const float sidebarInner = SidebarWidth - 2.0f * SidebarMargin;
        float y = canvas.text(m_boldFont, 27.0f, SidebarMargin, SidebarMargin, TextColor, "ASCEMU");
        y = canvas.text(m_semiboldFont, 12.0f, SidebarMargin, y, AccentColor, "LAUNCHER");

        y = canvas.text(m_semiboldFont, 10.0f, SidebarMargin, y + 46.0f, MutedColor, "GAME") + 8.0f;

        // the build line wraps inside the panel
        constexpr float PanelPadding = 13.0f;
        const float panelInner = sidebarInner - 2.0f * PanelPadding;
        const float panelHeight = 2.0f * PanelPadding + Canvas::heightOf(12.0f) + 4.0f + canvas.measure(m_regularFont, 12.0f, m_buildText, panelInner);
        canvas.fill(SidebarMargin, y, SidebarMargin + sidebarInner, y + panelHeight, PanelColor, 7.0f);
        const float buildTop = canvas.text(m_semiboldFont, 12.0f, SidebarMargin + PanelPadding, y + PanelPadding, TextColor, "World of Warcraft") + 4.0f;
        canvas.text(m_regularFont, 12.0f, SidebarMargin + PanelPadding, buildTop, MutedColor, m_buildText, panelInner);
        y += panelHeight;

        y = canvas.text(m_semiboldFont, 10.0f, SidebarMargin, y + 28.0f, MutedColor, "SERVICES") + 8.0f;

        const ImU32 serverColor = !server.checked ? MutedColor : server.online ? SuccessColor : DangerColor;
        const float serverBottom = canvas.text(m_regularFont, 12.0f, SidebarMargin, y, serverColor, server.text, sidebarInner);
        if (ImGui::IsMouseHoveringRect(canvas.toScreen(SidebarMargin, y), canvas.toScreen(SidebarMargin + sidebarInner, serverBottom)))
        {
            ImGui::PushFont(m_regularFont, Canvas::heightOf(12.0f) * scale);
            ImGui::SetTooltip("%s", m_loadedSettings.path.empty() ? "default settings" : toUtf8(m_loadedSettings.path.native()).c_str());
            ImGui::PopFont();
        }

        // title area
        canvas.fillGradient(SidebarWidth, 0.0f, width, footerTop, HeroStartColor, HeroMiddleColor, HeroEndColor);

        const float titleHeight = Canvas::heightOf(12.0f) + 2.0f + Canvas::heightOf(54.0f) + 5.0f + Canvas::heightOf(17.0f) + 24.0f + Canvas::heightOf(12.0f);
        const float titleLeft = SidebarWidth + ContentMargin;
        y = (footerTop - titleHeight) / 2.0f;
        y = canvas.text(m_semiboldFont, 12.0f, titleLeft, y, HeroLabelColor, "WORLD OF WARCRAFT");
        y = canvas.text(m_boldFont, 54.0f, titleLeft, y + 2.0f, TextColor, "Forever");
        y = canvas.text(m_regularFont, 17.0f, titleLeft, y + 5.0f, MutedColor, "Powered by AscEmu");
        canvas.text(m_regularFont, 12.0f, titleLeft, y + 24.0f, MutedColor, std::format("Forever client support · builds {}", getSupportedBuildRange()));

        // footer with the status and the play button
        canvas.fill(SidebarWidth, footerTop, width, height, FooterColor);
        canvas.fill(SidebarWidth, footerTop, width, footerTop + 1.0f, BorderColor);

        const float statusHeight = Canvas::heightOf(12.0f) + 4.0f + Canvas::heightOf(11.0f);
        y = footerTop + (FooterHeight - statusHeight) / 2.0f;
        y = canvas.text(m_semiboldFont, 12.0f, titleLeft, y, TextColor, patchStatus);
        canvas.text(m_regularFont, 11.0f, titleLeft, y + 4.0f, MutedColor, m_patchDetails);

        const bool canPlay = m_clientReady && server.online;
        ImGui::SetCursorScreenPos(canvas.toScreen(width - ContentMargin - PlayButtonWidth, footerTop + (FooterHeight - PlayButtonHeight) / 2.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 5.0f * scale);
        ImGui::PushStyleVar(ImGuiStyleVar_DisabledAlpha, DisabledOpacity);
        ImGui::PushStyleColor(ImGuiCol_Button, AccentColor);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, AccentHoverColor);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, AccentHoverColor);
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32_WHITE);
        ImGui::PushFont(m_semiboldFont, Canvas::heightOf(20.0f) * scale);
        ImGui::BeginDisabled(!canPlay);
        if (ImGui::Button("PLAY", ImVec2(PlayButtonWidth * scale, PlayButtonHeight * scale)))
            m_playRequested = true;
        if (ImGui::IsItemHovered())
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        ImGui::EndDisabled();
        ImGui::PopFont();
        ImGui::PopStyleColor(4);
        ImGui::PopStyleVar(2);

        ImGui::End();
    }
}
