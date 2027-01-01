/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

// Finds the game clients in a folder and runs the other tools for them in the right order.

#include "ClientDataVersion.hpp"
#include "ClientJob.hpp"
#include "ToolFolders.hpp"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace AscEmuExtractor;

namespace
{
    constexpr char DATA_FOLDER[] = "ascemu_data";

    // a client lies in the searched folder, in a folder in it or one further down
    constexpr int SEARCH_DEPTH = 2;

    struct Settings
    {
        ToolFolders::Options folders;
        std::string clients;
        std::string steps;
        uint32_t threads = 0;
        bool again = false;
        bool list = false;
    };

    struct FoundClient
    {
        fs::path folder;
        mpqlib::ClientVersion version;
        uint32_t build;
    };

    void printUsage(char const* program)
    {
        printf("Finds the game clients in a folder and creates dbc, maps, vmaps and mmaps for the server.\n");
        printf("Finished steps are skipped, a stopped one goes on. Without --client it asks what to do.\n\n");
        printf("%s [options]\n", program);
        printf("   --client <list>       : numbers or folder names separated by commas, or all\n");
        printf("   --steps <list>        : dbc,maps,vmaps,mmaps or all (default)\n");
        printf("   --again               : create the chosen steps again, even if they are finished\n");
        printf("   --threads <count>     : for the mmaps, chosen by the free memory if it is not given\n");
        printf("   --list                : only show the clients and what is finished\n");
        printf("   -i is the folder with the clients. Every client gets its own folder in -o,\n");
        printf("   the default is %s in the folder this program is started in.\n", DATA_FOLDER);
        ToolFolders::printOptions();
    }

    std::optional<uint32_t> readNumber(std::string const& text)
    {
        uint32_t number = 0;
        auto const [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
        return error == std::errc() && end == text.data() + text.size() ? std::optional(number) : std::nullopt;
    }

    std::string lower(std::string text)
    {
        std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return c < 128 ? static_cast<char>(std::tolower(c)) : static_cast<char>(c); });
        return text;
    }

    std::vector<std::string> split(std::string const& text)
    {
        std::vector<std::string> parts;
        size_t start = 0;
        while (start <= text.size())
        {
            size_t const end = std::min(text.find(',', start), text.size());
            std::string const part = text.substr(start, end - start);
            size_t const first = part.find_first_not_of(" \t\r");
            if (first != std::string::npos)
                parts.push_back(part.substr(first, part.find_last_not_of(" \t\r") - first + 1));
            start = end + 1;
        }
        return parts;
    }

    bool readSettings(int argc, char** argv, Settings& settings)
    {
        if (!ToolFolders::readOptions(argc, argv, settings.folders))
            return false;

        for (int i = 1; i < argc; ++i)
        {
            std::string const option = argv[i];
            bool const hasValue = i + 1 < argc;

            if (ToolFolders::isFolderOption(argv[i]))
                ++i;
            else if (option == "--client" && hasValue)
                settings.clients = argv[++i];
            else if (option == "--steps" && hasValue)
                settings.steps = argv[++i];
            else if (option == "--threads" && hasValue)
            {
                auto const threads = readNumber(argv[++i]);
                if (!threads || *threads == 0)
                {
                    printf("--threads needs a number above 0\n");
                    return false;
                }
                settings.threads = *threads;
            }
            else if (option == "--again")
                settings.again = true;
            else if (option == "--list")
                settings.list = true;
            else if (option != "-h" && option != "--help" && option != "-?")
            {
                printf("Unknown or incomplete option %s\n", argv[i]);
                return false;
            }
        }
        return true;
    }

    void findClients(fs::path const& folder, int depth, std::vector<FoundClient>& clients)
    {
        if (auto const version = mpqlib::detectClientVersion(folder))
        {
            clients.push_back({ folder, *version, mpqlib::getDetectedBuildNumber() });
            return;
        }

        if (depth == 0)
            return;

        std::error_code error;
        for (auto const& entry : fs::directory_iterator(folder, fs::directory_options::skip_permission_denied, error))
        {
            if (entry.is_directory(error) && entry.path().filename() != DATA_FOLDER)
                findClients(entry.path(), depth - 1, clients);
        }
    }

    // The folder the program is started in comes first, then the one it lies in. The folders above are only
    // asked for a client itself, searching all of them could take very long.
    std::vector<FoundClient> searchClients(ToolFolders::Options const& options)
    {
        std::vector<FoundClient> clients;
        std::error_code error;

        if (!options.input.empty())
        {
            findClients(fs::absolute(options.input, error).lexically_normal(), SEARCH_DEPTH, clients);
        }
        else
        {
            fs::path const current = fs::current_path(error);
            fs::path const program = ToolFolders::programFolder();
            for (fs::path const& folder : ToolFolders::searchFolders())
            {
                findClients(folder, folder == current || folder == program ? SEARCH_DEPTH : 0, clients);
                if (!clients.empty())
                    break;
            }
        }

        std::sort(clients.begin(), clients.end(), [](FoundClient const& a, FoundClient const& b) { return a.folder < b.folder; });
        return clients;
    }

    // the folder name of the client, with a number behind it if two clients have the same one
    std::vector<ClientJob> createJobs(std::vector<FoundClient> const& clients, fs::path const& output)
    {
        std::vector<ClientJob> jobs;
        std::vector<std::string> usedNames;
        for (FoundClient const& client : clients)
        {
            // a path that ends with a separator has no file name
            fs::path const folder = client.folder.has_filename() ? client.folder : client.folder.parent_path();
            std::string const base = folder.filename().empty() ? "client" : folder.filename().string();

            std::string name = base;
            for (int number = 2; std::find(usedNames.begin(), usedNames.end(), lower(name)) != usedNames.end(); ++number)
                name = base + "_" + std::to_string(number);
            usedNames.push_back(lower(name));

            jobs.emplace_back(folder, client.version, client.build, output / name);
        }
        return jobs;
    }

    char const* stateText(StepState state)
    {
        switch (state)
        {
            case StepState::Missing: return "-";
            case StepState::Unfinished: return "started";
            case StepState::Outdated: return "old";
            case StepState::Finished: return "done";
        }
        return "";
    }

    size_t nameWidth(std::vector<ClientJob> const& jobs)
    {
        size_t width = 4;
        for (ClientJob const& job : jobs)
            width = std::max(width, job.name().size());
        return width;
    }

    void printJobs(std::vector<ClientJob> const& jobs)
    {
        int const width = static_cast<int>(nameWidth(jobs));
        printf("\n   Nr  %-*s  ", width, "Game");
        for (Step const step : ALL_STEPS)
            printf("%-9s", stepName(step));
        printf("Version\n");

        for (size_t i = 0; i < jobs.size(); ++i)
        {
            printf("  %3zu  %-*s  ", i + 1, width, jobs[i].name().c_str());
            for (Step const step : ALL_STEPS)
                printf("%-9s", stateText(jobs[i].state(step)));
            printf("%s\n", jobs[i].description().c_str());
        }
        printf("\n");
    }

    // nothing if the text names something that does not exist
    std::vector<size_t> chooseJobs(std::string const& text, std::vector<ClientJob> const& jobs)
    {
        std::vector<size_t> chosen;
        for (std::string const& part : split(text))
        {
            bool const all = lower(part) == "all" || lower(part) == "a";
            auto const number = readNumber(part);
            bool known = false;
            for (size_t i = 0; i < jobs.size(); ++i)
            {
                if (!all && number != i + 1 && lower(jobs[i].name()) != lower(part))
                    continue;

                known = true;
                if (std::find(chosen.begin(), chosen.end(), i) == chosen.end())
                    chosen.push_back(i);
            }

            if (!known)
            {
                printf("There is no client %s\n", part.c_str());
                return {};
            }
        }
        return chosen;
    }

    std::vector<Step> chooseSteps(std::string const& text)
    {
        std::vector<Step> chosen;
        for (std::string const& part : split(text))
        {
            bool const all = lower(part) == "all" || lower(part) == "a";
            auto const number = readNumber(part);
            bool known = false;
            for (size_t i = 0; i < ALL_STEPS.size(); ++i)
            {
                if (!all && number != i + 1 && lower(part) != stepName(ALL_STEPS[i]))
                    continue;

                known = true;
                if (std::find(chosen.begin(), chosen.end(), ALL_STEPS[i]) == chosen.end())
                    chosen.push_back(ALL_STEPS[i]);
            }

            if (!known)
            {
                printf("There is no step %s\n", part.c_str());
                return {};
            }
        }
        return chosen;
    }

    // nothing at the end of the input
    std::optional<std::string> ask(char const* question)
    {
        printf("%s", question);
        fflush(stdout);
        std::string answer;
        if (!std::getline(std::cin, answer))
            return std::nullopt;
        return answer;
    }

    std::string formatTime(std::chrono::steady_clock::duration time)
    {
        auto const seconds = std::chrono::duration_cast<std::chrono::seconds>(time).count();
        return std::to_string(seconds / 60) + " min " + std::to_string(seconds % 60) + " s";
    }

    char const* stepTitle(Step step)
    {
        switch (step)
        {
            case Step::Dbc: return "dbc, the tables of the game";
            case Step::Maps: return "maps, the ground";
            case Step::Vmaps: return "vmaps, the buildings";
            case Step::Mmaps: return "mmaps, where creatures can walk";
        }
        return "";
    }

    // One client after the other. A step that fails ends its client, the next client still runs.
    bool runJobs(std::vector<ClientJob>& jobs, std::vector<size_t> const& chosen, std::vector<Step> const& wanted, bool again, uint32_t threads)
    {
        struct Result
        {
            size_t job = 0;
            std::string text;
        };

        std::vector<Result> results;
        bool success = true;

        for (size_t number = 0; number < chosen.size(); ++number)
        {
            ClientJob& job = jobs[chosen[number]];
            printf("\n%s", job.name().c_str());
            if (chosen.size() > 1)
                printf("   (game %zu of %zu)", number + 1, chosen.size());
            printf("\n");
            ToolFolders::printInfo("Game", job.description());
            ToolFolders::printInfo("Read from", job.client().string());
            ToolFolders::printInfo("Write to", job.output().string());

            std::vector<Step> const steps = job.plan(wanted, again);
            if (steps.empty())
            {
                printf("  everything is finished already\n");
                results.push_back({ chosen[number], "was finished already" });
                continue;
            }

            std::error_code error;
            fs::remove(job.log(), error);

            auto const start = std::chrono::steady_clock::now();
            std::string failed;
            for (size_t i = 0; i < steps.size() && failed.empty(); ++i)
            {
                printf("\n  Step %zu of %zu: %s\n", i + 1, steps.size(), stepTitle(steps[i]));

                bool const wantedAgain = again && std::find(wanted.begin(), wanted.end(), steps[i]) != wanted.end();
                if (!job.run(steps[i], wantedAgain, threads))
                    failed = stepName(steps[i]);
            }

            std::string const time = formatTime(std::chrono::steady_clock::now() - start);
            if (failed.empty())
            {
                results.push_back({ chosen[number], "done in " + time });
            }
            else
            {
                success = false;
                printf("  FAILED, the reason is in %s\n", job.log().string().c_str());
                results.push_back({ chosen[number], "FAILED at " + failed + " after " + time });
            }
        }

        int const width = static_cast<int>(nameWidth(jobs));
        printf("\nResult\n");
        for (Result const& result : results)
        {
            printf("  %-*s  %s\n", width, jobs[result.job].name().c_str(), result.text.c_str());
        }

        return success;
    }

    int runMenu(std::vector<ClientJob>& jobs, uint32_t threads)
    {
        while (true)
        {
            printJobs(jobs);

            auto const clientText = ask("Which client? A number, several like 1,3, A for all, X to exit: ");
            if (!clientText || lower(*clientText) == "x")
                return 0;

            std::vector<size_t> const chosen = chooseJobs(*clientText, jobs);
            if (chosen.empty())
                continue;

            printf("\n  1 - dbc     tables of the client\n  2 - maps    ground\n  3 - vmaps   buildings\n");
            printf("  4 - mmaps   ways for the creatures, takes the longest, needs 2 and 3\n\n");
            auto const stepText = ask("What to create? A number, several like 1,2, A for everything, X to go back: ");
            if (!stepText)
                return 0;
            if (lower(*stepText) == "x")
                continue;

            std::vector<Step> const wanted = chooseSteps(*stepText);
            if (wanted.empty())
                continue;

            bool const hasFinished = std::any_of(chosen.begin(), chosen.end(), [&](size_t index)
            {
                return std::any_of(wanted.begin(), wanted.end(), [&](Step step) { return jobs[index].state(step) == StepState::Finished; });
            });

            bool again = false;
            if (hasFinished)
            {
                auto const answer = ask("Some of it is finished already. Create that again too? y/N: ");
                if (!answer)
                    return 0;
                again = lower(*answer) == "y";
            }

            runJobs(jobs, chosen, wanted, again, threads);
        }
    }
}

int main(int argc, char** argv)
{
    Settings settings;
    if (!readSettings(argc, argv, settings) || settings.folders.help)
    {
        printUsage(argv[0]);
        return settings.folders.help ? 0 : 1;
    }

    ToolFolders::printTitle("AscEmu Extractor");
    printf("Searching for clients...\n");

    std::vector<FoundClient> const clients = searchClients(settings.folders);
    if (clients.empty())
    {
        printf("No client found. Start this program in the folder with your clients or give it with -i <folder>.\n");
        if (settings.clients.empty() && !settings.list)
            ask("Press enter to close...");
        return 1;
    }

    std::error_code error;
    fs::path const output = fs::absolute(settings.folders.output.empty() ? fs::path(DATA_FOLDER) : settings.folders.output, error).lexically_normal();
    std::vector<ClientJob> jobs = createJobs(clients, output);

    if (settings.list)
    {
        printJobs(jobs);
        return 0;
    }

    if (settings.clients.empty())
        return runMenu(jobs, settings.threads);

    std::vector<size_t> const chosen = chooseJobs(settings.clients, jobs);
    std::vector<Step> const wanted = chooseSteps(settings.steps.empty() ? "all" : settings.steps);
    if (chosen.empty() || wanted.empty())
        return 1;

    return runJobs(jobs, chosen, wanted, settings.again, settings.threads) ? 0 : 1;
}
