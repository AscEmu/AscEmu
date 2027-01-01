/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include "Objects/Item.hpp"
#include <unordered_map>

namespace WDB::Structures
{
    struct AuctionHouseEntry;
}

namespace AscEmu::Packets
{
    class CmsgAuctionListItems;
}

enum AuctionRemoveType
{
    AUCTION_REMOVE_EXPIRED,
    AUCTION_REMOVE_WON,
    AUCTION_REMOVE_CANCELLED
};

enum AuctionAction
{
    AUCTION_ACTION_CREATE,
    AUCTION_ACTION_CANCEL,
    AUCTION_ACTION_BID,
    AUCTION_ACTION_BUYOUT
};

inline constexpr uint32_t MAX_AUCTION_ITEMS = 160;

[[nodiscard]] inline uint32_t getMinAuctionTime(bool isTbcOrNewer) noexcept
{
    return isTbcOrNewer ? (12 * HOUR) : (2 * HOUR);
}

enum AuctionResultError
{
    AUCTION_ERROR_NONE = 0,
    AUCTION_ERROR_INVENTORY = 1,
    AUCTION_ERROR_INTERNAL = 2,
    AUCTION_ERROR_MONEY = 3,
    AUCTION_ERROR_ITEM = 4,
    AUCTION_ERROR_HIGHER_BID = 5,
    AUCTION_ERROR_BID_INCREMENT = 7,
    AUCTION_ERROR_BID_OWN_AUCTION = 10,
    AUCTION_ERROR_RESTRICTED_ACCOUNT = 13
};

enum AuctionMailResult
{
    AUCTION_OUTBID,
    AUCTION_WON,
    AUCTION_SOLD,
    AUCTION_EXPIRED,
    AUCTION_EXPIRED2,
    AUCTION_CANCELLED
};

struct AuctionPacketItemEnchantment
{
    uint32_t Id;
    uint32_t duration;
    uint32_t charges;
};

struct AuctionPacketList
{
    uint32_t Id;
    uint32_t itemEntry;

    AuctionPacketItemEnchantment itemEnchantment[MAX_INSPECTED_ENCHANTMENT_SLOT];

    uint32_t propertiesId;
    uint32_t propertySeed;
    uint32_t stackCount;
    uint32_t chargesLeft;
    uint32_t unknown;

    uint64_t ownerGuid;

    uint64_t startPrice;
    uint64_t outBid;
    uint64_t buyoutPrice;

    uint32_t expireTime;

    uint64_t highestBidderGuid;

    uint64_t highestBid;

    void serialise(WorldPacket& packet, const WoW::ClientProtocol& protocol) const
    {
        packet << Id << itemEntry;

        // 1.x: the permanent enchantment only, no flags in front of the owner
        if (protocol.isClassic())
        {
            packet << itemEnchantment[0].Id;
            packet << propertiesId << propertySeed << stackCount << chargesLeft << ownerGuid;
            packet << static_cast<uint32_t>(startPrice) << static_cast<uint32_t>(outBid) << static_cast<uint32_t>(buyoutPrice);
            packet << expireTime << highestBidderGuid << static_cast<uint32_t>(highestBid);
            return;
        }

        for (const auto& enchantment : itemEnchantment)
            packet << enchantment.Id << enchantment.duration << enchantment.charges;

        if (protocol.isMop())
            packet << int32_t(0);

        packet << propertiesId << propertySeed << stackCount << chargesLeft;
        packet << unknown << ownerGuid;

        if (protocol.isContentAtLeast(WoW::Expansion::_Cata))
        {
            packet << startPrice << outBid << buyoutPrice;
            packet << expireTime << highestBidderGuid << highestBid;
        }
        else
        {
            packet << static_cast<uint32_t>(startPrice)
                << static_cast<uint32_t>(outBid)
                << static_cast<uint32_t>(buyoutPrice);
            packet << expireTime << highestBidderGuid
                << static_cast<uint32_t>(highestBid);
        }
    }
};

struct Auction
{
    Auction();
    Auction(Field const* fields, std::unique_ptr<Item> pItem);

    uint32_t Id;

    WoWGuid ownerGuid;
    WoWGuid highestBidderGuid;

    uint64_t highestBid;
    uint64_t startPrice;
    uint64_t buyoutPrice;

    uint32_t depositAmount;

    uint32_t expireTime;
    std::unique_ptr<Item> auctionItem;

    void deleteFromDB();
    void saveToDB(uint32_t auctionHouseId);
    void updateInDB();

    uint64_t getAuctionOutBid() const;

    bool isRemoved;
    uint32_t removedType;

    AuctionPacketList getListMember();
};

class AuctionHouse
{
public:
    AuctionHouse(uint32_t id);
    ~AuctionHouse();

    uint32_t getId() const;
    void loadAuctionsFromDB();

    void updateAuctions();
    void updateDeletionQueue();

    void removeAuction(Auction* auction);
    Auction* addAuction(std::unique_ptr<Auction> auction);
    Auction* getAuction(uint32_t id);
    void queueDeletion(Auction* auction, uint32_t reasonType);

    void sendOwnerListPacket(Player* player);
    void updateOwner(uint32_t oldGuid, uint32_t newGuid);
    void sendBidListPacket(Player* player);
    void sendAuctionBuyOutNotificationPacket(Auction* auction);
    void sendAuctionOutBidNotificationPacket(Auction* auction, uint64_t newBidder, uint64_t newHighestBid);
    void sendAuctionExpiredNotificationPacket(Auction* auction);
    void sendAuctionList(Player* player, AscEmu::Packets::CmsgAuctionListItems srlPacket);

private:
    std::mutex auctionLock;
    std::unordered_map<uint32_t, std::unique_ptr<Auction>> auctions;

    std::mutex removalLock;
    std::list<Auction*> removalList;

    WDB::Structures::AuctionHouseEntry const* auctionHouseEntryDbc;

public:
    float cutPercent;
    float depositPercent;
    bool isEnabled;
};
