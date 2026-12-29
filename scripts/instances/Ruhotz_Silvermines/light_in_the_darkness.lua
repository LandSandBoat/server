-----------------------------------
-- Quest: Light in the Darkness
-- !instance 93 light_in_the_darkness
-- MINE_SHAFT_KEY : !addkeyitem 961
--
-- WIKI:
-- - After a cutscene, you will find 9 Sapphirine Quadav and 1 Sapphire Quadav.
-- - Kill any 7 Quadav to complete the objective.
-- - You have 30 minutes to complete the objective.
-- - The Quadav will appear rather close to the player characters, in front of them. Moving away from them before any comes close enough, will give time to prepare for battle without aggravating them.
-- - The Quadav are in three groups of three Sapphirine Quadav with the Sapphire Quadav slowly roaming between the three groups.
-- - The Sapphire Quadav has about 2000 HP and can use Benediction.
-- - Killing the Sapphire Quadav will cause the Sapphirine Quadav to scatter, making it easier to pick them off one by one.
-- - They will still be aggressive as usual after scattering, but only after they stop "fleeing".
-- - It is possible to kill them one by one, as long as the Quadav of choice is a good distance from the other two in the group.
-- - They all have fairly low HP and Defense but are highly resistant or immune to Gravity and Bind.
-- - They have True Hearing.
-- - Trusts are allowed.
-----------------------------------
local content = InstanceCrystalWar:new(
{
    entrance =
    {
        zone        = xi.zone.PASHHOW_MARSHLANDS_S,
        npc         = 'Corroded_Door',
        events      = { leader = 3, others = 4 },
        destination = 1,
        closed      = zones[xi.zone.PASHHOW_MARSHLANDS_S].text.NOTHING_OUT_OF_ORDINARY,
    },

    keyItem      = xi.keyItem.MINE_SHAFT_KEY,
    quest        = xi.quest.id.crystalWar.LIGHT_IN_THE_DARKNESS,
    requiredVars = { Prog = { 4, 7 } },
    exitEvents   = { win = 10000 },
})

content.steps =
{
    {
        name  = 'quadav',
        count = 7,
    },
}

return content
