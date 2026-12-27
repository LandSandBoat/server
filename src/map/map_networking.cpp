/*
===========================================================================

  Copyright (c) 2025 LandSandBoat Dev Teams

  This program is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program.  If not, see http://www.gnu.org/licenses/

===========================================================================
*/

#include "map_networking.h"

#include <common/huffman.h>
#include <common/md52.h>
#include <common/tracy.h>

#include "entities/char_entity.h"
#include "enums/packet_s2c.h"

#include "packets/basic.h"
#include "packets/s2c/0x00b_logout.h"

#include "utils/charutils.h"
#include "utils/zoneutils.h"

#include "ipc_client.h"
#include "latent_effect_container.h"
#include "map_session.h"
#include "map_statistics.h"
#include "zone/entities.h"
#include "zone/zone.h"

extern std::map<xi::ZoneId, CZone*> g_PZoneList; // Global array of pointers for zones

namespace
{

// 0x00D is the client's reply to 0x00B, sent with the old key
auto hasZoneOutReply(const uint8* buff, const size_t buffsize) -> bool
{
    const uint8* end = buff + buffsize;
    for (const uint8* packet = buff + FFXI_HEADER_SIZE; packet + 4 <= end && (ref<uint8>(packet, 1) & 0xFE); packet += (ref<uint8>(packet, 1) & 0xFE) * 2)
    {
        if ((ref<uint16>(packet, 0) & 0x1FF) == 0x00D)
        {
            return true;
        }
    }

    return false;
}

// What retail sends before C2S 0x00C. The client drops and still acks anything else, so it would never be resent.
auto isSentBeforeGameOk(const PacketS2C type, const bool loginReplyQueued) -> bool
{
    // First the zone-in reply, alone in its datagram. The client drops this GRAP_LIST, and retail resends it after C2S 0x00C.
    if (loginReplyQueued)
    {
        switch (type)
        {
            case PacketS2C::GP_SERV_COMMAND_LOGIN:
            case PacketS2C::GP_SERV_COMMAND_ITEM_MAX:
            case PacketS2C::GP_SERV_COMMAND_EQUIP_CLEAR:
            case PacketS2C::GP_SERV_COMMAND_GRAP_LIST:
                return true;
            default:
                return false;
        }
    }

    // Then only the equip list and party lists
    switch (type)
    {
        case PacketS2C::GP_SERV_COMMAND_EQUIP_LIST:
        case PacketS2C::GP_SERV_COMMAND_GROUP_TBL:
        case PacketS2C::GP_SERV_COMMAND_GROUP_LIST:
            return true;
        default:
            return false;
    }
}

} // namespace

MapNetworking::MapNetworking(Scheduler& scheduler, MapStatistics& mapStatistics, MapConfig config)
: scheduler_(scheduler)
, mapStatistics_(mapStatistics)
, mapIPP_(config.ipp) // TODO: Refactor to not use this, since we have config_ in here
, mapSessions_(scheduler)
, config_(config)
, PBuff{}
, PBuffCopy{}
, PScratchBuffer{}
{
    TracyZoneScoped;

    // Embedded map server for testing does not actually need to open a socket
    if (config_.isTestServer)
    {
        return;
    }

    // TODO: Remove all of the SQL query logic that relies IPP being 0.
    try
    {
        const auto udpPort = mapIPP_.getPort() == 0 ? settings::get<uint16>("network.MAP_PORT") : mapIPP_.getPort();
        socket_            = std::make_unique<MapSocket>(scheduler_, mapStatistics_, udpPort, std::bind(&MapNetworking::handle_incoming_packet, this, std::placeholders::_1, std::placeholders::_2));
    }
    catch (const std::exception& e)
    {
        ShowCriticalFmt("Failed to create MapSocket: {}", e.what());
        std::exit(1);
    }
}

void MapNetworking::handle_incoming_packet(ByteSpan buffer, const IPP& ipp)
{
    TracyZoneScoped;

    // find player session. May be null if there is a pending session for that char id
    MapSession* PSession = mapSessions_.getSessionByIPP(ipp);

    // TODO: Don't copy into PBuff, use buffer directly and smaller scratch buffers if required
    std::memcpy(PBuff.data(), buffer.data(), buffer.size());
    size_t size = buffer.size();

    // set PSession if it's null and the incoming packet is non-encrypted 0x00A
    int32 decryptCount = recv_parse(PBuff.data(), &size, PSession, ipp);
    if (PSession == nullptr)
    {
        return;
    }

    if (decryptCount != -1)
    {
        // DecryptCount of 0 means the main key decrypted the packet
        if (decryptCount == 0 && PSession->PChar)
        {
            // If the previous package was lost, then we do not collect a new one,
            // and send the previous packet again
            if (!parse(PBuff.data(), &size, PSession))
            {
                send_parse(PBuff.data(), &size, PSession, UsePreviousKey::No);
            }
        }
        else if (decryptCount == 1 && PSession->blowfish.status == BLOWFISH_PENDING_ZONE)
        {
            // client already got 0x00B
            if (hasZoneOutReply(PBuff.data(), size))
            {
                return;
            }

            //
            // Client failed to receive 0x00B, manually rebuild it, and copy it into PBuff for
            // re-sending
            //

            mapStatistics_.increment(MapStatistics::Key::TotalPacketsToSendPerTick);

            preparePacket(PBuff.data(), PSession);

            // Build the packet
            GP_SERV_COMMAND_LOGOUT zonePacket(PSession->zone_type, PSession->zone_ipp);
            size = FFXI_HEADER_SIZE;
            zonePacket.setSequence(PSession->server_packet_id);

            // Copy into PBuff
            // TODO: This memcpy is funky, we need to fix the API of BasicPacket and derived
            //     : packets.
            std::memcpy(PBuff.data() + size, &(*zonePacket), zonePacket.getSize());
            size += zonePacket.getSize();

            auto maybePacketSize = compressPacket(PBuff.data(), size);
            if (!maybePacketSize)
            {
                ShowWarningFmt("Huffman encode failed for charid '{}', payload size '{}'", PSession->charID, size);
                size = 0;
            }
            else
            {
                finalizePacket(PBuff.data(), &size, *maybePacketSize, PSession, UsePreviousKey::Yes);
                mapStatistics_.increment(MapStatistics::Key::TotalPacketsSentPerTick);
            }

            // Increment sync count with every packet
            // TODO: match incoming with a new parse that only cares about sync count
            PSession->server_packet_id += 1;
        }

        socket_->send(ipp, { PBuff.data(), size });

        std::swap(PBuff, PSession->server_packet_data);
        std::swap(size, PSession->server_packet_size);
    }

    // If client is logging out, close it once its 0x00B has gone out
    if (PSession->shuttingDown == 1 && PSession->PChar == nullptr)
    {
        mapSessions_.destroySession(PSession);
    }
}

auto MapNetworking::map_decipher_packet(uint8* buff, size_t buffsize, MapSession* PSession, blowfish_t* pbfkey) -> int32
{
    TracyZoneScoped;

    uint16 tmp = 0;

    // counting blocks whose size = 4 byte
    tmp = (uint16)((buffsize - FFXI_HEADER_SIZE) / 4);
    tmp -= tmp % 2;

    const auto ip = PSession->client_ipp.getIP();

    // tmp is an even count of 4-byte words, i.e. 2 words (one 64-bit block) per cipher step.
    blowfish_decipher_blocks(reinterpret_cast<uint32*>(buff) + 7, tmp / 2, pbfkey->P, pbfkey->S[0]);

    if (checksum((uint8*)(buff + FFXI_HEADER_SIZE), (uint32)(buffsize - (FFXI_HEADER_SIZE + 16)), reinterpret_cast<char*>(buff + buffsize - 16)) == 0)
    {
        return 0;
    }

    // We can fail to decipher if the client is attempting to zone.
    if (PSession->blowfish.status != BLOWFISH_PENDING_ZONE)
    {
        ShowError(fmt::format("map_decipher_packet: bad packet from <{}> (charid {})", ip2str(ip), PSession->charID));
    }

    return -1;
}

auto MapNetworking::recv_parse(uint8* buff, size_t* buffsize, MapSession*& PSession, const IPP& ipp) -> int32
{
    TracyZoneScoped;

    size_t size           = *buffsize;
    int32  checksumResult = -1;

    try
    {
        if (size <= (FFXI_HEADER_SIZE + 16)) // check for underflow or no-data packet
        {
            return -1;
        }
        checksumResult = checksum((uint8*)(buff + FFXI_HEADER_SIZE), (uint32)(size - (FFXI_HEADER_SIZE + 16)), reinterpret_cast<char*>(buff + size - 16));
    }
    catch (...)
    {
        ShowError(fmt::format("Possible crash attempt from: {}", ipp.toString()));
        return -1;
    }

    if (checksumResult == 0)
    {
        // parse() reads sub-packets to *buffsize, so drop the checked MD5, as the encrypted path does
        *buffsize = size - 16;

        uint16 packetID = ref<uint16>(buff, FFXI_HEADER_SIZE) & 0x1FF;

        if (packetID != 0x00A)
        {
            return -1;
        }

        // Not big enough to be 0x00A
        if (*buffsize < (FFXI_HEADER_SIZE + sizeof(GP_CLI_LOGIN)))
        {
            return -1;
        }

        GP_CLI_LOGIN loginPacket = {};

        std::memcpy(&loginPacket, buff + FFXI_HEADER_SIZE, sizeof(GP_CLI_LOGIN));

        // See LoginPacketCheck from https://github.com/atom0s/XiPackets/tree/main/world/client/0x000A
        uint8 checksum = 0;

        const auto checksumOffset = offsetof(GP_CLI_LOGIN, unknown01);
        const auto checksumLength = sizeof(GP_CLI_LOGIN) - checksumOffset;

        for (int i = 0; i < checksumLength; i++)
        {
            checksum += ref<uint8>(&loginPacket, checksumOffset + i);
        }

        // Failed checksum
        if (checksum != loginPacket.LoginPacketCheck)
        {
            return -1;
        }

        const auto packetCharID = loginPacket.UniqueNo;
        const auto loginSeq     = ref<uint16>(buff, 0);

        // client may zone in from a new address, find the session by char instead
        if (PSession == nullptr)
        {
            if (auto* existing = mapSessions_.getSessionByCharId(packetCharID))
            {
                if (existing->blowfish.status == BLOWFISH_ACCEPTED && existing->hasDecryptedPacket)
                {
                    ShowWarningFmt("recv_parse: 0x00A for charid {} from {} ignored, session is bound to {} (client state {}, recv status {:08X})", packetCharID, ipp.toString(), existing->client_ipp.toString(), loginPacket.unknown00, loginPacket.unknown01);
                    return -1;
                }

                if (timer::now() < existing->addressChanged + std::chrono::seconds(1))
                {
                    ShowWarningFmt("recv_parse: 0x00A for charid {} from {} ignored, session moved to {} less than a second ago (client state {}, recv status {:08X})", packetCharID, ipp.toString(), existing->client_ipp.toString(), loginPacket.unknown00, loginPacket.unknown01);
                    return -1;
                }

                if (existing->isStaleLogin(loginSeq, ipp))
                {
                    ShowWarningFmt("recv_parse: stale 0x00A for charid {} from {} ignored, session stays at {} (seq {}, last {})", packetCharID, ipp.toString(), existing->client_ipp.toString(), loginSeq, existing->loginSeq);
                    return -1;
                }

                ShowInfoFmt("recv_parse: session for charid {} moved from {} to {} (client state {}, recv status {:08X})", packetCharID, existing->client_ipp.toString(), ipp.toString(), loginPacket.unknown00, loginPacket.unknown01);
                mapSessions_.moveSession(existing, ipp);
                existing->addressChanged = timer::now();
                PSession                 = existing;
            }
            else if (auto* pendingSession = mapSessions_.getPendingSessionByCharId(packetCharID))
            {
                PSession = mapSessions_.createSession(ipp);
                mapSessions_.destroyPendingSession(pendingSession);
            }
            else
            {
                ShowWarningFmt("recv_parse: 0x00A for charid {} from {} ignored, no session or pending session (client state {}, recv status {:08X})", packetCharID, ipp.toString(), loginPacket.unknown00, loginPacket.unknown01);
                return -1;
            }
        }

        if (PSession->charID != 0 && PSession->charID != packetCharID)
        {
            return -1;
        }

        if (PSession->blowfish.status == BLOWFISH_ACCEPTED && PSession->hasDecryptedPacket)
        {
            return -1;
        }

        if (PSession->isStaleLogin(loginSeq, ipp))
        {
            ShowWarningFmt("recv_parse: stale 0x00A for charid {} ignored (seq {}, last {})", packetCharID, loginSeq, PSession->loginSeq);
            return -1;
        }

        // The client is retrying, so it never got S2C 0x00A. Its receive status says why.
        if (PSession->loginSeq != 0)
        {
            ShowWarningFmt("recv_parse: 0x00A retry for charid {} (seq {}, client state {}, recv status {:08X})", packetCharID, loginSeq, loginPacket.unknown00, loginPacket.unknown01);
        }

        // We can only get here if an 0x00A (not encrypted) packet was here.
        // If we were pending zones, delete our old char
        if (PSession->blowfish.status == BLOWFISH_PENDING_ZONE)
        {
            PSession->PChar.reset();
        }

        if (PSession->PChar == nullptr)
        {
            uint16 langID    = loginPacket.uCliLang;
            uint32 accountID = 0;

            std::ignore = langID;

            auto rset = db::preparedStmt("SELECT c.accid, s.session_key "
                                         "FROM chars c "
                                         "LEFT JOIN accounts_sessions s ON s.charid = c.charid "
                                         "WHERE c.charid = ? LIMIT 1",
                                         packetCharID);
            if (!rset || rset->rowsCount() == 0 || !rset->next())
            {
                ShowError("recv_parse: Cannot load char %u (no such charid)", packetCharID);
                return -1;
            }

            accountID = rset->get<uint32>("accid");

            if (!rset->isNull("session_key"))
            {
                db::extractFromBlob(rset, "session_key", PSession->blowfish.key);
                PSession->initBlowfish();
            }
            else
            {
                ShowError("recv_parse: Cannot load session_key for charid %u", packetCharID);
                return -1;
            }

            PSession->PChar     = charutils::LoadChar(packetCharID);
            PSession->charID    = packetCharID;
            PSession->accountID = accountID;

            auto* PChar = PSession->PChar.get();

            PChar->PSession = PSession;

            // No process hosts this zone, so send the char home. A zone another process owns could be a jail
            if (static_cast<uint16>(PChar->loc.destination) >= MAX_ZONEID || zoneutils::GetZoneIPP(PChar->loc.destination) == 0)
            {
                ShowWarningFmt("recv_parse: {} can't enter zone {}, sending them to their home point", PChar->getName(), PChar->loc.destination);

                PChar->loc.destination = PChar->profile.home_point.destination;
                PChar->loc.p           = PChar->profile.home_point.p;
                PChar->loc.boundary    = 0;
                PChar->m_moghouseID    = 0;

                db::preparedStmt("UPDATE chars SET pos_zone = ?, pos_rot = ?, pos_x = ?, pos_y = ?, pos_z = ?, moghouse = 0, boundary = 0 WHERE charid = ?",
                                 PChar->loc.destination,
                                 PChar->loc.p.rotation,
                                 PChar->loc.p.x,
                                 PChar->loc.p.y,
                                 PChar->loc.p.z,
                                 PChar->id);
            }

            // the 0x00A handler puts the char in this zone, so it has to be loaded before it gets there
            if (static_cast<uint16>(PChar->loc.destination) < MAX_ZONEID)
            {
                zoneutils::EnsureZoneLoaded(scheduler_, config_, PChar->loc.destination);
            }

            // If we're a new char on a new instance and prevzone != zone
            if (PSession->blowfish.status == BLOWFISH_WAITING && PChar->loc.destination != PChar->loc.prevzone)
            {
                message::send(ipc::KillSession{
                    .victimId = packetCharID,
                });
            }
        }

        PSession->takeLogin(loginSeq, ipp);

        PSession->client_packet_id = 0;
        PSession->server_packet_id = 0;
        PSession->zone_ipp         = {};
        PSession->zone_type        = GP_GAME_LOGOUT_STATE::NONE;

        // Tap now, or a slow zone change flags the new char link-dead before its first encrypted packet
        PSession->tapLastUpdate();

        return 0;
    }
    else if (PSession != nullptr)
    {
        if (PSession->blowfish.status == BLOWFISH_PENDING_ZONE)
        {
            // Copy buff into the backup buffer. Blowfish can't be rewound currently.
            std::memcpy(PBuffCopy.data(), buff, *buffsize);
        }

        int decryptCount = 0;

        if (map_decipher_packet(buff, *buffsize, PSession, &PSession->blowfish) == -1)
        {
            // If the client is pending zone, they might not have received 0x00B, and thus not incremented their key
            // Check old blowfish data
            if (PSession->blowfish.status == BLOWFISH_PENDING_ZONE &&
                map_decipher_packet(PBuffCopy.data(), *buffsize, PSession, &PSession->prev_blowfish) != -1)
            {
                // Copy decrypted bytes back into buffer
                std::memcpy(buff, PBuffCopy.data(), *buffsize);
                decryptCount++;
            }
            else
            {
                *buffsize = 0;
                return -1;
            }
        }

        // This is when a real decrypt of the current key hits.
        // We gate this variable to allow no longer allow incoming 0x00As to be handled
        if (decryptCount == 0)
        {
            PSession->hasDecryptedPacket = true;
        }

        // The payload is followed by its size in bits, then the MD5
        if (*buffsize < FFXI_HEADER_SIZE + sizeof(uint32) + 16)
        {
            *buffsize = 0;
            return -1;
        }

        const auto encodedBits = ref<uint32>(buff, *buffsize - sizeof(uint32) - 16);
        const auto encoded     = std::span<const uint8>(buff + FFXI_HEADER_SIZE, *buffsize - FFXI_HEADER_SIZE - sizeof(uint32) - 16);

        // Bounded so the decoded payload still fits behind the header in buff
        const auto decodedSize = huffman_decode(encoded, encodedBits, std::span(PScratchBuffer).first(kMaxBufferSize - FFXI_HEADER_SIZE));
        if (!decodedSize)
        {
            *buffsize = 0;
            return -1;
        }

        std::memcpy(buff + FFXI_HEADER_SIZE, PScratchBuffer.data(), *decodedSize);
        *buffsize = FFXI_HEADER_SIZE + *decodedSize;

        return decryptCount;
    }

    return -1;
}

auto MapNetworking::parse(uint8* buff, size_t* buffsize, MapSession* PSession) -> int32
{
    TracyZoneScoped;

    // Start processing the incoming packet
    uint8* PacketData_Begin = &buff[FFXI_HEADER_SIZE];
    uint8* PacketData_End   = &buff[*buffsize];

    auto* PChar = PSession->PChar.get();

    TracyZoneString(PChar->getName());

    uint16 SmallPD_Size = 0;
    uint16 SmallPD_Type = 0;
    uint16 SmallPD_Code = ref<uint16>(buff, 0);

    // The client can put more packets after a 0x00A, so check the first one, as recv_parse does
    const bool isLoginDatagram = (ref<uint16>(buff, FFXI_HEADER_SIZE) & 0x1FF) == static_cast<uint16>(PacketC2S::GP_CLI_COMMAND_LOGIN);

    // TODO: figure out what exactly the client sends when you're not in a CS. there's no C2S packets being sent via the client,
    // and yet we receive something here. It doesnt look like a valid packet, as it has no size and the type is 0x001 which is not valid.
    // TODO: Should unencrypted 0x00As not tap the timer?
    if (PSession->blowfish.status != BLOWFISH_PENDING_ZONE && PSession->blowfish.status != BLOWFISH_WAITING)
    {
        // Update the time we last got a char sync packet
        // The client can spam some other packets when trying to zone, preventing timely session deletions
        PSession->tapLastUpdate();
    }

    for (uint8* SmallPD_ptr = PacketData_Begin; SmallPD_ptr + (ref<uint8>(SmallPD_ptr, 1) & 0xFE) * 2 <= PacketData_End && (ref<uint8>(SmallPD_ptr, 1) & 0xFE);
         SmallPD_ptr        = SmallPD_ptr + SmallPD_Size * 2)
    {
        SmallPD_Size = (ref<uint8>(SmallPD_ptr, 1) & 0x0FE);
        SmallPD_Type = (ref<uint16>(SmallPD_ptr, 0) & 0x1FF);

        const auto subPacketSync = ref<uint16>(SmallPD_ptr, 2);
        if (!isNewerSync(subPacketSync, PSession->client_packet_id) || isNewerSync(subPacketSync, SmallPD_Code))
        {
            continue;
        }

        // The client sends this once it has loaded the zone, whether or not the handler takes it
        if (SmallPD_Type == static_cast<uint16>(PacketC2S::GP_CLI_COMMAND_GAMEOK) && !PSession->hasSentGameOk)
        {
            PSession->hasSentGameOk = true;
            PSession->gameOkTime    = timer::now();
        }

        if (SmallPD_Type != static_cast<uint16>(PacketC2S::GP_CLI_COMMAND_POS))
        {
            DebugPackets("parse: %03hX | %04hX %04hX %02hX from user: %s",
                         SmallPD_Type,
                         ref<uint16>(SmallPD_ptr, 2),
                         ref<uint16>(buff, 2),
                         SmallPD_Size,
                         PChar->getName());
        }

        if (PChar->loc.zone == nullptr && SmallPD_Type != static_cast<uint16>(PacketC2S::GP_CLI_COMMAND_LOGIN))
        {
            // Packets aren't unexpected from the old key under BLOWFISH_PENDING_ZONE
            if (PSession->blowfish.status != BLOWFISH_PENDING_ZONE)
            {
                ShowWarning("This packet is unexpected from %s - Received %03hX earlier without matching 0x0A", PChar->getName(), SmallPD_Type);
            }
        }
        else
        {
            // Reuse one CBasicPacket (parseScratchPacket_) across the loop instead of re-allocating per inbound packet.
            // Zero the tail so a field the client didn't send reads as empty.
            // Retail doesn't do this, and its packets can carry stale bytes in unused fields.
            const auto subPacketSize = static_cast<std::size_t>(SmallPD_Size) * 2;
            std::memcpy(&parseScratchPacket_.ref<uint8>(0), SmallPD_ptr, subPacketSize);
            std::memset(&parseScratchPacket_.ref<uint8>(subPacketSize), 0, PACKET_SIZE - subPacketSize);
            ShowTraceFmt("map::parse: Char: {} ({}): {}", PChar->getName(), PChar->id, hex16ToString(parseScratchPacket_.getType()));
            packetSystem_.dispatch(SmallPD_Type, PSession, PChar, parseScratchPacket_);
        }
    }

    if (PChar->retriggerLatents)
    {
        TracyZoneNamed(latentZone, "parse: retrigger latents");

        for (uint8 equipSlotID = 0; equipSlotID < 16; ++equipSlotID)
        {
            if (PChar->getEquip(static_cast<SLOTTYPE>(equipSlotID)))
            {
                PChar->PLatentEffectContainer->CheckLatentsEquip(equipSlotID);
            }
        }
        PChar->retriggerLatents = false; // reset as we have retriggered the latents somewhere
    }

    {
        TracyZoneNamed(equipFlushZone, "parse: flush equip changes");

        // Flush any batched equip changes after processing all incoming packets
        PChar->flushEquipChanges();
    }

    PSession->client_packet_id = SmallPD_Code;

    // Google Translate:
    // here we check if the client received the previous package
    // if not received, then we do not create a new one, but send the previous one

    if (ref<uint16>(buff, 2) != PSession->server_packet_id)
    {
        // If the client and server have become out of sync, then caching takes place. However, caching
        // zone packets will result in the client never properly connecting. Ignore those specifically.
        if (isLoginDatagram)
        {
            return 0;
        }

        ref<uint16>(PSession->server_packet_data.data(), 2) = SmallPD_Code;
        ref<uint16>(PSession->server_packet_data.data(), 8) = earth_time::timestamp();

        PBuff     = PSession->server_packet_data;
        *buffsize = PSession->server_packet_size;

        std::memcpy(PSession->server_packet_data.data(), buff, *buffsize);

        return -1;
    }

    // GT: increase the number of the sent packet only if new data is sent

    PSession->server_packet_id += 1;

    return 0;
}

auto MapNetworking::send_parse(uint8* buff, size_t* buffsize, MapSession* PSession, UsePreviousKey usePreviousKey) -> int32
{
    TracyZoneScoped;

    preparePacket(buff, PSession);

    // build a large package, consisting of several small packets
    auto* PChar = PSession->PChar.get();
    TracyZoneString(PChar->name);

    mapStatistics_.increment(MapStatistics::Key::TotalPacketsToSendPerTick, static_cast<uint32>(PChar->getPacketCount()));

    // Keeps the datagram at 1300 bytes with header and MD5, under the client's 1360-byte receive limit
    constexpr auto kMaxEncodedSize = 1300 - FFXI_HEADER_SIZE - 16;

    // One packet of the longest (12-bit) codes always fits, so the queue can't stall behind it
    static_assert(1 + sizeof(uint32) + (PACKET_SIZE * 12 + 7) / 8 <= kMaxEncodedSize);

    bool          incrementKeyAfterEncrypt = false;
    uint8         packets                  = 0;
    CBasicPacket* PZoneOutPacket           = nullptr;

    // Flag byte and trailing bit count
    auto encodedSize = size_t{ 1 + sizeof(uint32) };

    // The 0x00A handler puts its reply at the front, so the reply goes out before anything else
    const auto loginReplyQueued = !PSession->hasLoadedZone() &&
                                  std::ranges::any_of(
                                      PChar->getPacketList(),
                                      [](const auto& PPacket)
                                      {
                                          return PPacket->getType() == static_cast<uint16>(PacketS2C::GP_SERV_COMMAND_LOGIN);
                                      });

    *buffsize = FFXI_HEADER_SIZE;

    // Estimate each packet's encoded size, as the client's send queue does, and stop before the batch passes the limit
    for (const auto& PSmallPacket : PChar->getPacketList())
    {
        if (packets >= kMaxPacketPerCompression)
        {
            break;
        }

        // Until C2S 0x00C everything else waits in order, 0x00B and entity spawns included
        if (!PSession->hasLoadedZone() && !isSentBeforeGameOk(static_cast<PacketS2C>(PSmallPacket->getType()), loginReplyQueued))
        {
            break;
        }

        // Hold 0x00B until the client decrypts with the current key and has settled after loading
        if (PSmallPacket->getType() == static_cast<uint16>(PacketS2C::GP_SERV_COMMAND_LOGOUT) && (!PSession->hasDecryptedPacket || !PSession->canZoneOut()))
        {
            break;
        }

        // The sequence is part of the encoded bytes, so set it before measuring
        PSmallPacket->setSequence(PSession->server_packet_id);

        const auto size        = PSmallPacket->getSize();
        const auto encodedNext = huffman_encoded_size({ static_cast<const uint8*>(*PSmallPacket), size });
        if (*buffsize + size >= kMaxBufferSize || encodedSize + encodedNext > kMaxEncodedSize)
        {
            break;
        }

        if (PSmallPacket->getType() == 0x00B)
        {
            PZoneOutPacket = PSmallPacket.get();
        }

        std::memcpy(buff + *buffsize, *PSmallPacket, size);
        *buffsize += size;
        encodedSize += encodedNext;

        packets++;

        // Retail ends the datagram with 0x00A, and the equip list follows in the next one
        if (PSmallPacket->getType() == static_cast<uint16>(PacketS2C::GP_SERV_COMMAND_LOGIN))
        {
            break;
        }
    }

    const auto maybePacketSize = [&]
    {
        TracyZoneNamed(compressZone, "send_parse: compress");

        return compressPacket(buff, *buffsize);
    }();

    if (!maybePacketSize)
    {
        ShowCriticalFmt("Huffman encode failed for charid '{}' although the batch was sized to fit, payload size '{}'", PSession->charID, *buffsize);
        *buffsize = 0;
        return -1;
    }

    // Store zoneout packet in case we need to re-send this
    if (PZoneOutPacket != nullptr)
    {
        const auto IPPacket = static_cast<GP_SERV_COMMAND_LOGOUT*>(PZoneOutPacket);

        PSession->zone_ipp  = IPPacket->zoneIPP();
        PSession->zone_type = IPPacket->zoneType();

        incrementKeyAfterEncrypt = true;

        if (PSession->zone_type != GP_GAME_LOGOUT_STATE::LOGOUT)
        {
            auto ip   = PSession->zone_ipp.getIP();
            auto port = PSession->zone_ipp.getPort();

            // Set client port to zero, indicating the client tried to zone out and no longer has a port until the next 0x00A
            db::preparedStmt("UPDATE accounts_sessions SET server_addr = ?, server_port = ?, client_port = 0, last_zoneout_time = NOW() WHERE charid = ?", ip, port, PSession->charID);
        }
        else
        {
            // This probably isn't necessary - the session should be deleted shortly.
            db::preparedStmt("UPDATE accounts_sessions SET client_port = 0, last_zoneout_time = NOW() WHERE charid = ?", PSession->charID);
        }
    }

    PChar->erasePackets(packets);

    mapStatistics_.increment(MapStatistics::Key::TotalPacketsSentPerTick, static_cast<uint32>(packets));
    TracyZoneString(fmt::format("Sending {} packets", packets));

    {
        TracyZoneNamed(finalizeZone, "send_parse: finalize");

        finalizePacket(buff, buffsize, *maybePacketSize, PSession, usePreviousKey);
    }

    auto remainingPackets = PChar->getPacketCount();
    mapStatistics_.increment(MapStatistics::Key::TotalPacketsDelayedPerTick, static_cast<uint32>(remainingPackets));

    if (settings::get<bool>("logging.DEBUG_PACKET_BACKLOG"))
    {
        TracyZoneString(fmt::format("{} packets remaining", remainingPackets));
        if (remainingPackets > kMaxPacketBacklogSize)
        {
            if (PChar->loc.zone == nullptr)
            {
                ShowWarning(fmt::format("Packet backlog exists for char {} with a nullptr zone. Clearing packet list.", PChar->name));
                PChar->clearPacketList();
                return 0;
            }
            ShowWarning(fmt::format("Packet backlog for char {} in {} is {}! Limit is: {}",
                                    PChar->name,
                                    PChar->loc.zone->getName(),
                                    remainingPackets,
                                    kMaxPacketBacklogSize));
        }
    }

    // Increment the key after 0x00B was sent (otherwise the client would never get it!)
    if (incrementKeyAfterEncrypt)
    {
        PSession->incrementBlowfish();
        ShowInfo(fmt::format("map_session: key counter for {} (charid {}) is now {:08X}", PChar->name, PChar->id, PSession->blowfish.key[4]));

        db::preparedStmt("UPDATE accounts_sessions SET session_key = ? WHERE charid = ? LIMIT 1",
                         PSession->blowfish.key,
                         PChar->id);

        // see https://github.com/atom0s/XiPackets/blob/main/world/server/0x000B/README.md
        // GP_GAME_LOGOUT_STATE::GP_GAME_LOGOUT_STATE_LOGOUT = disconnect/logout/shutdown
        if (PSession->zone_type != GP_GAME_LOGOUT_STATE::LOGOUT)
        {
            message::send(ipc::CharZone{
                .charId            = PChar->id,
                .destinationZoneId = PChar->loc.destination,
            });
        }

        PSession->blowfish.status = BLOWFISH_PENDING_ZONE;
        PChar->PSession->PChar.reset(); // destroy PChar
    }

    return 0;
}

void MapNetworking::preparePacket(uint8* buff, MapSession* PSession)
{
    // Modify the header of the outgoing packet
    // The essence of the transformations:
    // - send the client the number of the last packet received from him
    // - assign the outgoing packet the number of the last packet sent to the client +1
    // - write down the current time of sending the packet

    ref<uint16>(buff, 0) = PSession->server_packet_id;
    ref<uint16>(buff, 2) = PSession->client_packet_id;

    // save the current time (32 BIT!)
    ref<uint32>(buff, 8) = earth_time::timestamp();
}

auto MapNetworking::compressPacket(uint8* buff, size_t buffsize) -> Maybe<size_t>
{
    TracyZoneScoped;

    // Leaves room for the trailing bit count and MD5. The result is in bits.
    const auto result = huffman_encode({ buff + FFXI_HEADER_SIZE, buffsize - FFXI_HEADER_SIZE }, std::span(PScratchBuffer).first(kMaxBufferSize - FFXI_HEADER_SIZE - sizeof(uint32) - 16));

    if (!result)
    {
        return std::nullopt;
    }

    auto packetSize = static_cast<size_t>(*result);

    ref<uint32>(PScratchBuffer.data(), huffman_byte_size(packetSize)) = static_cast<uint32>(packetSize);

    packetSize = huffman_byte_size(packetSize) + 4;

    return packetSize;
}

void MapNetworking::finalizePacket(uint8* buff, size_t* buffsize, size_t PacketSize, MapSession* PSession, UsePreviousKey usePreviousKey)
{
    TracyZoneScoped;

    // Record data size excluding header
    uint8 hash[16];
    md5(PScratchBuffer.data(), hash, static_cast<int32>(PacketSize));
    std::memcpy(PScratchBuffer.data() + PacketSize, hash, 16);
    PacketSize += 16;

    if (PacketSize > kMaxBufferSize)
    {
        ShowCritical("Network: PScratchBuffer is overflowed (%u)", PacketSize);
    }

    // Making total outgoing packet
    std::memcpy(buff + FFXI_HEADER_SIZE, PScratchBuffer.data(), PacketSize);

    uint32 cypherSize = (PacketSize / 4) & -2;

    blowfish_t* pbfkey = nullptr;

    if (PSession->blowfish.status == BLOWFISH_PENDING_ZONE && usePreviousKey == UsePreviousKey::Yes)
    {
        pbfkey = &PSession->prev_blowfish;
    }
    else
    {
        pbfkey = &PSession->blowfish;
    }

    // cypherSize is an even count of 4-byte words, i.e. 2 words (one 64-bit block) per cipher step.
    blowfish_encipher_blocks(reinterpret_cast<uint32*>(buff) + 7, cypherSize / 2, pbfkey->P, pbfkey->S[0]);

    *buffsize = PacketSize + FFXI_HEADER_SIZE;
}

void MapNetworking::flushStatistics()
{
    // Collect statistics
    // TODO: Collect these inline
    std::size_t activeZoneCount       = 0;
    std::size_t playerCount           = 0;
    std::size_t mobCount              = 0;
    std::size_t dynamicTargIdCount    = 0;
    std::size_t dynamicTargIdCapacity = 0;

    for (auto& [id, PZone] : g_PZoneList)
    {
        if (!PZone->GetZoneEntities()->CharListEmpty())
        {
            activeZoneCount += 1;
            playerCount += PZone->GetZoneEntities()->GetCharList().size();
            mobCount += PZone->GetZoneEntities()->GetMobList().size();
            dynamicTargIdCount += PZone->GetZoneEntities()->GetUsedDynamicTargIDsCount();
            dynamicTargIdCapacity += 511;
        }
    }

    // Set statistics
    mapStatistics_.set(MapStatistics::Key::ActiveZones, activeZoneCount);
    mapStatistics_.set(MapStatistics::Key::ConnectedPlayers, playerCount);
    mapStatistics_.set(MapStatistics::Key::ActiveMobs, mobCount);

    const auto percent = dynamicTargIdCapacity > 0
                             ? static_cast<double>(dynamicTargIdCount) / static_cast<double>(dynamicTargIdCapacity) * 100.0
                             : 0.0;

    mapStatistics_.set(MapStatistics::Key::DynamicTargIdUsagePercent, static_cast<int64>(percent));

    // Null on test servers, which don't open a socket
    if (socket_)
    {
        socket_->flushDiagnostics();
    }

    // This also zeroes out all the stats
    mapStatistics_.flush();
}

auto MapNetworking::ipp() const -> IPP
{
    return mapIPP_;
}

auto MapNetworking::sessions() -> MapSessionContainer&
{
    return mapSessions_;
}

auto MapNetworking::scheduler() -> Scheduler&
{
    return scheduler_;
}

auto MapNetworking::socket() -> Socket&
{
    return *socket_;
}

auto MapNetworking::packetSystem() -> PacketSystem&
{
    return packetSystem_;
}

void MapNetworking::setSocket(std::unique_ptr<Socket> socket)
{
    socket_ = std::move(socket);
}
