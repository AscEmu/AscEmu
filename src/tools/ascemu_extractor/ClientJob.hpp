/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "mpqlib/ClientVersion.hpp"

#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace AscEmuExtractor
{
    enum class Step : uint8_t
    {
        Dbc,
        Maps,
        Vmaps,
        Mmaps
    };

    // in the order they have to run
    inline constexpr std::array<Step, 4> ALL_STEPS = { Step::Dbc, Step::Maps, Step::Vmaps, Step::Mmaps };

    char const* stepName(Step step);

    enum class StepState : uint8_t
    {
        Missing,    // nothing there
        Unfinished, // stopped in the middle, or made without this program so nobody knows
        Outdated,   // of another version or another build of the client
        Finished
    };

    char const* stateName(StepState state);

    // One client and the folder its files are written to.
    class ClientJob
    {
    public:
        ClientJob(std::filesystem::path client, mpqlib::ClientVersion version, uint32_t build, std::filesystem::path output);

        std::string name() const { return m_client.filename().string(); }
        std::string description() const;
        std::filesystem::path const& output() const { return m_output; }
        std::filesystem::path const& client() const { return m_client; }

        // what the tools wrote, without the percentages
        std::filesystem::path log() const { return m_output / "ascemu_extractor.log"; }

        StepState state(Step step) const;

        // The steps to run for the wanted ones: with the ones they need, without the finished ones.
        // With again the wanted steps run even if they are finished.
        std::vector<Step> plan(std::vector<Step> const& wanted, bool again) const;

        // threads is for the mmaps, 0 chooses it by the free memory
        bool run(Step step, bool again, uint32_t threads);

    private:
        struct Record
        {
            uint32_t version = 0;
            uint32_t build = 0;
            bool finished = false;
        };

        std::filesystem::path folder(Step step) const { return m_output / stepName(step); }

        // the files of the step are there and of the current version
        bool hasCurrentFiles(Step step) const;

        // the folder the tools read, false if the client can't be opened
        bool prepareSource();

        bool runDbc() const;
        bool runMaps() const;
        bool runVmaps() const;
        bool runMmaps(uint32_t threads) const;

        void removeMmaps() const;

        void readRecords();
        bool writeRecord(Step step, bool finished);

        std::filesystem::path m_client;
        std::filesystem::path m_source;
        mpqlib::ClientVersion m_version;
        uint32_t m_build;
        std::filesystem::path m_output;
        std::map<Step, Record> m_records;
    };
}
