-----------------------------------
---- ZNM Data Tables
---- Sanraku Trophies, Pop Items, Seals, etc.
-----------------------------------

xi = xi or {}
xi.znm = xi.znm or {}

-----------------------------------
--- General Helper Variables
-----------------------------------

-- Soultrapper Variables
xi.znm.SOULTRAPPER_SUCCESS     = 95   -- Success rate (%) when facing the target, falls to 0 at 90 degrees
xi.znm.SOULTRAPPER_NEAR_RANGE  = 2.5  -- Yalms past the target's hitbox before the success rate drops
xi.znm.SOULTRAPPER_FAR_RATE    = 0.64 -- Share of the success rate left past that range
xi.znm.SOULPLATE_FAUNA         = 0    -- Sanraku recommended fauna bonus. TODO: Capture needed
xi.znm.SOULPLATE_TRADE_LIMIT   = 10   -- The number of soul plates players can trade per day
xi.znm.SOULPLATE_BASE_QUALITY  = 43   -- Plate quality before any adjustment
xi.znm.SOULPLATE_IDLE_DIVISOR  = 3    -- Target is not fighting the player or their alliance
xi.znm.SOULPLATE_HP_BONUS      = 0.5  -- Share gained as the target goes from full to no HP
xi.znm.SOULPLATE_HEADING_LOSS  = 0.3  -- Share lost when the target faces directly away
xi.znm.SOULPLATE_AIM_LOSS      = 0.14 -- Share lost when the player faces 90 degrees away
xi.znm.SOULPLATE_DISTANCE_LOSS = 0.02 -- Share lost per yalm
xi.znm.SOULPLATE_MAX_QUALITY   = 63   -- Largest quality a plate can store

-- What a family's plates are worth, families not listed have no retail quote and pay as 1
xi.znm.SOULPLATE_FAMILY_FACTOR =
{
    [xi.mobFamily.ACROLITH]          = 2.5,
    [xi.mobFamily.ADAMANTOISE]       = 4.5,
    [xi.mobFamily.AERN]              = 2.0,
    [xi.mobFamily.AHRIMAN]           = 2.0,
    [xi.mobFamily.AMOEBAN]           = 1.5,
    [xi.mobFamily.AMPHIPTERE]        = 4.0,
    [xi.mobFamily.ANTICA]            = 2.0,
    [xi.mobFamily.ANTLION]           = 1.5,
    [xi.mobFamily.APKALLU]           = 1.0,
    [xi.mobFamily.AUTOMATON]         = 1.0,
    [xi.mobFamily.BAT]               = 1.0,
    [xi.mobFamily.BEE]               = 1.0,
    [xi.mobFamily.BEETLE]            = 1.5,
    [xi.mobFamily.BIRD]              = 1.5,
    [xi.mobFamily.BOMB]              = 1.5,
    [xi.mobFamily.BUFFALO]           = 2.0,
    [xi.mobFamily.BUGARD]            = 2.0,
    [xi.mobFamily.BUGBEAR]           = 2.0,
    [xi.mobFamily.CACTAUR]           = 2.5,
    [xi.mobFamily.CARDIAN]           = 1.5,
    [xi.mobFamily.CERBERUS]          = 5.0,
    [xi.mobFamily.CHIGOE]            = 1.0,
    [xi.mobFamily.CLIONIDAE]         = 1.5,
    [xi.mobFamily.CLUSTER]           = 1.5,
    [xi.mobFamily.COCKATRICE]        = 2.0,
    [xi.mobFamily.COEURL]            = 2.0,
    [xi.mobFamily.COLIBRI]           = 1.5,
    [xi.mobFamily.CORPSELIGHT]       = 2.5,
    [xi.mobFamily.CORSE]             = 2.5,
    [xi.mobFamily.CRAB]              = 1.0,
    [xi.mobFamily.CRAVER]            = 2.0,
    [xi.mobFamily.CRAWLER]           = 1.5,
    [xi.mobFamily.DEMON]             = 2.0,
    [xi.mobFamily.DHALMEL]           = 2.0,
    [xi.mobFamily.DIREMITE]          = 1.5,
    [xi.mobFamily.DOLL]              = 2.0,
    [xi.mobFamily.DOOMED]            = 1.5,
    [xi.mobFamily.DRAGON]            = 2.5,
    [xi.mobFamily.EFT]               = 1.5,
    [xi.mobFamily.ELEMENTAL]         = 1.5,
    [xi.mobFamily.EUVHI]             = 2.0,
    [xi.mobFamily.EVIL_WEAPON]       = 2.0,
    [xi.mobFamily.FLAN]              = 2.0,
    [xi.mobFamily.FLOCK_BAT]         = 1.0,
    [xi.mobFamily.FLY]               = 1.5,
    [xi.mobFamily.FLYTRAP]           = 1.0,
    [xi.mobFamily.FOMOR]             = 2.0,
    [xi.mobFamily.FROG]              = 2.0,
    [xi.mobFamily.FUNGUAR]           = 1.5,
    [xi.mobFamily.GARGOUILLE]        = 2.0,
    [xi.mobFamily.GEAR]              = 2.0,
    [xi.mobFamily.GHOST]             = 2.0,
    [xi.mobFamily.GHRAH]             = 2.0,
    [xi.mobFamily.GIGAS]             = 2.0,
    [xi.mobFamily.GNAT]              = 2.0,
    [xi.mobFamily.GNOLE]             = 2.0,
    [xi.mobFamily.GOBLIN]            = 1.5,
    [xi.mobFamily.GOLEM]             = 2.5,
    [xi.mobFamily.GOOBBUE]           = 2.0,
    [xi.mobFamily.GORGER]            = 2.5,
    [xi.mobFamily.GREATER_BIRD]      = 2.0,
    [xi.mobFamily.HECTEYES]          = 1.5,
    [xi.mobFamily.HIPPOGRYPH]        = 2.5,
    [xi.mobFamily.HOUND]             = 1.5,
    [xi.mobFamily.HPEMDE]            = 2.0,
    [xi.mobFamily.IMP]               = 1.5,
    [xi.mobFamily.LADYBUG]           = 1.5,
    [xi.mobFamily.LAMIAE]            = 2.0,
    [xi.mobFamily.LEECH]             = 1.0,
    [xi.mobFamily.LIMULE]            = 1.5,
    [xi.mobFamily.LIZARD]            = 1.5,
    [xi.mobFamily.MAGIC_POT]         = 2.0,
    [xi.mobFamily.MAMOOL_JA]         = 2.0,
    [xi.mobFamily.MANDRAGORA]        = 1.0,
    [xi.mobFamily.MANTICORE]         = 2.5,
    [xi.mobFamily.MARID]             = 2.5,
    [xi.mobFamily.MORBOL]            = 2.0,
    [xi.mobFamily.MUREX]             = 1.5,
    [xi.mobFamily.OPO_OPO]           = 2.0,
    [xi.mobFamily.ORC]               = 2.0,
    [xi.mobFamily.ORCISH_WARMACHINE] = 2.5,
    [xi.mobFamily.OROBON]            = 2.5,
    [xi.mobFamily.PEISTE]            = 2.0,
    [xi.mobFamily.PHUABO]            = 2.0,
    [xi.mobFamily.PIXIE]             = 1.5,
    [xi.mobFamily.POROGGO]           = 2.0,
    [xi.mobFamily.PUGIL]             = 1.0,
    [xi.mobFamily.PUK]               = 2.0,
    [xi.mobFamily.QIQIRN]            = 1.5,
    [xi.mobFamily.QUADAV]            = 2.0,
    [xi.mobFamily.QUTRUB]            = 2.0,
    [xi.mobFamily.RABBIT]            = 1.0,
    [xi.mobFamily.RAFFLESIA]         = 2.0,
    [xi.mobFamily.RAM]               = 2.5,
    [xi.mobFamily.RAPTOR]            = 1.5,
    [xi.mobFamily.RECEPTACLE]        = 2.0,
    [xi.mobFamily.RUSZOR]            = 2.0,
    [xi.mobFamily.SAHAGIN]           = 2.0,
    [xi.mobFamily.SANDWORM]          = 5.0,
    [xi.mobFamily.SAPLING]           = 1.0,
    [xi.mobFamily.SCORPION]          = 2.0,
    [xi.mobFamily.SEA_MONK]          = 1.5,
    [xi.mobFamily.SEETHER]           = 2.0,
    [xi.mobFamily.SHADOW]            = 2.0,
    [xi.mobFamily.SHEEP]             = 1.5,
    [xi.mobFamily.SKELETON]          = 1.5,
    [xi.mobFamily.SLIME]             = 1.5,
    [xi.mobFamily.SLUG]              = 2.0,
    [xi.mobFamily.SOULFLAYER]        = 2.5,
    [xi.mobFamily.SPHEROID]          = 1.0,
    [xi.mobFamily.SPIDER]            = 1.5,
    [xi.mobFamily.TAURUS]            = 2.5,
    [xi.mobFamily.THINKER]           = 2.0,
    [xi.mobFamily.TIGER]             = 2.0,
    [xi.mobFamily.TONBERRY]          = 2.0,
    [xi.mobFamily.TREANT]            = 2.0,
    [xi.mobFamily.TROLL]             = 2.0,
    [xi.mobFamily.URAGNITE]          = 2.0,
    [xi.mobFamily.VAMPYR]            = 3.0,
    [xi.mobFamily.WAMOURA]           = 2.5,
    [xi.mobFamily.WAMOURACAMPA]      = 1.5,
    [xi.mobFamily.WANDERER]          = 2.0,
    [xi.mobFamily.WEEPER]            = 2.0,
    [xi.mobFamily.WIVRE]             = 2.5,
    [xi.mobFamily.WORM]              = 1.0,
    [xi.mobFamily.WYNAV]             = 1.0,
    [xi.mobFamily.WYRM]              = 5.0,
    [xi.mobFamily.WYVERN]            = 2.5,
    [xi.mobFamily.WYVERN_PET]        = 1.0,
    [xi.mobFamily.XZOMIT]            = 2.0,
    [xi.mobFamily.YAGUDO]            = 2.0,
    [xi.mobFamily.YOVRA]             = 2.0,
    [xi.mobFamily.ZDEI]              = 2.0,
}

-----------------------------------
---- ZNM Pop-Item Prices
-----------------------------------
-- Set to true if you want ZNM pop item prices to stay fixed
xi.znm.ZNM_STATIC_POP_PRICES = false

xi.znm.ZNM_POP_COSTS =
{
    [1] = { minPrice = 1000, maxPrice = 2500, addedPrice = 100, decayPrice = 100 },
    [2] = { minPrice = 2000, maxPrice = 5000, addedPrice = 200, decayPrice = 200 },
    [3] = { minPrice = 3000, maxPrice = 7500, addedPrice = 300, decayPrice = 300 },
    [4] = { minPrice = 4000, maxPrice = 9000, addedPrice = 400, decayPrice = 400 },
    [5] = { minPrice = 5000, maxPrice = 12000, addedPrice = 500, decayPrice = 500 },
}

-----------------------------------
--- Sanraku's "Subjects of Interest" and "Recommended Fauna"
--- Their order matches Ryo's csid (913) 'eventUpdate' value
--- 62 "Subjects of Interest", 54 "Recommended Fauna"
-----------------------------------
xi.znm.SANRAKUS_INTEREST =
{ -- Rows with a species only match that species, the rest of its family counts as the ecosystem
    [0]  = { ecosystem = xi.ecosystem.AQUAN,     family = xi.mobFamily.CRAB                                                    },
    [1]  = { ecosystem = xi.ecosystem.AQUAN,     family = xi.mobFamily.PUGIL                                                   },
    [2]  = { ecosystem = xi.ecosystem.AQUAN,     family = xi.mobFamily.SEA_MONK                                                },
    [3]  = { ecosystem = xi.ecosystem.AQUAN,     family = xi.mobFamily.OROBON                                                  },
    [4]  = { ecosystem = xi.ecosystem.AMORPH,    family = xi.mobFamily.WORM                                                    },
    [5]  = { ecosystem = xi.ecosystem.AMORPH,    family = xi.mobFamily.LEECH                                                   },
    [6]  = { ecosystem = xi.ecosystem.AMORPH,    family = xi.mobFamily.SLIME                                                   },
    [7]  = { ecosystem = xi.ecosystem.AMORPH,    family = xi.mobFamily.FLAN                                                    },
    [8]  = { ecosystem = xi.ecosystem.ARCANA,    family = xi.mobFamily.BOMB                                                    },
    [9]  = { ecosystem = xi.ecosystem.ARCANA,    family = xi.mobFamily.CLUSTER                                                 },
    [10] = { ecosystem = xi.ecosystem.UNDEAD,    family = xi.mobFamily.GHOST                                                   },
    [11] = { ecosystem = xi.ecosystem.UNDEAD,    family = xi.mobFamily.SKELETON                                                },
    [12] = { ecosystem = xi.ecosystem.UNDEAD,    family = xi.mobFamily.DOOMED                                                  },
    [13] = { ecosystem = xi.ecosystem.VERMIN,    family = xi.mobFamily.CHIGOE                                                  },
    [14] = { ecosystem = xi.ecosystem.VERMIN,    family = xi.mobFamily.SPIDER                                                  },
    [15] = { ecosystem = xi.ecosystem.VERMIN,    family = xi.mobFamily.BEE                                                     },
    [16] = { ecosystem = xi.ecosystem.VERMIN,    family = xi.mobFamily.CRAWLER                                                 },
    [17] = { ecosystem = xi.ecosystem.VERMIN,    family = xi.mobFamily.WAMOURACAMPA                                            },
    [18] = { ecosystem = xi.ecosystem.VERMIN,    family = xi.mobFamily.FLY                                                     },
    [19] = { ecosystem = xi.ecosystem.VERMIN,    family = xi.mobFamily.DIREMITE                                                },
    [20] = { ecosystem = xi.ecosystem.VERMIN,    family = xi.mobFamily.SCORPION                                                },
    [21] = { ecosystem = xi.ecosystem.VERMIN,    family = xi.mobFamily.WAMOURA                                                 },
    [22] = { ecosystem = xi.ecosystem.DEMON,     family = xi.mobFamily.IMP                                                     },
    [23] = { ecosystem = xi.ecosystem.DRAGON,    family = xi.mobFamily.PUK                                                     },
    [24] = { ecosystem = xi.ecosystem.DRAGON,    family = xi.mobFamily.WYVERN                                                  },
    [25] = { ecosystem = xi.ecosystem.DRAGON,    family = xi.mobFamily.DRAGON                                                  },
    [26] = { ecosystem = xi.ecosystem.BIRD,      family = xi.mobFamily.BAT                                                     },
    [27] = { ecosystem = xi.ecosystem.BIRD,      family = xi.mobFamily.FLOCK_BAT                                               },
    [28] = { ecosystem = xi.ecosystem.BIRD,      family = xi.mobFamily.COLIBRI                                                 },
    [29] = { ecosystem = xi.ecosystem.BIRD,      family = xi.mobFamily.BIRD                                                    },
    [30] = { ecosystem = xi.ecosystem.BIRD,      family = xi.mobFamily.APKALLU                                                 },
    [31] = { ecosystem = xi.ecosystem.BIRD,      family = xi.mobFamily.COCKATRICE                                              },
    [32] = { ecosystem = xi.ecosystem.BEAST,     family = xi.mobFamily.SHEEP                                                   },
    [33] = { ecosystem = xi.ecosystem.BEAST,     family = xi.mobFamily.TIGER                                                   },
    [34] = { ecosystem = xi.ecosystem.BEAST,     family = xi.mobFamily.MARID                                                   },
    [35] = { ecosystem = xi.ecosystem.BEAST,     family = xi.mobFamily.RAM                                                     },
    [36] = { ecosystem = xi.ecosystem.PLANTOID,  family = xi.mobFamily.SAPLING                                                 },
    [37] = { ecosystem = xi.ecosystem.PLANTOID,  family = xi.mobFamily.FLYTRAP                                                 },
    [38] = { ecosystem = xi.ecosystem.PLANTOID,  family = xi.mobFamily.FUNGUAR                                                 },
    [39] = { ecosystem = xi.ecosystem.PLANTOID,  family = xi.mobFamily.TREANT                                                  },
    [40] = { ecosystem = xi.ecosystem.PLANTOID,  family = xi.mobFamily.MORBOL                                                  },
    [41] = { ecosystem = xi.ecosystem.LIZARD,    family = xi.mobFamily.LIZARD                                                  },
    [42] = { ecosystem = xi.ecosystem.LIZARD,    family = xi.mobFamily.RAPTOR                                                  },
    [43] = { ecosystem = xi.ecosystem.LIZARD,    family = xi.mobFamily.BUGARD                                                  },
    [44] = { ecosystem = xi.ecosystem.LIZARD,    family = xi.mobFamily.WIVRE                                                   },
    [45] = { ecosystem = xi.ecosystem.ELEMENTAL, family = xi.mobFamily.ELEMENTAL,    species = xi.mobSpecies.FIRE_ELEMENTAL    },
    [46] = { ecosystem = xi.ecosystem.ELEMENTAL, family = xi.mobFamily.ELEMENTAL,    species = xi.mobSpecies.ICE_ELEMENTAL     },
    [47] = { ecosystem = xi.ecosystem.ELEMENTAL, family = xi.mobFamily.ELEMENTAL,    species = xi.mobSpecies.AIR_ELEMENTAL     },
    [48] = { ecosystem = xi.ecosystem.ELEMENTAL, family = xi.mobFamily.ELEMENTAL,    species = xi.mobSpecies.EARTH_ELEMENTAL   },
    [49] = { ecosystem = xi.ecosystem.ELEMENTAL, family = xi.mobFamily.ELEMENTAL,    species = xi.mobSpecies.THUNDER_ELEMENTAL },
    [50] = { ecosystem = xi.ecosystem.ELEMENTAL, family = xi.mobFamily.ELEMENTAL,    species = xi.mobSpecies.WATER_ELEMENTAL   },
    [51] = { ecosystem = xi.ecosystem.ELEMENTAL, family = xi.mobFamily.ELEMENTAL,    species = xi.mobSpecies.DARK_ELEMENTAL    },
    [52] = { ecosystem = xi.ecosystem.BEASTMEN,  family = xi.mobFamily.GOBLIN,       species = xi.mobSpecies.MOBLIN            },
    [53] = { ecosystem = xi.ecosystem.BEASTMEN,  family = xi.mobFamily.POROGGO                                                 },
    [54] = { ecosystem = xi.ecosystem.BEASTMEN,  family = xi.mobFamily.SAHAGIN                                                 },
    [55] = { ecosystem = xi.ecosystem.BEASTMEN,  family = xi.mobFamily.MAMOOL_JA                                               },
    [56] = { ecosystem = xi.ecosystem.BEASTMEN,  family = xi.mobFamily.LAMIAE,       species = xi.mobSpecies.LAMIAE            },
    [57] = { ecosystem = xi.ecosystem.BEASTMEN,  family = xi.mobFamily.LAMIAE,       species = xi.mobSpecies.MERROW            },
    [58] = { ecosystem = xi.ecosystem.BEASTMEN,  family = xi.mobFamily.QIQIRN                                                  },
    [59] = { ecosystem = xi.ecosystem.BEASTMEN,  family = xi.mobFamily.TROLL                                                   },
    [60] = { ecosystem = xi.ecosystem.UNDEAD,    family = xi.mobFamily.QUTRUB                                                  },
    [61] = { ecosystem = xi.ecosystem.DEMON,     family = xi.mobFamily.SOULFLAYER                                              },
}

xi.znm.SANRAKUS_FAUNA =
{ -- Recommended Fauna refer to a specific enemy, identified by zone and type
    [1]  = { zone = xi.zone.MOUNT_ZHAYOLM, name = 'Cerberus' },                       -- Mount Zhayolm
    [2]  = { zone = xi.zone.WAJAOM_WOODLANDS, name = 'Hydra' },                       -- Wajaom Woodlands
    [3]  = { zone = xi.zone.ILRUSI_ATOLL, name = 'Cursed_Chest' },                    -- Golden Salvage (Assault)
    [4]  = { zone = xi.zone.ILRUSI_ATOLL, name = 'Imp' },                             -- Demolition Duty (Assault)
    [5]  = { zone = xi.zone.ILRUSI_ATOLL, name = 'Orobon' },                          -- Desperately Seeking Cephalopods (Assault)
    [6]  = { zone = xi.zone.ILRUSI_ATOLL, name = 'Khimaira_14X' },                    -- Bellerophon's Bliss (Assault)
    [7]  = { zone = xi.zone.ILRUSI_ATOLL, name = 'Martial_Maestro_Megomak' },         -- Bellerophon's Bliss (Assault)
    [8]  = { zone = xi.zone.PERIQIA, name = 'Arrapago_Crab' },                        -- Seagull Grounded (Assault)
    [9]  = { zone = xi.zone.PERIQIA, name = 'Batteilant_Bhoot' },                     -- Requiem (Assault)
    [10] = { zone = xi.zone.PERIQIA, name = 'Black_Baron' },                          -- Shooting Down the Baron (Assault)
    [11] = { zone = xi.zone.PERIQIA, name = 'Qiqirn_Miner' },                         -- Defuse the Threat (Assault)
    [12] = { zone = xi.zone.PERIQIA, name = 'King_Goldemar' },                        -- The Price is Right (Assault)
    [13] = { zone = xi.zone.LEBROS_CAVERN, name = 'Dahak' },                          -- Evade and Escape (Assault)
    [14] = { zone = xi.zone.LEBROS_CAVERN, name = 'Ranch_Wamoura' },                  -- Wamoura Farm Raid (Assault)
    [15] = { zone = xi.zone.LEBROS_CAVERN, name = 'Black_Shuck' },                    -- Better Than One (Assault)
    [16] = { zone = xi.zone.LEBROS_CAVERN, name = 'Nocuous_Inferno' },                -- Better Than One (Assault)
    [17] = { zone = xi.zone.MAMOOL_JA_TRAINING_GROUNDS, name = 'Festive_Firedrake' }, -- Blitzkrieg (Assault)
    [18] = { zone = xi.zone.MAMOOL_JA_TRAINING_GROUNDS, name = 'Molted_Ziz' },        -- Blitzkrieg (Assault)
    [19] = { zone = xi.zone.MAMOOL_JA_TRAINING_GROUNDS, name = 'Marid' },             -- Marids in the Mist (Assault)
    [20] = { zone = xi.zone.MAMOOL_JA_TRAINING_GROUNDS, name = 'Poroggo' },           -- Azure Ailments (Assault)
    [21] = { zone = xi.zone.MAMOOL_JA_TRAINING_GROUNDS, name = 'Qiqirn_Huckster' },   -- Azure Ailments (Assault)
    [22] = { zone = xi.zone.MAMOOL_JA_TRAINING_GROUNDS, name = 'Leech' },             -- Azure Ailments (Assault)
    [23] = { zone = xi.zone.MAMOOL_JA_TRAINING_GROUNDS, name = 'Orochi' },            -- The Susanoo Shuffle (Assault)
    [24] = { zone = xi.zone.LEUJAOAM_SANCTUM, name = 'Coney' },                       -- Shanarha Grass Conservation (Assault)
    [25] = { zone = xi.zone.LEUJAOAM_SANCTUM, name = 'Imp' },                         -- Supplies Recovery (Assault)
    [26] = { zone = xi.zone.LEUJAOAM_SANCTUM, name = 'Count_Dracula' },               -- Bloody Rondo (Assault)
    [27] = { zone = xi.zone.THE_ASHU_TALIF, name = 'Bubbly' },                        -- Targeting the Captain (Assault)
    [28] = { zone = xi.zone.TALACCA_COVE, name = 'Imp_Bandsman' },                    -- Call to Arms (ISNM)
    [29] = { zone = xi.zone.TALACCA_COVE, name = 'Angler_Orobon' },                   -- Compliments to the Chef (ISNM)
    [30] = { zone = xi.zone.NAVUKGO_EXECUTION_CHAMBER, name = 'Watch_Wamoura' },      -- Tough Nut to Crack (ISNM)
    [31] = { zone = xi.zone.NAVUKGO_EXECUTION_CHAMBER, name = 'Two-Faced_Flan' },     -- Happy Caster (ISNM)
    [32] = { zone = xi.zone.JADE_SEPULCHER, name = 'Mocking_Colibri' },               -- Making a Mockery (ISNM)
    [33] = { zone = xi.zone.JADE_SEPULCHER, name = 'Phantom_Puk' },                   -- Shadows of the Mind (ISNM)
    [34] = { zone = xi.zone.NYZUL_ISLE, name = 'Adamantoise' },                       -- (Floors 20, 40)
    [35] = { zone = xi.zone.NYZUL_ISLE, name = 'Behemoth' },                          -- (Floors 20, 40)
    [36] = { zone = xi.zone.NYZUL_ISLE, name = 'Fafnir' },                            -- (Floors 20, 40)
    [37] = { zone = xi.zone.NYZUL_ISLE, name = 'Khimaira' },                          -- (Floors 60, 80, 100)
    [38] = { zone = xi.zone.NYZUL_ISLE, name = 'Cerberus' },                          -- (Floors 60, 80, 100)
    [39] = { zone = xi.zone.NYZUL_ISLE, name = 'Hydra' },                             -- (Floors 60, 80, 100)
    [40] = { zone = xi.zone.ZHAYOLM_REMNANTS, name = 'Battleclad_Chariot' },          -- Zhayolm Remnants (Salvage)
    [41] = { zone = xi.zone.ZHAYOLM_REMNANTS, name = 'Jakko' },                       -- (Salvage)
    [42] = { zone = xi.zone.ARRAPAGO_REMNANTS, name = 'Armored_Chariot' },            -- (Salvage)
    [43] = { zone = xi.zone.ARRAPAGO_REMNANTS, name = 'Princess_Pudding' },           -- (Salvage)
    [44] = { zone = xi.zone.BHAFLAU_REMNANTS, name = 'Long-Bowed_Chariot' },          -- (Salvage)
    [45] = { zone = xi.zone.BHAFLAU_REMNANTS, name = 'Demented_Jalaawa' },            -- (Salvage)
    [46] = { zone = xi.zone.SILVER_SEA_REMNANTS, name = 'Long-Armed_Chariot' },       -- (Salvage)
    [47] = { zone = xi.zone.SILVER_SEA_REMNANTS, name = 'Don_Poroggo' },              -- (Salvage)
    [48] =
    {
        zone = xi.zone.HAZHALM_TESTING_GROUNDS, -- First Wing Bosses (Einherjar - one spawns at random)
        name = { 'Hakenmann', 'Hildesvini', 'Himinrjot', 'Hraesvelg', 'Morbol_Emperor', 'Nihhus' },
    },
    [49] =
    {
        zone = xi.zone.HAZHALM_TESTING_GROUNDS, -- Second Wing Bosses (Einherjar - one spawns at random)
        name = { 'Andhrimnir', 'Ariri_Samariri', 'Balrahn', 'Hrungnir', 'Mokkuralfi', 'Tanngrisnir' },
    },
    [50] =
    {
        zone = xi.zone.HAZHALM_TESTING_GROUNDS, -- Third Wing Bosses (Einherjar - one spawns at random)
        name = { 'Dendainsonne', 'Freke', 'Gorgimera', 'Motsognir', 'Stoorworm', 'Vampyr_Jarl' },
    },
    [51] = { zone = xi.zone.HAZHALM_TESTING_GROUNDS, 'Odin' },           -- Odin's Chamber (Einherjar)
    [52] = { zone = xi.zone.AL_ZAHBI, name = 'Gulool_Ja_Ja' },           -- Al Zhabi (Besieged)
    [53] = { zone = xi.zone.AL_ZAHBI, name = 'Gurfurlur_the_Menacing' }, -- Al Zhabi (Besieged)
    [54] = { zone = xi.zone.AL_ZAHBI, name = 'Medusa' },
}

-----------------------------------
---- Sanraku's Trophy Trades and Pop Items
-----------------------------------
xi.znm.TROPHIES =
{ -- [mob_trophy] = seal_rewarded
    [xi.item.VULPANGUES_WING]             = xi.keyItem.MAROON_SEAL,
    [xi.item.CHAMROSHS_BEAK]              = xi.keyItem.MAROON_SEAL,
    [xi.item.GIGIROONS_CAPE]              = xi.keyItem.MAROON_SEAL,
    [xi.item.BRASS_BORERS_COCOON]         = xi.keyItem.CERISE_SEAL,
    [xi.item.GLOBULE_OF_CLARET]           = xi.keyItem.CERISE_SEAL,
    [xi.item.OBS_ARM]                     = xi.keyItem.CERISE_SEAL,
    [xi.item.VELIONISS_BONE]              = xi.keyItem.PINE_GREEN_SEAL,
    [xi.item.LIL_APKALLUS_EGG]            = xi.keyItem.PINE_GREEN_SEAL,
    [xi.item.CHIGRE]                      = xi.keyItem.PINE_GREEN_SEAL,
    [xi.item.IRIZ_IMAS_HIDE]              = xi.keyItem.APPLE_GREEN_SEAL,
    [xi.item.AMOOSHAHS_TENDRIL]           = xi.keyItem.APPLE_GREEN_SEAL,
    [xi.item.IRIRI_SAMARIRIS_HAT]         = xi.keyItem.APPLE_GREEN_SEAL,
    [xi.item.ANANTABOGAS_HEART]           = xi.keyItem.SALMON_COLORED_SEAL,
    [xi.item.PILE_OF_REACTONS_ASHES]      = xi.keyItem.SALMON_COLORED_SEAL,
    [xi.item.BLOB_OF_DEXTROSES_BLUBBER]   = xi.keyItem.SALMON_COLORED_SEAL,
    [xi.item.ZAREEKHLS_NECKPIECE]         = xi.keyItem.AMBER_COLORED_SEAL,
    [xi.item.VERDELETS_WING]              = xi.keyItem.AMBER_COLORED_SEAL,
    [xi.item.WULGARUS_HEAD]               = xi.keyItem.AMBER_COLORED_SEAL,
    [xi.item.ARMED_GEARS_FRAGMENT]        = xi.keyItem.CHARCOAL_GREY_SEAL,
    [xi.item.GOTOH_ZHAS_NECKLACE]         = xi.keyItem.DEEP_PURPLE_SEAL,
    [xi.item.DEAS_HORN]                   = xi.keyItem.CHESTNUT_COLORED_SEAL,
    [xi.item.NOSFERATUS_CLAW]             = xi.keyItem.PURPLISH_GREY_SEAL,
    [xi.item.BHURBORLORS_VAMBRACE]        = xi.keyItem.GOLD_COLORED_SEAL,
    [xi.item.ACHAMOTHS_ANTENNA]           = xi.keyItem.COPPER_COLORED_SEAL,
    [xi.item.MAHJLAEFS_STAFF]             = xi.keyItem.FALLOW_COLORED_SEAL,
    [xi.item.EXPERIMENTAL_LAMIAS_ARMBAND] = xi.keyItem.TAUPE_COLORED_SEAL,
    [xi.item.NUHNS_ESCA]                  = xi.keyItem.SIENNA_COLORED_SEAL,
    [xi.item.TINNINS_FANG]                = xi.keyItem.LILAC_COLORED_SEAL,
    [xi.item.SARAMEYAS_HIDE]              = xi.keyItem.BRIGHT_BLUE_SEAL,
    [xi.item.TYGERS_TAIL]                 = xi.keyItem.LAVENDER_COLORED_SEAL,
}

xi.znm.POP_ITEMS =
{
    -- Ordered to match the csid options
    -- { mob, popitemID, ZNMtier (for pop price updating), seals_to_remove}
    { mob = 'Vulpangue',               item = xi.item.HELLCAGE_BUTTERFLY,            tier = 1, seal = 0 },
    { mob = 'Chamrosh',                item = xi.item.JUG_OF_FLORAL_NECTAR,          tier = 1, seal = 0 },
    { mob = 'Cheese Hoarder Gigiroon', item = xi.item.WEDGE_OF_RODENT_CHEESE,        tier = 1, seal = 0 },
    { mob = 'Iriz Ima',                item = xi.item.BUNCH_OF_SENORITA_PAMAMAS,     tier = 2, seal = xi.keyItem.MAROON_SEAL },
    { mob = 'Lividroot Amooshah',      item = xi.item.JAR_OF_OILY_BLOOD,             tier = 2, seal = xi.keyItem.MAROON_SEAL },
    { mob = 'Iriri Samariri',          item = xi.item.STRAND_OF_SAMARIRI_CORPSEHAIR, tier = 2, seal = xi.keyItem.MAROON_SEAL },
    { mob = 'Armed Gear',              item = xi.item.BAR_OF_FERRITE,                tier = 3, seal = xi.keyItem.APPLE_GREEN_SEAL },
    { mob = 'Gotoh Zha the Redolent',  item = xi.item.BAGGED_SHEEP_BOTFLY,           tier = 3, seal = xi.keyItem.APPLE_GREEN_SEAL },
    { mob = 'Dea',                     item = xi.item.OLZHIRYAN_CACTUS_PADDLE,       tier = 3, seal = xi.keyItem.APPLE_GREEN_SEAL },
    {
        mob = 'Tinnin',
        item = xi.item.JUG_OF_MONKEY_WINE,
        tier = 4,
        seal =
        {
            xi.keyItem.CHARCOAL_GREY_SEAL,
            xi.keyItem.DEEP_PURPLE_SEAL,
            xi.keyItem.CHESTNUT_COLORED_SEAL,
        },
    },
    { mob = 'Brass Borer',           item = xi.item.CLUMP_OF_SHADELEAVES,      tier = 1, seal = 0 },
    { mob = 'Claret',                item = xi.item.BEAKER_OF_PECTIN,          tier = 1, seal = 0 },
    { mob = 'Ob',                    item = xi.item.FLASK_OF_COG_LUBRICANT,    tier = 1, seal = 0 },
    { mob = 'Anantaboga',            item = xi.item.SLAB_OF_RAW_BUFFALO,       tier = 2, seal = xi.keyItem.CERISE_SEAL },
    { mob = 'Reacton',               item = xi.item.LUMP_OF_BONE_CHARCOAL,     tier = 2, seal = xi.keyItem.CERISE_SEAL },
    { mob = 'Dextrose',              item = xi.item.PINCH_OF_GRANULATED_SUGAR, tier = 2, seal = xi.keyItem.CERISE_SEAL },
    { mob = 'Nosferatu',             item = xi.item.VIAL_OF_PURE_BLOOD,        tier = 3, seal = xi.keyItem.SALMON_COLORED_SEAL },
    { mob = 'Khromasoul Bhurborlor', item = xi.item.VINEGAR_PIE,               tier = 3, seal = xi.keyItem.SALMON_COLORED_SEAL },
    { mob = 'Achamoth',              item = xi.item.JAR_OF_ROCK_JUICE,         tier = 3, seal = xi.keyItem.SALMON_COLORED_SEAL },
    {
        mob = 'Sarameya',
        item = xi.item.CHUNK_OF_BUFFALO_CORPSE,
        tier = 4,
        seal =
        {
            xi.keyItem.COPPER_COLORED_SEAL,
            xi.keyItem.GOLD_COLORED_SEAL,
            xi.keyItem.PURPLISH_GREY_SEAL,
        },
    },
    { mob = 'Velionis',              item = xi.item.GOLDEN_TEETH,            tier = 1, seal = 0 },
    { mob = 'Lil\' Apkallu',         item = xi.item.GREENLING,               tier = 1, seal = 0 },
    { mob = 'Chigre',                item = xi.item.BOTTLE_OF_SPOILT_BLOOD,  tier = 1, seal = 0 },
    { mob = 'Wulgaru',               item = xi.item.OPALUS_GEM,              tier = 2, seal = xi.keyItem.PINE_GREEN_SEAL },
    { mob = 'Zareehkl the Jubilant', item = xi.item.MERROW_NO_11_MOLTING,    tier = 2, seal = xi.keyItem.PINE_GREEN_SEAL },
    { mob = 'Verdelet',              item = xi.item.MINT_DROP,               tier = 2, seal = xi.keyItem.PINE_GREEN_SEAL },
    { mob = 'Mahjlaef the Paintorn', item = xi.item.BOUND_EXORCISM_TREATISE, tier = 3, seal = xi.keyItem.AMBER_COLORED_SEAL },
    { mob = 'Experimental Lamia',    item = xi.item.CLUMP_OF_MYRRH,          tier = 3, seal = xi.keyItem.AMBER_COLORED_SEAL },
    { mob = 'Nuhn',                  item = xi.item.WHOLE_ROSE_SCAMPI,       tier = 3, seal = xi.keyItem.AMBER_COLORED_SEAL },
    {
        mob = 'Tyger',
        item = xi.item.CHUNK_OF_SINGED_BUFFALO,
        tier = 4,
        seal =
        {
            xi.keyItem.TAUPE_COLORED_SEAL,
            xi.keyItem.FALLOW_COLORED_SEAL,
            xi.keyItem.SIENNA_COLORED_SEAL,
        },
    },
    {
        mob = 'Pandemonium Warden',
        item = xi.item.PANDEMONIUM_KEY,
        tier = 5,
        seal =
        {
            xi.keyItem.LILAC_COLORED_SEAL,
            xi.keyItem.LAVENDER_COLORED_SEAL,
            xi.keyItem.BRIGHT_BLUE_SEAL,
        },
    },
}

-----------------------------------
---- Sanraku's ZNM Menu Options
---- ZNM bitmask order is the same as pop_items' order
-----------------------------------
-- Default: Tier 1 ZNMs + 'Don't Ask'
-- (if bit = 0: add ZNM to Sanraku's Menu)
xi.znm.DefaultMenu = 0x7F8FE3F8
-- xi.znm.DefaultMenu = 0x7FFFFFFF -- No Tier 1 NMs available (need to audit their behaviours)

-- Adjusts the bitmask based on owned seals
xi.znm.MENU_BITMASKS =
{
    [0x38]       = xi.keyItem.MAROON_SEAL,         -- Tinnin T2 ZNMs
    [0x1C0]      = xi.keyItem.APPLE_GREEN_SEAL,    -- Tinnin T3 ZNMs
    [0xE000]     = xi.keyItem.CERISE_SEAL,         -- Sarameya T2 ZNMs
    [0x70000]    = xi.keyItem.SALMON_COLORED_SEAL, -- Sarameya T3 ZNMs
    [0x3800000]  = xi.keyItem.PINE_GREEN_SEAL,     -- Tyger T2 ZNMs
    [0x1C000000] = xi.keyItem.AMBER_COLORED_SEAL,  -- Tyger T3 ZNMs
    [0x200]      =
    {
        xi.keyItem.CHARCOAL_GREY_SEAL, -- Tinnin
        xi.keyItem.DEEP_PURPLE_SEAL,
        xi.keyItem.CHESTNUT_COLORED_SEAL,
    },
    [0x80000]    =
    {
        xi.keyItem.PURPLISH_GREY_SEAL, -- Sarameya
        xi.keyItem.GOLD_COLORED_SEAL,
        xi.keyItem.COPPER_COLORED_SEAL,
    },
    [0x20000000] =
    {
        xi.keyItem.TAUPE_COLORED_SEAL, -- Tyger
        xi.keyItem.FALLOW_COLORED_SEAL,
        xi.keyItem.SIENNA_COLORED_SEAL,
    },
    [0x40000000] =
    {
        xi.keyItem.LILAC_COLORED_SEAL, -- Pandemonium Warden
        xi.keyItem.BRIGHT_BLUE_SEAL,
        xi.keyItem.LAVENDER_COLORED_SEAL,
    },
}
