-----------------------------------
-- Global file for all summons
-----------------------------------
xi = xi or {}
xi.pets = xi.pets or {}
xi.pets.summon = xi.pets.summon or {}
-----------------------------------
-- Summon enums. Note: This aren't their real IDs.
xi.pets.summon.type =
{
    FIRE_SPIRIT    =  1,
    ICE_SPIRIT     =  2,
    AIR_SPIRIT     =  3,
    EARTH_SPIRIT   =  4,
    THUNDER_SPIRIT =  5,
    WATER_SPIRIT   =  6,
    LIGHT_SPIRIT   =  7,
    DARK_SPIRIT    =  8,
    CARBUNCLE      =  9,
    FENRIR         = 10,
    IFRIT          = 11,
    TITAN          = 12,
    LEVIATHAN      = 13,
    GARUDA         = 14,
    SHIVA          = 15,
    RAMUH          = 16,
    DIABOLOS       = 17,
    ALEXANDER      = 18,
    ODIN           = 19,
    ATOMOS         = 20,
    CAIT_SITH      = 21,
    SIREN          = 22,
    -- Add new entries if different expansion summons have different properties.
}

-- Summon associated element.
xi.pets.summon.element =
{
    [xi.pets.summon.type.FIRE_SPIRIT   ] = xi.element.FIRE,
    [xi.pets.summon.type.ICE_SPIRIT    ] = xi.element.ICE,
    [xi.pets.summon.type.AIR_SPIRIT    ] = xi.element.WIND,
    [xi.pets.summon.type.EARTH_SPIRIT  ] = xi.element.EARTH,
    [xi.pets.summon.type.THUNDER_SPIRIT] = xi.element.THUNDER,
    [xi.pets.summon.type.WATER_SPIRIT  ] = xi.element.WATER,
    [xi.pets.summon.type.LIGHT_SPIRIT  ] = xi.element.LIGHT,
    [xi.pets.summon.type.DARK_SPIRIT   ] = xi.element.DARK,
    [xi.pets.summon.type.CARBUNCLE     ] = xi.element.LIGHT,
    [xi.pets.summon.type.FENRIR        ] = xi.element.DARK,
    [xi.pets.summon.type.IFRIT         ] = xi.element.FIRE,
    [xi.pets.summon.type.TITAN         ] = xi.element.EARTH,
    [xi.pets.summon.type.LEVIATHAN     ] = xi.element.WATER,
    [xi.pets.summon.type.GARUDA        ] = xi.element.WIND,
    [xi.pets.summon.type.SHIVA         ] = xi.element.ICE,
    [xi.pets.summon.type.RAMUH         ] = xi.element.THUNDER,
    [xi.pets.summon.type.DIABOLOS      ] = xi.element.DARK,
    [xi.pets.summon.type.ALEXANDER     ] = xi.element.LIGHT,
    [xi.pets.summon.type.ODIN          ] = xi.element.DARK,
    [xi.pets.summon.type.ATOMOS        ] = xi.element.DARK,
    [xi.pets.summon.type.CAIT_SITH     ] = xi.element.LIGHT,
    [xi.pets.summon.type.SIREN         ] = xi.element.WIND,
}

-- Summon associated resistance ranks. Ordered by element order. TODO: Study effect resistance ranks.
xi.pets.summon.resistanceRanks =
{
-- [avatar] = { fire, ice, wind, earth, thunder, water, light, dark }
    [xi.pets.summon.type.FIRE_SPIRIT   ] = { 11, 11,  1,  1,  1, -3,  1,  1 },
    [xi.pets.summon.type.ICE_SPIRIT    ] = { -3, 11, 11,  1,  1,  1,  1,  1 },
    [xi.pets.summon.type.AIR_SPIRIT    ] = {  1, -3, 11, 11,  1,  1,  1,  1 },
    [xi.pets.summon.type.EARTH_SPIRIT  ] = {  1,  1, -3, 11, 11,  1,  1,  1 },
    [xi.pets.summon.type.THUNDER_SPIRIT] = {  1,  1,  1, -3, 11, 11,  1,  1 },
    [xi.pets.summon.type.WATER_SPIRIT  ] = { 11,  1,  1,  1, -3, 11,  1,  1 },
    [xi.pets.summon.type.LIGHT_SPIRIT  ] = {  1,  1,  1,  1,  1,  1, 11, -3 },
    [xi.pets.summon.type.DARK_SPIRIT   ] = {  1,  1,  1,  1,  1,  1, -3, 11 },
    [xi.pets.summon.type.CARBUNCLE     ] = {  1,  1,  1,  1,  1,  1, 11, -3 },
    [xi.pets.summon.type.FENRIR        ] = {  1,  1,  1,  1,  1,  1, -3, 11 },
    [xi.pets.summon.type.IFRIT         ] = { 11, 11,  1,  1,  1, -3,  1,  1 },
    [xi.pets.summon.type.TITAN         ] = {  1,  1, -3, 11, 11,  1,  1,  1 },
    [xi.pets.summon.type.LEVIATHAN     ] = { 11,  1,  1,  1, -3, 11,  1,  1 },
    [xi.pets.summon.type.GARUDA        ] = {  1, -3, 11, 11,  1,  1,  1,  1 },
    [xi.pets.summon.type.SHIVA         ] = { -3, 11, 11,  1,  1,  1,  1,  1 },
    [xi.pets.summon.type.RAMUH         ] = {  1,  1,  1, -3, 11, 11,  1,  1 },
    [xi.pets.summon.type.DIABOLOS      ] = {  1,  1,  1,  1,  1,  1, -3, 11 },
    [xi.pets.summon.type.ALEXANDER     ] = {  1,  1,  1,  1,  1,  1, 11, -3 },
    [xi.pets.summon.type.ODIN          ] = {  1,  1,  1,  1,  1,  1, -3, 11 },
    [xi.pets.summon.type.ATOMOS        ] = {  1,  1,  1,  1,  1,  1, -3, 11 },
    [xi.pets.summon.type.CAIT_SITH     ] = {  1,  1,  1,  1,  1,  1, 11, -3 },
    [xi.pets.summon.type.SIREN         ] = {  1, -3, 11, 11,  1,  1,  1,  1 },
}

xi.pets.summon.modelId =
{
    [xi.pets.summon.type.FIRE_SPIRIT   ] =  8,
    [xi.pets.summon.type.ICE_SPIRIT    ] =  9,
    [xi.pets.summon.type.AIR_SPIRIT    ] = 10,
    [xi.pets.summon.type.EARTH_SPIRIT  ] = 11,
    [xi.pets.summon.type.THUNDER_SPIRIT] = 13,
    [xi.pets.summon.type.WATER_SPIRIT  ] = 12,
    [xi.pets.summon.type.LIGHT_SPIRIT  ] = 14,
    [xi.pets.summon.type.DARK_SPIRIT   ] = 15,
    [xi.pets.summon.type.CARBUNCLE     ] = 791,
    [xi.pets.summon.type.FENRIR        ] = 792,
    [xi.pets.summon.type.IFRIT         ] = 793,
    [xi.pets.summon.type.TITAN         ] = 794,
    [xi.pets.summon.type.LEVIATHAN     ] = 795,
    [xi.pets.summon.type.GARUDA        ] = 796,
    [xi.pets.summon.type.SHIVA         ] = 797,
    [xi.pets.summon.type.RAMUH         ] = 798,
    [xi.pets.summon.type.DIABOLOS      ] = 0,
    [xi.pets.summon.type.ALEXANDER     ] = 0,
    [xi.pets.summon.type.ODIN          ] = 0,
    [xi.pets.summon.type.ATOMOS        ] = 0,
    [xi.pets.summon.type.CAIT_SITH     ] = 0,
    [xi.pets.summon.type.SIREN         ] = 0,
}

xi.pets.summon.spellListId =
{
    [xi.pets.summon.type.FIRE_SPIRIT   ] = xi.mobSpellList.ELEMENTAL_FIRE,
    [xi.pets.summon.type.ICE_SPIRIT    ] = xi.mobSpellList.ELEMENTAL_ICE,
    [xi.pets.summon.type.AIR_SPIRIT    ] = xi.mobSpellList.ELEMENTAL_AIR,
    [xi.pets.summon.type.EARTH_SPIRIT  ] = xi.mobSpellList.ELEMENTAL_EARTH,
    [xi.pets.summon.type.THUNDER_SPIRIT] = xi.mobSpellList.ELEMENTAL_THUNDER,
    [xi.pets.summon.type.WATER_SPIRIT  ] = xi.mobSpellList.ELEMENTAL_WATER,
    [xi.pets.summon.type.LIGHT_SPIRIT  ] = xi.mobSpellList.ELEMENTAL_LIGHT,
    [xi.pets.summon.type.DARK_SPIRIT   ] = xi.mobSpellList.ELEMENTAL_DARK,
    [xi.pets.summon.type.CARBUNCLE     ] = xi.mobSpellList.NONE,
    [xi.pets.summon.type.FENRIR        ] = xi.mobSpellList.NONE,
    [xi.pets.summon.type.IFRIT         ] = xi.mobSpellList.NONE,
    [xi.pets.summon.type.TITAN         ] = xi.mobSpellList.NONE,
    [xi.pets.summon.type.LEVIATHAN     ] = xi.mobSpellList.NONE,
    [xi.pets.summon.type.GARUDA        ] = xi.mobSpellList.NONE,
    [xi.pets.summon.type.SHIVA         ] = xi.mobSpellList.NONE,
    [xi.pets.summon.type.RAMUH         ] = xi.mobSpellList.NONE,
    [xi.pets.summon.type.DIABOLOS      ] = xi.mobSpellList.NONE,
    [xi.pets.summon.type.ALEXANDER     ] = xi.mobSpellList.NONE,
    [xi.pets.summon.type.ODIN          ] = xi.mobSpellList.NONE,
    [xi.pets.summon.type.ATOMOS        ] = xi.mobSpellList.NONE,
    [xi.pets.summon.type.CAIT_SITH     ] = xi.mobSpellList.NONE,
    [xi.pets.summon.type.SIREN         ] = xi.mobSpellList.NONE,
}

-- Astral Flow ENUMs. Alexander, Odin, Atomos, Cait Sith & Siren are currently not supported.
xi.pets.summon.astralFlowId =
{
    [xi.pets.summon.type.CARBUNCLE     ] = xi.mobSkill.SEARING_LIGHT_1,
    [xi.pets.summon.type.FENRIR        ] = xi.mobSkill.HOWLING_MOON_2,
    [xi.pets.summon.type.IFRIT         ] = xi.mobSkill.INFERNO_1,
    [xi.pets.summon.type.TITAN         ] = xi.mobSkill.EARTHEN_FURY_1,
    [xi.pets.summon.type.LEVIATHAN     ] = xi.mobSkill.TIDAL_WAVE_1,
    [xi.pets.summon.type.GARUDA        ] = xi.mobSkill.AERIAL_BLAST_1,
    [xi.pets.summon.type.SHIVA         ] = xi.mobSkill.DIAMOND_DUST_1,
    [xi.pets.summon.type.RAMUH         ] = xi.mobSkill.JUDGMENT_BOLT_1,
    [xi.pets.summon.type.DIABOLOS      ] = xi.mobSkill.RUINOUS_OMEN_1,
    [xi.pets.summon.type.ALEXANDER     ] = 0,
    [xi.pets.summon.type.ODIN          ] = 0,
    [xi.pets.summon.type.ATOMOS        ] = 0,
    [xi.pets.summon.type.CAIT_SITH     ] = 0,
    [xi.pets.summon.type.SIREN         ] = 0,
}

xi.pets.summon.petId =
{
    [xi.pets.summon.type.FIRE_SPIRIT   ] = xi.petId.FIRE_SPIRIT,
    [xi.pets.summon.type.ICE_SPIRIT    ] = xi.petId.ICE_SPIRIT,
    [xi.pets.summon.type.AIR_SPIRIT    ] = xi.petId.AIR_SPIRIT,
    [xi.pets.summon.type.EARTH_SPIRIT  ] = xi.petId.EARTH_SPIRIT,
    [xi.pets.summon.type.THUNDER_SPIRIT] = xi.petId.THUNDER_SPIRIT,
    [xi.pets.summon.type.WATER_SPIRIT  ] = xi.petId.WATER_SPIRIT,
    [xi.pets.summon.type.LIGHT_SPIRIT  ] = xi.petId.LIGHT_SPIRIT,
    [xi.pets.summon.type.DARK_SPIRIT   ] = xi.petId.DARK_SPIRIT,
}

xi.pets.summon.setupSummon = function(mob, summonTable, usePetStats)
    local chosenSummon = summonTable[math.randomInt(1, #summonTable)]

    -- Give the pet the same jobs, spells and stats it would get from a spirit spell.
    if usePetStats then
        mob:setPetStats(xi.pets.summon.petId[chosenSummon])
        return
    end

    -- Sets the spell list, model and astral flow skill ID if needed.
    mob:setSpellList(xi.pets.summon.spellListId[chosenSummon])
    mob:setModelId(xi.pets.summon.modelId[chosenSummon])

    if chosenSummon >= xi.pets.summon.type.CARBUNCLE then
        mob:setLocalVar('astralFlowId', xi.pets.summon.astralFlowId[chosenSummon] or 0)
    else
        mob:setLocalVar('astralFlowId', 0)
    end

    -- Apply resistance ranks
    for element = xi.element.FIRE, xi.element.DARK do
        local resistanceRankMod   = xi.data.element.getElementalResistanceRankModifier(element)
        local resistanceRankValue = xi.pets.summon.resistanceRanks[chosenSummon][element]
        mob:setMod(resistanceRankMod, resistanceRankValue)
    end
end
