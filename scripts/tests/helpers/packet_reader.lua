-----------------------------------
-- Little-endian readers for the byte arrays packets:getIncoming() returns.
-----------------------------------
local packetReader = {}

function packetReader.readU16(data, offset)
    return data[offset] + data[offset + 1] * 0x100
end

function packetReader.readU32(data, offset)
    return packetReader.readU16(data, offset) + packetReader.readU16(data, offset + 2) * 0x10000
end

-- The eight u32 event params starting at offset, 0-indexed like the server sends them.
function packetReader.readParams(data, offset)
    local params = {}
    for i = 0, 7 do
        params[i] = packetReader.readU32(data, offset + i * 4)
    end

    return params
end

-- The text at offset, up to its first zero byte or length bytes.
function packetReader.readString(data, offset, length)
    local chars = {}
    for i = 0, length - 1 do
        local byte = data[offset + i]
        if byte == 0 then
            break
        end

        chars[#chars + 1] = string.char(byte)
    end

    return table.concat(chars)
end

-- The actor, event id, params, mode (the cutscene flags) and strings (0x033 only) of the last event start (0x032, 0x033
-- or 0x034) since the last clear.
function packetReader.lastEventStart(player)
    local start
    for _, packet in ipairs(player.packets:getIncoming()) do
        if packet.type == 0x032 then
            -- 0x032 carries no params, which the client reads as zeros.
            start = { actor = packetReader.readU32(packet.data, 0x04), eventId = packetReader.readU16(packet.data, 0x0C), params = { [0] = 0, 0, 0, 0, 0, 0, 0, 0 }, mode = packetReader.readU16(packet.data, 0x0E) }
        elseif packet.type == 0x033 then
            local strings = {}
            for i = 0, 3 do
                strings[i] = packetReader.readString(packet.data, 0x10 + i * 16, 16)
            end

            start = { actor = packetReader.readU32(packet.data, 0x04), eventId = packetReader.readU16(packet.data, 0x0C), params = packetReader.readParams(packet.data, 0x50), mode = packetReader.readU16(packet.data, 0x0E), strings = strings }
        elseif packet.type == 0x034 then
            start = { actor = packetReader.readU32(packet.data, 0x04), eventId = packetReader.readU16(packet.data, 0x2C), params = packetReader.readParams(packet.data, 0x08), mode = packetReader.readU16(packet.data, 0x2E) }
        end
    end

    assert(start, 'No event start was sent')

    return start
end

-- The entity id and effect code of each scenery packet (0x039) since the last clear, in order.
function packetReader.visualEffects(player)
    local effects = {}
    for _, packet in ipairs(player.packets:getIncoming()) do
        if packet.type == 0x039 then
            table.insert(effects, { entityId = packetReader.readU32(packet.data, 0x04), code = packetReader.readString(packet.data, 0x0C, 4) })
        end
    end

    return effects
end

-- True when a zone message (0x036 or 0x02A) has been shown since the packets were last cleared.
function packetReader.saidMessage(player, messageId)
    for _, packet in ipairs(player.packets:getIncoming()) do
        if
            packet.type == 0x036 and
            packetReader.readU16(packet.data, 0x0A) == messageId
        then
            return true
        end

        -- The high bit of a 0x02A message id hides the speaker's name.
        if
            packet.type == 0x02A and
            bit.band(packetReader.readU16(packet.data, 0x1A), 0x7FFF) == messageId
        then
            return true
        end
    end

    return false
end

return packetReader
