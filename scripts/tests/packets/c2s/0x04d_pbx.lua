-----------------------------------
-- Delivery box cancel and slot refresh (C2S 0x04D, S2C 0x04B)
--
-- The sender's outbox window is not refreshed while it is open, so the sender
-- can still press Cancel on an item the receiver's box has already pulled in.
-- That cancel must answer the client's request without an error: the server
-- reports the item as not found and clears the slot, the receiver keeps the
-- item, and the sender does not get it back.
--
-- After a cancel that does not succeed, the client asks for that one slot
-- again (Work with a slot number), and only that slot is sent back. A cancel
-- repeated on an item that was already cancelled leaves the item in the
-- outbox, so the sender can still take it back.
--
-- Each test drives both characters with raw delivery box packets, as the
-- client would, and reads the 0x04B replies.
-----------------------------------
local ffi          = require('ffi')
local packetReader = require('scripts.tests.helpers.packet_reader')

ffi.cdef [[
    typedef struct {
        uint16_t id : 9;
        uint16_t size : 7;
        uint16_t sync;
        uint8_t  Command;
        int8_t   BoxNo;
        int8_t   PostWorkNo;
        int8_t   ItemWorkNo;
        int32_t  ItemStacks;
        int8_t   Result;
        int8_t   ResParam1;
        int8_t   ResParam2;
        int8_t   ResParam3;
        uint8_t  TargetName[16];
    } GP_CLI_COMMAND_PBX;
]]

local command =
{
    WORK      = 0x01,
    SET       = 0x02,
    SEND      = 0x03,
    CANCEL    = 0x04,
    RECV      = 0x06,
    CONFIRM   = 0x07,
    GET       = 0x0A,
    DELI_OPEN = 0x0D,
    POST_OPEN = 0x0E,
}

local boxNo =
{
    NONE     = -1,
    INCOMING = 1,
    OUTGOING = 2,
}

local result =
{
    SUCCESS         = 0x01,
    INTERIM         = 0x02,
    CANCEL_NOTFOUND = 0xE0,
}

local slotStat =
{
    EMPTY      = 0,
    SENT       = 3,
    CANCELLING = 4,
}

local function sendPbx(player, fields)
    local packet = ffi.new('GP_CLI_COMMAND_PBX', {
        Command    = fields.command,
        BoxNo      = fields.boxNo or boxNo.NONE,
        PostWorkNo = fields.postWorkNo or -1,
        ItemWorkNo = fields.itemWorkNo or -1,
        ItemStacks = fields.itemStacks or -1,
    })

    if fields.targetName then
        ffi.copy(packet.TargetName, fields.targetName)
    end

    player.packets:send(0x04D, packet, assert(ffi.sizeof(packet)))
end

-- The 0x04B replies for one command since the last clear, as { postWorkNo, result, slotStat } with signed bytes read unsigned.
local function pbxResults(player, wantedCommand)
    local results = {}
    for _, packet in ipairs(player.packets:getIncoming()) do
        if
            packet.type == 0x04B and
            packet.data[0x04] == wantedCommand
        then
            table.insert(results, { postWorkNo = packet.data[0x06], result = packet.data[0x0C], slotStat = packetReader.readU32(packet.data, 0x10) })
        end
    end

    return results
end

describe('Delivery box', function()
    ---@type CClientEntityPair
    local sender
    ---@type CClientEntityPair
    local receiver

    before_each(function()
        sender   = xi.test.world:spawnPlayer({ zone = xi.zone.LOWER_JEUNO })
        receiver = xi.test.world:spawnPlayer({ zone = xi.zone.LOWER_JEUNO })

        sender:addItem(xi.item.FIRE_CRYSTAL)

        sendPbx(sender, { command = command.DELI_OPEN })
        sendPbx(sender, {
            command    = command.SET,
            boxNo      = boxNo.OUTGOING,
            postWorkNo = 0,
            itemWorkNo = assert(sender:findItem(xi.item.FIRE_CRYSTAL)):getSlotID(),
            itemStacks = 1,
            targetName = receiver:getName(),
        })
        sendPbx(sender, { command = command.SEND, boxNo = boxNo.OUTGOING, postWorkNo = 0 })
    end)

    it('reports a cancel after pickup as not found and clears the slot', function()
        sendPbx(receiver, { command = command.POST_OPEN })
        sendPbx(receiver, { command = command.RECV, boxNo = boxNo.INCOMING, postWorkNo = 0, itemWorkNo = 1 })

        sender.packets:clear()
        sendPbx(sender, { command = command.CANCEL, boxNo = boxNo.OUTGOING, postWorkNo = 0 })

        local cancels = pbxResults(sender, command.CANCEL)
        assert(#cancels == 2, string.format('Cancel was answered %d times', #cancels))
        assert(cancels[1].result == result.INTERIM and cancels[1].slotStat == slotStat.CANCELLING, 'First reply was not the interim cancel')
        assert(cancels[2].result == result.CANCEL_NOTFOUND and cancels[2].postWorkNo == 0 and cancels[2].slotStat == slotStat.EMPTY, 'Second reply was not cancel not found')

        -- The client asks for the slot again after a cancel that did not succeed
        sender.packets:clear()
        sendPbx(sender, { command = command.WORK, boxNo = boxNo.OUTGOING, postWorkNo = 0 })

        local works = pbxResults(sender, command.WORK)
        assert(#works == 1, string.format('Work for one slot was answered %d times', #works))
        assert(works[1].postWorkNo == 0 and works[1].slotStat == slotStat.EMPTY, 'Slot 0 was not empty after the cancel')

        sendPbx(receiver, { command = command.GET, boxNo = boxNo.INCOMING, postWorkNo = 0 })
        receiver.assert:hasItem(xi.item.FIRE_CRYSTAL)

        sendPbx(sender, { command = command.GET, boxNo = boxNo.OUTGOING, postWorkNo = 0 })
        assert(not sender:hasItem(xi.item.FIRE_CRYSTAL), 'Sender got the delivered item back')
    end)

    it('cancels an item the receiver has not taken', function()
        sender.packets:clear()
        sendPbx(sender, { command = command.CANCEL, boxNo = boxNo.OUTGOING, postWorkNo = 0 })

        local cancels = pbxResults(sender, command.CANCEL)
        assert(#cancels == 2 and cancels[2].result == result.SUCCESS, 'Cancel did not succeed')
    end)

    it('keeps a cancelled item when cancel is sent again', function()
        sendPbx(sender, { command = command.CANCEL, boxNo = boxNo.OUTGOING, postWorkNo = 0 })
        sendPbx(sender, { command = command.CANCEL, boxNo = boxNo.OUTGOING, postWorkNo = 0 })

        sendPbx(sender, { command = command.GET, boxNo = boxNo.OUTGOING, postWorkNo = 0 })
        sender.assert:hasItem(xi.item.FIRE_CRYSTAL)
    end)

    it('answers a Work for one slot with that slot only', function()
        sender.packets:clear()
        sendPbx(sender, { command = command.WORK, boxNo = boxNo.OUTGOING, postWorkNo = 0 })

        local works = pbxResults(sender, command.WORK)
        assert(#works == 1, string.format('Work for one slot was answered %d times', #works))
        assert(works[1].postWorkNo == 0 and works[1].slotStat == slotStat.SENT, 'Slot 0 did not come back as sent')
    end)
end)
