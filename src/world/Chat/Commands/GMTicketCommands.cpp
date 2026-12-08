/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include <sstream>

#include "Chat/Channel.hpp"
#include "Chat/ChannelMgr.hpp"
#include "Chat/ChatCommandHandler.hpp"
#include "Management/ObjectMgr.hpp"
#include "Management/Tickets/TicketMgr.hpp"
#include "Objects/Units/Players/Player.hpp"
#include "Server/World.h"
#include "Server/WorldSession.h"
#include "Server/Packets/SmsgGmTicketDeleteTicket.h"
#include "Server/Packets/SmsgGmTicketStatusUpdate.h"

using namespace AscEmu::Packets;

bool ChatCommandHandler::HandleGMTicketListCommand(const char* /*args*/, WorldSession* m_session)
{
    Player* cplr = m_session->GetPlayer();

    auto* chn = sChannelMgr.getChannel(worldConfig.getGmClientChannelName(), cplr);
    if (!chn)
        return false;

    chn->say(cplr, "GmTicket 2", cplr, true);

    for (GmTicketList::iterator itr = sTicketMgr.m_ticketList.begin(); itr != sTicketMgr.m_ticketList.end(); ++itr)
    {
        if ((*itr)->deleted)
            continue;

        Player* plr = sObjectMgr.getPlayer((uint32_t)(*itr)->playerGuid);

        if (plr == nullptr)
            continue;

        //        Player* aplr = ((*itr)->assignedToPlayer == 0 ? nullptr : sObjectMgr.GetPlayer((uint32_t)(*itr)->assignedToPlayer));

        std::stringstream ss;

        uint32_t zone = 0;
        if (plr->IsInWorld())
        {
            zone = plr->getZoneId();
        }
        ss << "GmTicket 0," << (*itr)->name << "," << (*itr)->level << ",0," << zone;
        chn->say(cplr, ss.str(), cplr, true);
    }

    return true;
}

bool ChatCommandHandler::HandleGMTicketGetByIdCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    Player* cplr = m_session->GetPlayer();
    auto* chn = sChannelMgr.getChannel(worldConfig.getGmClientChannelName(), cplr);
    if (!chn)
        return false;

    Player* plr = sObjectMgr.getPlayer(args, false);
    if (plr == nullptr)
    {
        redSystemMessage(m_session, "Player not found.");
        return true;
    }
    GM_Ticket* ticket = sTicketMgr.getGMTicketByPlayer(plr->getGuid());
    if (ticket == nullptr || ticket->deleted)
    {
        redSystemMessage(m_session, "Ticket not found.");
        return true;
    }

    auto msg = std::make_unique<char[]>(ticket->message.size() + 1);
    strcpy(msg.get(), ticket->message.c_str());
    char* start = msg.get(), *end;
    bool firstLine = true;
    for (;;)
    {
        end = strchr(start, '\n');
        if (!end)
            break;

        *end = '\0';

        std::stringstream ss;
        ss << "GmTicket " << (firstLine ? "3" : "4") << "," << ticket->name << "," << start;
        chn->say(cplr, ss.str(), cplr, true);

        firstLine = false;

        start = end + 1;
    }
    if (*start != '\0')
    {
        std::stringstream ss;
        ss << "GmTicket " << (firstLine ? "3" : "4") << "," << ticket->name << "," << start;
        chn->say(cplr, ss.str(), cplr, true);
    }

    return true;
}

bool ChatCommandHandler::HandleGMTicketRemoveByIdCommand(const char* args, WorldSession* m_session)
{
    if (!*args)
        return false;

    Player* cplr = m_session->GetPlayer();
    auto* chn = sChannelMgr.getChannel(worldConfig.getGmClientChannelName(), cplr);
    if (!chn)
        return false;

    Player* plr = sObjectMgr.getPlayer(args, true);
    if (plr == nullptr)
    {
        redSystemMessage(m_session, "Player not found.");
        return true;
    }
    GM_Ticket* ticket = sTicketMgr.getGMTicketByPlayer(plr->getGuid());
    if (ticket == nullptr || ticket->deleted)
    {
        redSystemMessage(m_session, "Ticket not found.");
        return true;
    }

    std::stringstream ss;
    ss << "GmTicket 1," << ticket->name;
    chn->say(cplr, ss.str(), nullptr, true);

    sTicketMgr.removeGMTicket(ticket->guid);

    if (!plr->IsInWorld())
        return true;

    // Notify player about removing ticket
    SmsgGmTicketDeleteTicket deletePacket(9);
    plr->getSession()->sendManagedPacket(deletePacket);

    // Response - Send GM Survey
    SmsgGmTicketStatusUpdate statusPacket(3);
    plr->getSession()->sendManagedPacket(statusPacket);

    return true;
}

bool ChatCommandHandler::HandleGMTicketToggleTicketSystemStatusCommand(const char* /*args*/, WorldSession* m_session)
{
    sWorld.toggleGmTicketStatus();

    if (sWorld.getGmTicketStatus())
        greenSystemMessage(m_session, "TicketSystem enabled.");
    else
        greenSystemMessage(m_session, "TicketSystem disabled.");

    return true;
}
