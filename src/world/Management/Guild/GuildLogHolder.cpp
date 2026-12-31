/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "GuildLog.hpp"
#include "GuildLogHolder.hpp"
#include "Macros/GuildMacros.hpp"
#include "Management/Guild/GuildDefinitions.hpp"
#include "Server/ClientProtocol.hpp"

GuildLogHolder::GuildLogHolder(uint32_t /*guildId*/, uint32_t maxRecords) : mMaxRecords(maxRecords), mNextGUID(static_cast<uint32_t>(UNK_EVENT_LOG_GUID))
{
}

GuildLogHolder::~GuildLogHolder() = default;

uint8_t GuildLogHolder::getSize() const
{
    return uint8_t(mLog.size());
}

bool GuildLogHolder::canInsert() const
{
    return mLog.size() < mMaxRecords;
}

void GuildLogHolder::loadEvent(std::unique_ptr<GuildLogEntry> entry)
{
    if (mNextGUID == uint32_t(UNK_EVENT_LOG_GUID))
    {
        mNextGUID = entry->getGUID();
    }

    mLog.push_front(std::move(entry));
}

void GuildLogHolder::addEvent(std::unique_ptr<GuildLogEntry> entry)
{
    // no log is kept (EventLogCount etc. are 0 by default)
    if (mMaxRecords == 0)
        return;

    if (mLog.size() >= mMaxRecords)
    {
        mLog.pop_front();
    }

    entry->saveGuildLogToDB();

    mLog.push_back(std::move(entry));
}

void GuildLogHolder::writeLogHolderPacket(WorldPacket& data) const
{
    ByteBuffer buffer;
    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Cata))
    {
        data << uint8_t(mLog.size());
        for (auto itr = mLog.begin(); itr != mLog.end(); ++itr)
            (*itr)->writeGuildLogPacket(data, buffer);
        return;
    }

    // the count has 23 bits in cata and 21 from mop on
    data.writeBits(mLog.size(), WoW::isServerExpansion(WoW::Expansion::_Cata) ? 23 : 21);
    for (GuildLog::const_iterator itr = mLog.begin(); itr != mLog.end(); ++itr)
        (*itr)->writeGuildLogPacket(data, buffer);

    data.flushBits();
    data.append(buffer);
}

uint32_t GuildLogHolder::getNextGUID()
{
    if (mMaxRecords == 0 || mNextGUID == uint32_t(UNK_EVENT_LOG_GUID))
    {
        mNextGUID = 0;
    }
    else
    {
        mNextGUID = (mNextGUID + 1) % mMaxRecords;
    }

    return mNextGUID;
}

GuildLog* GuildLogHolder::getGuildLog()
{
    return &mLog;
}
