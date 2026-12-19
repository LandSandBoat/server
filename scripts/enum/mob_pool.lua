-----------------------------------
-- Mob pools, same as the pools in mob_pools.sql
-- Usually used for some custom mobskill effects for NMs
-----------------------------------
xi = xi or {}

---@enum xi.mobPool
xi.mobPool =
{
    AGONIZER               = 63,   -- Agonizer (CoP 5-2 Spire Battle)
    ARMED_GEARS            = 243,  -- Armed Gears Restoral
    ASANBOSAM              = 256,  -- Asanbosam's Blood Drain ignores shadows
    AWZDEI_RIGHT           = 301,  -- Aw'zdei right rotation
    BUGBEAR_MATMAN         = 562,  -- Used for exdata Soul Plate Test
    CEMETERY_CHERRY        = 671,  -- Specific variant of Entangle
    CERNUNNOS              = 682,  -- Specific variant of Entangle
    CYRANUCE_M_CUTAULEON   = 884,  -- Dread Shriek bonus potency
    ENERGETIC_ERUCA        = 1215, -- Stronger Incinerate (800 cap)
    EOZDEI_RIGHT           = 1242, -- Eo'zdei right rotation
    FALLEN_VOLUNTEER       = 1292, -- Uses Foxfire as a WAR
    LEAFLESS_JIDRA         = 1346, -- Specific variant of Entangle
    FENRIR_PRIME           = 1322, -- Lunar Roar strips every buff
    GULOOL_JA_JA           = 1846, -- Gulool Ja Ja skill check
    HADAL_SATIATOR         = 1869, -- Fission (Number of Adds)
    INGESTER               = 2080, -- Fission (Number of Adds)
    INGURGITATOR           = 2081, -- Fission (Number of Adds)
    KING_VINEGARROON       = 2262, -- KV poison on Wild Rage
    LAMIA_NO13             = 2340, -- Animation subs 12 and 13 for her weapon
    MOSSHORN               = 2753, -- Sheds two chigoes per TP move
    NIDHOGG                = 2840, -- Nidhogg's stronger hurricane wing
    HPEMDE_DIVING          = 2976, -- Om'hpemde in south half of Al'Taieu: the only hpemde that dive
    OSSCHAART              = 3064, -- Osschaart's charm duration.
    PEALLAIDH              = 3109, -- Peallaidh's chigoe pets
    PEPPER                 = 3116, -- BCNM20 Charming Trio, Absorbing Kiss
    PHOEDME                = 3132, -- BCNM20 Charming Trio, Deep Kiss
    PLATOON_SCORPION       = 3157, -- KS30 Platoon Scorpion Wild Rage behavior
    PRISHE_DAWN            = 3199, -- Prishe (CoP 8-4 Dawn)
    PROCREATOR             = 3202, -- Fission (Number of Adds)
    PROGENERATOR           = 3204, -- Fission (Number of Adds)
    PROPAGATOR             = 3206, -- Fission (Number of Adds)
    QNAERN_RDM             = 3269, -- Qn'Aern RDM chainspell check
    RASKOVNIK              = 3326, -- Raskovnik Soothing Aroma
    RAZON                  = 3333, -- Self-Destruct Damage
    SHIKAREE_X             = 3598, -- Shikaree X (Head Wind/TWT/ROS)
    SHIKAREE_Y             = 3600, -- Shikaree Y (Head Wind/TWT/ROS)
    SHIKAREE_Z             = 3601, -- Shikaree Z (Head Wind/TWT/ROS)
    TINNIN                 = 3922, -- Tinnin
    QUBIA_ARENA_TRION      = 4006, -- Qu'Bia Arena Trion
    THRONE_ROOM_VOLKER     = 4249, -- Throne Room BC, Volker
    WREAKER                = 4382, -- Wreaker (CoP 1-3 Spire Battle)
    ZIZZY_ZILLAH           = 4509, -- Zizzy Zillah (Mamook NM)
    ZOREDONITE             = 4519, -- Zoredonite (Manaclipper NM) Venom Shell 30/tick poison
    QNAERN_WHM             = 4651, -- Qn'Aern WHM benediction check
    GROUNDSKEEPER_WALL     = 5128, -- Groundskeepers in wall that aggro
    AMNAF_PSYCHEFLAYER     = 5310, -- Reset enmity on sleepga
    SELHTEUS_DAWN          = 5417, -- Selhteus (CoP 8-4 Dawn)
    FAHRAFAHR_THE_BLOODIED = 6750, -- Reset Enmity on Drop Hammer
    EOZDEI_LEFT            = 7095, -- Eo'zdei left rotation
    AWZDEI_LEFT            = 7096, -- Aw'zdei left rotation
    AWZDEI_FAST_R          = 7097, -- Aw'zdei fast right rotation
    AWZDEI_FAST_L          = 7098, -- Aw'zdei fast left rotation
}
