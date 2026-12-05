local ffi          = require('ffi')
local packetReader = require('scripts.tests.helpers.packet_reader')

ffi.cdef [[
    typedef struct {
        uint16_t id : 9;
        uint16_t size : 7;
        uint16_t sync;
        uint32_t UniqueNo;
        uint16_t ActIndex;
        uint8_t  Number;
        uint8_t  Mode;
        uint16_t Param;
        uint16_t padding00;
    } GP_CLI_COMMAND_MOTION;
]]

-- The Param of each /aim emote packet since the last clear.
local function aimParams(player)
    local params = {}
    for _, packet in ipairs(player.packets:getIncoming()) do
        if
            packet.type == 0x05A and
            packetReader.readU16(packet.data, 0x10) == xi.emote.AIM
        then
            table.insert(params, packetReader.readU16(packet.data, 0x12))
        end
    end

    return params
end

describe('Aim emote', function()
    ---@type CClientEntityPair
    local aimer
    ---@type CClientEntityPair
    local bystander

    before_each(function()
        aimer     = xi.test.world:spawnPlayer()
        bystander = xi.test.world:spawnPlayer()

        aimer:addItem(xi.item.LIGHT_CROSSBOW)
        aimer:equipItem(xi.item.LIGHT_CROSSBOW, nil, xi.slot.RANGED)

        aimer.packets:clear()
        bystander.packets:clear()
    end)

    it('shows players nearby an aim with ammo', function()
        aimer:addItem(xi.item.CROSSBOW_BOLT)
        aimer:equipItem(xi.item.CROSSBOW_BOLT, nil, xi.slot.AMMO)

        local packet = ffi.new('GP_CLI_COMMAND_MOTION', { Number = xi.emote.AIM, Mode = xi.emoteMode.ALL })
        aimer.packets:send(0x05D, packet, assert(ffi.sizeof(packet)))

        local aimerParams     = aimParams(aimer)
        local bystanderParams = aimParams(bystander)
        assert(#aimerParams == 1 and aimerParams[1] == xi.item.LIGHT_CROSSBOW, string.format('aimer got { %s }', table.concat(aimerParams, ', ')))
        assert(#bystanderParams == 1 and bystanderParams[1] == xi.item.LIGHT_CROSSBOW, string.format('bystander got { %s }', table.concat(bystanderParams, ', ')))
    end)

    it('sends a failed aim only to the player', function()
        local packet = ffi.new('GP_CLI_COMMAND_MOTION', { Number = xi.emote.AIM, Mode = xi.emoteMode.ALL })
        aimer.packets:send(0x05D, packet, assert(ffi.sizeof(packet)))

        local aimerParams     = aimParams(aimer)
        local bystanderParams = aimParams(bystander)
        assert(#aimerParams == 1 and aimerParams[1] == 65535, string.format('aimer got { %s }', table.concat(aimerParams, ', ')))
        assert(#bystanderParams == 0, string.format('bystander got { %s }', table.concat(bystanderParams, ', ')))
    end)
end)
