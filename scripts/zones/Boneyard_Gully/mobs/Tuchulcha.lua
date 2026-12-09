-----------------------------------
-- Area: Boneyard Gully
--  Mob: Tuchulcha
--  ENM: Sheep in Antlion's Clothing
-- TODO : Create function to augment fTP modifier for Antlion Ambush to make it do more damage.
-----------------------------------
mixins = { require('scripts/mixins/families/antlion_ambush') }
local ID = zones[xi.zone.BONEYARD_GULLY]
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    mob:setMobMod(xi.mobMod.SUPERLINK, 0)
    mob:addImmunity(xi.immunity.DARK_SLEEP)
    mob:addImmunity(xi.immunity.LIGHT_SLEEP)
    mob:addImmunity(xi.immunity.GRAVITY)
    mob:addImmunity(xi.immunity.BIND)
    mob:addImmunity(xi.immunity.STUN)
    mob:addImmunity(xi.immunity.PARALYZE)
end

entity.onMobSpawn = function(mob)
    mob:setLocalVar('sandpitsUsed', 0)

    mob:addListener('WEAPONSKILL_STATE_EXIT', 'TUCHULCHA_SANDPIT', function(tuchulcha, skillId, wasExecuted)
        if skillId ~= xi.mobSkill.SANDPIT_1 then
            return
        end

        local battlefield = tuchulcha:getBattlefield()
        if not battlefield then
            return
        end

        -- Reset enmity and remove all negative status effects from Tuchulcha and her allies when she burrows underground.
        for _, member in pairs(battlefield:getAllies()) do
            tuchulcha:resetEnmity(member)
        end

        tuchulcha:delStatusEffectsByFlag(xi.effectFlag.ERASABLE)

        if tuchulcha:getLocalVar('sandpitTriggered') == 1 then
            -- Prevent further teleports until the next triggered Sandpit.
            tuchulcha:setLocalVar('sandpitTriggered', 0)

            -- Disable movement and prevent healing while underground.
            tuchulcha:disengage()
            tuchulcha:setMobMod(xi.mobMod.NO_MOVE, 1)
            tuchulcha:setMobMod(xi.mobMod.NO_REST, 1)

            -- Fetch the next Sandpit coordinates.
            local pitNum      = tuchulcha:getLocalVar('sandpitsUsed')
            local posIndex    = tuchulcha:getLocalVar(string.format('sand_pit%d', pitNum))
            local area        = battlefield:getArea()
            local positions   = xi.battlefield.contents[xi.battlefield.id.SHEEP_IN_ANTLIONS_CLOTHING].antlionPositions
            local coordinates = positions[area] and positions[area][posIndex] or nil

            if not coordinates then
                return
            end

            -- Force disengage all player characters & pets in the battlefield. We also play the flavor text here.
            local players = battlefield:getPlayers()
            for _, char in pairs(players) do
                char:messageSpecial(ID.text.TUCHULCHA_SANDPIT)
                char:disengage()
                if char:hasPet() then
                    char:petRetreat()
                end
            end

            -- Move Tuchulcha to the new Sandpit location.
            tuchulcha:setPos(unpack(coordinates))
        end
    end)
end

entity.onMobEngage = function(mob, target)
    -- Re-enable normal behavior after emerging from Antlion Ambush.
    if mob:getMobMod(xi.mobMod.NO_REST) == 1 then
        mob:setMobMod(xi.mobMod.NO_MOVE, 0)
        mob:setMobMod(xi.mobMod.NO_REST, 0)
        mob:setAutoAttackEnabled(true)
    end
end

entity.onMobFight = function(mob, target)
    -- We check if Tuchulcha is busy here to prevent any overlapping abilities triggering our injected action packet.
    if xi.combat.behavior.isEntityBusy(mob) then
        return
    end

    local mobHPP = mob:getHPP()
    local pit    = mob:getLocalVar('sandpitsUsed')

    if
        (mobHPP < 75 and
        pit == 0) or
        (mobHPP < 50 and
        pit == 1) or
        (mobHPP < 25 and
        pit == 2)
    then
        mob:setLocalVar('sandpitsUsed', pit + 1)

        -- Every 25% HP, use Sandpit to burrow to a new location.
        mob:useMobAbility(xi.mobSkill.SANDPIT_1, nil, 1, true)
        mob:setLocalVar('sandpitTriggered', 1) -- Protect against multiple teleports.

        -- We inject this action after a short delay to create the "dust cloud" effect.
        mob:timer(500, function(tuchulchaMob)
            tuchulchaMob:injectActionPacket(tuchulchaMob:getID(), 11, 435, 0, 0x18, 0, 0, 0)
        end)
    end
end

entity.onMobDeath = function(mob, player, optParams)
    -- Despawn remaining Antlions when Tuchulcha dies.
    if optParams.isKiller or optParams.noKiller then
        local base = mob:getID()
        for id = base + 1, base + 3 do
            DespawnMob(id)
        end
    end
end

return entity
