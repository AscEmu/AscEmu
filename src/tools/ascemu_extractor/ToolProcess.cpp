/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "ToolProcess.hpp"
#include "ToolFolders.hpp"

#include <algorithm>
#include <cstdio>
#include <thread>

#ifndef _WIN32
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace AscEmuExtractor
{
    namespace
    {
        constexpr uint64_t MEGABYTE = 1024 * 1024;

        // what a thread of the mmaps needs at most, about 50 MB were measured on average
        constexpr uint64_t MEMORY_PER_THREAD = 256 * MEGABYTE;

        // this part of the memory stays free for everything else
        constexpr uint64_t FREE_PERCENT = 20;

        // both 0 if they are unknown
        struct Memory
        {
            uint64_t total = 0;
            uint64_t available = 0;
        };

#ifdef _WIN32
        Memory readMemory()
        {
            MEMORYSTATUSEX status{};
            status.dwLength = sizeof(status);
            return GlobalMemoryStatusEx(&status) ? Memory{ status.ullTotalPhys, status.ullAvailPhys } : Memory{};
        }

        // one argument the way the C runtime of the started program splits its command line
        std::wstring quote(std::wstring const& argument)
        {
            std::wstring quoted = L"\"";
            size_t backslashes = 0;
            for (wchar_t const c : argument)
            {
                if (c == L'\\')
                {
                    ++backslashes;
                    continue;
                }

                quoted.append(c == L'"' ? backslashes * 2 + 1 : backslashes, L'\\');
                backslashes = 0;
                quoted += c;
            }
            quoted.append(backslashes * 2, L'\\');
            return quoted + L'"';
        }

        bool runProgram(fs::path const& program, std::vector<std::string> const& arguments, fs::path const& log)
        {
            std::wstring commandLine = quote(program.wstring());
            for (std::string const& argument : arguments)
                commandLine += L' ' + quote(fs::path(argument).wstring());

            SECURITY_ATTRIBUTES inherit{ sizeof(inherit), nullptr, TRUE };
            HANDLE const noInput = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &inherit, OPEN_EXISTING, 0, nullptr);

            HANDLE const logFile = CreateFileW(log.wstring().c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, &inherit, OPEN_ALWAYS, 0, nullptr);

            STARTUPINFOW startup{};
            startup.cb = sizeof(startup);
            startup.dwFlags = STARTF_USESTDHANDLES;
            startup.hStdInput = noInput;
            startup.hStdOutput = logFile != INVALID_HANDLE_VALUE ? logFile : GetStdHandle(STD_OUTPUT_HANDLE);
            startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);

            PROCESS_INFORMATION process{};
            bool const started = CreateProcessW(program.wstring().c_str(), commandLine.data(), nullptr, nullptr, TRUE,
                BELOW_NORMAL_PRIORITY_CLASS, nullptr, nullptr, &startup, &process);

            DWORD exitCode = 1;
            if (started)
            {
                WaitForSingleObject(process.hProcess, INFINITE);
                GetExitCodeProcess(process.hProcess, &exitCode);
                CloseHandle(process.hThread);
                CloseHandle(process.hProcess);
            }

            if (noInput != INVALID_HANDLE_VALUE)
                CloseHandle(noInput);
            if (logFile != INVALID_HANDLE_VALUE)
                CloseHandle(logFile);

            return started && exitCode == 0;
        }
#else
        Memory readMemory()
        {
            Memory memory;
            std::ifstream file("/proc/meminfo");
            std::string name;
            uint64_t kilobytes = 0;
            std::string unit;
            while (file >> name >> kilobytes && std::getline(file, unit))
            {
                if (name == "MemTotal:")
                    memory.total = kilobytes * 1024;
                else if (name == "MemAvailable:")
                    memory.available = kilobytes * 1024;
            }
            return memory;
        }

        bool runProgram(fs::path const& program, std::vector<std::string> const& arguments, fs::path const& log)
        {
            std::string programName = program.string();
            std::vector<std::string> values = arguments;

            std::vector<char*> argv{ programName.data() };
            for (std::string& value : values)
                argv.push_back(value.data());
            argv.push_back(nullptr);

            pid_t const child = fork();
            if (child < 0)
                return false;

            if (child == 0)
            {
                int const noInput = open("/dev/null", O_RDONLY);
                if (noInput >= 0)
                    dup2(noInput, STDIN_FILENO);

                int const logFile = open(log.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0644);
                if (logFile >= 0)
                    dup2(logFile, STDOUT_FILENO);

                // the computer stays usable while the tools run on all cores
                if (nice(10) == -1) {}

                execv(argv[0], argv.data());
                _exit(127);
            }

            int status = 0;
            while (waitpid(child, &status, 0) < 0)
            {
                if (errno != EINTR)
                    return false;
            }

            if (WIFSIGNALED(status))
                printf("%s was stopped: %s\n", program.filename().string().c_str(), strsignal(WTERMSIG(status)));

            return WIFEXITED(status) && WEXITSTATUS(status) == 0;
        }
#endif
    }

    fs::path findTool(std::string const& name)
    {
        fs::path tool = ToolFolders::programFolder() / name;
#ifdef _WIN32
        tool += ".exe";
#endif
        std::error_code error;
        return fs::is_regular_file(tool, error) ? tool : fs::path();
    }

    bool runTool(std::string const& name, std::vector<std::string> const& arguments, fs::path const& log)
    {
        fs::path const tool = findTool(name);
        if (tool.empty())
        {
            printf("%s is missing in %s\n", name.c_str(), ToolFolders::programFolder().string().c_str());
            return false;
        }

        // the percentage of the tool goes to the same window, behind what is already printed
        fflush(stdout);
        return runProgram(tool, arguments, log);
    }

    uint32_t chooseThreadCount()
    {
        uint32_t const cores = std::max(1u, std::thread::hardware_concurrency());

        Memory const memory = readMemory();
        if (memory.total == 0)
            return std::max(1u, cores / 2);

        uint64_t const reserved = memory.total * FREE_PERCENT / 100;
        uint64_t const usable = memory.available > reserved ? memory.available - reserved : 0;
        return static_cast<uint32_t>(std::clamp<uint64_t>(usable / MEMORY_PER_THREAD, 1, cores));
    }
}
