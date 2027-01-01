/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "WorldSocket.hpp"

#include "DatabaseDefinition.hpp"
#include "Utilities/Util.hpp"
#include "Server/LogonCommClient/LogonCommHandler.h"
#include "World.h"
#include "Packets/SmsgPong.h"
#include "Packets/SmsgAuthChallenge.h"
#include "Packets/SmsgAuthResponse.h"
#include "Packets/SmsgAccountDataTimes.h"
#include "Packets/SmsgFeatureSystemStatusGlueScreen.h"
#include "Packets/SmsgSetTimeZoneInformation.h"
#include "Packets/SmsgAvailableHotfixes.h"
#include "Packets/SmsgTutorialFlags.h"
#include "Packets/SmsgBattleNetConnectionStatus.h"
#include "Packets/SmsgMirrorVars.h"
#include "Version/VersionRegistry.hpp"
#include "WorldSession.h"
#include "Management/BattlePets/BattlePetCollection.hpp"
#include "Management/Achievements/AccountAchievements.hpp"
#include "Utilities/Random.hpp"
#include "Packets/CmsgAuthSession.h"

using namespace AscEmu::Packets;

#pragma pack(push, 1)
struct ClientPktHeader
{
    uint16_t size;
    uint32_t cmd;

    uint16_t mopCmd;

    static constexpr uint32_t MopOpcodeMask = 0x01FFF;
    static constexpr uint32_t MopMaxPayloadSize = 0x07FFF;

    static ClientPktHeader mopEncrypted(uint32_t raw)
    {
        ClientPktHeader pkt{};

        pkt.size = static_cast<uint16_t>((raw & ~MopOpcodeMask) >> 13);
        pkt.mopCmd = static_cast<uint16_t>(raw & MopOpcodeMask);
        pkt.cmd = pkt.dropMopHighBytes(pkt.mopCmd);

        return pkt;
    }

    static uint16_t dropMopHighBytes(uint16_t opcode)
    {
        return static_cast<uint16_t>(opcode & MopOpcodeMask);
    }

    bool isMopPayloadValid() const { return size <= MopMaxPayloadSize; }
    uint32_t getMopPayloadSize() const { return size; }
    uint16_t getMopOpcode() const { return static_cast<uint16_t>(cmd); }
    uint16_t getRawMopOpcode() const { return mopCmd; }
};

struct ServerPktHeader
{
    uint16_t legacySize{0};
    uint16_t legacyCmd{0};

    static ServerPktHeader legacy(uint16_t size, uint16_t cmd)
    {
        ServerPktHeader pkt;
        pkt.legacySize = size;
        pkt.legacyCmd = cmd;
        return pkt;
    }

    uint8_t cataHeader[6]{};
    uint8_t cataHeaderLength{0};

    static ServerPktHeader cataEncrypted(uint32_t size, uint16_t cmd)
    {
        ServerPktHeader pkt;

        if (size > 0x7FFF)
            pkt.cataHeader[pkt.cataHeaderLength++] = static_cast<uint8_t>(0x80 | ((size >> 16) & 0xFF));

        // Mop = low byte, high byte / Cata = high byte, low byte
        pkt.cataHeader[pkt.cataHeaderLength++] = static_cast<uint8_t>((size >> 8) & 0xFF);
        pkt.cataHeader[pkt.cataHeaderLength++] = static_cast<uint8_t>(size & 0xFF);

        pkt.cataHeader[pkt.cataHeaderLength++] = static_cast<uint8_t>(cmd & 0xFF);
        pkt.cataHeader[pkt.cataHeaderLength++] = static_cast<uint8_t>((cmd >> 8) & 0xFF);

        return pkt;
    }

    static constexpr uint32_t MopOpcodeMask = 0x01FFF;
    uint8_t mopHeader[4]{};
    uint32_t mopHeaderLength{0};

    static ServerPktHeader mopEncrypted(uint32_t size, uint32_t cmd)
    {
        ServerPktHeader pkt;

        const uint32_t raw = (size << 13) | (cmd & MopOpcodeMask);
        memcpy(pkt.mopHeader, &raw, 4);
        pkt.mopHeaderLength = 4;

        return pkt;
    }

    static ServerPktHeader mopUnencrypted(uint32_t size, uint32_t cmd)
    {
        ServerPktHeader header;

        memcpy(&header.mopHeader[0], &size, 2);
        memcpy(&header.mopHeader[2], &cmd, 2);

        header.mopHeaderLength = 4;
        return header;
    }

    const uint8_t* legacyData() const { return reinterpret_cast<const uint8_t*>(&legacySize); }
    const uint8_t* cataData() const { return cataHeader; }
    const uint8_t* mopData() const { return mopHeader; }
};
#pragma pack(pop)

static constexpr uint32_t WORLDSOCKET_SENDBUF_SIZE = 131078;
static constexpr uint32_t WORLDSOCKET_RECVBUF_SIZE = 16384;

enum OutPacketResult : uint8_t
{
    OUTPACKET_RESULT_SUCCESS = 1,
    OUTPACKET_RESULT_NO_ROOM_IN_BUFFER = 2,
    OUTPACKET_RESULT_NOT_CONNECTED = 3,
    OUTPACKET_RESULT_SOCKET_ERROR = 4,
};

// 11.x: values of the server switches of the client, the defaults of 12.1.5 apart from the features this server offers or lacks
static std::vector<SmsgMirrorVars::Variable> serverSwitches()
{
    return {
        // friends and the Battle.net social features, the Battle.net friend services do not exist
        { "battleNetTitleFriendCustomNamesEnabledClient", "0" },
        { "battleNetTitleFriendTagsEnabledClient", "0" },
        { "battleNetTitleFriendsEnabledClient", "0" },
        { "bnetDelegationURL", "" },
        { "legacyFriendSystemEnabledClient", "1" },
        { "recentAlliesEnabledClient", "0" },
        { "recentAlliesRequestDataThrottle", "180" },
        { "socialUIEnabledClient", "0" },
        { "socialUIFriendsListEnabledClient", "0" },
        { "socialUISocialQueueEnabledClient", "0" },

        // shop: commented out, the client keeps its own values; in-game browser off
        // { "bpayStoreEnable", "0" },
        // { "bpayStorePurchaseTimeout", "180" },
        { "browserEnabled", "0" },
        // { "shop2AdditionalScopesStr", "" },
        // { "shop2BlockedPlacements", "" },
        // { "shop2ClientErrorTelemetryAllowed", "1" },
        // { "shop2ClientIdStr", "Unset" },
        // { "shop2ClientRetriesEnabled", "1" },
        // { "shop2DefaultCurrencyMaxTries", "3" },
        // { "shop2DefaultCurrencyPerMilliseconds", "1000" },
        // { "shop2DynamicBundleMaxTries", "10" },
        // { "shop2DynamicBundlePerMilliseconds", "1000" },
        // { "shop2Enabled", "0" },
        // { "shop2HostUrlAuth", "https://oauth.web.blizzard.net" },
        // { "shop2HostUrlRequests", "https://us.apidev.blizzard.net" },
        // { "shop2OrderStatusMaxTries", "3" },
        // { "shop2OrderStatusPerMilliseconds", "1000" },
        // { "shop2PMTMaxTries", "10" },
        // { "shop2PMTPerMilliseconds", "1000" },
        // { "shop2POPStr", "b94aa31b-f910-4ec8-a180-3fb6bdac3215" },
        // { "shop2PendingOrderPollCheckoutEnabled", "1" },
        // { "shop2PendingOrderPollFileEnabled", "1" },
        // { "shop2PendingOrderPollSeconds", "5" },
        // { "shop2SFMMaxTries", "15" },
        // { "shop2SFMPerMilliseconds", "1000" },
        // { "shop2SSOMaxTries", "3" },
        // { "shop2SSOPerMilliseconds", "1000" },
        // { "shop2TelemetryAllowed", "1" },
        // { "shop2UseConnectedRealmGameServiceRegionId", "0" },
        // { "shop2VCPlacementStr", "" },
        // { "shop2VCSegmentStr", "Unset" },
        // { "shop2VirtualCurrencyBalanceMaxTries", "3" },
        // { "shop2VirtualCurrencyBalancePerMilliseconds", "1000" },

        // housing, no housing service
        { "housingBasicDecor_MaxPreviewLimit", "100" },
        { "housingBlueprintExportEnabled", "0" },
        { "housingBlueprintImportEnabled", "0" },
        { "housingBlueprintsEnabled", "0" },
        { "housingCatalog_CartSizeLimit", "20" },
        { "housingDecorReportScreenshotDistanceThreshold", "150" },
        { "housingDecorUseQuaternionInstantiation", "1" },
        { "housingEnableBuyHouse", "0" },
        { "housingEnableCreateCharterNeighborhood", "0" },
        { "housingEnableCreateGuildNeighborhood", "0" },
        { "housingEnableDeleteHouse", "0" },
        { "housingEnableMoveHouse", "0" },
        { "housingEntryRoomMoveEnabled", "1" },
        { "housingExpertDecor_Scale_Indoor_Max", "2" },
        { "housingExpertDecor_Scale_Indoor_Min", "0.2" },
        { "housingExpertDecor_Scale_Outdoor_Max", "2" },
        { "housingExpertDecor_Scale_Outdoor_Min", "0.2" },
        { "housingExteriorLightsAllowed", "1" },
        { "housingExteriorLightsRadiusMultiplier", "0.5" },
        { "housingExteriorTypeByNeighborhoodFactionRestriction", "1" },
        { "housingMarketAddToCartTelemThrottle", "10" },
        { "housingMarketCartFullRemoveEnabled", "1" },
        { "housingMarketClearCartTelemThrottle", "10" },
        { "housingMarketEnabled", "0" },
        { "housingMarketRemoveFromCartTelemThrottle", "10" },
        { "housingMarketShopEnabled", "0" },
        { "housingMarketThrottleTimePeriodMs", "10000" },
        { "housingMarketViewBundleTelemThrottle", "10" },
        { "housingMarketViewInStoreTelemThrottle", "10" },
        { "housingMaxPetBedsExterior", "25" },
        { "housingMaxPetBedsInterior", "100" },
        { "housingRotationControlUseQuaternion", "0" },
        { "housingServiceEnabled", "0" },
        { "meshObjectUseQuaternionRotation", "1" },
        { "minNeighborhoodGroupMembers", "3" },
        { "performHousingExpansionCheckClient", "1" },

        // transmog
        { "enableAutomaticSituations", "1" },
        { "enableManualSituations", "1" },
        { "enableTransmogUpdateSituation", "1" },
        { "transmogAllowArtifactOverride", "1" },
        { "transmogAllowCanUseEverChanges", "0" },
        { "transmogEnableOutfitPurchases", "1" },
        { "transmogEnableOutfitSlotChanges", "1" },
        { "transmogEnableSystem", "1" },
        { "transmogSheatheAllowFistWeapons", "0" },
        { "transmogSheatheAllowHiddenDefaults", "0" },
        { "transmogSheatheEnableSystem", "1" },
        { "transmogSheatheMonkForceBack", "0" },

        // addons and Lua limits
        { "addonChatRestrictionsEnabled", "1" },
        { "addonChatRestrictionsEnabledForOutgoingAddonMessages", "1" },
        { "hardcoreScriptThrottlingEnabled", "1" },
        { "limitedLuaResourcesAddonCapacityAnim", "5000" },
        { "limitedLuaResourcesAddonCapacityAnimGroup", "2000" },
        { "limitedLuaResourcesAddonCapacityFont", "300" },
        { "limitedLuaResourcesAddonCapacityFontString", "5000" },
        { "limitedLuaResourcesAddonCapacityFrame", "10000" },
        { "limitedLuaResourcesAddonCapacityTexture", "40000" },
        { "limitedLuaResourcesAddonCapacityTimer", "500" },
        { "limitedLuaResourcesEnabled", "0" },
        { "limitedLuaResourcesGlobalCapacityAnim", "50000" },
        { "limitedLuaResourcesGlobalCapacityAnimGroup", "20000" },
        { "limitedLuaResourcesGlobalCapacityFont", "3000" },
        { "limitedLuaResourcesGlobalCapacityFontString", "50000" },
        { "limitedLuaResourcesGlobalCapacityFrame", "100000" },
        { "limitedLuaResourcesGlobalCapacityTexture", "400000" },
        { "limitedLuaResourcesGlobalCapacityTimer", "500" },
        { "luaScriptBucketThrottleEnabled", "1" },
        { "luaScriptBucketThrottleMaxMsBurstNormal", "20000" },
        { "luaScriptBucketThrottleMaxMsBurstRestricted", "1000" },
        { "luaScriptBucketThrottleMaxMsPerSecondNormal", "800" },
        { "luaScriptBucketThrottleMaxMsPerSecondRestricted", "500" },

        // image sharing
        { "imageSharingApiEndpoint", "" },
        { "imageSharingEnabled", "0" },
        { "imageSharingOAuthUrl", "" },
        { "imageSharingPageFieldId", "" },
        { "imageSharingPageSuffix", "" },
        { "imageSharingPostSuffix", "" },
        { "imageSharingPostUrl", "" },
        { "imageSharingScreenshotQuality", "70" },

        // remaining features
        { "assistedCombatCastFailureTelemetryFlags", "1" },
        { "damageMeterCacheEnabled", "1" },
        { "damageMeterProcessingEnabled", "1" },
        { "disabledGamemodes", "" },
        { "discordEnabled", "1" },
        { "enableEndgameEditRestrictionsForLFGText", "1" },
        { "externalEventURL", "" },
        { "lorewalkingQuestMoneyMultiplier", "1" },
        { "lorewalkingQuestRepMultiplier", "0" },
        { "lorewalkingQuestXPMultiplier", "1" },
        { "masterLooterEnabled", "1" },
        { "pvpTrainingGroundsEnabledClient", "0" },
        { "raidLockoutExtendEnabled", "1" },
        { "sellAllJunkEnabled", "0" }
    };
}

WorldSocket::WorldSocket(SOCKET fd)
    :
    Socket(fd, WORLDSOCKET_SENDBUF_SIZE, WORLDSOCKET_RECVBUF_SIZE),
    m_socketSeed(Util::getRandomUInt(RAND_MAX))
{
}

WorldSocket::~WorldSocket()
{
    while (auto pck = m_queue.tryPop())
    {
    }

    if (m_session)
    {
        // the second connection of a session only gives up its own slot
        if (m_session->getInstanceSocket() == this)
            m_session->setInstanceSocket(nullptr);
        else
            m_session->SetSocket(nullptr);

        m_session = nullptr;
    }
}

//////////////////////////////////////////////////////////////////////////////////////////
// virtual functions (Socket)
void WorldSocket::onRead()
{
    // Give a selected version-specific transport first chance to consume the
    // socket. Legacy framing below stays version-agnostic.
    if (processVersionedRead())
        return;

    for (;;)
    {
        if (m_remaining == 0 && !processHeader())
            return;

        if (m_remaining > 0 && readBuffer.GetSize() < m_remaining)
            return;

        auto packet = std::make_unique<WorldPacket>(Version::opcodeHexFor(m_opcode, m_protocol), m_size);
        packet->resize(m_size);

        if (m_remaining > 0)
            readBuffer.Read(packet->contents(), m_remaining);

        sWorldPacketLog.logPacket(m_size, static_cast<uint16_t>(m_opcode), m_size ? packet->contents() : nullptr, 0, (m_session ? m_session->GetAccountId() : 0), m_protocol.expansion);

        m_remaining = m_size = 0;

        dispatchPacket(std::move(packet));
    }
}

void WorldSocket::onConnect()
{
    sWorld.increaseAcceptedConnections();
    m_latency = Util::getMSTime();

    if (initializeVersionedConnection())
        return;

    if (m_protocolSetByLogonComm)
    {
        // If the client reached us over loopback, it's on the same host as this world server.
        // If the logon server is also local, that's exactly what it would have recorded at auth
        // time too, so loopback is still the correct lookup key - leave it alone. But if the logon
        // server lives on a different host, it only ever sees the client's real network address, so
        // asking it about "127.0.0.1"/"::1" would never match. In that case substitute our own
        // configured realm address instead - that's the same address the client used to reach the
        // logon server to get to us in the first place.
        std::string requestIp = getRemoteIp();
        if (requestIp == "127.0.0.1" || requestIp == "::1")
        {
            const std::string& logonAddress = worldConfig.logonServer.address;
            const bool logonIsLocal = logonAddress.empty() || logonAddress == "127.0.0.1" || logonAddress == "::1" || logonAddress == "localhost";

            if (!logonIsLocal)
            {
                std::string realmAddress = sLogonCommHandler.getRealmAddress();
                const auto portSeparator = realmAddress.find(':');
                if (portSeparator != std::string::npos)
                    realmAddress.resize(portSeparator);

                if (!realmAddress.empty() && realmAddress != "127.0.0.1" && realmAddress != "::1")
                {
                    sLogger.debug("WorldSocket::onConnect(): client connected via loopback and LogonServer ({}) is remote, using configured realm address {} instead for the build request.", logonAddress, realmAddress);
                    requestIp = realmAddress;
                }
            }
        }

        sLogger.debug("WorldSocket::onConnect(): sending build request for ip {}", requestIp);
        sLogonCommHandler.sendBuildRequest(requestIp, this);
    }
    else
    {
        setCurrentVersionAsProtocol();
        sendClientConnectionPacket();
    }
}

void WorldSocket::onDisconnect()
{
    while (auto pck = m_queue.tryPop())
    {
    }

    // the session must not keep a pointer to a closed socket, its slot is given up here even when no
    // packet was queued
    if (m_session)
    {
        // the second connection of a session only gives up its own slot
        if (m_session->getInstanceSocket() == this)
            m_session->setInstanceSocket(nullptr);
        else
            m_session->SetSocket(nullptr);

        m_session = nullptr;
    }

    if (m_requestId != 0)
    {
        sLogonCommHandler.removeUnauthedClientSocketClose(m_requestId);
        m_requestId = 0;
    }

    if (m_queued)
    {
        sWorld.removeQueuedSocket(this);
        m_queued = false;
    }
}

//////////////////////////////////////////////////////////////////////////////////////////
// helper for protocol setup
void WorldSocket::setClientProtocol(WoW::ClientProtocol protocol)
{
    m_protocol = protocol;
}

WoW::ClientProtocol WorldSocket::getClientProtocol()
{
    return m_protocol;
}

void WorldSocket::setCurrentVersionAsProtocol()
{
    // Fallback when client version is not set by client information
    setClientProtocol(WoW::ClientProtocol{.expansion = WoW::getServerExpansion()});
}

void WorldSocket::setClientProtocolByBuild(uint32_t build)
{
    // The logon server only knows the last client of an address, that can be another one: two players behind one
    // address, or two versions on one computer. The values and tables of this world belong to its own version anyway.
    if (WoW::getExpansionFromBuild(build) != WoW::getServerExpansion())
    {
        setCurrentVersionAsProtocol();
        return;
    }

    setClientProtocol(WoW::ClientProtocol{.expansion = WoW::getExpansionFromBuild(build)});
}

//////////////////////////////////////////////////////////////////////////////////////////
// packet sending SERVER->CLIENT
void WorldSocket::outPacket(uint32_t opcode, size_t len, const void* data)
{
    if ((len + 10) > WORLDSOCKET_SENDBUF_SIZE)
    {
        sLogger.failure("WARNING: Tried to send a packet of {} bytes (which is too large) to a socket. Opcode was: {} (0x{:03X})",
            static_cast<unsigned int>(len), static_cast<unsigned int>(opcode), static_cast<unsigned int>(opcode));
        return;
    }

    // connections with their own framing and encryption take every packet through it
    if (usesVersionedTransport())
    {
        WorldPacket packet(static_cast<WorldPacket::Opcode>(opcode), len);
        if (len)
            packet.append(static_cast<const uint8_t*>(data), len);

        if (sendVersionedPacket(&packet))
            return;
    }

    uint8_t res = _outPacket(opcode, len, data);
    if (res == OUTPACKET_RESULT_SUCCESS)
        return;

    if (res == OUTPACKET_RESULT_NO_ROOM_IN_BUFFER)
    {
        auto packet = std::make_unique<WorldPacket>(opcode, len);
        if (len)
            packet->append(static_cast<const uint8_t*>(data), len);

        m_queue.push(std::move(packet));
    }
}

uint8_t WorldSocket::_outPacket(uint32_t opcode, size_t len, const void* data)
{
    if (!isConnected())
        return OUTPACKET_RESULT_NOT_CONNECTED;

    burstBegin();

    if (writeBuffer.GetSpace() < (len + 4))
    {
        burstEnd();
        return OUTPACKET_RESULT_NO_ROOM_IN_BUFFER;
    }

    sWorldPacketLog.logPacket(static_cast<uint32_t>(len), static_cast<uint16_t>(opcode),
                              static_cast<const uint8_t*>(data), 1,
                              (m_session ? m_session->GetAccountId() : 0),
                              m_protocol.expansion);

    const auto version = m_protocol.expansion;
    const bool isClassic = version == WoW::Expansion::_Vanilla;
    const bool isTbc = version == WoW::Expansion::_TBC;
    const bool isWotlk = version == WoW::Expansion::_WotLK;
    const bool isCata = version == WoW::Expansion::_Cata;
    const bool isMop = version == WoW::Expansion::_Mop;
    const bool isLegacy = isClassic || isTbc;

    bool rv = false;

    if (isMop)
    {
        if (m_crypt.isInitialized())
        {
            ServerPktHeader header = ServerPktHeader::mopEncrypted(static_cast<uint32_t>(len),
                static_cast<uint32_t>(Version::opcodeHexFor(opcode, m_protocol)));

            m_crypt.encryptWotlkSend(header.mopHeader, header.mopHeaderLength);
            rv = burstSend(header.mopData(), header.mopHeaderLength);
        }
        else
        {
            ServerPktHeader header = ServerPktHeader::mopUnencrypted(static_cast<uint32_t>(len + 2),
                static_cast<uint32_t>(Version::opcodeHexFor(opcode, m_protocol)));

            rv = burstSend(header.mopData(), header.mopHeaderLength);
        }
    }
    else if (isCata)
    {
        ServerPktHeader header = ServerPktHeader::cataEncrypted(static_cast<uint32_t>(len + 2),
            static_cast<uint16_t>(Version::opcodeHexFor(opcode, m_protocol)));

        m_crypt.encryptWotlkSend(header.cataHeader, header.cataHeaderLength);
        rv = burstSend(header.cataData(), header.cataHeaderLength);
    }
    else
    {
        ServerPktHeader header = ServerPktHeader::legacy(ntohs(static_cast<uint16_t>(len + 2)),
            static_cast<uint16_t>(Version::opcodeHexFor(opcode, m_protocol)));

        if (m_crypt.isInitialized())
        {
            if (isLegacy)
                m_crypt.encryptLegacySend(reinterpret_cast<uint8_t*>(&header.legacySize), 4);
            else if (isWotlk)
                m_crypt.encryptWotlkSend(reinterpret_cast<uint8_t*>(&header.legacySize), 4);
        }

        rv = burstSend(header.legacyData(), 4);
    }

    if (len > 0 && rv)
        rv = burstSend(static_cast<const uint8_t*>(data), static_cast<uint32_t>(len));

    if (rv)
        burstPush();

    burstEnd();
    return rv ? OUTPACKET_RESULT_SUCCESS : OUTPACKET_RESULT_SOCKET_ERROR;
}

void WorldSocket::updateQueuedPackets()
{
    if (!m_queue.hasItems())
        return;

    while (auto itr = m_queue.tryPop())
    {
        const auto& pck = itr.value();

        switch (_outPacket(pck->getOpcode(), pck->size(), pck->size() ? pck->contents() : nullptr))
        {
            case OUTPACKET_RESULT_SUCCESS:
                break;

            case OUTPACKET_RESULT_NO_ROOM_IN_BUFFER:
                return;

            // pop remaining packets
            default:
                {
                    while (auto remainingPacket = m_queue.tryPop())
                    {
                    }
                    return;
                }
        }
    }
}

void WorldSocket::sendPacket(WorldPacket* packet)
{
    if (!packet)
        return;

    if (sendVersionedPacket(packet))
        return;

    outPacket(packet->getOpcode(), packet->size(), (packet->size() ? (const void*)packet->contents() : nullptr));
}

void WorldSocket::sendUpdateQueuePosition(uint32_t Position)
{
    SmsgAuthResponse response(0, ARST_QUEUE, Position);
    sendManagedPacket(response);
}

void WorldSocket::sendAuthenticated(std::unique_ptr<WorldSession> sessionHolder)
{
    m_queued = false;

    if (m_session == nullptr || sessionHolder == nullptr)
        return;

    SmsgAuthResponse response(AuthOkay, ARST_ACCOUNT_DATA);
    response.realmName = worldConfig.realm.name;
    sendManagedPacket(response);

    // 10.x and 11.x: the time zones before the glue screen status
    if (m_protocol.isMainlineAtLeast(WoW::Expansion::_Dragonflight))
    {
        SmsgSetTimeZoneInformation timeZonePacket("Etc/UTC");
        sendManagedPacket(timeZonePacket);
    }

    if (m_protocol.isMainlineAtLeast(WoW::Expansion::_BfA))
    {
        SmsgFeatureSystemStatusGlueScreen glueScreen(WoW::getClientExpansionLevel(m_protocol.expansion));
        sendManagedPacket(glueScreen);
    }

    // 11.x: the server switches of the client
    if (m_protocol.isTheWarWithinOrLater())
    {
        SmsgMirrorVars mirrorVars(serverSwitches());
        sendManagedPacket(mirrorVars);
    }

    // 9.x: the global account data times before the character list
    if (m_protocol.isShadowlands())
    {
        SmsgAccountDataTimes accountDataTimes(static_cast<uint32_t>(UNIXTIME), 1, 0, 0, 0);
        sendManagedPacket(accountDataTimes);
    }

    m_session->sendAddonInfo();

    if (m_protocol.isMainlineAtLeast(WoW::Expansion::_WotLK))
    {
        m_session->sendClientCacheVersion(WoW::getBuildForExpansion(m_protocol.expansion));
    }

    // 10.x and 11.x: the hotfix list, the global account data times and the account tutorials after the cache version
    if (m_protocol.isMainlineAtLeast(WoW::Expansion::_Dragonflight))
    {
        SmsgAvailableHotfixes availableHotfixes;
        sendManagedPacket(availableHotfixes);

        SmsgAccountDataTimes accountDataTimes(static_cast<uint32_t>(UNIXTIME), 1, 0, 0, 0);
        sendManagedPacket(accountDataTimes);

        // the tutorials are kept with the characters, the glue screen gets an empty set
        SmsgTutorialFlags tutorialFlags(std::vector<uint32_t>(8, 0));
        sendManagedPacket(tutorialFlags);

        // 11.x: the Battle.net connection state closes the glue sequence
        if (m_protocol.isMainlineAtLeast(WoW::Expansion::_TheWarWithin))
        {
            SmsgBattleNetConnectionStatus connectionStatus(1, false);
            sendManagedPacket(connectionStatus);
        }
    }

    m_session->_latency = m_latency;

    sWorld.addGlobalSession(m_session);
    sWorld.addSession(std::move(sessionHolder));

    if (isServerExpansionAtLeast(WoW::Expansion::_Mop) &&
        m_protocol.isContentAtLeast(WoW::Expansion::_Mop))
    {
        // the answer finds the session by its account
        m_session->getBattlePets().requestLoad();
        m_session->getAccountAchievements().requestLoad();
    }
}

void WorldSocket::sendClientConnectionPacket()
{
    if (m_protocol.isMainlineAtMost(WoW::Expansion::_WotLK))
        sendAuthChallengePacket();
    else
        sendVerifyConnectPacket();
}

void WorldSocket::sendAuthChallengePacket()
{
    SmsgAuthChallenge challengePacket(m_socketSeed);
    sendManagedPacket(challengePacket);
}

void WorldSocket::sendVerifyConnectPacket()
{
    const std::string handshake = "WORLD OF WARCRAFT CONNECTION - SERVER TO CLIENT";
    uint16_t handshaleLength = static_cast<uint16_t>(handshake.length());
    uint8_t sizeBytes[2];

    if (m_protocol.expansion == WoW::Expansion::_Mop)
    {
        sizeBytes[0] = handshaleLength & 0xFF;
        sizeBytes[1] = (handshaleLength >> 8) & 0xFF;
    }
    else // Cata
    {
        sizeBytes[0] = (handshaleLength >> 8) & 0xFF;
        sizeBytes[1] = handshaleLength & 0xFF;
    }

    burstBegin();
    burstSend(sizeBytes, 2);
    burstSend(reinterpret_cast<const uint8_t*>(handshake.c_str()), static_cast<uint32_t>(handshake.length()));
    burstPush();
    burstEnd();
}

//////////////////////////////////////////////////////////////////////////////////////////
// packet receiving CLIENT->SERVER (after onRead from Socket class)
bool WorldSocket::processHeader()
{
    const auto version = m_protocol.expansion;
    const bool isClassic = version == WoW::Expansion::_Vanilla;
    const bool isTBC = version == WoW::Expansion::_TBC;
    const bool legacyDecrypt = isClassic || isTBC;
    const bool isWotLK = version == WoW::Expansion::_WotLK;
    const bool isCata = version == WoW::Expansion::_Cata;
    const bool isMop = version == WoW::Expansion::_Mop;
    const bool isHandshakeRequired = isCata || isMop;

    if (isHandshakeRequired && !m_handshakeReceived)
    {
        if (readBuffer.GetSize() < 2)
            return false;

        sLogger.debug("WorldSocket::processHeader(): Received handshake size: {}", readBuffer.GetSize());

        uint8_t header[2];
        readBuffer.Read(header, 2);
        uint16_t size = 0;

        if (isCata)
            size = (static_cast<uint16_t>(header[0]) << 8) | static_cast<uint16_t>(header[1]);
        if (isMop)
            size = static_cast<uint16_t>(header[0]) | (static_cast<uint16_t>(header[1]) << 8);

        m_remaining = m_size = size;
        m_opcode = MSG_VERIFY_CONNECTIVITY;
        m_handshakeReceived = true;

        sLogger.debug("WorldSocket::processHeader(): Received handshake header. Raw: {:02X} {:02X}, size: {}",
            header[0], header[1], m_size);

        return true;
    }

    if (isMop && m_crypt.isInitialized())
    {
        if (readBuffer.GetSize() < 4)
            return false;

        uint32_t rawHeader = 0;
        readBuffer.Read(reinterpret_cast<uint8_t*>(&rawHeader), 4);
        m_crypt.decryptWotlkReceive(reinterpret_cast<uint8_t*>(&rawHeader), 4);

        const ClientPktHeader header = ClientPktHeader::mopEncrypted(rawHeader);

        if (!header.isMopPayloadValid())
        {
            sLogger.failure("WorldSocket::processHeader(): Received broken MoP packet from client. Size: {}, Opcode: {}",
                header.getMopPayloadSize(), header.getRawMopOpcode());

            disconnect();
            return false;
        }

        m_remaining = m_size = header.getMopPayloadSize();
        m_opcode = Version::opcodeIdForHex(header.getMopOpcode(), m_protocol);

        const auto opcodeState = Version::opcodeState(m_opcode);

        if (opcodeState == OpcodeDevelopmentState::NotUsed)
        {
            m_opcode = MSG_NULL_ACTION;
            return true;
        }

        if (m_opcode == 0)
            sLogger.debugFlag(AscEmu::Logging::LF_OPCODE, "WorldSocket::processHeader(): Unmapped MoP opcode 0x{:04X} (payload size {}) - falling back to MSG_NULL_ACTION.",
                header.getMopOpcode(), header.getMopPayloadSize());

        return true;
    }

    if (readBuffer.GetSize() < 6)
        return false;

    ClientPktHeader header;
    readBuffer.Read(&header, 6);

    if (legacyDecrypt)
    {
        m_crypt.decryptLegacyReceive(reinterpret_cast<uint8_t*>(&header), 6);
        m_remaining = m_size = ntohs(header.size) - 4;
    }
    else if (isCata || isWotLK)
    {
        m_crypt.decryptWotlkReceive(reinterpret_cast<uint8_t*>(&header), 6);
        m_remaining = m_size = ntohs(header.size) - 4;
    }
    else
    {
        m_crypt.decryptWotlkReceive(reinterpret_cast<uint8_t*>(&header), 8);
        m_remaining = m_size = header.size - 4;
    }

    m_opcode = Version::opcodeIdForHex(static_cast<uint16_t>(header.cmd), m_protocol);
    return true;
}

void WorldSocket::dispatchPacket(std::unique_ptr<WorldPacket> packet)
{
    switch (Version::opcodeIdForHex(packet->getOpcode(), m_protocol))
    {
        case CMSG_PING:
            handlePing(std::move(packet));
            break;
        case CMSG_AUTH_SESSION:
            handleAuthSession(std::move(packet));
            break;
        case MSG_VERIFY_CONNECTIVITY:
            handleMsgVerifyConnection(std::move(packet));
            break;
        default:
        {
            if (m_session)
                m_session->QueuePacket(std::move(packet));
        } break;
    }
}

void WorldSocket::handlePing(std::unique_ptr<WorldPacket> recvPacket)
{
    uint32_t ping;
    if (recvPacket->size() < 4)
    {
        sLogger.failure("WorldSocket::handlePing: Socket closed due to incomplete ping packet.");
        disconnect();
        return;
    }

    // Mop alone sends the latency first
    if (m_protocol.expansion <= WoW::Expansion::_Cata || (m_protocol.expansion >= WoW::Expansion::_WoD && m_protocol.expansion <= WoW::Expansion::_BfA))
    {
        *recvPacket >> ping;
        *recvPacket >> m_latency;
    }
    else
    {
        *recvPacket >> m_latency;
        *recvPacket >> ping;
    }

    if (m_session)
    {
        m_session->_latency = m_latency;
        m_session->m_lastPing = static_cast<uint32_t>(UNIXTIME);
        m_session->m_clientTimeDelay = 0;
    }

    SmsgPong pong(ping);
    sendManagedPacket(pong);

#ifdef WIN32
    // Dynamically change nagle buffering status based on latency.
    //if (_latency >= 250)
    // I think 350 is better, in a MMO 350 latency isn't that big that we need to worry about reducing the number of packets being sent.
    if (m_latency >= 350)
    {
        if (!m_nagleEanbled)
        {
            u_long arg = 0;
            setsockopt(getFd(), 0x6, 0x1, reinterpret_cast<const char*>(&arg), sizeof(arg));
            m_nagleEanbled = true;
        }
    }
    else
    {
        if (m_nagleEanbled)
        {
            u_long arg = 1;
            setsockopt(getFd(), 0x6, 0x1, reinterpret_cast<const char*>(&arg), sizeof(arg));
            m_nagleEanbled = false;
        }
    }
#endif
}

void WorldSocket::handleAuthSession(std::unique_ptr<WorldPacket> recvPacket)
{
    CmsgAuthSession authSession;
    if (!parsePacket(*recvPacket, authSession))
    {
        sLogger.failure("WorldSocket::handleAuthSession: Error {}", authSession.errorMsg);

        disconnect();
        return;
    }

    m_latency = Util::getMSTime() - m_latency;

    m_accountName = authSession.accountName;
    std::copy(authSession.authDigest, authSession.authDigest + 20, m_authDigest);
    m_clientSeed = authSession.clientSeed;
    m_clientBuild = authSession.clientBuild;
    m_addonInfoBuffer = std::move(authSession.addonInfoBuffer);

    // Send out a request for this account.
    m_requestId = sLogonCommHandler.clientConnectionId(m_accountName, this);

    if (m_requestId == 0xFFFFFFFF)
    {
        disconnect();
        return;
    }
}

void WorldSocket::handleMsgVerifyConnection(std::unique_ptr<WorldPacket> recvPacket)
{
    std::string ClientToServerMsg;
    *recvPacket >> ClientToServerMsg;

    sLogger.debugOpcode("WorldSocket::handleMsgVerifyConnection Received client Message: {}.", ClientToServerMsg);

    m_handshakeReceived = true;

    sendAuthChallengePacket();
}

void WorldSocket::informationRetreiveCallback(WorldPacket& recvData, uint32_t requestid)
{
    if (requestid != m_requestId)
        return;

    uint32_t error;
    recvData >> error;

    if (error != 0)
    {
        SmsgAuthResponse response(AuthFailed, ARST_ONLY_ERROR);
        sendManagedPacket(response);
        return;
    }

    // Extract account information from the packet.
    std::string AccountName;
    uint32_t AccountID;
    std::string GMFlags;
    uint8_t AccountFlags;
    uint8_t K[40];
    std::string lang;
    uint32_t muted;

    recvData >> AccountID;
    recvData >> AccountName;
    recvData >> GMFlags;
    recvData >> AccountFlags;
    recvData.read(K, 40);
    recvData >> lang;
    recvData >> muted;

    sLogger.debug("WorldSocket::informationRetreiveCallback: Account: '{}', ID: {}, GMFlags: '{}', Flags: {}",
        AccountName, AccountID, GMFlags, AccountFlags);

    std::string forcedPermissions = sLogonCommHandler.getPermissionStringForAccountId(AccountID);
    if (!forcedPermissions.empty())
        GMFlags = forcedPermissions;

    sLogger.debug("WorldSocket::informationRetreiveCallback: got information packet from logon: `{}` ID {} (request {})",
        AccountName, AccountID, m_requestId);

    m_requestId = 0;

    const std::string& authAccountName = m_accountName.empty() ? AccountName : m_accountName;

    m_crypt.initForClientVersion(WoW::getClientExpansionLevel(m_protocol.expansion), K);
    if (!m_crypt.isInitialized())
    {
        SmsgAuthResponse response(AuthFailed, ARST_ONLY_ERROR);
        sendManagedPacket(response);
        return;
    }

    if (!m_crypt.verifyWorldAuthDigest(WoW::getClientExpansionLevel(m_protocol.expansion), authAccountName,
        m_clientSeed, m_socketSeed, K, m_authDigest))
    {
        SmsgAuthResponse response(AuthUnknownAccount, ARST_ONLY_ERROR);
        sendManagedPacket(response);
        return;
    }

    completeAuthentication(AccountID, AccountName, GMFlags, AccountFlags, lang, muted);
}

void WorldSocket::completeAuthentication(uint32_t AccountID, const std::string& AccountName, std::string GMFlags, uint8_t AccountFlags, const std::string& lang, uint32_t muted)
{
    // disconnect current player and login this one(blizzlike)
    WorldSession* oldSession = sWorld.getSessionByAccountId(AccountID);
    if (oldSession)
    {
        if (oldSession->GetSocket() == nullptr)
        {
            sLogger.info("WorldSocket::informationRetreiveCallback: reconnect session for account {} (ID: {})", AccountName, AccountID);
            if (oldSession->GetPlayer() && !oldSession->IsLoggingOut())
                oldSession->LogoutPlayer(true);

            sWorld.deleteSession(oldSession);
        }
        else
        {
            sLogger.info("WorldSocket::informationRetreiveCallback: account {} (ID: {}) already connected from {}; rejecting new connection",
                AccountName, AccountID, oldSession->GetSocket() ? oldSession->GetSocket()->getRemoteIp().c_str() : "unknown");
            
            oldSession->Disconnect();
            oldSession->SetLogoutTimer(1);

            SmsgAuthResponse response(AuthUnknownAccount, ARST_ONLY_ERROR);
            sendManagedPacket(response);
            return;
        }
    }

    auto pSession = std::make_unique<WorldSession>(AccountID, AccountName, this);

    m_session = pSession.get();

    std::lock_guard guard(pSession->deleteMutex);

    pSession->SetClientBuild(m_clientBuild);
    pSession->readAddonInfoPacket(m_addonInfoBuffer);
    pSession->LoadSecurity(GMFlags);
    pSession->SetAccountFlags(AccountFlags);
    pSession->m_lastPing = static_cast<uint32_t>(UNIXTIME);
    pSession->language = Util::getLanguagesIdFromString(lang);
    pSession->m_muted = muted;

    for (uint8_t i = 0; i < 8; ++i)
        pSession->SetAccountData(i, nullptr, true, 0);

    if (worldConfig.server.useAccountData)
    {
        auto pResult = CharacterDatabase.query("SELECT * FROM account_data WHERE acct = %u", AccountID);
        if (pResult == nullptr)
        {
            CharacterDatabase.execute("INSERT INTO account_data VALUES(%u, '', '', '', '', '', '', '', '', '')", AccountID);
        }
        else
        {
            Field* fields = pResult->fetch();
            for (uint8_t i = 0; i < 8; ++i)
            {
                const char* data = fields[1 + i].asCString();
                size_t len = data ? strlen(data) : 0;
                if (len > 1)
                {
                    auto d = std::make_unique<char[]>(len + 1);
                    memcpy(d.get(), data, len + 1);
                    pSession->SetAccountData(i, std::move(d), true, static_cast<uint32_t>(len));
                }
            }
        }
    }

    sLogger.debug("WorldSocket::informationRetreiveCallback: {} from {}:{} [{}ms]", AccountName, getRemoteIp(), getRemotePort(), m_latency);

    uint32_t playerLimit = worldConfig.getPlayerLimit();
    if ((sWorld.getSessionCount() < playerLimit) || pSession->HasGMPermissions())
    {
        sendAuthenticated(std::move(pSession));
    }
    else if (playerLimit > 0)
    {
        uint32_t Position = sWorld.addQueuedSocket(this, std::move(pSession));
        m_queued = true;
        sLogger.debug("WorldSocket::informationRetreiveCallback: {} added to queue in position {}", AccountName, Position);

        sendUpdateQueuePosition(Position);
    }
    else
    {
        SmsgAuthResponse response(AuthRejected, ARST_ONLY_ERROR);
        sendManagedPacket(response);
        disconnect();
    }
}

void WorldPacketLog::logPacket(uint32_t const len, uint16_t const opcode, const uint8_t* data, uint8_t const direction, uint32_t const accountId)
{
    logPacket(len, opcode, data, direction, accountId, WoW::getServerExpansion());
}

void WorldPacketLog::logPacket(uint32_t len, uint16_t opcode, const uint8_t* data, uint8_t direction, uint32_t accountId, WoW::Expansion expansion /*= WoW::Expansion::Unknown*/)
{
    // Fallback to active server expansion if unknown
    if (expansion == WoW::Expansion::Unknown)
    {
        expansion = WoW::getServerExpansion();
    }

    switch (opcode)
    {
        //stop spaming opcodes here
        case SMSG_MONSTER_MOVE:
        case MSG_MOVE_HEARTBEAT:
        case SMSG_ATTACKERSTATEUPDATE:
        case SMSG_EMOTE:
        case SMSG_TIME_SYNC_REQUEST:
        case CMSG_TIME_SYNC_RESPONSE:
        case SMSG_PONG:
        case CMSG_PING:
        case SMSG_UPDATE_OBJECT:
            break;
        default:
            {
                sLogger.debugOpcode("[{}]: {} {} (0x{:03X}) of {} bytes.",
                                    direction ? "SERVER" : "CLIENT",
                                    direction ? "sent" : "received",
                                    Version::opcodeNameForId(opcode, expansion),
                                    Version::opcodeHexFor(opcode, expansion),
                                    len);
            } break;
    }

    if (isLogEnabled)
    {
        std::lock_guard lock(mPacketLogMutex);

        unsigned int line = 1;
        unsigned int countpos = 0;
        uint16_t lenght = static_cast<uint16_t>(len);

        fprintf(mPacketLogFile, "{%s} Packet: (0x%04X) %s PacketSize = %u stamp = %u accountid = %u\n", (direction ? "SERVER" : "CLIENT"), 
            Version::opcodeHexFor(opcode, expansion),
            Version::opcodeNameForId(opcode, expansion).c_str(), lenght, Util::getMSTime(), accountId);

        fprintf(mPacketLogFile, "|------------------------------------------------|----------------|\n");
        fprintf(mPacketLogFile, "|00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F |0123456789ABCDEF|\n");
        fprintf(mPacketLogFile, "|------------------------------------------------|----------------|\n");

        if (lenght > 0)
        {
            fprintf(mPacketLogFile, "|");
            for (unsigned int count = 0; count < lenght; count++)
            {
                if (countpos == 16)
                {
                    countpos = 0;

                    fprintf(mPacketLogFile, "|");

                    for (unsigned int a = count - 16; a < count; a++)
                    {
                        if ((data[a] < 32) || (data[a] > 126))
                        {
                            fprintf(mPacketLogFile, ".");
                        }
                        else
                        {
                            fprintf(mPacketLogFile, "%c", data[a]);
                        }
                    }

                    fprintf(mPacketLogFile, "|\n");

                    line++;
                    fprintf(mPacketLogFile, "|");
                }

                fprintf(mPacketLogFile, "%02X ", data[count]);

                //FIX TO PARSE PACKETS WITH LENGTH < OR = TO 16 BYTES.
                if (count + 1 == lenght && lenght <= 16)
                {
                    for (unsigned int b = countpos + 1; b < 16; b++)
                    {
                        fprintf(mPacketLogFile, "   ");
                    }

                    fprintf(mPacketLogFile, "|");

                    for (unsigned int a = 0; a < lenght; a++)
                    {
                        if ((data[a] < 32) || (data[a] > 126))
                        {
                            fprintf(mPacketLogFile, ".");
                        }
                        else
                        {
                            fprintf(mPacketLogFile, "%c", data[a]);
                        }
                    }

                    for (unsigned int c = count; c < 15; c++)
                    {
                        fprintf(mPacketLogFile, " ");
                    }

                    fprintf(mPacketLogFile, "|\n");
                }

                //FIX TO PARSE THE LAST LINE OF THE PACKETS WHEN THE LENGTH IS > 16 AND ITS IN THE LAST LINE.
                if (count + 1 == lenght && lenght > 16)
                {
                    for (unsigned int b = countpos + 1; b < 16; b++)
                    {
                        fprintf(mPacketLogFile, "   ");
                    }

                    fprintf(mPacketLogFile, "|");

                    unsigned short _print = 0;

                    for (unsigned int a = line * 16 - 16; a < lenght; a++)
                    {
                        if ((data[a] < 32) || (data[a] > 126))
                        {
                            fprintf(mPacketLogFile, ".");
                        }
                        else
                        {
                            fprintf(mPacketLogFile, "%c", data[a]);
                        }

                        _print++;
                    }

                    for (unsigned int c = _print; c < 16; c++)
                    {
                        fprintf(mPacketLogFile, " ");
                    }

                    fprintf(mPacketLogFile, "|\n");
                }

                countpos++;
            }
        }

        fprintf(mPacketLogFile, "-------------------------------------------------------------------\n\n");
        fflush(mPacketLogFile);
    }
}
