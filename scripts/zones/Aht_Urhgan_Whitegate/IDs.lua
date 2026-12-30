-----------------------------------
-- Area: Aht_Urhgan_Whitegate
-----------------------------------
zones = zones or {}

zones[xi.zone.AHT_URHGAN_WHITEGATE] =
{
    text =
    {
        ASSIST_CHANNEL                = 217,   -- You will be able to use the Assist Channel until #/#/# at #:# (JST).
        ITEM_CANNOT_BE_OBTAINED       = 224,   -- You cannot obtain the <item>. Come back after sorting your inventory.
        ITEM_CANNOT_BE_OBTAINEDX      = 228,   -- You cannot obtain the <item>. Try trading again after sorting your inventory.
        ITEM_OBTAINED                 = 232,   -- Obtained: <item>.
        GIL_OBTAINED                  = 233,   -- Obtained <number> gil.
        KEYITEM_OBTAINED              = 235,   -- Obtained key item: <keyitem>.
        NOT_HAVE_ENOUGH_GIL           = 237,   -- You do not have enough gil.
        YOU_MUST_WAIT_ANOTHER_N_DAYS  = 840,   -- You must wait another <number> [day/days] to perform that action.
        CARRIED_OVER_POINTS           = 843,   -- You have carried over <number> login point[/s].
        LOGIN_CAMPAIGN_UNDERWAY       = 844,   -- The [/January/February/March/April/May/June/July/August/September/October/November/December] <number> Login Campaign is currently underway!
        LOGIN_NUMBER                  = 845,   -- In celebration of your most recent login (login no. <number>), we have provided you with <number> points! You currently have a total of <number> points.
        MEMBERS_LEVELS_ARE_RESTRICTED = 865,   -- Your party is unable to participate because certain members' levels are restricted.
        YOU_LEARNED_TRUST             = 867,   -- You learned Trust: <name>!
        UNABLE_TO_PROGRESS_ROV        = 889,   -- You are unable to make further progress in Rhapsodies of Vana'diel due to an event occurring in the [Chains of Promathia/Treasures of Aht Urhgan/Wings of the Goddess/Seekers of Adoulin/Rise of the Zilart] missions.
        UNABLE_TO_PROGRESS_ROV2       = 890,   -- You are unable to make further progress in Rhapsodies of Vana'diel due to an event occurring in the quest [Champion of the Dawn/A Forbidden Reunion].
        FISHING_MESSAGE_OFFSET        = 906,   -- You can't fish here.
        MOG_LOCKER_OFFSET             = 1251,  -- Your Mog Locker lease is valid until <timestamp>, kupo.
        HOMEPOINT_SET                 = 1392,  -- Home point set!
        TITLE_CHANGE_SONG             = 1422,  -- <title>, a hero of our time! The name of <player> throughout the world will chime.
        IMAGE_SUPPORT_ACTIVE          = 1431,  -- You have to wait a bit longer before asking for synthesis image support again.
        IMAGE_SUPPORT                 = 1433,  -- Your [fishing/woodworking/smithing/goldsmithing/clothcraft/leatherworking/bonecraft/alchemy/cooking] skills went up [a little/ever so slightly/ever so slightly].
        GATE_IS_FIRMLY_CLOSED         = 1450,  -- The gate is firmly closed...
        REGIME_CANCELED               = 1492,  -- Current training regime canceled.
        HUNT_ACCEPTED                 = 1510,  -- Hunt accepted!
        USE_SCYLDS                    = 1511,  -- You use <number> [scyld/scylds]. Scyld balance: <number>.
        HUNT_RECORDED                 = 1522,  -- You record your hunt.
        ITEM_OBTAINEDX                = 1523,  -- You obtain <item>!
        OBTAIN_SCYLDS                 = 1524,  -- You obtain <number> [scyld/scylds]! Current balance: <number> [scyld/scylds].
        HUNT_CANCELED                 = 1528,  -- Hunt canceled.
        RUNIC_PORTAL                  = 4610,  -- You cannot use the runic portal without Imperial authorization.
        IMPERIAL_AUTHORIZATION        = 4613,  -- Confirming Imperial authorization... You are authorized to use the runic portal.
        SUFFICIENT_IMPERIAL_STANDING  = 4618,  -- You do not possess sufficient Imperial Standing.
        CONFIRMING                    = 4619,  -- Confirming <assault>...
        RUNIC_DENIED_ASSAULT_OFFSET   = 4627,  -- You have not opened a path between the Chamber of Passage and the Azouph Isle staging point (Leujaoam Sanctum). Unable to use runic portal.
        UGRIHD_PURCHASE_DIALOGUE      = 4671,  -- Salaheem's Sentinels values your contribution to the success of the company. Please come again!
        FERRY_ARRIVING                = 4689,  -- Thank you for your patience. The ship has now arrived and is rrready for boarding!
        FERRY_DEPARTING               = 4691,  -- We are now departing.
        HADAHDA_DIALOG                = 4941,  -- Hey, think you could help me out?
        MUSHAYRA_DIALOG               = 4990,  -- Sorry for all the trouble. Please ignore Hadahda the next time he asks you to do something.
        CANNOT_ISSUE_TAG              = 5671,  -- A new <keyitem> cannot be issued until you complete your current Assault mission.
        ASSAULT_COMPLETE              = 5678,  -- Congratulations. You have been awarded Assault Points for the successful completion of your mission.
        ASSAULT_FAILED                = 5679,  -- Your mission was not successful; however, the Empire recognizes your contribution and has awarded you Assault Points.
        AUTOMATON_RENAME              = 5856,  -- Your automaton has a new name.
        YOU_CAN_BECOME_PUP            = 5859,  -- You can now become a puppetmaster!
        YOU_LOST_YOUR_ANIMATOR        = 5877,  -- What? You lost your <item>? Well... I suppose I can provide you with a spare if you pay me 10000 gil.
        YOU_BETTER_NOT_LOSE_IT_AGAIN  = 5878,  -- You better not lose it again.
        PROMOTION_SERGEANT_MAJOR      = 6183,  -- <player> has been promoted to Sergeant Major!
        NYZUL_FAIL                    = 6200,  -- Your mission was not successful. I regret to inform you that the Imperial Army does not officially recognize your efforts within this Assault area.
        PRIVATE_FIRST_CLASS           = 6272,  -- <player> has been promoted to Private First Class!
        SUPERIOR_PRIVATE              = 6324,  -- <player> has been promoted to Superior Private!
        LANCE_CORPORAL                = 6690,  -- <player> has been promoted to Lance Corporal!
        BESIEGED_OFFSET               = 6841,  -- Your Imperial Standing has increased!
        PROMOTION_SERGEANT            = 7749,  -- <player> has been promoted to Sergeant!
        PAY_DIVINATION                = 8793,  -- You pay 1000 gil for the divination.
        MEMBER_OF_SALAHEEMS_SENTINELS = 9271,  -- You are now a member of Salaheem's Sentinels.
        ACCESS_TO_A_MOG_LOCKER        = 9272,  -- You now have access to a Mog Locker.
        GAVRIE_SHOP_DIALOG            = 9291,  -- Remember to take your medicine in small doses... Sometimes you can get a little too much of a good thing!
        MALFUD_SHOP_DIALOG            = 9292,  -- Welcome, welcome! Flavor your meals with Malfud's ingredients!
        RUBAHAH_SHOP_DIALOG           = 9293,  -- Flour! Flooour! Corn! Rice and beans! Get your rice and beans here! If you're looking for grain, you've come to the right place!
        MULNITH_SHOP_DIALOG           = 9294,  -- Drawn in by my shop's irresistible aroma, were you? How would you like some of the Near East's famous skewers to enjoy during your journeys?
        SALUHWA_SHOP_DIALOG           = 9295,  -- Looking for undentable shields? This shop's got the best of 'em! These are absolute must-haves for a mercenary's dangerous work!
        DWAGO_SHOP_DIALOG             = 9296,  -- Buy your goods here...or you'll regret it!
        KULHAMARIYO_SHOP_DIALOG       = 9297,  -- Some fish to savorrr while you enjoy the sights of Aht Urhgan?
        KHAFJHIFANM_SHOP_DIALOG       = 9298,  -- How about a souvenir for back home? There's nothing like dried dates to remind you of good times in Al Zahbi!
        HAGAKOFF_SHOP_DIALOG          = 9299,  -- Welcome! Fill all your destructive needs with my superb weaponry! No good mercenary goes without a good weapon!
        BAJAHB_SHOP_DIALOG            = 9300,  -- Good day! If you want to live long, you'll buy your armor here.
        MAZWEEN_SHOP_DIALOG           = 9301,  -- Magic scrolls! Get your magic scrolls here!
        FAYEEWAH_SHOP_DIALOG          = 9302,  -- Why not sit back a spell and enjoy the rich aroma and taste of a cup of chai?
        YAFAAF_SHOP_DIALOG            = 9303,  -- There's nothing like the mature taste and luxurious aroma of coffee... Would you like a cup?
        WAHNID_SHOP_DIALOG            = 9304,  -- All the fishing gear you'll ever need, here in one place!
        WAHRAGA_SHOP_DIALOG           = 9305,  -- Welcome to the Alchemists' Guild. We open ourselves to the hidden secrets of nature in order to create wonders. Are you looking to buy one of them?
        GATHWEEDA_SHOP_DIALOG         = 9306,  -- Only members of the Alchemists' Guild have the vision to create such fine products... Would you like to purchase something?
        ITEM_DELIVERY_DIALOG          = 9377,  -- You have something you want delivered?
        FIRST_LIEUTENANT              = 9571,  -- <player> has been promoted to First Lieutenant!
        AUTOMATON_VALOREDGE_UNLOCK    = 9618,  -- You obtain the Valoredge X-900 head and frame!
        AUTOMATON_SHARPSHOT_UNLOCK    = 9623,  -- You obtain the Sharpshot Z-500 head and frame!
        AUTOMATON_STORMWAKER_UNLOCK   = 9628,  -- You obtain the Stormwaker Y-700 head and frame!
        AUTOMATON_SOULSOOTHER_UNLOCK  = 9660,  -- You obtain the Soulsoother C-1000 head!
        AUTOMATON_SPIRITREAVER_UNLOCK = 9661,  -- You obtain the Spiritreaver M-400 head!
        AUTOMATON_ATTACHMENT_UNLOCK   = 9677,  -- You can now equip your automaton with <item>.
        MOG_LOCKER_ACCESS_ALL_AREAS   = 9803,  -- Your Mog Locker is now available in the nations of San d'Oria, Bastok, Windurst, and Jeuno. Accordingly, your lease is now valid until // :: (Earth time).
        MOG_LOCKER_ACCESS_AL_ZAHBI    = 9810,  -- Your Mog Locker is now only available in Al Zahbi. Accordingly, your lease is now valid until // :: (Earth time).
        SANCTION                      = 9830,  -- You have received the Empire's Sanction.
        USE_BALLISTA_POINTS           = 10385, -- You use <number> Ballista [Point/Points]!
        HAND_OVER_KEYITEM             = 10386, -- You hand over the key item: <keyitem>.
        ZASSHAL_DIALOG                = 11044, -- 'ang about. Looks like the permit you got was the last one I 'ad, so it might take me a bit o' time to scrounge up some more. 'ere, don't gimme that look. I'll be restocked before you know it.
        SECOND_LIEUTENANT             = 12070, -- <player> has been promoted to Second Lieutenant!
        PROMOTION_CHIEF_SERGEANT      = 12374, -- <player> has been promoted to Chief Sergeant!
        ALEXANDER_UNLOCKED            = 12403, -- You have gained the ability to summon Alexander!
        HOPES_REST                    = 13154, -- Our hopes rest upon your able shoulders, noble adventurer.
        ALREADY_IN_POSSESSION         = 13160, -- Oh, it seems you are already in possession of one. In that case, you will not be requiring another.
        APPRECIATE_MORE               = 13161, -- I appreciate you bringing me more <item>. However, I'm afraid I can only accept up to <number> for each <number> [day/days]. After all, we need to travel light.
        SINGLE_TALLY                  = 13191, -- A single tally seal is proof positive of your prowess as an adventurer. You shan't be requiring another.
        MASTER_FORBID                 = 13192, -- Ah, please forgive me. My master, Sanraku, whom I respect and revere, has forbidden me from engaging in conversation, as it will disrupt my attunement with nature.
        RETRIEVE_DIALOG_ID            = 13563, -- You retrieve <item> from the porter moogle's care.
        COMMON_SENSE_SURVIVAL         = 14355, -- It appears that you have arrived at a new survival guide provided by the Adventurers' Mutual Aid Network. Common sense dictates that you should now be able to teleport here from similar tomes throughout the world.
    },
    mob =
    {
    },
    npc =
    {
        SANRAKU = GetFirstID('Sanraku'),
    },
}

return zones[xi.zone.AHT_URHGAN_WHITEGATE]
