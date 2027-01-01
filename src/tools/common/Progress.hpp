/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <string>
#include <utility>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#else
#include <sys/ioctl.h>
#include <unistd.h>
#endif

// The percentage of one part of the work, written over the same line again and again:
//     Buildings and trees   [##########--------------]  42 %    9831 / 23409     6 min left
// It goes to stderr: ascemu_extractor shows that and keeps the other text of a tool in a file.
// step() can be called from every thread. Other text has to go through message(), else it is
// written behind the percentage.
class Progress
{
public:
    Progress(std::string name, size_t total) : m_name(std::move(name)), m_total(total), m_start(Clock::now()), m_lastPrint(m_start)
    {
        if (m_total != 0)
            print(m_start);
        s_current = this;
    }

    Progress(Progress const&) = delete;
    Progress& operator=(Progress const&) = delete;

    ~Progress()
    {
        s_current = nullptr;
        std::lock_guard<std::mutex> const lock(m_mutex);
        endLine();
    }

    // printf on a line of its own. The text ends with a line break.
    static void message(char const* format, ...)
    {
        char text[1024];
        va_list arguments;
        va_start(arguments, format);
        vsnprintf(text, sizeof(text), format, arguments);
        va_end(arguments);

        // names out of the client can hold bytes that are no text in the window
        for (char* c = text; *c != '\0'; ++c)
            if (static_cast<unsigned char>(*c) >= 0x80)
                *c = '?';

        if (Progress* const current = s_current)
            current->printAbove(text);
        else
            printf("%s", text);
    }

    void step(size_t count = 1)
    {
        std::lock_guard<std::mutex> const lock(m_mutex);
        set(m_done + count);
    }

    void moveTo(size_t done)
    {
        std::lock_guard<std::mutex> const lock(m_mutex);
        set(done);
    }

    // Everything is done: for a total that was only an estimate, and before other text is printed.
    void finish()
    {
        std::lock_guard<std::mutex> const lock(m_mutex);
        m_done = m_total;
        endLine();
    }

private:
    using Clock = std::chrono::steady_clock;

    static constexpr size_t BAR_LENGTH = 24;

    static constexpr std::chrono::milliseconds PRINT_INTERVAL{ 500 };
    static constexpr double SECONDS_BEFORE_ESTIMATE = 15.0;    // the first items say too little about the rest

    void set(size_t done)
    {
        m_done = std::min(done, m_total);

        auto const now = Clock::now();
        if (!m_isEnded && now - m_lastPrint >= PRINT_INTERVAL)
            print(now);
    }

    void printAbove(char const* text)
    {
        std::lock_guard<std::mutex> const lock(m_mutex);
        if (m_isEnded || m_total == 0)
        {
            printf("%s", text);
            return;
        }

        fprintf(stderr, "\r%s\r", std::string(m_lineLength, ' ').c_str());
        fflush(stderr);
        printf("%s", text);
        fflush(stdout);
        print(Clock::now());
    }

    void endLine()
    {
        if (m_isEnded || m_total == 0)
            return;

        m_isEnded = true;
        print(Clock::now());
        fprintf(stderr, "\n");
    }

    static size_t windowWidth()
    {
#ifdef _WIN32
        CONSOLE_SCREEN_BUFFER_INFO info{};
        if (GetConsoleScreenBufferInfo(GetStdHandle(STD_ERROR_HANDLE), &info))
            return static_cast<size_t>(info.srWindow.Right - info.srWindow.Left + 1);
#else
        winsize size{};
        if (ioctl(STDERR_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col != 0)
            return size.ws_col;
#endif
        return 100;
    }

    static std::string formatTime(uint64_t seconds)
    {
        if (seconds >= 3600)
            return std::to_string(seconds / 3600) + " h " + std::to_string(seconds % 3600 / 60) + " min";
        if (seconds >= 60)
            return std::to_string(seconds / 60) + " min";
        return std::to_string(seconds) + " s";
    }

    void print(Clock::time_point now)
    {
        m_lastPrint = now;

        // 100 % is only written when everything is done
        auto const percent = static_cast<unsigned>(static_cast<uint64_t>(m_done) * 100 / m_total);

        double const seconds = std::chrono::duration<double>(now - m_start).count();
        std::string time;
        if (m_done == m_total)
            time = "done in " + formatTime(static_cast<uint64_t>(seconds));
        else if (m_done != 0 && seconds >= SECONDS_BEFORE_ESTIMATE)
        {
            auto const left = static_cast<uint64_t>(seconds * static_cast<double>(m_total - m_done) / static_cast<double>(m_done));
            time = left < 60 ? "under 1 min left" : formatTime(left) + " left";
        }

        char start[64];
        snprintf(start, sizeof(start), "    %-20s ", m_name.c_str());
        char numbers[96];
        snprintf(numbers, sizeof(numbers), " %3u %%  %7zu / %-7zu  %-17s", percent, m_done, m_total, time.c_str());

        // a line that is wider than the window can't be written over, the bar gives way
        size_t const used = std::string(start).size() + std::string(numbers).size() + 3;
        size_t const width = windowWidth();
        size_t const barLength = width > used ? std::min(width - used, BAR_LENGTH) : 0;
        size_t const filled = barLength * percent / 100;

        std::string bar;
        if (barLength != 0)
            bar = "[" + std::string(filled, '#') + std::string(barLength - filled, '-') + "]";

        std::string const line = start + bar + numbers;
        m_lineLength = line.size();
        fprintf(stderr, "\r%s", line.c_str());
        fflush(stderr);
    }

    static inline std::atomic<Progress*> s_current = nullptr;

    std::string const m_name;
    size_t const m_total;
    size_t m_done = 0;
    size_t m_lineLength = 0;
    bool m_isEnded = false;
    Clock::time_point const m_start;
    Clock::time_point m_lastPrint;
    std::mutex m_mutex;
};
