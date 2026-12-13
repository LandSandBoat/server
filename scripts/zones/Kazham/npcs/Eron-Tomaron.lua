-----------------------------------
-- Area: Kazham
--  NPC: Eron-Tomaron
-- Title Change NPC
-- !pos -22 -4 -24 250
-----------------------------------
---@type TNpcEntity
local entity = {}

local eventId = 10013
local titleInfo =
{
    {
        cost = 200,
        title =
        {
            xi.title.DISCERNING_INDIVIDUAL,
            xi.title.VERY_DISCERNING_INDIVIDUAL,
            xi.title.EXTREMELY_DISCERNING_INDIVIDUAL,
        },
    },
    {
        cost = 300,
        title =
        {
            xi.title.HEIR_OF_THE_GREAT_FIRE,
            xi.title.YA_DONE_GOOD,
            xi.title.GULLIBLES_TRAVELS,
            xi.title.KAZHAM_CALLER,
            xi.title.EXCOMMUNICATE_OF_KAZHAM,
            xi.title.EVEN_MORE_GULLIBLES_TRAVELS,
            xi.title.KING_OF_THE_OPO_OPOS,
        },
    },
    {
        cost = 400,
        title =
        {
            xi.title.FODDERCHIEF_FLAYER,
            xi.title.WARCHIEF_WRECKER,
            xi.title.DREAD_DRAGON_SLAYER,
            xi.title.OVERLORD_EXECUTIONER,
            xi.title.DARK_DRAGON_SLAYER,
            xi.title.ADAMANTKING_KILLER,
            xi.title.BLACK_DRAGON_SLAYER,
            xi.title.MANIFEST_MAULER,
            xi.title.BEHEMOTHS_BANE,
            xi.title.ARCHMAGE_ASSASSIN,
            xi.title.HELLSBANE,
            xi.title.GIANT_KILLER,
            xi.title.LICH_BANISHER,
            xi.title.JELLYBANE,
            xi.title.BOGEYDOWNER,
            xi.title.BEAKBENDER,
            xi.title.SKULLCRUSHER,
            xi.title.MORBOLBANE,
            xi.title.GOLIATH_KILLER,
            xi.title.MARYS_GUIDE,
        },
    },
    {
        cost = 500,
        title =
        {
            xi.title.SIMURGH_POACHER,
            xi.title.ROC_STAR,
            xi.title.SERKET_BREAKER,
            xi.title.CASSIENOVA,
            xi.title.THE_HORNSPLITTER,
            xi.title.TORTOISE_TORTURER,
            xi.title.MON_CHERRY,
            xi.title.BEHEMOTH_DETHRONER,
            xi.title.THE_VIVISECTOR,
            xi.title.DRAGON_ASHER,
            xi.title.EXPEDITIONARY_TROOPER,
            xi.title.RABBIT_TUSSLER,
            xi.title.HELMINTH_MINCER,
            xi.title.MANDRAGARDENER,
            xi.title.MOPPET_MASSACRER,
            xi.title.RIP_ROARING_LIMBRENDER,
            xi.title.SHELL_SHOCKER,
            xi.title.YAGUDO_COOPKEEPER,
            xi.title.GIGASPLOSION_EXPERT,
            xi.title.BROTHER_IN_ARMS,
            xi.title.ANTICA_HUNTER,
            xi.title.AMPHIBIAN_ADULTERATOR,
            xi.title.TONBERRY_TOPPLER,
            xi.title.BLOODLINE_CORRUPTER,
            xi.title.BLAZE_MARSHALLER,
            xi.title.SIROCCO_TAMER,
            xi.title.FULMINATION_DISRUPTOR,
            xi.title.RUBY_REPULSER,
        },
    },
    {
        cost = 600,
        title =
        {
            xi.title.ADAMANTKING_USURPER,
            xi.title.OVERLORD_OVERTHROWER,
            xi.title.DEITY_DEBUNKER,
            xi.title.FAFNIR_SLAYER,
            xi.title.ASPIDOCHELONE_SINKER,
            xi.title.NIDHOGG_SLAYER,
            xi.title.MAAT_MASHER,
            xi.title.KIRIN_CAPTIVATOR,
            xi.title.CACTROT_DESACELERADOR,
            xi.title.LIFTER_OF_SHADOWS,
            xi.title.TIAMAT_TROUNCER,
            xi.title.VRTRA_VANQUISHER,
            xi.title.WORLD_SERPENT_SLAYER,
            xi.title.XOLOTL_XTRAPOLATOR,
            xi.title.BOROKA_BELEAGUERER,
            xi.title.OURYU_OVERWHELMER,
            xi.title.VINEGAR_EVAPORATOR,
            xi.title.VIRTUOUS_SAINT,
            xi.title.BYE_BYE_TAISAI,
            xi.title.TEMENOS_LIBERATOR,
            xi.title.APOLLYON_RAVAGER,
            xi.title.WYRM_ASTONISHER,
            xi.title.NIGHTMARE_AWAKENER,
            xi.title.MIMIC_MASHER,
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
