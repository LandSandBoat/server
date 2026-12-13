-----------------------------------
-- Area: Norg
--  NPC: Quntsu-Nointsu
-- Title Change NPC
-- !pos -67 -1 34 252
-----------------------------------
---@type TNpcEntity
local entity = {}

local eventId = 1011
local titleInfo =
{
    {
        cost = 200,
        title =
        {
            xi.title.HONORARY_DOCTORATE_MAJORING_IN_TONBERRIES,
            xi.title.BUSHIDO_BLADE,
            xi.title.BLACK_MARKETEER,
            xi.title.CRACKER_OF_THE_SECRET_CODE,
            xi.title.LOOKS_SUBLIME_IN_A_SUBLIGAR,
            xi.title.LOOKS_GOOD_IN_LEGGINGS,
            xi.title.THE_FATED,
            xi.title.ABYSSAL_PURVEYOR,
            xi.title.BANISHER_OF_THE_PROFANE,
            xi.title.SPIRIT_SEEKER,
            xi.title.THE_DECIDER,
            xi.title.THE_ASCENDED,
            xi.title.THE_SAVIOR_OF_VANADIEL,
            xi.title.BLESSED_BY_THE_AVATARS,
            xi.title.SEER_OF_SONGS,
            xi.title.DESTINY_MASTER,
            xi.title.TIRELESS_TRACKER,
        },
    },
    {
        cost = 300,
        title =
        {
            xi.title.APPRENTICE_SOMMELIER,
            xi.title.TREASURE_HOUSE_RANSACKER,
            xi.title.HEIR_OF_THE_GREAT_WATER,
            xi.title.PARAGON_OF_SAMURAI_EXCELLENCE,
            xi.title.PARAGON_OF_NINJA_EXCELLENCE,
            xi.title.GUIDER_OF_SOULS_TO_THE_SANCTUARY,
            xi.title.BEARER_OF_BONDS_BEYOND_TIME,
            xi.title.FRIEND_OF_THE_OPO_OPOS,
            xi.title.PENTACIDE_PERPETRATOR,
        },
    },
    {
        cost = 400,
        title =
        {
            xi.title.BEARER_OF_THE_WISEWOMANS_HOPE,
            xi.title.BEARER_OF_THE_EIGHT_PRAYERS,
            xi.title.LIGHTWEAVER,
            xi.title.DESTROYER_OF_ANTIQUITY,
            xi.title.SEALER_OF_THE_PORTAL_OF_THE_GODS,
            xi.title.BURIER_OF_THE_ILLUSION,
        },
    },
    {
        cost = 500,
        title =
        {
            xi.title.ARK_HUME_HUMILIATOR,
            xi.title.ARK_ELVAAN_EVISCERATOR,
            xi.title.ARK_MITHRA_MALIGNER,
            xi.title.ARK_TARUTARU_TROUNCER,
            xi.title.ARK_GALKA_GOUGER,
            xi.title.PENTARCH_PACIFIER,
            xi.title.QUIETER_OF_ANCIENT_THOUGHTS,
            xi.title.DREAM_DISTILLER,
            xi.title.BORE_REPULSOR,
            xi.title.FLEETSTALKER_FILETER,
            xi.title.SHOCKMAW_SUBJUGATOR,
            xi.title.URMAHLULLU_USURPER,
            xi.title.BLAZEWING_BERATER,
            xi.title.COVEN_COLLAPSER,
            xi.title.PAZUZU_PERPLEXER,
            xi.title.WRATHARE_WAXER,
            xi.title.AZI_DAHAKA_ANNIHILATOR,
            xi.title.NAGA_RAJA_NULLIFIER,
            xi.title.BYAKKO_TAMER,
            xi.title.GENBU_CRACKER,
            xi.title.SEIRYU_CLIPPER,
            xi.title.SUZAKU_PLUCKER,
            xi.title.KIRIN_DISMANTLER,
            xi.title.VANQUISHER_OF_APATHY,
            xi.title.VANQUISHER_OF_COWARDICE,
            xi.title.VANQUISHER_OF_ENVY,
            xi.title.VANQUISHER_OF_ARROGANCE,
            xi.title.VANQUISHER_OF_RAGE,
        },
    },
    {
        cost = 600,
        title =
        {
            xi.title.PAKECET_PACIFIER,
            xi.title.DUKE_VEPAR_VANQUISHER,
            xi.title.VIRAVA_VEGETATOR,
            xi.title.PURGER_OF_THE_WARDER,
            xi.title.QUETZALCOATL_PLUCKER,
            xi.title.MAJU_MAULER,
            xi.title.YAKSHI_YANKER,
            xi.title.NEAK_NULLIFIER,
            xi.title.TELES_TERRIFIER,
            xi.title.ZERDE_ZAPPER,
            xi.title.VINIPATA_VANQUISHER,
            xi.title.SCHAH_SCRAPER,
            xi.title.ALBUMEN_AGGRIVATOR,
            xi.title.ONYCHOPHORA_OBLITERATOR,
            xi.title.ERINYS_ENGULFER,
            xi.title.HERALD_OF_A_NEW_AGE,
            xi.title.FU_FIGHTER,
            xi.title.KYOU_KILLER,
            xi.title.KEI_COMBUSTER,
            xi.title.GIN_GAGGER,
            xi.title.KIN_KICKER,
            xi.title.OU_OBLITERATOR,
            xi.title.ZEROINE_TO_HEROINE,
            xi.title.EVERY_ILM_A_HEROINE,
            xi.title.MIREU_MINCER,
            xi.title.ETERNAL_MASTER,
        },
    },
}

entity.onTrigger = function(player, npc)
    xi.titleChanger.onTrigger(player, npc, eventId, titleInfo)
end

entity.onEventFinish = function(player, csid, option, npc)
    xi.titleChanger.onEventFinish(player, csid, option, npc, eventId, titleInfo)
end

return entity
