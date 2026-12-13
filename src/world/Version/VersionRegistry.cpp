/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "VersionRegistry.hpp"

#include "Logging/Logger.hpp"

namespace Version
{
    Registry& Registry::getInstance()
    {
        static Registry mInstance;
        return mInstance;
    }

    void Registry::initialize()
    {
        static constexpr WoW::Expansion supported[kTableCount] =
        {
            WoW::Expansion::_Vanilla,
            WoW::Expansion::_TBC,
            WoW::Expansion::_WotLK,
            WoW::Expansion::_Cata,
            WoW::Expansion::_Mop,
            WoW::Expansion::_WoD,
            WoW::Expansion::_Legion,
            WoW::Expansion::_BfA,
            WoW::Expansion::_Shadowlands,
            WoW::Expansion::_Dragonflight,
            WoW::Expansion::_TheWarWithin,
            WoW::Expansion::_Midnight,
        };

        size_t opcodeCount = 0;
        // the Forever client shares the Midnight slot; a Forever server fills it with the 1.60 numbering
        const bool foreverServer = WoW::getServerExpansion() == WoW::Expansion::_WoWForever;
        for (size_t i = 0; i < kTableCount; ++i)
        {
            m_opcodeTables[i].build(foreverServer && supported[i] == WoW::Expansion::_Midnight ? WoW::Expansion::_WoWForever : supported[i]);
            opcodeCount += m_opcodeTables[i].size();
        }

        m_buildTables.clear();
        for (const BuildOpcodeSource& source : buildOpcodeSources())
        {
            // on a Forever server the Midnight slot holds the 1.60 numbering
            if (foreverServer && source.expansion == WoW::Expansion::_Midnight)
                continue;

            BuildTable& entry = m_buildTables.emplace_back();
            entry.build = source.build;
            entry.table.build(source.expansion, source.source);
            opcodeCount += entry.table.size();
        }

        const auto serverExpansion = WoW::getServerExpansion();
        m_layouts = &layoutsForExpansion(serverExpansion);

        sLogger.info("Version::Registry : {} opcodes in {} version tables, struct layouts bound to {} ({} unit values, {} player values).",
            opcodeCount, kTableCount + m_buildTables.size(), WoW::getExpansionName(serverExpansion), m_layouts->unit.valueCount(), m_layouts->player.valueCount());
    }

    void Registry::finalize()
    {
        for (auto& table : m_opcodeTables)
            table.clear();

        m_buildTables.clear();
        m_layouts = nullptr;
    }

    const OpcodeTable& Registry::opcodes(WoW::Expansion expansion) const noexcept
    {
        auto index = WoW::getOpcodeTableIndex(expansion);
        if (index < 0 || static_cast<size_t>(index) >= kTableCount)
            index = WoW::getOpcodeTableIndex(WoW::getServerExpansion());

        if (index < 0 || static_cast<size_t>(index) >= kTableCount)
            index = 0;

        return m_opcodeTables[static_cast<size_t>(index)];
    }

    const OpcodeTable* Registry::buildOpcodes(uint32_t build) const noexcept
    {
        if (build == 0)
            return nullptr;

        for (const BuildTable& entry : m_buildTables)
        {
            if (entry.build == build)
                return &entry.table;
        }

        return nullptr;
    }

    const ExpansionLayouts& Registry::layouts() const noexcept
    {
        return m_layouts != nullptr ? *m_layouts : layoutsForExpansion(WoW::getServerExpansion());
    }

    const ExpansionLayouts& layouts() noexcept
    {
        return sVersionRegistry.layouts();
    }
}
