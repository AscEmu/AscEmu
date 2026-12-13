/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "LauncherApp.hpp"

#include "BattleNetStatus.hpp"
#include "BuildProfiles.hpp"
#include "ClientLocator.hpp"
#include "GameLauncher.hpp"
#include "Palette.hpp"
#include "Shading.hpp"
#include "SystemTrust.hpp"
#include "Text.hpp"
#include "Wordmark.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cstring>
#include <cmath>
#include <condition_variable>
#include <exception>
#include <filesystem>
#include <format>
#include <mutex>
#include <optional>
#include <string_view>

#include <windows.h>
#include <shlobj.h>

#include <imgui.h>

namespace AscEmu::Launcher
{
    namespace
    {
        using Palette::color;

        constexpr auto ServiceCheckInterval = std::chrono::seconds(10);

        // layout in device independent pixels
        constexpr float TopBarHeight = 72.0f;
        constexpr float FooterHeight = 92.0f;
        constexpr float OuterMargin = 24.0f;
        constexpr float ContentInset = 14.0f;
        constexpr float WordmarkHeight = 32.0f;
        constexpr float WidgetWidth = 300.0f;
        constexpr float WidgetPadding = 16.0f;
        constexpr float WidgetGap = 16.0f;
        constexpr float PanelRounding = 4.0f;
        constexpr float ChipHeight = 24.0f;
        constexpr float ChipPadding = 10.0f;
        constexpr float DotRadius = 3.5f;
        constexpr float DotGap = 8.0f;
        constexpr float TitleRuleWidth = 460.0f;
        constexpr float TitleAccentWidth = 72.0f;
        constexpr float PlayButtonWidth = 225.0f;
        constexpr float PlayButtonHeight = 54.0f;
        constexpr float PlayButtonRounding = 3.0f;
        constexpr float DisabledOpacity = 0.45f;

        // letter spacing in parts of the font size
        constexpr float LabelSpacing = 0.14f;
        constexpr float ChipSpacing = 0.08f;

        // line height of the interface font for a font size of one
        constexpr float LineHeight = 1.33f;
        // the display font: line height and how far its capitals sit above the middle of the line
        constexpr float DisplayLineHeight = 1.0f;
        constexpr float DisplayCenterShift = 0.06f;

        // a frame that took longer moves the background only this far
        constexpr float LongestFrameSeconds = 0.1f;


        // font with its line height in device independent pixels
        struct TextStyle
        {
            ImFont* font;
            float size;
        };

        // draws in device independent pixels, the scale of the window is applied here
        class Canvas
        {
        public:
            Canvas(ImDrawList* drawList, const Theme& theme, ImVec2 origin, float scale) : m_drawList(drawList), m_theme(theme), m_origin(origin), m_scale(scale)
            {
            }

            ImVec2 toScreen(float x, float y) const
            {
                return ImVec2(std::floor(m_origin.x + x * m_scale), std::floor(m_origin.y + y * m_scale));
            }

            void fill(float left, float top, float right, float bottom, ImU32 fillColor, float rounding = 0.0f) const
            {
                m_drawList->AddRectFilled(toScreen(left, top), toScreen(right, bottom), fillColor, rounding * m_scale);
            }

            void fillVertical(float left, float top, float right, float bottom, ImU32 topColor, ImU32 bottomColor) const
            {
                m_drawList->AddRectFilledMultiColor(toScreen(left, top), toScreen(right, bottom), topColor, topColor, bottomColor, bottomColor);
            }

            void frame(float left, float top, float right, float bottom, ImU32 lineColor, float rounding) const
            {
                m_drawList->AddRect(toScreen(left, top), toScreen(right, bottom), lineColor, rounding * m_scale, getLineWidth());
            }

            // horizontal line
            void rule(float left, float right, float y, ImU32 lineColor) const
            {
                const ImVec2 start = toScreen(left, y);
                m_drawList->AddRectFilled(start, ImVec2(toScreen(right, y).x, start.y + getLineWidth()), lineColor);
            }

            // translucent box that lets the grid shine through
            void panel(float left, float top, float right, float bottom) const
            {
                fill(left, top, right, bottom, color(m_theme.panel, 0.86f), PanelRounding);
                frame(left, top, right, bottom, color(m_theme.line), PanelRounding);
            }

            void dot(float x, float y, float radius, unsigned int rgb, bool glowing) const
            {
                const ImVec2 center(m_origin.x + x * m_scale, m_origin.y + y * m_scale);
                if (glowing)
                    m_drawList->AddCircleFilled(center, (radius + 3.0f) * m_scale, color(rgb, 0.25f));
                m_drawList->AddCircleFilled(center, radius * m_scale, color(rgb));
            }

            // height of the text in device independent pixels
            float measure(const TextStyle& style, std::string_view text, float wrapWidth = 0.0f) const
            {
                return style.font->CalcTextSizeA(style.size * m_scale, FLT_MAX, wrapWidth * m_scale, text.data(), text.data() + text.size()).y / m_scale;
            }

            // draws the text and returns the y below it
            float text(const TextStyle& style, float x, float y, ImU32 textColor, std::string_view text, float wrapWidth = 0.0f) const
            {
                m_drawList->AddText(style.font, style.size * m_scale, toScreen(x, y), textColor, text.data(), text.data() + text.size(), wrapWidth * m_scale);
                return y + (wrapWidth > 0.0f ? measure(style, text, wrapWidth) : style.size);
            }

            // width of a line with extra room between its letters
            float spacedWidth(const TextStyle& style, std::string_view text, float spacing) const
            {
                float width = 0.0f;
                for (const char* letter = text.data(); letter != text.data() + text.size();)
                {
                    const char* next = getNextLetter(letter, text.data() + text.size());
                    width += getLetterWidth(style, letter, next);
                    if (next != text.data() + text.size())
                        width += spacing * style.size * m_scale;
                    letter = next;
                }
                return width / m_scale;
            }

            // draws one line with extra room between its letters and returns the y below it
            float spacedText(const TextStyle& style, float x, float y, ImU32 textColor, std::string_view text, float spacing) const
            {
                ImVec2 pen = toScreen(x, y);
                for (const char* letter = text.data(); letter != text.data() + text.size();)
                {
                    const char* next = getNextLetter(letter, text.data() + text.size());
                    m_drawList->AddText(style.font, style.size * m_scale, pen, textColor, letter, next);
                    pen.x += getLetterWidth(style, letter, next) + spacing * style.size * m_scale;
                    letter = next;
                }
                return y + style.size;
            }

        private:
            float getLineWidth() const
            {
                return std::max(1.0f, std::floor(m_scale + 0.5f));
            }

            // end of the UTF-8 letter that starts here
            static const char* getNextLetter(const char* letter, const char* end)
            {
                ++letter;
                while (letter != end && (static_cast<unsigned char>(*letter) & 0xC0) == 0x80)
                    ++letter;
                return letter;
            }

            // in pixels
            float getLetterWidth(const TextStyle& style, const char* letter, const char* next) const
            {
                return style.font->CalcTextSizeA(style.size * m_scale, FLT_MAX, 0.0f, letter, next).x;
            }

            ImDrawList* m_drawList;
            const Theme& m_theme;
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
        const std::string& server = m_loadedSettings.settings.server;
        std::memcpy(m_serverInput.data(), server.data(), std::min(server.size(), m_serverInput.size() - 1));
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

        m_semiboldFont = loadSystemFont(L"seguisb.ttf");
        if (m_semiboldFont == nullptr)
            m_semiboldFont = loadSystemFont(L"segoeuib.ttf");
        if (m_semiboldFont == nullptr)
            m_semiboldFont = m_regularFont;

        // headings in the narrow technical face of Windows, the interface font stands in for it
        m_displayFont = loadSystemFont(L"bahnschrift.ttf");
        if (m_displayFont != nullptr)
        {
            m_displayLineHeight = DisplayLineHeight;
            m_displayCenterShift = DisplayCenterShift;
        }
        else
        {
            m_displayFont = m_semiboldFont;
            m_displayLineHeight = LineHeight;
        }
    }

    void LauncherApp::start()
    {
        refreshClient();
        m_serviceThread = std::jthread([this](const std::stop_token& stopToken) { runServices(stopToken); });
    }

    void LauncherApp::runServices(const std::stop_token& stopToken)
    {
        while (!stopToken.stop_requested())
        {
            bool setup = false;
            {
                std::unique_lock lock(m_waitLock);
                setup = m_reconfigure;
                m_reconfigure = false;
            }

            if (setup)
                applyServerSettings(stopToken);

            refreshServer();

            std::unique_lock lock(m_waitLock);
            m_waitSignal.wait_for(lock, stopToken, ServiceCheckInterval, [this] { return m_reconfigure; });
        }
    }

    void LauncherApp::applyServerSettings(const std::stop_token& stopToken)
    {
        LauncherSettings settings;
        {
            const std::scoped_lock lock(m_stateLock);
            settings = m_loadedSettings.settings;
            m_serverNotice.clear();
        }

        std::string portalHost;
        std::string serverAddress = settings.serverAddress;
        uint16_t portalPort = 0;
        std::string activePortal = settings.portal;

        if (!settings.server.empty())
        {
            setPatchStatus("Resolving the server...");
            const ResolvedServer resolved = resolveServer(settings.server);
            if (resolved.ok)
            {
                portalHost = resolved.portalHost;
                serverAddress = resolved.serverAddress;
                portalPort = resolved.port;
                activePortal = std::format("{}:{}", resolved.portalHost, resolved.port);
            }
            else
            {
                const std::scoped_lock lock(m_stateLock);
                m_serverNotice = "Could not read the server: " + resolved.error;
            }
        }
        else
        {
            // no server set means the local default; a cleared field also resets a stale hosts override
            const PortalAddress portal = parsePortal(LauncherSettings{}.portal);
            portalHost = portal.host;
            portalPort = portal.port;
            serverAddress = LauncherSettings{}.serverAddress;
            activePortal = std::format("{}:{}", portal.host, portal.port);
        }

        {
            const std::scoped_lock lock(m_stateLock);
            m_activePortal = activePortal;
        }

        if (settings.autoConfigureHosts && !portalHost.empty() && portalPort != 0)
            ensureSystemTrust(portalHost, serverAddress, portalPort, settings.caCertificatePath,
                [this](const std::string& text) { setPatchStatus(text); }, stopToken);
    }

    void LauncherApp::requestReconfigure()
    {
        {
            const std::scoped_lock lock(m_waitLock);
            m_reconfigure = true;
        }
        m_waitSignal.notify_all();
    }

    void LauncherApp::refreshServer()
    {
        std::string portal;
        {
            const std::scoped_lock lock(m_stateLock);
            portal = m_activePortal.empty() ? m_loadedSettings.settings.portal : m_activePortal;
        }

        const BattleNetStatus status = checkBattleNet(portal);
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
            m_flavor = ClientFlavor::Forever;
            m_clientReady = false;
            m_buildText = std::format("{} not found", ExpectedBinaryNames);
            m_patchDetails = std::format("Place AscEmu Launcher.exe next to {}", ExpectedBinaryNames);
            return;
        }

        m_flavor = client->flavor;
        m_clientReady = isSupportedBuild(client->flavor, client->build);
        m_buildText = getBuildLabel(client->flavor, client->build);
        m_patchDetails = m_clientReady
            ? std::format("Supported {} build · {}", getFlavorName(client->flavor), getSupportedBuildRange(client->flavor))
            : std::format("Unsupported build · supported {}", getSupportedBuildRange(client->flavor));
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

        m_flavor = client->flavor;
        if (!isSupportedBuild(client->flavor, client->build))
        {
            m_clientReady = false;
            showMessage(std::format("Unsupported {} build {}. Supported builds are {}.", getFlavorName(client->flavor), client->build, getSupportedBuildRange(client->flavor)), MB_ICONWARNING);
            return;
        }

        LauncherSettings effective = m_loadedSettings.settings;
        {
            const std::scoped_lock lock(m_stateLock);
            if (!m_activePortal.empty())
                effective.portal = m_activePortal;
        }

        try
        {
            m_runningGame.reset();
            m_runningGame = launchGame(*client, effective, [this](const std::string& text) { setPatchStatus(text); });
            setPatchStatus("Game launched - waiting for region keys");
        }
        catch (const std::exception& exception)
        {
            setPatchStatus("Launch failed");
            showMessage(exception.what(), MB_ICONERROR);
        }
    }

    void LauncherApp::draw(float scale, bool animate)
    {
        std::string patchStatus;
        ServerState server;
        {
            const std::scoped_lock lock(m_stateLock);
            patchStatus = m_patchStatus;
            server = m_server;
        }

        if (animate)
            m_backdrop.advance(std::min(ImGui::GetIO().DeltaTime, LongestFrameSeconds));

        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->Pos);
        ImGui::SetNextWindowSize(viewport->Size);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::Begin("##launcher", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::PopStyleVar(3);

        ImDrawList* drawList = ImGui::GetWindowDrawList();

        const Theme& theme = getTheme(m_flavor);
        const std::array<GradientStop, 2> titleStops = {{ { 0.0f, theme.logoTop }, { 1.0f, theme.logoMiddle } }};
        const std::array<GradientStop, 2> playStops = {{ { 0.0f, theme.accent }, { 1.0f, theme.accentDeep } }};
        const std::array<GradientStop, 2> playHoverStops = {{ { 0.0f, theme.accentHigh }, { 1.0f, theme.accent } }};

        // name of the client for the headings, "FOREVER" / "MIDNIGHT"
        std::string flavorUpper = getFlavorName(m_flavor);
        for (char& letter : flavorUpper)
            letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));

        m_backdrop.draw(drawList, theme, viewport->Pos, viewport->Size, scale);

        const Canvas canvas(drawList, theme, viewport->Pos, scale);
        const float width = viewport->Size.x / scale;
        const float height = viewport->Size.y / scale;
        const float footerTop = height - FooterHeight;

        const auto body = [](ImFont* font, float size) { return TextStyle{ font, size * LineHeight }; };
        const auto display = [this](float size) { return TextStyle{ m_displayFont, size * m_displayLineHeight }; };
        // top of a display line whose capitals sit in the middle of a box
        const auto centerDisplay = [this](const TextStyle& style, float top, float boxHeight)
        {
            return top + (boxHeight - style.size) / 2.0f + style.size * m_displayCenterShift;
        };

        const TextStyle regularText = body(m_regularFont, 12.0f);
        const TextStyle strongText = body(m_semiboldFont, 12.5f);

        const unsigned int serverColor = !server.checked ? Palette::Idle : server.online ? Palette::Ok : Palette::Danger;

        // top bar with the wordmark
        canvas.fillVertical(0.0f, 0.0f, width, TopBarHeight, color(theme.panel, 0.95f), color(theme.background, 0.97f));
        canvas.rule(0.0f, width, TopBarHeight, color(theme.line));
        canvas.rule(0.0f, width, TopBarHeight + 1.0f, color(theme.grid, 0.25f));

        drawWordmark(drawList, theme, canvas.toScreen(OuterMargin, (TopBarHeight - WordmarkHeight) / 2.0f), std::floor(WordmarkHeight * scale));

        const TextStyle barLabel = display(12.5f);
        canvas.spacedText(barLabel, OuterMargin + getWordmarkWidth(WordmarkHeight) + 16.0f, centerDisplay(barLabel, 0.0f, TopBarHeight),
            color(theme.textDim), flavorUpper + " LAUNCHER", LabelSpacing);

        // state of the service as a chip on the right
        const std::string_view chipLabel = !server.checked ? "BATTLE.NET CHECKING" : server.online ? "BATTLE.NET ONLINE" : "BATTLE.NET OFFLINE";
        const TextStyle chipText = body(m_semiboldFont, 10.5f);
        const float chipWidth = 2.0f * ChipPadding + 2.0f * DotRadius + DotGap + canvas.spacedWidth(chipText, chipLabel, ChipSpacing);
        const float chipLeft = width - OuterMargin - chipWidth;
        const float chipTop = (TopBarHeight - ChipHeight) / 2.0f;
        canvas.fill(chipLeft, chipTop, chipLeft + chipWidth, chipTop + ChipHeight, color(serverColor, 0.08f), 2.0f);
        canvas.frame(chipLeft, chipTop, chipLeft + chipWidth, chipTop + ChipHeight, color(serverColor, 0.45f), 2.0f);
        canvas.dot(chipLeft + ChipPadding + DotRadius, chipTop + ChipHeight / 2.0f, DotRadius, serverColor, server.online);
        canvas.spacedText(chipText, chipLeft + ChipPadding + 2.0f * DotRadius + DotGap, chipTop + (ChipHeight - chipText.size) / 2.0f,
            color(serverColor), chipLabel, ChipSpacing);

        // settings button opens the logon server overlay
        const TextStyle gearText = body(m_semiboldFont, 10.5f);
        const std::string gearLabel = "SERVER";
        const float gearWidth = 2.0f * ChipPadding + canvas.spacedWidth(gearText, gearLabel, ChipSpacing);
        const float gearLeft = chipLeft - 10.0f - gearWidth;
        ImGui::SetCursorScreenPos(canvas.toScreen(gearLeft, chipTop));
        if (ImGui::InvisibleButton("##settings", ImVec2(gearWidth * scale, ChipHeight * scale)))
        {
            const std::string& current = m_loadedSettings.settings.server;
            m_serverInput.fill('\0');
            std::memcpy(m_serverInput.data(), current.data(), std::min(current.size(), m_serverInput.size() - 1));
            m_settingsOpen = true;
        }
        const bool gearHovered = ImGui::IsItemHovered();
        if (gearHovered)
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        canvas.fill(gearLeft, chipTop, gearLeft + gearWidth, chipTop + ChipHeight, color(theme.line, gearHovered ? 0.5f : 0.22f), 2.0f);
        canvas.spacedText(gearText, gearLeft + ChipPadding, chipTop + (ChipHeight - gearText.size) / 2.0f, color(theme.text), gearLabel, ChipSpacing);

        // widgets on the right: a panel with a heading, the function returns the top of its content
        const float columnLeft = width - OuterMargin - WidgetWidth;
        const float widgetLeft = columnLeft + WidgetPadding;
        const float widgetInner = WidgetWidth - 2.0f * WidgetPadding;
        const TextStyle widgetHeading = display(20.0f);
        const auto widget = [&](float top, std::string_view heading, float contentHeight)
        {
            const float headingBottom = top + WidgetPadding + widgetHeading.size + 7.0f;
            canvas.panel(columnLeft, top, columnLeft + WidgetWidth, headingBottom + 11.0f + contentHeight + WidgetPadding);
            canvas.text(widgetHeading, widgetLeft, top + WidgetPadding, color(theme.text), heading);
            canvas.rule(widgetLeft, widgetLeft + widgetInner, headingBottom, color(theme.line));
            return headingBottom + 11.0f;
        };

        // the build line wraps inside the panel
        float y = widget(TopBarHeight + OuterMargin, "Game", strongText.size + 4.0f + canvas.measure(regularText, m_buildText, widgetInner));
        y = canvas.text(strongText, widgetLeft, y, color(theme.text), "World of Warcraft") + 4.0f;
        y = canvas.text(regularText, widgetLeft, y, color(theme.textDim), m_buildText, widgetInner) + WidgetPadding;

        const float serverLeft = widgetLeft + 2.0f * DotRadius + DotGap;
        const float serverWidth = widgetInner - 2.0f * DotRadius - DotGap;
        y = widget(y + WidgetGap, "Services", canvas.measure(regularText, server.text, serverWidth));
        canvas.dot(widgetLeft + DotRadius, y + regularText.size / 2.0f, DotRadius, serverColor, server.online);
        const float serverBottom = canvas.text(regularText, serverLeft, y, color(server.checked && !server.online ? Palette::Danger : theme.text),
            server.text, serverWidth);
        if (ImGui::IsMouseHoveringRect(canvas.toScreen(widgetLeft, y), canvas.toScreen(widgetLeft + widgetInner, serverBottom)))
        {
            ImGui::PushStyleColor(ImGuiCol_PopupBg, color(theme.panel));
            ImGui::PushStyleColor(ImGuiCol_Border, color(theme.line));
            ImGui::PushStyleColor(ImGuiCol_Text, color(theme.text));
            ImGui::PushFont(m_regularFont, regularText.size * scale);
            ImGui::SetTooltip("%s", m_loadedSettings.path.empty() ? "default settings" : toUtf8(m_loadedSettings.path.native()).c_str());
            ImGui::PopFont();
            ImGui::PopStyleColor(3);
        }

        // title over the open grid
        const TextStyle titleLabel = display(14.0f);
        const TextStyle title = display(76.0f);
        const TextStyle titleText = body(m_regularFont, 17.0f);
        const float titleLeft = OuterMargin + ContentInset;
        const float titleRule = std::min(TitleRuleWidth, columnLeft - OuterMargin - titleLeft);
        const float titleHeight = titleLabel.size + 8.0f + title.size + 12.0f + 19.0f + titleText.size + 10.0f + regularText.size;

        y = TopBarHeight + (footerTop - TopBarHeight - titleHeight) / 2.0f;
        y = canvas.spacedText(titleLabel, titleLeft, y, color(theme.accent), "WORLD OF WARCRAFT", LabelSpacing) + 8.0f;

        // ivory lettering that turns to bronze at its foot
        const int titleVertex = drawList->VtxBuffer.Size;
        const float titleTop = y;
        y = canvas.text(title, titleLeft - 3.0f, y, IM_COL32_WHITE, getFlavorName(m_flavor)) + 12.0f;
        shadeVertical(drawList, titleVertex, canvas.toScreen(0.0f, titleTop + 0.08f * title.size).y, canvas.toScreen(0.0f, titleTop + 0.80f * title.size).y, titleStops);

        canvas.rule(titleLeft, titleLeft + titleRule, y, color(theme.line));
        canvas.rule(titleLeft, titleLeft + TitleAccentWidth, y, color(theme.accent));
        y = canvas.text(titleText, titleLeft, y + 19.0f, color(theme.text), "Because Burralis snitched") + 10.0f;
        canvas.text(regularText, titleLeft, y, color(theme.textDim), std::format("{} client support · builds {}", getFlavorName(m_flavor), getSupportedBuildRange(m_flavor)));

        // footer with the status and the play button
        canvas.fill(0.0f, footerTop, width, height, color(theme.background, 0.85f));
        canvas.rule(0.0f, width, footerTop, color(theme.line));

        const TextStyle statusText = body(m_semiboldFont, 13.0f);
        const TextStyle detailText = body(m_regularFont, 11.5f);
        y = footerTop + (FooterHeight - statusText.size - 3.0f - detailText.size) / 2.0f;
        y = canvas.text(statusText, titleLeft, y, color(theme.text), patchStatus) + 3.0f;
        canvas.text(detailText, titleLeft, y, color(theme.textDim), m_patchDetails);

        const bool canPlay = m_clientReady && server.online;
        const float playLeft = width - OuterMargin - PlayButtonWidth;
        const float playTop = footerTop + (FooterHeight - PlayButtonHeight) / 2.0f;
        const ImVec2 playMin = canvas.toScreen(playLeft, playTop);
        const ImVec2 playMax = canvas.toScreen(playLeft + PlayButtonWidth, playTop + PlayButtonHeight);

        ImGui::SetCursorScreenPos(playMin);
        ImGui::BeginDisabled(!canPlay);
        if (ImGui::InvisibleButton("##play", ImVec2(playMax.x - playMin.x, playMax.y - playMin.y)))
            m_playRequested = true;
        const bool playHovered = ImGui::IsItemHovered();
        ImGui::EndDisabled();
        if (playHovered)
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

        // light around the button while it can be used
        if (canPlay)
        {
            for (int ring = 1; ring <= 4; ++ring)
            {
                const float spread = static_cast<float>(ring) * 3.0f * scale;
                drawList->AddRectFilled(ImVec2(playMin.x - spread, playMin.y - spread), ImVec2(playMax.x + spread, playMax.y + spread),
                    color(theme.grid, playHovered ? 0.08f : 0.05f), PlayButtonRounding * scale + spread);
            }
        }

        const float playOpacity = canPlay ? 1.0f : DisabledOpacity;
        const int playVertex = drawList->VtxBuffer.Size;
        drawList->AddRectFilled(playMin, playMax, color(0xFFFFFF, playOpacity), PlayButtonRounding * scale);
        shadeVertical(drawList, playVertex, playMin.y, playMax.y, playHovered ? playHoverStops : playStops);

        const TextStyle playText = display(21.0f);
        const float playLabelWidth = canvas.spacedWidth(playText, "PLAY", LabelSpacing);
        canvas.spacedText(playText, playLeft + (PlayButtonWidth - playLabelWidth) / 2.0f, centerDisplay(playText, playTop, PlayButtonHeight),
            color(theme.onAccent, playOpacity), "PLAY", LabelSpacing);

        ImGui::End();

        if (m_settingsOpen)
            drawSettingsOverlay(theme, scale);
    }

    void LauncherApp::drawSettingsOverlay(const Theme& theme, float scale)
    {
        using Palette::color;

        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(460.0f * scale, 0.0f), ImGuiCond_Appearing);

        ImGui::PushStyleColor(ImGuiCol_WindowBg, color(theme.panel));
        ImGui::PushStyleColor(ImGuiCol_TitleBg, color(theme.panel));
        ImGui::PushStyleColor(ImGuiCol_TitleBgActive, color(theme.panel));
        ImGui::PushStyleColor(ImGuiCol_Border, color(theme.line));
        ImGui::PushStyleColor(ImGuiCol_Text, color(theme.text));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, color(theme.background));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, color(theme.background));
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, color(theme.background));
        ImGui::PushStyleColor(ImGuiCol_Button, color(theme.accentDeep));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, color(theme.accent));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, color(theme.accent));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18.0f * scale, 18.0f * scale));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.0f * scale, 6.0f * scale));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f * scale);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 3.0f * scale);
        ImGui::PushFont(m_regularFont, 15.0f * scale);

        bool open = true;
        if (ImGui::Begin("Logon server", &open, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::TextUnformatted("IP or domain of the logon server");
            ImGui::Spacing();
            ImGui::SetNextItemWidth(424.0f * scale);
            const bool entered = ImGui::InputText("##server", m_serverInput.data(), m_serverInput.size(), ImGuiInputTextFlags_EnterReturnsTrue);

            std::string notice;
            {
                const std::scoped_lock lock(m_stateLock);
                notice = m_serverNotice;
            }

            ImGui::Spacing();
            ImGui::PushStyleColor(ImGuiCol_Text, color(notice.empty() ? theme.textDim : Palette::Danger));
            ImGui::PushTextWrapPos(424.0f * scale);
            ImGui::TextUnformatted(notice.empty()
                ? "The launcher reads the host name from the server certificate, writes the portal, sets the hosts entry and trusts the certificate."
                : notice.c_str());
            ImGui::PopTextWrapPos();
            ImGui::PopStyleColor();

            ImGui::Spacing();
            ImGui::Spacing();
            const bool save = ImGui::Button("Save", ImVec2(100.0f * scale, 0.0f)) || entered;
            ImGui::SameLine();
            if (ImGui::Button("Cancel", ImVec2(100.0f * scale, 0.0f)))
                m_settingsOpen = false;

            if (save)
            {
                saveServerSetting();
                m_settingsOpen = false;
            }
        }
        ImGui::End();

        if (!open)
            m_settingsOpen = false;

        ImGui::PopFont();
        ImGui::PopStyleVar(4);
        ImGui::PopStyleColor(11);
    }

    void LauncherApp::saveServerSetting()
    {
        const std::string value(m_serverInput.data());

        LauncherSettings snapshot;
        {
            const std::scoped_lock lock(m_stateLock);
            m_loadedSettings.settings.server = value;
            snapshot = m_loadedSettings.settings;
        }

        const std::filesystem::path path = getSettingsSavePath(m_loadedSettings);
        if (saveSettings(snapshot, path))
            m_loadedSettings.path = path;
        else
        {
            const std::scoped_lock lock(m_stateLock);
            m_serverNotice = "Could not save launcher.json";
        }

        requestReconfigure();
    }
}
