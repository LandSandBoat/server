-----------------------------------
-- Module: Jug Pet Adjustments
-- Description: Various overrides for jug pet related changes.
-----------------------------------
require('modules/module_utils')
-----------------------------------
local m = Module:new('era_jugpet_adjustments')

-- Jug pet skill lists mapped to mob species for utilization in Sic.
-- The jug lists in data/mob_skill_lists.yaml hold the job abilities for "Ready"
-- This breaks when reverting to Sic, causing jug pets to use the wrong skills
local jugSkillLists =
{
    [xi.mobSpecies.RABBIT]       = xi.mobSkillList.JUG_HARE,
    [xi.mobSpecies.MANDRAGORA]   = xi.mobSkillList.JUG_MANDRAGORA,
    [xi.mobSpecies.KORRIGAN]     = xi.mobSkillList.JUG_MANDRAGORA,
    [xi.mobSpecies.TIGER]        = xi.mobSkillList.JUG_TIGER,
    [xi.mobSpecies.HILL_LIZARD]  = xi.mobSkillList.JUG_LIZARD,
    [xi.mobSpecies.SHEEP]        = xi.mobSkillList.JUG_SHEEP,
    [xi.mobSpecies.CRAB]         = xi.mobSkillList.JUG_CRAB,
    [xi.mobSpecies.SABOTENDER]   = xi.mobSkillList.JUG_CACTUAR,
    [xi.mobSpecies.FUNGUAR]      = xi.mobSkillList.JUG_FUNGUAR,
    [xi.mobSpecies.BEETLE]       = xi.mobSkillList.JUG_BEETLE,
    [xi.mobSpecies.FLY]          = xi.mobSkillList.JUG_FLY,
    [xi.mobSpecies.ANTLION]      = xi.mobSkillList.JUG_ANTLION,
    [xi.mobSpecies.FLYTRAP]      = xi.mobSkillList.JUG_FLYTRAP,
    [xi.mobSpecies.EFT]          = xi.mobSkillList.JUG_EFT,
    [xi.mobSpecies.DIREMITE]     = xi.mobSkillList.JUG_DIREMITE,
}

-- Jug Pets: Applies a skill list on spawn of pet to properly utilize Sic.
-- Source: https://www.bg-wiki.com/ffxi/Version_Update_(11/09/2009)
m:addOverrideByEra('xi.pets.jug.onPetStatCalculate', {
    [xi.expansion.WOTG] = function(master, pet)
        super(master, pet)

        if pet then
            local listId = jugSkillLists[pet:getSpecies()]
            if listId then
                pet:setMobMod(xi.mobMod.SKILL_LIST, listId)
            end
        end
    end,
})
