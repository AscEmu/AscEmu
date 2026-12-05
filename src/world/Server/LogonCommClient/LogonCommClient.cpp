/*
 * AscEmu Framework based on ArcEmu MMORPG Server
 * Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
 * Copyright (C) 2008-2012 ArcEmu Team <http://www.ArcEmu.org/>
 * Copyright (C) 2005-2007 Ascent Team
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include <set>
#include <map>
#include <zlib.h>
#include <mutex>

#include "Utilities/Util.hpp"
#include "LogonCommClient.h"
#include "LogonCommHandler.h"
#include "Network/WorldPacket.hpp"
#include "Database/Database.hpp"
#include "Server/World.h"
#include "LogonCommDefines.hpp"
#include "Logging/Logger.hpp"
#include "Server/ConfigMgr.hpp"
#include "Server/DatabaseDefinition.hpp"
#include "LogonCommBattlePets.hpp"
#include "Management/BattlePets/BattlePetCollection.hpp"
#include "Management/Achievements/AccountAchievements.hpp"
#include "Management/Achievements/AchievementConverter.hpp"
#include "LogonCommAchievements.hpp"
#include "Server/ClientProtocol.hpp"
#include "Server/WorldSession.h"
#include "Server/WorldSessionLog.hpp"
#include "Server/WorldSocket.hpp"

LogonCommClientSocket::LogonCommClientSocket(SOCKET fd) : Socket(fd, 724288, 262444)
{
    // do nothing
    last_ping = last_pong = (uint32_t)UNIXTIME;
    remaining = opcode = 0;
    _id = 0;
    latency = 0;
    use_crypto = false;
    authenticated = 0;
    pingtime = 0;

    sLogger.debug("Create new LogonCommClientSocket {}", m_socket);
}

void LogonCommClientSocket::onRead()
{
    while (true)
    {
        if (!remaining)
        {
            if (readBuffer.GetSize() < 6)
                return;     // no header

            // read header
            readBuffer.Read(&opcode, 2);
            readBuffer.Read(&remaining, 4);

            // decrypt the first two bytes
            if (use_crypto)
            {
                _rwCrypto.process((uint8_t*)&opcode, (uint8_t*)&opcode, 2);
                _rwCrypto.process((uint8_t*)&remaining, (uint8_t*)&remaining, 4);
            }

            // convert network byte order
            byteSwapUInt32(&remaining);
        }

        // do we have a full packet?
        if (readBuffer.GetSize() < remaining)
            return;

        // create the buffer
        WorldPacket buff(opcode, remaining);
        if (remaining)
        {
            buff.resize(remaining);
            //Read(remaining, (uint8_t*)buff.contents());
            readBuffer.Read(buff.contents(), remaining);
        }

        // decrypt the rest of the packet
        if (use_crypto && remaining)
            _rwCrypto.process(buff.contents(), buff.contents(), remaining);

        // handle the packet
        HandlePacket(buff);

        remaining = 0;
        opcode = 0;
    }
}

void LogonCommClientSocket::HandlePacket(WorldPacket& recvData)
{
    static logonpacket_handler Handlers[LRMSG_MAX_OPCODES] =
    {
        NULL,
        NULL,                                                   // LRCMSG_REALM_REGISTER_REQUEST
        &LogonCommClientSocket::HandleRegister,                 // LRSMSG_REALM_REGISTER_RESULT
        NULL,                                                   // LRCMSG_ACC_SESSION_REQUEST
        &LogonCommClientSocket::HandleSessionInfo,              // LRSMSG_ACC_SESSION_RESULT
        NULL,                                                   // LRCMSG_LOGON_PING_STATUS
        &LogonCommClientSocket::HandlePong,                     // LRSMSG_LOGON_PING_RESULT
        NULL,                                                   // LRCMSG_BUILD_REQUEST
        &LogonCommClientSocket::HandleBuildResult,              // LRSMSG_BUILD_RESULT
        NULL,                                                   // LRCMSG_AUTH_REQUEST
        &LogonCommClientSocket::HandleAuthResponse,             // LRSMSG_AUTH_RESPONSE
        &LogonCommClientSocket::HandleRequestAccountMapping,    // LRSMSG_ACC_CHAR_MAPPING_REQUEST
        NULL,                                                   // LRCMSG_ACC_CHAR_MAPPING_RESULT
        NULL,                                                   // LRCMSG_ACC_CHAR_MAPPING_UPDATE
        &LogonCommClientSocket::HandleDisconnectAccount,        // LRSMSG_SEND_ACCOUNT_DISCONNECT
        NULL,                                                   // LRCMSG_LOGIN_CONSOLE_REQUEST
        &LogonCommClientSocket::HandleConsoleAuthResult,        // LRSMSG_LOGIN_CONSOLE_RESULT
        NULL,                                                   // LRCMSG_ACCOUNT_DB_MODIFY_REQUEST
        &LogonCommClientSocket::HandleModifyDatabaseResult,     // LRSMSG_ACCOUNT_DB_MODIFY_RESULT
        &LogonCommClientSocket::HandlePopulationRequest,        // LRSMSG_REALM_POPULATION_REQUEST
        NULL,                                                   // LRCMSG_REALM_POPULATION_RESULT
        NULL,                                                   // LRCMSG_ACCOUNT_REQUEST
        &LogonCommClientSocket::HandleResultCheckAccount,       // LRSMSG_ACCOUNT_RESULT
        NULL,                                                   // LRCMSG_ALL_ACCOUNT_REQUEST
        &LogonCommClientSocket::HandleResultAllAccount,         // LRSMSG_ALL_ACCOUNT_RESULT
        &LogonCommClientSocket::HandlePendingWorldSession,      // LRSMSG_PENDING_WORLD_SESSION
        NULL,                                                   // LRCMSG_BATTLE_PET_REQUEST
        &LogonCommClientSocket::HandleBattlePetResult,          // LRSMSG_BATTLE_PET_RESULT
        NULL,                                                   // LRCMSG_BATTLE_PET_SAVE
        NULL,                                                   // LRCMSG_BATTLE_PET_ADD
        &LogonCommClientSocket::HandleBattlePetAddResult,       // LRSMSG_BATTLE_PET_ADD_RESULT
        NULL,                                                   // LRCMSG_ACHIEVEMENT_REQUEST
        &LogonCommClientSocket::HandleAchievementResult,        // LRSMSG_ACHIEVEMENT_RESULT
        NULL,                                                   // LRCMSG_ACHIEVEMENT_SAVE
        NULL,                                                   // LRCMSG_ACHIEVEMENT_RESET
    };

    if (recvData.getOpcode() >= LRMSG_MAX_OPCODES || Handlers[recvData.getOpcode()] == 0)
    {
        sLogger.failure("Got unknown packet from logoncomm: {}", recvData.getOpcode());
        return;
    }

    (this->*(Handlers[recvData.getOpcode()]))(recvData);
}

void LogonCommClientSocket::HandleRegister(WorldPacket& recvData)
{
    uint32_t realmlid;
    uint32_t error;
    std::string realmname;

    recvData >> error;
    recvData >> realmlid;
    recvData >> realmname;

    if (error == 1)
    {
        sLogger.failure("Realm `{}` with id {} is not known by logonserver - failed!", realmname, realmlid);
        return;
    }

    if (error == 2)
    {
        sLogger.failure("Realm `{}` already registered - failed!", realmname);
        return;
    }

    sLogger.info("Realm `{}` registered as realm {}.", realmname, realmlid);

    sLogonCommHandler.addRealmToRealmlistResult(_id, realmlid);

    if (WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
        Achievements::sendPendingConversions();

    realm_ids.insert(realmlid);
}

void LogonCommClientSocket::HandleSessionInfo(WorldPacket& recvData)
{
    uint32_t request_id;
    recvData >> request_id;

    std::unique_lock lock{sLogonCommHandler.getPendingLock()};

    // find the socket with this request
    WorldSocket* sock = sLogonCommHandler.getWorldSocketForClientRequestId(request_id);
    if (sock == nullptr || sock->isAuthenticated || !sock->isConnected())       // Expired/Client disconnected
    {
        return;
    }

    // extract sessionkey / account information (done by WS)
    sock->isAuthenticated = true;
    sLogonCommHandler.removeUnauthedClientSocket(request_id);
    sock->informationRetreiveCallback(recvData, request_id);
}

void LogonCommClientSocket::HandleBuildResult(WorldPacket& recvData)
{
    uint32_t request_id;
    uint32_t build;

    recvData >> request_id;
    recvData >> build; 

    sLogger.info("Received build {} for request_id {}", build, request_id);

    std::unique_lock lock{sLogonCommHandler.getPendingLock()};

    // find the socket with this request
    WorldSocket* sock = sLogonCommHandler.getWorldSocketForClientRequestId(request_id);
    if (sock == nullptr || sock->isAuthenticated || !sock->isConnected())       // Expired/Client disconnected
    {
        return;
    }

    // extract sessionkey / account information (done by WS)
    sock->setClientProtocolByBuild(build);
    sLogonCommHandler.removeUnauthedClientSocket(request_id);
    sock->sendClientConnectionPacket();
}

void LogonCommClientSocket::HandlePong(WorldPacket& /*recvData*/)
{
    latency = Util::getMSTime() - pingtime;
    last_pong = (uint32_t)UNIXTIME;
}

void LogonCommClientSocket::SendPing()
{
    pingtime = Util::getMSTime();
    WorldPacket data(LRCMSG_LOGON_PING_STATUS, 4);
    data << uint8_t(Config.MainConfig.getIntDefault("Realm1", "Id", 1));
    SendPacket(&data, false);

    last_ping = (uint32_t)UNIXTIME;
}

void LogonCommClientSocket::SendPacket(WorldPacket* data, bool no_crypto)
{
    LogonWorldPacket header;
    if (!isConnected() || isDeleted())
        return;

    burstBegin();

    header.opcode = static_cast<uint16_t>(data->getOpcode());

    uint32_t sizeVal = static_cast<uint32_t>(data->size());
    byteSwapUInt32(&sizeVal);
    header.size = sizeVal;

    if (use_crypto && !no_crypto)
    {
        auto* headerPtr = reinterpret_cast<unsigned char*>(&header);
        _sendCrypto.process(headerPtr, headerPtr, 6);
    }

    bool rv = burstSend(reinterpret_cast<const uint8_t*>(&header), 6);

    if (data->size() > 0 && rv)
    {
        if (use_crypto && !no_crypto)
            _sendCrypto.process(data->contents(), data->contents(), static_cast<unsigned int>(data->size()));

        rv = burstSend(data->contents(), static_cast<uint32_t>(data->size()));
    }

    if (rv)
        burstPush();

    burstEnd();
}

void LogonCommClientSocket::onDisconnect()
{
    if (_id != 0)
    {
        sLogger.info("Calling ConnectionDropped() due to onDisconnect().");
        sLogonCommHandler.dropLogonServerConnection(_id);
    }
}

LogonCommClientSocket::~LogonCommClientSocket()
{}

void LogonCommClientSocket::SendChallenge()
{
    uint8_t* key = sLogonCommHandler.sql_passhash;

    _rwCrypto.setup(key, 20);
    _sendCrypto.setup(key, 20);

    // packets are encrypted from now on
    use_crypto = true;

    WorldPacket data(LRCMSG_AUTH_REQUEST, 21);
    data.append(key, 20);
    data << uint8_t(Config.MainConfig.getIntDefault("Realm1", "Id", 1));
    SendPacket(&data, true);
}

void LogonCommClientSocket::HandleAuthResponse(WorldPacket& recvData)
{
    uint8_t result;
    recvData >> result;
    if (result != 1)
    {
        authenticated = 0xFFFFFFFF;
    }
    else
    {
        authenticated = 1;
    }
}

void LogonCommClientSocket::UpdateAccountCount(uint32_t account_id, uint8_t add)
{
    WorldPacket data(LRCMSG_ACC_CHAR_MAPPING_UPDATE, 9);
    std::set<uint32_t>::iterator itr = realm_ids.begin();

    for (; itr != realm_ids.end(); ++itr)
    {
        data.clear();
        data << (*itr);
        data << account_id;
        data << add;
        SendPacket(&data, false);
    }
}

void LogonCommClientSocket::HandleRequestAccountMapping(WorldPacket& recvData)
{
    auto startTime = Util::TimeNow();
    uint32_t realm_id;
    uint32_t account_id;
    std::map<uint32_t, uint8_t> mapping_to_send;
    std::map<uint32_t, uint8_t>::iterator itr;

    // grab the realm id
    recvData >> realm_id;

    // fetch the character mapping
    auto result = CharacterDatabase.query("SELECT acct FROM characters");

    if (result)
    {
        do
        {
            account_id = result->fetch()[0].asUint32();
            itr = mapping_to_send.find(account_id);
            if (itr != mapping_to_send.end())
                itr->second++;
            else
                mapping_to_send.insert(std::make_pair(account_id, static_cast<uint8_t>(1)));
        }
        while (result->nextRow());
    }

    if (!mapping_to_send.size())
    {
        // no point sending empty shit
        return;
    }

    ByteBuffer uncompressed(40000 * 5 + 8);
    //uint32_t Count = 0;
    uint32_t Remaining = (uint32_t)mapping_to_send.size();
    itr = mapping_to_send.begin();
    for (;;)
    {
        // Send no more than 40000 characters at once.
        uncompressed << realm_id;

        if (Remaining > 40000)
            uncompressed << uint32_t(40000);
        else
            uncompressed << Remaining;

        for (uint32_t i = 0; i < 40000; ++i, ++itr)
        {
            uncompressed << uint32_t(itr->first) << uint8_t(itr->second);
            if (!--Remaining)
                break;
        }

        CompressAndSend(uncompressed);
        if (!Remaining)
            break;

        uncompressed.clear();
    }
    sLogger.info("LogonCommClient : Build character mapping in {} ms. ({})", static_cast<uint32_t>(Util::GetTimeDifferenceToNow(startTime)), static_cast<uint32_t>(mapping_to_send.size()));
}

void LogonCommClientSocket::CompressAndSend(ByteBuffer& uncompressed)
{
    // I still got no idea where this came from :p
    size_t destsize = uncompressed.size() + uncompressed.size() / 10 + 16;

    // w000t w000t kat000t for gzipped packets
    WorldPacket data(LRCMSG_ACC_CHAR_MAPPING_RESULT, destsize + 4);
    data.resize(destsize + 4);

    z_stream stream;
    stream.zalloc = 0;
    stream.zfree = 0;
    stream.opaque = 0;

    if (deflateInit(&stream, 1) != Z_OK)
    {
        sLogger.failure("deflateInit failed.");
        return;
    }

    // set up stream pointers
    stream.next_out = data.contents() + 4;
    stream.avail_out = (uInt)destsize;
    stream.next_in = uncompressed.contents();
    stream.avail_in = (uInt)uncompressed.size();

    // call the actual process
    if (deflate(&stream, Z_NO_FLUSH) != Z_OK ||
        stream.avail_in != 0)
    {
        sLogger.failure("deflate failed.");
        return;
    }

    // finish the deflate
    if (deflate(&stream, Z_FINISH) != Z_STREAM_END)
    {
        sLogger.failure("deflate failed: did not end stream");
        return;
    }

    // finish up
    if (deflateEnd(&stream) != Z_OK)
    {
        sLogger.failure("deflateEnd failed.");
        return;
    }

    *(uint32_t*)data.contents() = (uint32_t)uncompressed.size();

    data.resize(stream.total_out + 4);
    SendPacket(&data, false);
}

void LogonCommClientSocket::HandleDisconnectAccount(WorldPacket& recvData)
{
    uint32_t id;
    recvData >> id;

    WorldSession* sess = sWorld.getSessionByAccountId(id);
    if (sess != NULL)
        sess->Disconnect();
}

void ConsoleAuthCallback(uint32_t request, uint32_t result);
void LogonCommClientSocket::HandleConsoleAuthResult(WorldPacket& recvData)
{
    uint32_t requestid;
    uint32_t result;

    recvData >> requestid;
    recvData >> result;

    ConsoleAuthCallback(requestid, result);
}

void LogonCommClientSocket::HandlePopulationRequest(WorldPacket& recvData)
{
    uint32_t realmId;
    // Grab the realm id
    recvData >> realmId;

    // Send the result
    WorldPacket data(LRCMSG_REALM_POPULATION_RESULT, 16);
    data << realmId;
    data << sLogonCommHandler.getRealmPopulation();
    SendPacket(&data, false);
}

void LogonCommClientSocket::HandleModifyDatabaseResult(WorldPacket& recvData)
{
    uint32_t method_id;
    uint8_t result_id;
    //Get the result/method id for further processing
    recvData >> method_id;
    recvData >> result_id;

    switch (method_id)
    {
        case Method_Account_Change_PW:
        {
            std::string account_name;
            recvData >> account_name;
            const char* account_string = account_name.c_str();

            WorldSession* pSession = sWorld.getSessionByAccountName(account_string);
            if (pSession == nullptr)
            {
                sLogger.failure("No session found!");
                return;
            }

            if (result_id == Result_Account_PW_wrong)
            {
                pSession->systemMessage("Your entered old password did not match database password!");
            }
            else if (result_id == Result_Account_SQL_error)
            {
                pSession->systemMessage("Something went wrong by updating mysql data!");
            }
            else if (result_id == Result_Account_Finished)
            {
                pSession->systemMessage("Your password is now updated");
            }
            else if (result_id == Result_Account_Not_Allowed)
            {
                pSession->systemMessage("This realm is not allowed to change accounts on the logonserver!");
            }
            else
            {
                sLogger.failure("HandleModifyDatabaseResult: Unknown logon result in Method_Account_Change_PW");
            }

        }break;
        case Method_Account_Create:
        {
            std::string account_name;
            std::string created_name;

            recvData >> account_name;
            recvData >> created_name;

            const char* account_string = account_name.c_str();
            const char* created_string = created_name.c_str();

            if (account_name.compare("none") != 0)
            {
                WorldSession* pSession = sWorld.getSessionByAccountName(account_string);
                if (pSession == nullptr)
                {
                    sLogger.failure("No session found!");
                    return;
                }

                if (result_id == Result_Account_Exists)
                {
                    pSession->systemMessage("Account name: '{}' already in use!", created_string);
                }
                else if (result_id == Result_Account_Finished)
                {
                    pSession->systemMessage("Account: '{}' created", created_string);
                }
                else if (result_id == Result_Account_Not_Allowed)
                {
                    pSession->systemMessage("This realm is not allowed to create accounts on the logonserver!");
                }
                else
                {
                    sLogger.failure("HandleModifyDatabaseResult: Unknown logon result in Method_Account_Create");
                }
            }

        }break;
    }
}

void LogonCommClientSocket::HandleResultCheckAccount(WorldPacket& recvData)
{
    uint8_t result_id;
    std::string account_name;
    std::string request_name;

    recvData >> result_id; // Get the result id for further processing
    recvData >> account_name;
    recvData >> request_name;

    // transform std::string to const char
    const char* request_string = request_name.c_str();
    const char* account_string = account_name.c_str();

    WorldSession* session_name = sWorld.getSessionByAccountName(request_string);
    if (session_name == nullptr)
    {
        if (request_name.compare("none") != 0)
        {
            sLogger.failure("Receiver {} not found!", request_string);
            return;
        }
    }

    switch (result_id)
    {
        case 1: // Account not available
        {
            if (request_name.compare("none") != 0)
                session_name->systemMessage("Account: {} not found in database!", account_string);
        } break;
        case 2: // No additional data set
        {
            if (request_name.compare("none") != 0)
                session_name->systemMessage("No gmlevel set for account: {} !", account_string);
        } break;
        case 3: // Everything is okay
        {
            std::string gmlevel;
            recvData >> gmlevel;

            uint32_t accountId;
            recvData >> accountId;

            if (gmlevel.compare("0") != 0)
            {
                // Update account_permissions
                CharacterDatabase.execute("REPLACE INTO account_permissions (`id`, `permissions`, `name`) VALUES (%u, '%s', '%s')", accountId, gmlevel.c_str(), account_string);
                if (request_name.compare("none") != 0)
                    session_name->systemMessage("Account permissions have been updated to '{}' for account '{}' ({}). The change will be effective immediately.", gmlevel, account_string, accountId);

                // Update forcedpermission map
                sLogonCommHandler.setAccountPermission(accountId, gmlevel);

                // Write info to gmlog
                if (request_name.compare("none") != 0)
                    sGMLog.writefromsession(session_name, "Set account permissions for {} ({}): {}.", account_string, accountId, gmlevel);

                // Send information to updated account
                WorldSession* updated_account_session = sWorld.getSessionByAccountName(account_string);
                if (updated_account_session != nullptr)
                {
                    updated_account_session->systemMessage("Your permissions has been updated! Please reconnect your account.");
                }
            }
            else
            {
                // Update account_permissions
                CharacterDatabase.execute("DELETE FROM account_permissions WHERE id = %u", accountId);
                if (request_name.compare("none") != 0)
                    session_name->systemMessage("Account permissions removed for account '{}' ({}). The change will be effective immediately.", account_string, accountId);

                // Update forcedpermission map
                sLogonCommHandler.removeAccountPermission(accountId);

                // Write info to gmlog
                if (request_name.compare("none") != 0)
                    sGMLog.writefromsession(session_name, "Removed account permissions for {} ({}).", account_string, accountId);

                // Send information to updated account
                WorldSession* updated_account_session = sWorld.getSessionByAccountName(account_string);
                if (updated_account_session != nullptr)
                {
                    sWorld.disconnectSessionByAccountName(account_string, session_name);
                }
            }

        } break;
        case 4: // Account ID
        {
            uint32_t account_id;
            recvData >> account_id;

            if (request_name.compare("none") != 0)
                session_name->systemMessage("Account '{}' has account ID {}.", account_string, account_id);
        }
    }
}

void LogonCommClientSocket::HandleResultAllAccount(WorldPacket& recvData)
{
    std::string accountResult;
    recvData >> accountResult;

    sLogonCommHandler.accountResult = accountResult;
}

void LogonCommClientSocket::HandlePendingWorldSession(WorldPacket& recvData)
{
    PendingWorldSession session;
    recvData >> session.accountId;
    recvData >> session.gameAccountId;
    recvData >> session.realmId;
    recvData >> session.clientBuild;
    recvData >> session.region;
    recvData >> session.expiresAt;
    recvData >> session.gameAccountName;
    recvData >> session.realmJoinTicket;
    recvData.read(session.worldAuthKeyData.data(), session.worldAuthKeyData.size());
    recvData.read(session.joinSecret.data(), session.joinSecret.size());
    recvData >> session.gmFlags;
    recvData >> session.accountFlags;
    recvData >> session.forcedLanguage;
    recvData >> session.muted;

    if (recvData.hadReadFailure() || session.realmJoinTicket.empty())
    {
        sLogger.failure("LogonCommClient: malformed pending world session for game account {}", session.gameAccountId);
        return;
    }

    sLogger.debug("LogonCommClient: pending world session of game account {} ('{}'), build {}, expires at {}", session.gameAccountId, session.gameAccountName, session.clientBuild, session.expiresAt);
    sLogonCommHandler.storePendingSession(std::move(session));
}

void LogonCommClientSocket::HandleBattlePetResult(WorldPacket& recvData)
{
    uint32_t accountId = 0;
    uint32_t petCount = 0;
    recvData >> accountId >> petCount;

    std::vector<LogonComm::BattlePetRecord> pets;
    pets.reserve(petCount);
    for (uint32_t i = 0; i < petCount; ++i)
        pets.push_back(LogonComm::readBattlePet(recvData));

    auto slots = LogonComm::readBattlePetSlots(recvData);
    if (recvData.hadReadFailure())
    {
        sLogger.failure("LogonCommClient: malformed battle pet journal for account {}", accountId);
        return;
    }

    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
        return;

    if (WorldSession* session = sWorld.getSessionByAccountId(accountId))
        session->getBattlePets().onLoaded(std::move(pets), std::move(slots));
}

void LogonCommClientSocket::HandleBattlePetAddResult(WorldPacket& recvData)
{
    uint32_t accountId = 0;
    uint8_t result = 0;
    recvData >> accountId >> result;
    auto pet = LogonComm::readBattlePet(recvData);

    if (recvData.hadReadFailure())
    {
        sLogger.failure("LogonCommClient: malformed battle pet add result for account {}", accountId);
        return;
    }

    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
        return;

    if (WorldSession* session = sWorld.getSessionByAccountId(accountId))
        session->getBattlePets().onAddResult(result, std::move(pet));
}

void LogonCommClientSocket::HandleAchievementResult(WorldPacket& recvData)
{
    uint32_t accountId = 0;
    recvData >> accountId;

    std::vector<LogonComm::AccountAchievementRecord> achievements;
    std::vector<LogonComm::AccountCriteriaRecord> criteria;
    LogonComm::readAccountAchievements(recvData, achievements, criteria);
    if (recvData.hadReadFailure())
    {
        sLogger.failure("LogonCommClient: malformed account achievements for account {}", accountId);
        return;
    }

    if (!WoW::isServerExpansionAtLeast(WoW::Expansion::_Mop))
        return;

    if (WorldSession* session = sWorld.getSessionByAccountId(accountId))
        session->getAccountAchievements().onLoaded(std::move(achievements), std::move(criteria));
}
