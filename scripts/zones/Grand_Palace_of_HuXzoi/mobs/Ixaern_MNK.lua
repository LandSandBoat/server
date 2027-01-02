-----------------------------------
-- Area: Grand Palace of HuXzoi
--  Mob: Ix'aern MNK
-----------------------------------
local ID = zones[xi.zone.GRAND_PALACE_OF_HUXZOI]
-----------------------------------
---@type TMobEntity
local entity = {}

entity.onMobInitialize = function(mob)
    mob:setMobMod(xi.mobMod.IDLE_DESPAWN, 300)
    mob:setMobMod(xi.mobMod.SUPERLINK, mob:getTargID())
    mob:addImmunity(xi.immunity.BIND)
    mob:addImmunity(xi.immunity.BLIND)
    mob:addImmunity(xi.immunity.DARK_SLEEP)
    mob:addImmunity(xi.immunity.GRAVITY)
    mob:addImmunity(xi.immunity.LIGHT_SLEEP)
    mob:addImmunity(xi.immunity.PARALYZE)
    mob:addImmunity(xi.immunity.STUN)
    mob:addImmunity(xi.immunity.TERROR)

    mob:addListener('ITEM_DROPS', 'ITEM_DROPS_IXAERN_MNK', function(mobArg, loot)
        local rate = mob:getLocalVar('[SEA]IxAern_DropRate')
        loot:addGroupFixed(rate,
        {
            { item = xi.item.DEED_OF_PLACIDITY, weight = 850 },
            { item = xi.item.VICE_OF_ANTIPATHY, weight = 150 },
        })
    end)
end

entity.onMobSpawn = function(mob)
    mob:setMod(xi.mod.STORETP, 100)
    -- Capture needed. Seen with its bracelets on, and about the same without them in a video.
    mob:setMod(xi.mod.DMGMAGIC, -3000)
    -- reset the subanim otherwise it will respawn with bracers on
    -- note that Aerns are never actually supposed to be in subanim 0
    mob:setAnimationSub(1)
end

entity.onMobFight = function(mob, target)
    if xi.combat.behavior.isEntityBusy(mob) then
        return
    end

    -- The lowest HP of the three counts for all of them.
    local lowestHPP = mob:getHPP()
    for i = 1, 2 do
        local qnAern = GetMobByID(mob:getID() + i)
        if qnAern and qnAern:isAlive() then
            lowestHPP = math.min(lowestHPP, qnAern:getHPP())
        end
    end

    if lowestHPP < 60 and mob:getLocalVar('usedHundredFists') == 0 then
        mob:setLocalVar('usedHundredFists', 1)
        mob:useMobAbility(xi.mobSkill.HUNDRED_FISTS_1)
        return
    end

    if lowestHPP < 50 then
        mob:setLocalVar('BracerMode', 1)
    end

    if mob:getLocalVar('BracerMode') == 0 then
        return
    end

    -- All three put on their bracelets. Ix'Aern waits for Hundred Fists to be over.
    for i = 0, 2 do
        local aern = GetMobByID(mob:getID() + i)
        if
            aern and
            aern:isAlive() and
            aern:getAnimationSub() ~= 2 and
            not aern:hasStatusEffect(xi.effect.HUNDRED_FISTS)
        then
            aern:setAnimationSub(2) -- Bracers
            aern:addMod(xi.mod.ATT, 200)
            -- captures show delay reduction from 240 -> 120
            -- note this is actual delay reduction with change in tp gained and imparted
            aern:setMod(xi.mod.DELAY, -2000)
        end
    end
end

entity.onMobSkillReadyTime = function(target, mob, skill)
    if skill:getID() == xi.mobSkill.SIDESWIPE then
        return 800
    end
end

entity.onMobEngage = function(mob, target)
    -- Qn'Aerns reaggro if Ix'aern attacked while idle
    for i = 1, 2 do
        local qnAernID = mob:getID() + i
        local qnAern = GetMobByID(qnAernID)
        if
            qnAern and
            qnAern:isAlive() and
            qnAern:getCurrentAction() == xi.action.category.ROAMING
        then
            qnAern:updateEnmity(target)
        end
    end
end

entity.onMobDeath = function(mob, player, optParams)
    -- Qn'Aerns despawn if Ix'aern is killed
    for i = 1, 2 do
        local qnAernID = mob:getID() + i
        local qnAern = GetMobByID(qnAernID)
        if
            qnAern and
            qnAern:isAlive()
        then
            DespawnMob(qnAernID)
        end
    end
end

entity.onMobDespawn = function(mob)
    -- Qn'Aerns despawn if Ix'aern just despawns
    for i = 1, 2 do
        local qnAernID = mob:getID() + i
        local qnAern = GetMobByID(qnAernID)
        if
            qnAern and
            qnAern:isAlive()
        then
            DespawnMob(qnAernID)
        end
    end

    local qm = GetNPCByID(ID.npc.QM_IXAERN_MNK)
    if qm then
        if math.randomInt(0, 1) == 1 then
            qm:setPos(380, 0, 540, 0) -- G-7
        else
            qm:setPos(460, 0, 540, 0) -- I-7
        end

        qm:updateNPCHideTime(xi.settings.main.FORCE_SPAWN_QM_RESET_TIME)
    end
end

return entity
