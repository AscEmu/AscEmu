/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "Backdrop.hpp"
#include "ClientFlavor.hpp"
#include "RegionKeyMonitor.hpp"
#include "Settings.hpp"

#include <functional>
#include <memory>
#include <mutex>
#include <stop_token>
#include <string>
#include <thread>

struct ImFont;

namespace AscEmu::Launcher
{
    // State and user interface of the launcher window.
    class LauncherApp
    {
    public:
        // requestRedraw is called from worker threads when something on screen changed
        LauncherApp(void* windowHandle, std::function<void()> requestRedraw);
        ~LauncherApp();

        LauncherApp(const LauncherApp&) = delete;
        LauncherApp& operator=(const LauncherApp&) = delete;

        void loadFonts();
        // begins the background work: host and certificate setup, then the service check
        void start();

        // draws one frame, scale is the DPI factor of the window, animate moves the background on
        void draw(float scale, bool animate);
        // runs what the last frame asked for, outside of the frame
        void processRequests();

    private:
        struct ServerState
        {
            std::string text = "Battle.net: checking...";
            bool checked = false;
            bool online = false;
        };

        void runServices(const std::stop_token& stopToken);
        void refreshServer();
        void refreshClient();
        void setPatchStatus(const std::string& text);
        void play();
        void showMessage(const std::string& text, unsigned int icon) const;

        void* m_windowHandle;
        std::function<void()> m_requestRedraw;
        LoadedSettings m_loadedSettings;

        ImFont* m_regularFont = nullptr;
        ImFont* m_semiboldFont = nullptr;
        ImFont* m_displayFont = nullptr;
        // line height and optical centering of the display font in parts of its size
        float m_displayLineHeight = 1.0f;
        float m_displayCenterShift = 0.0f;

        Backdrop m_backdrop;

        ClientFlavor m_flavor = ClientFlavor::Forever;
        std::string m_buildText = "Forever";
        std::string m_patchDetails = "AscEmu Forever";
        bool m_clientReady = false;
        bool m_playRequested = false;

        // shared with the worker threads
        std::mutex m_stateLock;
        std::string m_patchStatus = "Ready";
        ServerState m_server;

        std::unique_ptr<RegionKeyMonitor> m_runningGame;
        std::jthread m_serviceThread;
    };
}
