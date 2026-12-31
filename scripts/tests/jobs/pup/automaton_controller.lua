describe('Automaton controller', function()
    local harlequin =
    {
        pet       = xi.petId.HARLEQUIN_FRAME,
        frame     = xi.automaton.frame.HARLEQUIN,
        frameItem = xi.item.HARLEQUIN_FRAME,
        head      = xi.automaton.head.HARLEQUIN,
        headItem  = xi.item.HARLEQUIN_HEAD,
    }

    local stormwaker =
    {
        pet       = xi.petId.STORMWAKER_FRAME,
        frame     = xi.automaton.frame.STORMWAKER,
        frameItem = xi.item.STORMWAKER_YM700_FRAME,
        head      = xi.automaton.head.STORMWAKER,
        headItem  = xi.item.STORMWAKER_YM700_HEAD,
    }

    ---@type CClientEntityPair
    local player
    ---@type CTestEntity
    local mob
    ---@type CBaseEntity
    local automaton

    local keepAlive = xi.test.helpers.useUnkillableMob()

    before_each(function()
        player = xi.test.world:spawnPlayer(
            {
                job   = xi.job.PUP,
                level = 99,
                zone  = xi.zone.WEST_RONFAURE,
            })

        mob = player.entities:moveTo('Wild_Rabbit')
        mob:respawn()
        keepAlive(mob)
    end)

    local function startFight(build)
        player:unlockAttachment(build.frameItem)
        player:unlockAttachment(build.headItem)
        player:setAutomatonFrame(build.frame)
        player:setAutomatonHead(build.head)
        player:spawnPet(build.pet)

        automaton = assert(player:getPet())

        automaton:setAutoAttackEnabled(false)
        automaton:engage(mob:getTargID())

        mob:addEnmity(player, 10000, 10000)
        mob:engage(player:getTargID())
    end

    local function tick(count)
        for _ = 1, count do
            xi.test.world:tick()
        end
    end

    describe('movement', function()
        local globalCooldowns = {}

        before_each(function()
            -- No spells, so the automaton never stops to cast
            for _, build in ipairs({ harlequin, stormwaker }) do
                local cooldowns = xi.pets.automaton.magicCooldowns[build.head]

                globalCooldowns[build.head] = cooldowns.global
                cooldowns.global            = 0
            end
        end)

        after_each(function()
            for head, cooldown in pairs(globalCooldowns) do
                xi.pets.automaton.magicCooldowns[head].global = cooldown
            end
        end)

        local function equipAnimator(animator)
            player:addItem(animator)
            player:equipItem(animator, nil, xi.slot.RANGED)
        end

        local function expectOnRing()
            local distance = automaton:checkDistance(mob)

            assert(distance >= 12 and distance <= 13, string.format('stands %.1f yalms away', distance))
        end

        it('sends a melee automaton back in when the Animator II comes off', function()
            equipAnimator(xi.item.EMINENT_ANIMATOR_II)
            startFight(harlequin)
            tick(60)
            expectOnRing()

            equipAnimator(xi.item.ANIMATOR)
            tick(20)
            assert(automaton:checkDistance(mob) <= automaton:getMeleeRange(mob))
        end)

        it('leaves a caster automaton in place when the Animator II comes off', function()
            equipAnimator(xi.item.EMINENT_ANIMATOR_II)
            startFight(stormwaker)
            tick(60)
            expectOnRing()

            equipAnimator(xi.item.ANIMATOR)
            tick(20)
            expectOnRing()
        end)

        it('sends a silenced caster automaton into melee', function()
            equipAnimator(xi.item.EMINENT_ANIMATOR_II)
            startFight(stormwaker)
            tick(60)
            expectOnRing()

            equipAnimator(xi.item.ANIMATOR)
            automaton:addStatusEffect(xi.effect.SILENCE, { power = 1, duration = 60, origin = mob })
            tick(20)
            assert(automaton:checkDistance(mob) <= automaton:getMeleeRange(mob))
        end)

        it('sends a caster automaton all the way in from beyond 21 yalms', function()
            equipAnimator(xi.item.ANIMATOR)
            startFight(stormwaker)

            automaton:setPos(mob:getXPos() + 25, mob:getYPos(), mob:getZPos())
            tick(30)
            assert(automaton:checkDistance(mob) <= automaton:getMeleeRange(mob))
        end)

        it('stands still with an Animator II while the target fights the automaton', function()
            equipAnimator(xi.item.EMINENT_ANIMATOR_II)
            startFight(stormwaker)

            mob:addEnmity(automaton, 30000, 30000)
            mob:engage(automaton:getTargID())

            local start = automaton:getPos()
            tick(10)
            local finish = automaton:getPos()

            assert(start.x == finish.x and start.z == finish.z)
        end)
    end)
end)
