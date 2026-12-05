/*
===========================================================================

  Copyright (c) 2010-2015 Darkstar Dev Teams

  This program is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program.  If not, see http://www.gnu.org/licenses/

===========================================================================
*/

#include "common/logging.h"
#include "data/enums/item_state.h"
#include "items/item_access.h"
#include "items/transactions/item_claim.h"
#include "items/transactions/npc_trade.h"

#include "common/macros.h"
#include "common/settings.h"
#include "common/timer.h"
#include "common/utils.h"
#include "common/vana_time.h"
#include <fmt/ranges.h>

#include <common/database.h>

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>

#include "map_constants.h"
#include "persist_batch.h"

#include "lua/luautils.h"

#include "ai/ai_container.h"
#include "ai/states/attack_state.h"
#include "ai/states/item_state.h"
#include "ai/states/range_state.h"
#include "ai/states/weaponskill_state.h"

#include "packets/char_status.h"
#include "packets/char_sync.h"
#include "packets/s2c/0x009_message.h"
#include "packets/s2c/0x00b_logout.h"
#include "packets/s2c/0x01b_job_info.h"
#include "packets/s2c/0x01c_item_max.h"
#include "packets/s2c/0x01d_item_same.h"
#include "packets/s2c/0x01e_item_num.h"
#include "packets/s2c/0x01f_item_list.h"
#include "packets/s2c/0x020_item_attr.h"
#include "packets/s2c/0x026_item_subcontainer.h"
#include "packets/s2c/0x02d_battle_message2.h"
#include "packets/s2c/0x04f_equip_clear.h"
#include "packets/s2c/0x050_equip_list.h"
#include "packets/s2c/0x051_grap_list.h"
#include "packets/s2c/0x053_systemmes.h"
#include "packets/s2c/0x055_scenarioitem.h"
#include "packets/s2c/0x061_clistatus.h"
#include "packets/s2c/0x062_clistatus2.h"
#include "packets/s2c/0x0ac_command_data.h"
#include "packets/s2c/0x0ad_dungeon.h"
#include "packets/s2c/0x0b4_config.h"
#include "packets/s2c/0x0e0_group_comlink.h"
#include "packets/s2c/0x119_abil_recast.h"

#include "ability.h"
#include "alliance.h"
#include "conquest_system.h"
#include "data/datasets/experience/dataset.h"
#include "data/datasets/monstrosity/dataset.h"
#include "data/enums/mob_mod.h"
#include "grades.h"
#include "ipc_client.h"
#include "item_container.h"
#include "items.h"
#include "latent_effect_container.h"
#include "linkshell.h"
#include "map_networking.h"
#include "monstrosity.h"
#include "nominate_manager.h"
#include "recast_container.h"
#include "roe.h"
#include "spell.h"
#include "status_effect_container.h"
#include "trade_container.h"
#include "trait.h"
#include "treasure_pool.h"
#include "unitychat.h"
#include "universal_container.h"
#include "utils/dataset_loader.h"
#include "weapon_skill.h"
#include "zone.h"

#include "entities/automaton_entity.h"
#include "entities/char_entity.h"
#include "entities/mob_entity.h"
#include "entities/pet_entity.h"

#include "battleutils.h"
#include "blueutils.h"
#include "char_points_queries.h"
#include "charutils.h"
#include "enums/item_lockflg.h"
#include "items/transactions/player_trade.h"
#include "items/transactions/synth.h"
#include "itemutils.h"
#include "job_points.h"
#include "map_engine.h"
#include "mountutils.h"
#include "petutils.h"
#include "puppetutils.h"
#include "synthutils.h"
#include "zoneutils.h"

#include "data/enums/key_item.h"
#include "data/enums/msg_basic.h"
#include "enums/mission_log.h"
#include "enums/quest_log.h"
#include "items/item_furnishing.h"
#include "items/item_linkshell.h"
#include "packets/s2c/0x029_battle_message.h"
#include "packets/s2c/0x044_extended_job_blu.h"
#include "packets/s2c/0x044_extended_job_mon.h"
#include "packets/s2c/0x044_extended_job_pup.h"
#include "packets/s2c/0x056_mission.h"
#include "packets/s2c/0x056_mission_other.h"
#include "packets/s2c/0x056_mission_tvr.h"
#include "packets/s2c/0x05e_conquest.h"
#include "packets/s2c/0x063_miscdata_job_points.h"
#include "packets/s2c/0x063_miscdata_merits.h"
#include "packets/s2c/0x063_miscdata_monstrosity.h"
#include "packets/s2c/0x063_miscdata_unity.h"
#include "packets/s2c/0x075_battlefield.h"
#include "packets/s2c/0x0df_group_attr.h"
#include "packets/s2c/0x110_unity.h"
#include "packets/s2c/0x111_roe_activelog.h"
#include "packets/s2c/0x112_roe_log.h"

/************************************************************************
 *                                                                       *
 *  Experience tables                                                    *
 *                                                                       *
 ************************************************************************/

namespace
{

// Number of rows in the exp table
constexpr int32                                      ExpTableRowCount = 60;
std::array<std::array<uint16, 20>, ExpTableRowCount> g_ExpTable;

std::vector<std::pair<uint16, EMobDifficulty>> ExpToDifficultyTable = {};
// Eventually loaded as something like...
/*
    //  { EXP value, check result }
    { 400, EMobDifficulty::IncrediblyTough },
    { 350, EMobDifficulty::VeryTough },
    { 220, EMobDifficulty::Tough },
    { 200, EMobDifficulty::EvenMatch },
    { 160, EMobDifficulty::DecentChallenge },
    { 60, EMobDifficulty::EasyPrey },
*/

std::pair<uint16, uint8> IncrediblyEasyPreyCheck = { 1, 56 };

// { EXP value, mob level }
// { 1, 56 }
// Must gain more than 1 exp but less than the lowest of ExpToDifficultyTable and greater than or equal to mob level

// Key items granting an increase to the rate of skillups
const std::set skillupIncreaseKeyItems = {
    xi::KeyItem::RhapsodyInWhite,
    xi::KeyItem::RhapsodyInCrimson,
    xi::KeyItem::RhapsodyInFuchsia
};

// Key items granting an increase to earned capacity points
const std::set capacityBonusKeyItems = {
    xi::KeyItem::RhapsodyInFuchsia,
    xi::KeyItem::RhapsodyInPuce,
    xi::KeyItem::RhapsodyInOchre,
};

// Key items reducing the time for traverser stones
const std::set traverserStoneReductionKeyItems = {
    xi::KeyItem::AzureAbyssiteOfCelerity,
    xi::KeyItem::CrimsonAbyssiteOfCelerity,
    xi::KeyItem::IvoryAbyssiteOfCelerity
};

auto experience() -> const xi::data::Experience&
{
    static const auto data = xi::data::loadDataset<xi::data::datasets::experience::Dataset>();
    return data;
}

auto findCharPointsQueries(const std::string_view type) -> const charutils::CharPointsQueries*
{
    const auto it = std::ranges::find_if(
        charutils::charPointsQueries,
        [&](const charutils::CharPointsQueries& queries)
        {
            return queries.column.name == type;
        });

    if (it == charutils::charPointsQueries.end())
    {
        return nullptr;
    }

    return &*it;
}

} // namespace

namespace charutils
{

/************************************************************************
 *                                                                       *
 *  Calculation of stats of characters                                   *
 *                                                                       *
 ************************************************************************/

void CalculateStats(CCharEntity* PChar)
{
    uint8     mlvl        = PChar->GetMLevel();
    uint8     slvl        = PChar->GetSLevel();
    xi::Job   mjob        = PChar->GetMJob();
    xi::Job   sjob        = PChar->GetSJob();
    xi::Merit statMerit[] = { xi::Merit::Str, xi::Merit::Dex, xi::Merit::Vit, xi::Merit::Agi, xi::Merit::Int, xi::Merit::Mnd, xi::Merit::Chr };

    // We have to make sure we don't leave the job as JOB_MON - we CANNOT generate stats for it.
    if (mjob == xi::Job::MON || sjob == xi::Job::MON)
    {
        mjob = xi::Job::WAR;
        sjob = xi::Job::WAR;
    }

    if (PChar->m_PMonstrosity != nullptr)
    {
        const auto species = monstrosity::GetSpeciesJobs(PChar);
        mjob               = species.mainJob;
        sjob               = species.subJob;
        mlvl               = species.level;
        slvl               = species.level;
    }

    uint8 race = 0; // Hume

    switch (static_cast<CharRace>(PChar->look.race))
    {
        case CharRace::HumeMale:
        case CharRace::HumeFemale:
            race = 0;
            break;
        case CharRace::ElvaanMale:
        case CharRace::ElvaanFemale:
            race = 1;
            break;
        case CharRace::TarutaruMale:
        case CharRace::TarutaruFemale:
            race = 2;
            break;
        case CharRace::Mithra:
            race = 3;
            break;
        case CharRace::Galka:
            race = 4;
            break;
        default:
            race = 0;
            break;
    }

    // Max HP and MP from the captured growth tables in grades.cpp
    const auto hpMerits = PChar->PMeritPoints->GetMeritValue(xi::Merit::MaxHp, PChar);
    const auto mpMerits = PChar->PMeritPoints->GetMeritValue(xi::Merit::MaxMp, PChar);

    PChar->health.maxhp = static_cast<int16>(grade::GetBaseHP(race, grade::GetJobGrade(mjob, 0), mlvl, grade::GetJobGrade(sjob, 0), slvl) + hpMerits);
    PChar->health.maxmp = static_cast<int16>(grade::GetBaseMP(race, grade::GetJobGrade(mjob, 1), mlvl, grade::GetJobGrade(sjob, 1), slvl) + mpMerits);

    // Start calculating Stats

    uint8 counter = 0;

    for (uint8 StatIndex = 2; StatIndex <= 8; ++StatIndex)
    {
        const auto baseStat = grade::GetBaseStat(grade::GetRaceGrades(race, StatIndex), grade::GetJobGrade(mjob, StatIndex), mlvl, grade::GetJobGrade(sjob, StatIndex), slvl);

        // get each merit bonus stat, str,dex,vit and so on...
        const auto meritBonus = PChar->PMeritPoints->GetMeritValue(statMerit[StatIndex - 2], PChar);

        // Value output
        ref<uint16>(&PChar->stats, counter) = static_cast<uint16>(baseStat + meritBonus);
        counter += 2;
    }

    if (PChar->m_PMonstrosity != nullptr)
    {
        monstrosity::CalculateStats(PChar);
    }
}

/************************************************************************
 *                                                                       *
 *  The preliminary version of the character loading. Function will be   *
 *  optimized after determining all the necessary data and tables        *
 *                                                                       *
 ************************************************************************/

namespace
{

struct CharExpRow
{
    uint8  meritPoints = 0;
    uint16 limitPoints = 0;
};

struct CharStatsRow
{
    int32 hp     = 0;
    int32 mp     = 0;
    uint8 zoning = 0;
};

auto LoadFromCharsSQL(CCharEntity* PChar) -> void
{
    const auto rset = db::preparedStmt("SELECT "
                                       "charname, "
                                       "nation, "
                                       "pos_zone, "
                                       "pos_prevzone, "
                                       "pos_prevzonelineid, "
                                       "pos_rot, "
                                       "pos_x, "
                                       "pos_y, "
                                       "pos_z, "
                                       "moghouse, "
                                       "boundary, "
                                       "accid, "
                                       "home_zone, "
                                       "home_rot, "
                                       "home_x, "
                                       "home_y, "
                                       "home_z, "
                                       "missions, "
                                       "assault, "
                                       "campaign, "
                                       "eminence, "
                                       "quests, "
                                       "keyitems, "
                                       "abilities, "
                                       "weaponskills, "
                                       "titles, "
                                       "zones, "
                                       "playtime, "
                                       "gmlevel, "
                                       "languages, "
                                       "job_master, "
                                       "campaign_allegiance, "
                                       "isstylelocked, "
                                       "settings, "
                                       "chatfilters_1, "
                                       "chatfilters_2, "
                                       "moghancement, "
                                       "UNIX_TIMESTAMP(`lastupdate`) AS lastonline "
                                       "FROM chars "
                                       "WHERE charid = ?",
                                       PChar->id);
    if (rset && rset->rowsCount() && rset->next())
    {
        PChar->targid = 0x400;
        PChar->SetName(rset->get<std::string>("charname").c_str());

        PChar->loc.destination  = rset->get<xi::ZoneId>("pos_zone");
        PChar->loc.prevzone     = rset->get<xi::ZoneId>("pos_prevzone");
        PChar->m_PrevZonelineID = rset->get<uint32>("pos_prevzonelineid");

        PChar->loc.p.rotation = rset->get<uint8>("pos_rot");
        PChar->loc.p.x        = rset->get<float>("pos_x");
        PChar->loc.p.y        = rset->get<float>("pos_y");
        PChar->loc.p.z        = rset->get<float>("pos_z");
        PChar->m_moghouseID   = rset->get<uint32>("moghouse");
        PChar->loc.boundary   = rset->get<uint16>("boundary");
        PChar->accid          = rset->get<uint32>("accid");

        PChar->profile.home_point.destination = rset->get<xi::ZoneId>("home_zone");
        PChar->profile.home_point.p.rotation  = rset->get<uint8>("home_rot");
        PChar->profile.home_point.p.x         = rset->get<float>("home_x");
        PChar->profile.home_point.p.y         = rset->get<float>("home_y");
        PChar->profile.home_point.p.z         = rset->get<float>("home_z");

        PChar->profile.nation = rset->get<xi::Nation>("nation");

        db::extractFromBlob(rset, "quests", PChar->m_questLog);
        db::extractFromBlob(rset, "keyitems", PChar->keys);
        db::extractFromBlob(rset, "abilities", PChar->m_LearnedAbilities);
        db::extractFromBlob(rset, "weaponskills", PChar->m_LearnedWeaponskills);
        db::extractFromBlob(rset, "titles", PChar->m_TitleList);
        db::extractFromBlob(rset, "zones", PChar->m_ZonesVisitedList);
        db::extractFromBlob(rset, "missions", PChar->m_missionLog);
        db::extractFromBlob(rset, "assault", PChar->m_assaultLog);
        db::extractFromBlob(rset, "campaign", PChar->m_campaignLog);
        db::extractFromBlob(rset, "eminence", PChar->m_eminenceLog);

        PChar->SetPlayTime(std::chrono::seconds(rset->get<uint32>("playtime")));
        PChar->profile.campaign_allegiance = rset->get<uint8>("campaign_allegiance");
        PChar->setStyleLocked(rset->get<uint32>("isstylelocked") == 1);
        PChar->SetMoghancement(rset->get<uint16>("moghancement"));
        PChar->lastOnline      = earth_time::time_point(std::chrono::seconds(rset->get<uint32>("lastonline")));
        PChar->search.language = rset->get<uint8>("languages");

        PChar->m_GMlevel          = rset->get<uint8>("gmlevel");
        PChar->m_jobMasterDisplay = rset->get<uint32>("job_master") > 0;

        const auto playerSettings = rset->get<uint32>("settings");
        const auto MessageFilter  = rset->get<uint32>("chatfilters_1");
        const auto MessageFilter2 = rset->get<uint32>("chatfilters_2");

        std::memcpy(&PChar->playerConfig, &playerSettings, sizeof(uint32_t));
        std::memcpy(&PChar->playerConfig.MessageFilter, &MessageFilter, sizeof(uint32_t));
        std::memcpy(&PChar->playerConfig.MessageFilter2, &MessageFilter2, sizeof(uint32_t));
    }
}

auto LoadFromCharProfileSQL(CCharEntity* PChar) -> void
{
    const auto rset = db::preparedStmt("SELECT "
                                       "rank_points,"
                                       "rank_sandoria,"
                                       "rank_bastok,"
                                       "rank_windurst,"
                                       "fame_sandoria,"
                                       "fame_bastok,"
                                       "fame_windurst,"
                                       "fame_norg, "
                                       "fame_aby_konschtat, "
                                       "fame_aby_tahrongi, "
                                       "fame_aby_latheine, "
                                       "fame_aby_misareaux, "
                                       "fame_aby_vunkerl, "
                                       "fame_aby_attohwa, "
                                       "fame_aby_altepa, "
                                       "fame_aby_grauberg, "
                                       "fame_aby_uleguerand, "
                                       "fame_adoulin,"
                                       "unity_leader "
                                       "FROM char_profile "
                                       "WHERE charid = ?",
                                       PChar->id);
    if (rset && rset->rowsCount() && rset->next())
    {
        PChar->profile.rankpoints = rset->get<uint16>("rank_points");

        PChar->profile.rank[0] = rset->get<uint8>("rank_sandoria");
        PChar->profile.rank[1] = rset->get<uint8>("rank_bastok");
        PChar->profile.rank[2] = rset->get<uint8>("rank_windurst");

        PChar->profile.fame = {
            .Sandoria          = rset->get<uint16>("fame_sandoria"),
            .Bastok            = rset->get<uint16>("fame_bastok"),
            .Windurst          = rset->get<uint16>("fame_windurst"),
            .Norg              = rset->get<uint16>("fame_norg"),
            .AbysseaKonschtat  = rset->get<uint16>("fame_aby_konschtat"),
            .AbysseaTahrongi   = rset->get<uint16>("fame_aby_tahrongi"),
            .AbysseaLaTheine   = rset->get<uint16>("fame_aby_latheine"),
            .AbysseaMisareaux  = rset->get<uint16>("fame_aby_misareaux"),
            .AbysseaVunkerl    = rset->get<uint16>("fame_aby_vunkerl"),
            .AbysseaAttohwa    = rset->get<uint16>("fame_aby_attohwa"),
            .AbysseaAltepa     = rset->get<uint16>("fame_aby_altepa"),
            .AbysseaGrauberg   = rset->get<uint16>("fame_aby_grauberg"),
            .AbysseaUleguerand = rset->get<uint16>("fame_aby_uleguerand"),
            .Adoulin           = rset->get<uint16>("fame_adoulin")
        };

        PChar->profile.unity_leader = rset->get<uint8>("unity_leader");
    }
}

auto LoadFromCharStorageSQL(CCharEntity* PChar) -> void
{
    const auto rset = db::preparedStmt("SELECT "
                                       "inventory,"
                                       "safe,"
                                       "locker,"
                                       "satchel,"
                                       "sack,"
                                       "`case`,"
                                       "wardrobe,"
                                       "wardrobe2,"
                                       "wardrobe3,"
                                       "wardrobe4,"
                                       "wardrobe5,"
                                       "wardrobe6,"
                                       "wardrobe7,"
                                       "wardrobe8 "
                                       "FROM char_storage "
                                       "WHERE charid = ?",
                                       PChar->id);
    if (rset && rset->rowsCount() && rset->next())
    {
        PChar->getStorage(xi::Container::Inventory)->AddBuff(rset->get<uint8>("inventory"));
        PChar->getStorage(xi::Container::MogSafe)->AddBuff(rset->get<uint8>("safe"));
        PChar->getStorage(xi::Container::MogSafe2)->AddBuff(rset->get<uint8>("safe"));
        PChar->getStorage(xi::Container::TempItems)->AddBuff(50);
        PChar->getStorage(xi::Container::MogLocker)->AddBuff(rset->get<uint8>("locker"));
        PChar->getStorage(xi::Container::MogSatchel)->AddBuff(rset->get<uint8>("satchel"));
        PChar->getStorage(xi::Container::MogSack)->AddBuff(rset->get<uint8>("sack"));
        PChar->getStorage(xi::Container::MogCase)->AddBuff(rset->get<uint8>("case"));

        PChar->getStorage(xi::Container::Wardrobe)->AddBuff(rset->get<uint8>("wardrobe"));
        PChar->getStorage(xi::Container::Wardrobe2)->AddBuff(rset->get<uint8>("wardrobe2"));
        PChar->getStorage(xi::Container::Wardrobe3)->AddBuff(rset->get<uint8>("wardrobe3"));
        PChar->getStorage(xi::Container::Wardrobe4)->AddBuff(rset->get<uint8>("wardrobe4"));

        PChar->getStorage(xi::Container::Wardrobe5)->AddBuff(rset->get<uint8>("wardrobe5"));
        PChar->getStorage(xi::Container::Wardrobe6)->AddBuff(rset->get<uint8>("wardrobe6"));
        PChar->getStorage(xi::Container::Wardrobe7)->AddBuff(rset->get<uint8>("wardrobe7"));
        PChar->getStorage(xi::Container::Wardrobe8)->AddBuff(rset->get<uint8>("wardrobe8"));

        // NOTE: Not from the db, hard-coded to 10!
        PChar->getStorage(xi::Container::RecycleBin)->AddBuff(10);
    }
}

auto LoadFromCharLookSQL(CCharEntity* PChar) -> void
{
    const auto rset = db::preparedStmt("SELECT face, race, size, head, body, hands, legs, feet, main, sub, ranged "
                                       "FROM char_look "
                                       "WHERE charid = ?",
                                       PChar->id);
    if (rset && rset->rowsCount() && rset->next())
    {
        PChar->look.face = rset->get<uint8>("face");
        PChar->look.race = rset->get<uint8>("race");
        PChar->look.size = rset->get<uint8>("size");

        PChar->look.head   = rset->get<uint16>("head");
        PChar->look.body   = rset->get<uint16>("body");
        PChar->look.hands  = rset->get<uint16>("hands");
        PChar->look.legs   = rset->get<uint16>("legs");
        PChar->look.feet   = rset->get<uint16>("feet");
        PChar->look.main   = rset->get<uint16>("main");
        PChar->look.sub    = rset->get<uint16>("sub");
        PChar->look.ranged = rset->get<uint16>("ranged");

        std::memcpy(&PChar->mainlook, &PChar->look, sizeof(PChar->look));
    }

    charutils::SetRaceHitbox(PChar);
}

auto LoadFromCharStyleSQL(CCharEntity* PChar) -> void
{
    const auto rset = db::preparedStmt("SELECT head, body, hands, legs, feet, main, sub, ranged FROM char_style WHERE charid = ?", PChar->id);
    if (rset && rset->rowsCount() && rset->next())
    {
        PChar->styleItems[SLOT_HEAD]   = rset->get<uint16>("head");
        PChar->styleItems[SLOT_BODY]   = rset->get<uint16>("body");
        PChar->styleItems[SLOT_HANDS]  = rset->get<uint16>("hands");
        PChar->styleItems[SLOT_LEGS]   = rset->get<uint16>("legs");
        PChar->styleItems[SLOT_FEET]   = rset->get<uint16>("feet");
        PChar->styleItems[SLOT_MAIN]   = rset->get<uint16>("main");
        PChar->styleItems[SLOT_SUB]    = rset->get<uint16>("sub");
        PChar->styleItems[SLOT_RANGED] = rset->get<uint16>("ranged");
    }
}

auto LoadFromCharJobsSQL(CCharEntity* PChar) -> void
{
    const auto rset = db::preparedStmt("SELECT unlocked, genkai, war, mnk, whm, blm, rdm, thf, pld, drk, bst, brd, rng, sam, nin, drg, smn, blu, cor, pup, dnc, sch, geo, run, mon "
                                       "FROM char_jobs "
                                       "WHERE charid = ?",
                                       PChar->id);
    if (rset && rset->rowsCount() && rset->next())
    {
        PChar->jobs.unlocked = rset->get<uint32>("unlocked");
        PChar->jobs.genkai   = rset->get<uint8>("genkai");

        PChar->jobs.job[static_cast<uint8>(xi::Job::WAR)] = rset->get<uint8>("war");
        PChar->jobs.job[static_cast<uint8>(xi::Job::MNK)] = rset->get<uint8>("mnk");
        PChar->jobs.job[static_cast<uint8>(xi::Job::WHM)] = rset->get<uint8>("whm");
        PChar->jobs.job[static_cast<uint8>(xi::Job::BLM)] = rset->get<uint8>("blm");
        PChar->jobs.job[static_cast<uint8>(xi::Job::RDM)] = rset->get<uint8>("rdm");
        PChar->jobs.job[static_cast<uint8>(xi::Job::THF)] = rset->get<uint8>("thf");
        PChar->jobs.job[static_cast<uint8>(xi::Job::PLD)] = rset->get<uint8>("pld");
        PChar->jobs.job[static_cast<uint8>(xi::Job::DRK)] = rset->get<uint8>("drk");
        PChar->jobs.job[static_cast<uint8>(xi::Job::BST)] = rset->get<uint8>("bst");
        PChar->jobs.job[static_cast<uint8>(xi::Job::BRD)] = rset->get<uint8>("brd");
        PChar->jobs.job[static_cast<uint8>(xi::Job::RNG)] = rset->get<uint8>("rng");
        PChar->jobs.job[static_cast<uint8>(xi::Job::SAM)] = rset->get<uint8>("sam");
        PChar->jobs.job[static_cast<uint8>(xi::Job::NIN)] = rset->get<uint8>("nin");
        PChar->jobs.job[static_cast<uint8>(xi::Job::DRG)] = rset->get<uint8>("drg");
        PChar->jobs.job[static_cast<uint8>(xi::Job::SMN)] = rset->get<uint8>("smn");
        PChar->jobs.job[static_cast<uint8>(xi::Job::BLU)] = rset->get<uint8>("blu");
        PChar->jobs.job[static_cast<uint8>(xi::Job::COR)] = rset->get<uint8>("cor");
        PChar->jobs.job[static_cast<uint8>(xi::Job::PUP)] = rset->get<uint8>("pup");
        PChar->jobs.job[static_cast<uint8>(xi::Job::DNC)] = rset->get<uint8>("dnc");
        PChar->jobs.job[static_cast<uint8>(xi::Job::SCH)] = rset->get<uint8>("sch");
        PChar->jobs.job[static_cast<uint8>(xi::Job::GEO)] = rset->get<uint8>("geo");
        PChar->jobs.job[static_cast<uint8>(xi::Job::RUN)] = rset->get<uint8>("run");
        PChar->jobs.job[static_cast<uint8>(xi::Job::MON)] = rset->get<uint8>("mon");
    }
}

auto LoadFromCharExpSQL(CCharEntity* PChar) -> CharExpRow
{
    uint8  meritPoints = 0;
    uint16 limitPoints = 0;

    const auto rset = db::preparedStmt("SELECT mode, war, mnk, whm, blm, rdm, thf, pld, drk, bst, brd, rng, sam, nin, drg, smn, blu, cor, pup, dnc, sch, geo, run, mon, merits, limits "
                                       "FROM char_exp "
                                       "WHERE charid = ?",
                                       PChar->id);
    if (rset && rset->rowsCount() && rset->next())
    {
        PChar->MeritMode = rset->get<uint8>("mode");

        PChar->jobs.exp[static_cast<uint8>(xi::Job::WAR)] = rset->get<uint16>("war");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::MNK)] = rset->get<uint16>("mnk");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::WHM)] = rset->get<uint16>("whm");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::BLM)] = rset->get<uint16>("blm");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::RDM)] = rset->get<uint16>("rdm");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::THF)] = rset->get<uint16>("thf");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::PLD)] = rset->get<uint16>("pld");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::DRK)] = rset->get<uint16>("drk");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::BST)] = rset->get<uint16>("bst");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::BRD)] = rset->get<uint16>("brd");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::RNG)] = rset->get<uint16>("rng");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::SAM)] = rset->get<uint16>("sam");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::NIN)] = rset->get<uint16>("nin");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::DRG)] = rset->get<uint16>("drg");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::SMN)] = rset->get<uint16>("smn");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::BLU)] = rset->get<uint16>("blu");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::COR)] = rset->get<uint16>("cor");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::PUP)] = rset->get<uint16>("pup");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::DNC)] = rset->get<uint16>("dnc");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::SCH)] = rset->get<uint16>("sch");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::GEO)] = rset->get<uint16>("geo");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::RUN)] = rset->get<uint16>("run");
        PChar->jobs.exp[static_cast<uint8>(xi::Job::MON)] = rset->get<uint16>("mon");

        meritPoints = rset->get<uint8>("merits");
        limitPoints = rset->get<uint16>("limits");
    }

    return { .meritPoints = meritPoints, .limitPoints = limitPoints };
}

auto LoadFromCharStatsSQL(CCharEntity* PChar) -> CharStatsRow
{
    int32 HP = 0;
    int32 MP = 0;

    uint8      zoning = 0;
    const auto rset   = db::preparedStmt("SELECT mjob, sjob, hp, mp, mhflag, title, bazaar_message, zoning, "
                                         "pet_id, pet_type, pet_hp, pet_mp, pet_level "
                                         "FROM char_stats WHERE charid = ?",
                                         PChar->id);
    if (rset && rset->rowsCount() && rset->next())
    {
        PChar->SetMJob(rset->get<uint8>("mjob"));
        PChar->SetSJob(rset->get<uint8>("sjob"));

        HP = rset->get<int32>("hp");
        MP = rset->get<int32>("mp");

        PChar->profile.mhflag = rset->get<uint16>("mhflag");
        PChar->profile.title  = static_cast<xi::Title>(rset->get<uint16>("title"));

        std::array<uint8, 512> bazaarMessageArray{};
        db::extractFromBlob(rset, "bazaar_message", bazaarMessageArray);
        const char* bazaarMessageStr = reinterpret_cast<const char*>(bazaarMessageArray.data());
        if (bazaarMessageStr != nullptr)
        {
            PChar->bazaar.message.insert(0, bazaarMessageStr);
        }
        else
        {
            PChar->bazaar.message = '\0';
        }

        zoning = rset->get<uint8>("zoning");

        // Determine if the pet should be respawned.
        int16 petHP = rset->get<int16>("pet_hp");
        if (petHP)
        {
            PChar->petZoningInfo.petHP        = petHP;
            PChar->petZoningInfo.petID        = rset->get<uint8>("pet_id");
            PChar->petZoningInfo.petMP        = rset->get<int16>("pet_mp");
            PChar->petZoningInfo.petType      = rset->get<PET_TYPE>("pet_type");
            PChar->petZoningInfo.petLevel     = rset->get<uint8>("pet_level");
            PChar->petZoningInfo.respawnPet   = true;
            auto jugTimestamp                 = static_cast<uint32>(PChar->getCharVar("jugpet-spawn-time"));
            PChar->petZoningInfo.jugSpawnTime = timer::from_utc(earth_time::time_point(std::chrono::seconds(jugTimestamp)));
            PChar->petZoningInfo.jugDuration  = std::chrono::seconds(PChar->getCharVar("jugpet-duration-seconds"));

            // clear the charvars used for jug state
            PChar->clearCharVarsWithPrefix("jugpet-");
        }
    }

    return { .hp = HP, .mp = MP, .zoning = zoning };
}

auto LoadFromCharRecastSQL(CCharEntity* PChar) -> void
{
    const auto rset = db::preparedStmt("SELECT id, time, recast FROM char_recast WHERE charid = ?", PChar->id);
    if (rset && rset->rowsCount())
    {
        while (rset->next())
        {
            auto            now        = timer::now();
            auto            cast_time  = timer::from_utc(earth_time::time_point(std::chrono::seconds(rset->get<uint32>("time"))));
            auto            recast     = std::chrono::seconds(rset->get<uint32>("recast"));
            timer::duration chargeTime = 0s;
            uint8           maxCharges = 0;
            Charge_t*       charge     = ability::GetCharge(PChar, rset->get<uint32>("id"));
            if (charge != nullptr)
            {
                chargeTime = charge->chargeTime;
                maxCharges = charge->maxCharges;
            }
            if (now < cast_time + recast)
            {
                PChar->PRecastContainer->Load(xi::RecastType::Ability, rset->get<xi::Recast>("id"), (cast_time + recast - now), chargeTime, maxCharges);
            }
        }
    }
}

auto LoadFromCharSkillsSQL(CCharEntity* PChar) -> void
{
    const auto rset = db::preparedStmt("SELECT skillid, value, rank "
                                       "FROM char_skills "
                                       "WHERE charid = ?",
                                       PChar->id);
    if (rset && rset->rowsCount())
    {
        while (rset->next())
        {
            uint8 SkillID = rset->get<uint8>("skillid");
            if (SkillID < MAX_SKILLTYPE)
            {
                PChar->RealSkills.skill[SkillID] = rset->get<uint16>("value");
                if (SkillID >= static_cast<uint8>(xi::SkillType::Fishing))
                {
                    PChar->RealSkills.rank[SkillID] = rset->get<uint8>("rank");
                }
            }
        }
    }
}

auto LoadFromCharUnlocksSQL(CCharEntity* PChar) -> void
{
    const auto rset = db::preparedStmt("SELECT outpost_sandy, outpost_bastok, outpost_windy, runic_portal, maw, "
                                       "campaign_sandy, campaign_bastok, campaign_windy, homepoints, survivals, "
                                       "abyssea_conflux, waypoints, eschan_portals, claimed_deeds, unique_event, "
                                       "maze_vouchers, maze_runes "
                                       "FROM char_unlocks "
                                       "WHERE charid = ?",
                                       PChar->id);
    if (rset && rset->rowsCount() && rset->next())
    {
        PChar->teleport.outpostSandy   = rset->get<uint32>("outpost_sandy");
        PChar->teleport.outpostBastok  = rset->get<uint32>("outpost_bastok");
        PChar->teleport.outpostWindy   = rset->get<uint32>("outpost_windy");
        PChar->teleport.runicPortal    = rset->get<uint32>("runic_portal");
        PChar->teleport.pastMaw        = rset->get<uint32>("maw");
        PChar->teleport.campaignSandy  = rset->get<uint32>("campaign_sandy");
        PChar->teleport.campaignBastok = rset->get<uint32>("campaign_bastok");
        PChar->teleport.campaignWindy  = rset->get<uint32>("campaign_windy");

        db::extractFromBlob(rset, "homepoints", PChar->teleport.homepoint);
        db::extractFromBlob(rset, "survivals", PChar->teleport.survival);
        db::extractFromBlob(rset, "abyssea_conflux", PChar->teleport.abysseaConflux);
        db::extractFromBlob(rset, "waypoints", PChar->teleport.waypoints);
        db::extractFromBlob(rset, "eschan_portals", PChar->teleport.eschanPortal);
        db::extractFromBlob(rset, "claimed_deeds", PChar->m_claimedDeeds);
        db::extractFromBlob(rset, "unique_event", PChar->m_uniqueEvents);
        db::extractFromBlob(rset, "maze_vouchers", PChar->maze().vouchers);
        db::extractFromBlob(rset, "maze_runes", PChar->maze().runes);
    }
}

auto LoadFromCharPetSQL(CCharEntity* PChar) -> void
{
    const auto rset = db::preparedStmt("SELECT chocobo_user_data FROM char_pet WHERE charid = ?", PChar->id);
    if (rset && rset->rowsCount() && rset->next())
    {
        db::extractFromBlob(rset, "chocobo_user_data", PChar->m_chocoboUserData);
    }
}

auto LoadFromCharFlagsSQL(CCharEntity* PChar) -> void
{
    const auto rset = db::preparedStmt("SELECT gmModeEnabled, gmHiddenEnabled FROM char_flags WHERE charid = ?", PChar->id);
    if (rset && rset->rowsCount() && rset->next())
    {
        bool gmEnabled = rset->get<uint32>("gmModeEnabled");
        bool gmHidden  = rset->get<uint32>("gmHiddenEnabled");

        if (gmEnabled)
        {
            // + 3 because visible GM level starts at 3 (0 is none, 1-2 are special icons)
            PChar->visibleGmLevel = std::min(PChar->m_GMlevel + 3, 7);
        }

        PChar->m_isGMHidden = gmHidden;
    }
}

void onPointsChanged(CCharEntity* PChar, const char* type)
{
    // Spending infamy can lower a Monipulator's rank.
    if (strcmp(type, "infamy") == 0 && PChar->m_PMonstrosity != nullptr)
    {
        monstrosity::UpdateRank(PChar, GetPoints(PChar, type));
    }

    if (strcmp(type, "spark_of_eminence") == 0)
    {
        PChar->pushPacket<GP_SERV_COMMAND_UNITY>(PChar);
    }
}

} // namespace

auto LoadChar(const uint32 charId) -> std::unique_ptr<CCharEntity>
{
    TracyZoneScoped;

    std::unique_ptr<CCharEntity> charEntity = std::make_unique<CCharEntity>();
    auto*                        PChar      = charEntity.get();
    PChar->id                               = charId;

    LoadFromCharsSQL(PChar);
    LoadFromCharSpellsSQL(PChar);
    LoadFromCharProfileSQL(PChar);

    roeutils::onCharLoad(PChar);

    LoadFromCharStorageSQL(PChar);
    LoadFromCharLookSQL(PChar);
    LoadFromCharStyleSQL(PChar);
    LoadFromCharJobsSQL(PChar);

    const auto charExp   = LoadFromCharExpSQL(PChar);
    const auto charStats = LoadFromCharStatsSQL(PChar);

    db::preparedStmt("UPDATE char_stats SET zoning = 0 WHERE charid = ? LIMIT 1", PChar->id);

    PChar->arrivedByZoning = charStats.zoning == 1;

    if (charStats.zoning == 2)
    {
        ShowDebug("Player <%s> logging in to zone <%u>", PChar->name.c_str(), PChar->getZone());

        // Set this value so we can not process some effects until the player is fully in-game.
        // This is cleared in the player global, onGameIn function.
        PChar->SetLocalVar("gameLogin", 1);
    }

    PChar->SetMLevel(PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())]);
    PChar->SetSLevel(PChar->jobs.job[static_cast<uint8>(PChar->GetSJob())]);

    LoadFromCharRecastSQL(PChar);
    LoadFromCharSkillsSQL(PChar);
    LoadFromCharUnlocksSQL(PChar);

    PChar->PMeritPoints = std::make_unique<CMeritPoints>(PChar);
    PChar->PMeritPoints->SetMeritPoints(charExp.meritPoints);
    PChar->PMeritPoints->SetLimitPoints(charExp.limitPoints);
    PChar->PJobPoints = std::make_unique<CJobPoints>(PChar);

    LoadFromCharPetSQL(PChar);
    LoadFromCharFlagsSQL(PChar);

    monstrosity::TryPopulateMonstrosityData(PChar);

    charutils::LoadInventory(PChar);

    CalculateStats(PChar);
    jobpointutils::RefreshGiftMods(PChar);

    // This must come after refreshing gift modifiers, but before loading job traits.
    blueutils::LoadSetSpells(PChar);

    BuildingCharSkillsTable(PChar);
    BuildingCharAbilityTable(PChar);
    BuildingCharTraitsTable(PChar);

    // Order matters as this uses merits and JP gifts.
    puppetutils::LoadAutomaton(PChar);

    PChar->animation = [&]
    {
        if (charStats.hp == 0)
        {
            return xi::Animation::Death;
        }

        return xi::Animation::None;
    }();

    PChar->StatusEffectContainer->LoadStatusEffects();

    charutils::LoadEquip(PChar);
    charutils::EmptyRecycleBin(PChar);

    const bool canRestore = zoneutils::IsResidentialArea(PChar) && charStats.hp > 0;

    PChar->health.hp = [&]() -> int32
    {
        if (canRestore)
        {
            return PChar->GetMaxHP();
        }

        return charStats.hp;
    }();

    PChar->health.mp = [&]() -> int32
    {
        if (canRestore)
        {
            return PChar->GetMaxMP();
        }

        return charStats.mp;
    }();

    PChar->UpdateHealth();

    PChar->status = xi::Status::Disappear;

    return charEntity;
}

void LoadFromCharSpellsSQL(CCharEntity* PChar)
{
    TracyZoneScoped;

    // disable all spells
    PChar->m_SpellList.reset();

    const auto rset = db::preparedStmt("SELECT spellid FROM char_spells WHERE charid = ?", PChar->id);
    if (rset && rset->rowsCount())
    {
        while (rset->next())
        {
            const auto spellId = rset->get<uint16>("spellid");
            auto*      PSpell  = spell::GetSpell(static_cast<xi::Spell>(spellId));
            if (PSpell != nullptr && luautils::IsContentEnabled(PSpell->getContent()))
            {
                PChar->m_SpellList.set(spellId);
            }
        }
    }

    // Handle trust spells that are enabled via settings.
    bool hasTrustPermit =
        charutils::hasKeyItem(PChar, xi::KeyItem::WindurstTrustPermit) ||
        charutils::hasKeyItem(PChar, xi::KeyItem::BastokTrustPermit) ||
        charutils::hasKeyItem(PChar, xi::KeyItem::SanDoriaTrustPermit);

    if (hasTrustPermit)
    {
        static const HashMap<uint8, uint16> trustSpells = {
            { 1, 1002 }, // Cornelia
            { 2, 1003 }, // Matsui-P
        }; // This can be expanded if more trust spells are added as settings options.

        uint8 trustSetting = settings::get<uint8>("main.ENABLE_LIMITED_TIME_TRUST");

        auto it = trustSpells.find(trustSetting);
        if (it != trustSpells.end())
        {
            PChar->m_SpellList.set(it->second);
        }
    }
}

/************************************************************************
 *                                                                       *
 *  Download Character inventory                                         *
 *                                                                       *
 ************************************************************************/

void LoadInventory(CCharEntity* PChar)
{
    TracyZoneScoped;

    auto rset = db::preparedStmt("SELECT "
                                 "itemid, "
                                 "location, "
                                 "slot, "
                                 "quantity, "
                                 "bazaar, "
                                 "signature, "
                                 "extra "
                                 "FROM char_inventory "
                                 "WHERE charid = ? "
                                 "ORDER BY FIELD(location,0,1,9,2,3,4,5,6,7,8,10,11,12)",
                                 PChar->id);
    if (rset && rset->rowsCount())
    {
        while (rset->next())
        {
            auto PItem = xi::items::spawn(rset->get<uint16>("itemid"));
            if (PItem != nullptr)
            {
                PItem->setLocationID(rset->get<uint8>("location"));
                PItem->setSlotID(rset->get<uint8>("slot"));
                PItem->setQuantity(rset->get<uint32>("quantity"));
                PItem->setCharPrice(rset->get<uint32>("bazaar"));

                db::extractFromBlob(rset, "extra", PItem->m_extra);

                if (PItem->getCharPrice() != 0 && !xi::items::mark(PItem.get(), xi::ItemState::Bazaar))
                {
                    ShowWarningFmt("LoadInventory: could not mark bazaar item {} for {}, taking it off display", PItem->getID(), PChar->getName());

                    // price and state have to agree, or the item is listed with nothing guarding it
                    PItem->setCharPrice(0);
                }

                if (PItem->isType(ITEM_LINKSHELL))
                {
                    auto* PLink = static_cast<CItemLinkshell*>(PItem.get());
                    if (PLink->GetLSType() == 0)
                    {
                        PLink->SetLSType((LSTYPE)(PItem->getID() - 0x200));
                    }
                    PItem->setSignature(rset->get<std::string>("signature"));
                }
                else if (PItem->hasFlag(xi::ItemFlag::Inscribable))
                {
                    PItem->setSignature(rset->get<std::string>("signature"));
                }

                if (auto* PItemUsable = dynamic_cast<CItemUsable*>(PItem.get()))
                {
                    uint32 useTime = 0;
                    std::memcpy(&useTime, PItemUsable->m_extra + 0x04, sizeof(useTime));
                    if (useTime != 0)
                    {
                        PItemUsable->setLastUseTime(timer::now() - std::chrono::seconds(earth_time::vanadiel_timestamp() - useTime));
                    }
                }

                if (PItem->isType(ITEM_FURNISHING) && (PItem->getLocationID() == static_cast<uint8>(xi::Container::MogSafe) || PItem->getLocationID() == static_cast<uint8>(xi::Container::MogSafe2)))
                {
                    auto* PFurnishing = static_cast<CItemFurnishing*>(PItem.get());
                    if (PFurnishing->isInstalled())
                    {
                        if (xi::items::mark(PFurnishing, xi::ItemState::PlacedFurniture))
                        {
                            PChar->getStorage(xi::Container::Storage)->AddBuff(PFurnishing->getStorage());
                        }
                        else
                        {
                            ShowWarningFmt("LoadInventory: could not mark installed furnishing {} for {}, uninstalling it", PFurnishing->getID(), PChar->getName());
                            PFurnishing->setInstalled(false);
                        }
                    }
                }
                const uint8 locID  = PItem->getLocationID();
                const uint8 slotID = PItem->getSlotID();
                PChar->getStorage(static_cast<xi::Container>(locID))->InsertItem(std::move(PItem), slotID);
            }
        }
    }

    // apply augments
    // loop over each container
    for (uint8 i = 0; i < MAX_CONTAINER_ID; ++i)
    {
        CItemContainer* PItemContainer = PChar->getStorage(static_cast<xi::Container>(i));

        if (PItemContainer != nullptr)
        {
            // now find each item in the container
            for (uint8 y = 0; y < MAX_CONTAINER_SIZE; ++y)
            {
                CItem* PItem = PItemContainer->GetItem(y);

                // check if the item is valid and can have an augment applied to it
                if (PItem != nullptr && ((PItem->isType(ITEM_EQUIPMENT) || PItem->isType(ITEM_WEAPON)) && !PItem->isSubType(ITEM_CHARGED)))
                {
                    // check if there are any valid augments to be applied to the item
                    for (uint8 j = 0; j < 4; ++j)
                    {
                        // found a match, apply the augment
                        if (static_cast<CItemEquipment*>(PItem)->getAugment(j) != 0)
                        {
                            static_cast<CItemEquipment*>(PItem)->ApplyAugment(j);
                        }
                    }
                }
            }
        }
    }
}

void LoadEquip(CCharEntity* PChar)
{
    TracyZoneScoped;

    auto rset = db::preparedStmt("SELECT "
                                 "slotid,"
                                 "equipslotid,"
                                 "containerid "
                                 "FROM char_equip "
                                 "WHERE charid = ?",
                                 PChar->id);
    if (rset)
    {
        // equipSlotData[equipSlotId] = { slotId, containerId }
        std::map<uint8, std::pair<uint8, xi::Container>> equipSlotData;

        // NOTE: This data is stored in the above map since if the item has an augment, another db
        // query will occur, which will destroy the current query results.
        while (rset->next())
        {
            uint8      equipSlotId     = rset->get<uint8>("equipslotid");
            uint8      slotId          = rset->get<uint8>("slotid");
            const auto containerId     = static_cast<xi::Container>(rset->get<uint8>("containerid"));
            equipSlotData[equipSlotId] = { slotId, containerId };
        }

        CItemLinkshell* PLinkshell1   = nullptr;
        CItemLinkshell* PLinkshell2   = nullptr;
        bool            hasMainWeapon = false;

        for (const auto& [equipSlotId, inventoryLoc] : equipSlotData)
        {
            if (equipSlotId < 16)
            {
                if (equipSlotId == SLOT_MAIN)
                {
                    hasMainWeapon = true;
                }

                EquipItem(PChar, inventoryLoc.first, equipSlotId, inventoryLoc.second);
            }
            else
            {
                CItem* PItem = PChar->getStorage(inventoryLoc.second)->GetItem(inventoryLoc.first);

                if ((PItem != nullptr) && PItem->isType(ITEM_LINKSHELL))
                {
                    if (!PChar->bindEquip(equipSlotId, PItem))
                    {
                        continue;
                    }

                    if (equipSlotId == SLOT_LINK1)
                    {
                        PLinkshell1 = static_cast<CItemLinkshell*>(PItem);
                    }
                    else if (equipSlotId == SLOT_LINK2)
                    {
                        PLinkshell2 = static_cast<CItemLinkshell*>(PItem);
                    }
                }
            }
        }

        // If no weapon is equipped, equip the appropriate unarmed weapon item
        if (!hasMainWeapon)
        {
            CheckUnarmedWeapon(PChar);
        }

        if (PLinkshell1)
        {
            rset = db::preparedStmt("SELECT broken FROM linkshells WHERE linkshellid = ? LIMIT 1", PLinkshell1->GetLSID());
            if (PLinkshell1->GetLSType() == LSTYPE_BROKEN || (rset && rset->rowsCount() && rset->next() && rset->get<uint32>("broken") == 1))
            { // if the linkshell has been broken, unequip
                uint8 SlotID     = PLinkshell1->getSlotID();
                uint8 LocationID = PLinkshell1->getLocationID();
                PChar->clearEquip(SLOT_LINK1);
                db::preparedStmt("DELETE FROM char_equip WHERE charid = ? AND slotid = ? AND containerid = ? LIMIT 1",
                                 PChar->id,
                                 SlotID,
                                 LocationID);
            }
            else
            {
                linkshell::AddOnlineMember(PChar, PLinkshell1, 1);
            }
        }

        if (PLinkshell2)
        {
            rset = db::preparedStmt("SELECT broken FROM linkshells WHERE linkshellid = ? LIMIT 1", PLinkshell2->GetLSID());
            if (PLinkshell2->GetLSType() == LSTYPE_BROKEN || (rset && rset->rowsCount() && rset->next() && rset->get<uint32>("broken") == 1))
            { // if the linkshell has been broken, unequip
                uint8 SlotID     = PLinkshell2->getSlotID();
                uint8 LocationID = PLinkshell2->getLocationID();
                PChar->clearEquip(SLOT_LINK2);
                db::preparedStmt("DELETE FROM char_equip WHERE charid = ? AND slotid = ? AND containerid = ? LIMIT 1",
                                 PChar->id,
                                 SlotID,
                                 LocationID);
            }
            else
            {
                linkshell::AddOnlineMember(PChar, PLinkshell2, 2);
            }
        }
    }
    else
    {
        ShowError("Loading error from char_equip");
    }

    // Fill in the unarmed psuedo-weapons if no item was equipped
    if (PChar->m_Weapons[SLOT_MAIN] == nullptr)
    {
        CheckUnarmedWeapon(PChar);
    }
}

/************************************************************************
 *                                                                       *
 *  Send lists of current / completed quests and missions.               *
 *                                                                       *
 ************************************************************************/

// Only race sets the hitbox, not model size.
void SetRaceHitbox(CCharEntity* PChar)
{
    PChar->modelHitboxSize = [&]
    {
        switch (static_cast<CharRace>(PChar->look.race))
        {
            case CharRace::TarutaruMale:
            case CharRace::TarutaruFemale:
                return 3.0f / 10.0f;
            case CharRace::Galka:
                return 8.0f / 10.0f;
            default:
                return 4.0f / 10.0f;
        }
    }();
}

void SendQuestMissionLog(CCharEntity* PChar)
{
    // Actual verified retail order.
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::Sandoria);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::Bastok);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::Windurst);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::Jeuno);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::OtherAreas);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::Outlands);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::AhtUrhgan);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::CrystalWar);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::Sandoria);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::Bastok);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::Windurst);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::Jeuno);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::OtherAreas);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::Outlands);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::AhtUrhgan);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::CrystalWar);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, MissionComplete::Nations);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, MissionComplete::ToAU_WoTG);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, MissionComplete::Campaign1);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, MissionComplete::Campaign2);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::Abyssea);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::Abyssea);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::Adoulin);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::Adoulin);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::Coalition);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::Coalition);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::MISSION>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_MISSION::TVR>(PChar);
}

void SendPartialMissionLog(CCharEntity* PChar, const MissionLog log, const bool completed)
{
    switch (log)
    {
        case MissionLog::Sandoria:
        case MissionLog::Bastok:
        case MissionLog::Windurst:
        case MissionLog::Zilart:
        {
            completed ? PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, MissionComplete::Nations)
                      : PChar->pushPacket<GP_SERV_COMMAND_MISSION::MISSION>(PChar);
            break;
        }
        case MissionLog::ToAU:
        case MissionLog::WoTG:
        {
            completed ? PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, MissionComplete::ToAU_WoTG)
                      : PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::AhtUrhgan);
            break;
        }
        case MissionLog::Assault:
        {
            completed ? PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::AhtUrhgan)
                      : PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::AhtUrhgan);
            break;
        }
        case MissionLog::Campaign:
        {
            if (completed)
            {
                PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, MissionComplete::Campaign1);
                PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, MissionComplete::Campaign2);
            }
            else
            {
                // Not a typo...
                PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::AhtUrhgan);
            }
            break;
        }
        case MissionLog::CoP:
        case MissionLog::ACP:
        case MissionLog::AMK:
        case MissionLog::ASA:
        case MissionLog::SoA:
        case MissionLog::RoV:
        {
            // These expansions store both completed and in-progress in the same structure
            PChar->pushPacket<GP_SERV_COMMAND_MISSION::MISSION>(PChar);
            break;
        }
    }
}

void SendPartialQuestLog(CCharEntity* PChar, const xi::QuestLog log, const bool completed)
{
    switch (log)
    {
        case xi::QuestLog::Sandoria:
        {
            completed ? PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::Sandoria)
                      : PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::Sandoria);
            break;
        }
        case xi::QuestLog::Bastok:
        {
            completed ? PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::Bastok)
                      : PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::Bastok);
            break;
        }
        case xi::QuestLog::Windurst:
        {
            completed ? PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::Windurst)
                      : PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::Windurst);
            break;
        }
        case xi::QuestLog::Jeuno:
        {
            completed ? PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::Jeuno)
                      : PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::Jeuno);
            break;
        }
        case xi::QuestLog::OtherAreas:
        {
            completed ? PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::OtherAreas)
                      : PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::OtherAreas);
            break;
        }
        case xi::QuestLog::Outlands:
        {
            completed ? PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::Outlands)
                      : PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::Outlands);
            break;
        }
        case xi::QuestLog::AhtUrhgan:
        {
            completed ? PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::AhtUrhgan)
                      : PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::AhtUrhgan);
            break;
        }
        case xi::QuestLog::CrystalWar:
        {
            completed ? PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::CrystalWar)
                      : PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::CrystalWar);
            break;
        }
        case xi::QuestLog::Abyssea:
        {
            completed ? PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::Abyssea)
                      : PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::Abyssea);
            break;
        }
        case xi::QuestLog::Adoulin:
        {
            completed ? PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::Adoulin)
                      : PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::Adoulin);
            break;
        }
        case xi::QuestLog::Coalition:
        {
            completed ? PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestComplete::Coalition)
                      : PChar->pushPacket<GP_SERV_COMMAND_MISSION::OTHER>(PChar, QuestOffer::Coalition);
            break;
        }
        case xi::QuestLog::None:
        {
            break;
        }
    }
}

void SendRecordsOfEminenceLog(CCharEntity* PChar)
{
    // Send spark updates
    PChar->pushPacket<GP_SERV_COMMAND_UNITY>(PChar);

    if (settings::get<bool>("main.ENABLE_ROE"))
    {
        // Current RoE quests
        PChar->pushPacket<GP_SERV_COMMAND_ROE_ACTIVELOG>(PChar);

        // Players logging in to a new timed record get one-time message
        if (PChar->m_eminenceCache.notifyTimedRecord)
        {
            PChar->m_eminenceCache.notifyTimedRecord = false;
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, roeutils::GetActiveTimedRecord(), 0, xi::MsgBasic::RoeTimed);
        }

        // 4-part Eminence Completion bitmap
        for (int i = 0; i < 4; i++)
        {
            PChar->pushPacket<GP_SERV_COMMAND_ROE_LOG>(PChar, i);
        }
    }
}

/************************************************************************
 *                                                                       *
 *  Send lists of character key items                                    *
 *                                                                       *
 ************************************************************************/

void SendKeyItems(CCharEntity* PChar)
{
    for (size_t table = 0; table < PChar->keys.tables.size(); table++)
    {
        PChar->pushPacket<GP_SERV_COMMAND_SCENARIOITEM>(PChar, static_cast<uint8>(table));
    }
}

/************************************************************************
 *                                                                       *
 *  Send the character all its inventory                                 *
 *                                                                       *
 ************************************************************************/

void SendInventory(CCharEntity* PChar)
{
    // Visitors get the owner's installed furniture instead of their own safes, compacted to slots 1..N of the same safe
    CCharEntity* PVisitedOwner = nullptr;
    if (PChar->inMogHouse(xi::MogHouse::Visiting))
    {
        PVisitedOwner = PChar->moghouse().host();
    }

    auto pushVisitedFurniture = [&](auto LocationID)
    {
        uint8 slotID         = 1;
        auto* PFurnitureSafe = PVisitedOwner->getStorage(LocationID);
        PFurnitureSafe->ForEachItem(
            [&](CItem* PItem)
            {
                if (PItem->isType(ITEM_FURNISHING) && static_cast<CItemFurnishing*>(PItem)->isInstalled())
                {
                    PChar->pushPacket<GP_SERV_COMMAND_ITEM_ATTR>(PItem, LocationID, slotID++);
                }
            });

        PChar->inventorySyncState().markSynced(LocationID);
        PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(LocationID, PChar);
    };

    auto pushContainer = [&](auto LocationID)
    {
        if (PVisitedOwner && (LocationID == xi::Container::MogSafe || LocationID == xi::Container::MogSafe2))
        {
            pushVisitedFurniture(LocationID);
            return;
        }

        CItemContainer* container = PChar->getStorage(LocationID);
        if (container == nullptr)
        {
            return;
        }

        uint8 size = container->GetSize();
        for (uint8 slotID = 0; slotID <= size; ++slotID)
        {
            CItem* PItem = PChar->getStorage(LocationID)->GetItem(slotID);
            if (PItem != nullptr)
            {
                PChar->pushPacket<GP_SERV_COMMAND_ITEM_ATTR>(PItem, LocationID, slotID);
            }
        }

        // Mark this container as synced and send ITEM_SAME with updated flags
        PChar->inventorySyncState().markSynced(LocationID);
        PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(LocationID, PChar);
    };

    // Send important items first
    // Note: it's possible that non-essential inventory items are sent in response to another packet

    // Container order based on retail capture
    for (auto&& containerID : { xi::Container::Inventory, xi::Container::MogSafe, xi::Container::MogSafe2, xi::Container::Storage, xi::Container::RecycleBin, xi::Container::Wardrobe, xi::Container::Wardrobe2, xi::Container::Wardrobe3, xi::Container::Wardrobe4, xi::Container::Wardrobe5, xi::Container::Wardrobe6, xi::Container::Wardrobe7, xi::Container::Wardrobe8, xi::Container::TempItems, xi::Container::MogLocker, xi::Container::MogSatchel, xi::Container::MogSack, xi::Container::MogCase })
    {
        pushContainer(containerID);
    }

    for (int32 i = 0; i < 16; ++i)
    {
        CItem* PItem = PChar->getEquip((SLOTTYPE)i);
        if (PItem != nullptr)
        {
            PChar->pushPacket<GP_SERV_COMMAND_ITEM_LIST>(PItem, ItemLockFlg::NoDrop);
        }
    }

    CItem* PItem = PChar->getLinkshell(SLOT_LINK1);
    if (const auto eloc1 = PChar->equipLocation(SLOT_LINK1); PItem != nullptr && eloc1)
    {
        PChar->pushPacket<GP_SERV_COMMAND_ITEM_ATTR>(PItem, *eloc1);
        PChar->pushPacket<GP_SERV_COMMAND_ITEM_LIST>(PItem, ItemLockFlg::Linkshell);
        PChar->pushPacket<GP_SERV_COMMAND_GROUP_COMLINK>(PChar, 1);
    }

    PItem = PChar->getLinkshell(SLOT_LINK2);
    if (const auto eloc2 = PChar->equipLocation(SLOT_LINK2); PItem != nullptr && eloc2)
    {
        PChar->pushPacket<GP_SERV_COMMAND_ITEM_ATTR>(PItem, *eloc2);
        PChar->pushPacket<GP_SERV_COMMAND_ITEM_LIST>(PItem, ItemLockFlg::Linkshell);
        PChar->pushPacket<GP_SERV_COMMAND_GROUP_COMLINK>(PChar, 2);
    }

    PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(PChar);
}

// Sends all 64 Unity ranking packets to the client (0x063 type 0x07)
// Packet sequence:
//   - PreviousWeek (resultSet 0x00): 32 packets (types 0x00-0x1F)
//   - CurrentWeek  (resultSet 0x01): 32 packets (types 0x00-0x1F)
// Client buffers all packets and marks data ready when complete.
// Sent on zone-in and when Unity menu is opened.
// TODO: Some of it needs further research to determine exact values.
void SendUnityPackets(CCharEntity* PChar)
{
    // Query database for unity system data
    const auto rset = db::preparedStmt("SELECT leader, members_current, points_current, members_prev, points_prev "
                                       "FROM unity_system");

    std::pair<int32, double> unity_current[11];
    std::pair<int32, double> unity_previous[11];

    FOR_DB_MULTIPLE_RESULTS(rset)
    {
        auto unity_leader = rset->get<int>("leader") - 1;
        if (unity_leader >= 0 && unity_leader < 11)
        {
            unity_current[unity_leader].first   = rset->get<int32>("members_current");
            unity_current[unity_leader].second  = rset->get<double>("points_current");
            unity_previous[unity_leader].first  = rset->get<int32>("members_prev");
            unity_previous[unity_leader].second = rset->get<double>("points_prev");
        }
    }

    // Previous week (full results)
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::BASE>(UNITY_RESULTSET::PreviousWeek, UNITY_DATATYPE::Base);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::MEMBERS>(UNITY_RESULTSET::PreviousWeek, unity_previous);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::POINTS>(UNITY_RESULTSET::PreviousWeek, unity_previous);
    // Types 0x03-0x0F (empty/flag packets)
    for (int i = 3; i < 0x10; i++)
    {
        PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::BASE>(UNITY_RESULTSET::PreviousWeek, static_cast<UNITY_DATATYPE>(i));
    }
    // Types 0x10-0x1F for PreviousWeek (mostly 0x0008 flags from retail captures)
    for (int i = 0x10; i < 0x20; i++)
    {
        PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::DATA>(UNITY_RESULTSET::PreviousWeek, i, 0x0008);
    }

    // Current week (partial results)
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::BASE>(UNITY_RESULTSET::CurrentWeek, UNITY_DATATYPE::Base);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::MEMBERS>(UNITY_RESULTSET::CurrentWeek, unity_current);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::POINTS>(UNITY_RESULTSET::CurrentWeek, unity_current);
    // Types 0x03-0x0F (empty/flag packets)
    for (int i = 3; i < 0x10; i++)
    {
        PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::BASE>(UNITY_RESULTSET::CurrentWeek, static_cast<UNITY_DATATYPE>(i));
    }
    // Types 0x10-0x1F for CurrentWeek with appropriate values
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::DATA>(UNITY_RESULTSET::CurrentWeek, 0x10, 0x2007);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::DATA>(UNITY_RESULTSET::CurrentWeek, 0x11, 0x2CC2);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::DATA>(UNITY_RESULTSET::CurrentWeek, 0x12, 0x6867); // ASCII 'gh'
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::DATA>(UNITY_RESULTSET::CurrentWeek, 0x13, 0x6E6F); // ASCII 'on'
    // Type 0x14: Personal ranking points (TODO: calculate from player's Unity contributions)
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::PERSONAL>(UNITY_RESULTSET::CurrentWeek, 0);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::DATA>(UNITY_RESULTSET::CurrentWeek, 0x15, 0x3605);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::DATA>(UNITY_RESULTSET::CurrentWeek, 0x16, 0x2007);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::DATA>(UNITY_RESULTSET::CurrentWeek, 0x17, 0x6C6C); // ASCII 'll'
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::DATA>(UNITY_RESULTSET::CurrentWeek, 0x18, 0x616E); // ASCII 'na'
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::DATA>(UNITY_RESULTSET::CurrentWeek, 0x19, 0x6767); // ASCII 'gg'
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::DATA>(UNITY_RESULTSET::CurrentWeek, 0x1A, 0x0000);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::DATA>(UNITY_RESULTSET::CurrentWeek, 0x1B, 0x2007);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::DATA>(UNITY_RESULTSET::CurrentWeek, 0x1C, 0x2007);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::DATA>(UNITY_RESULTSET::CurrentWeek, 0x1D, 0x0022);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::DATA>(UNITY_RESULTSET::CurrentWeek, 0x1E, 0x0004);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::UNITY::DATA>(UNITY_RESULTSET::CurrentWeek, 0x1F, 0x2007);
}

// Send relevant 0x044 packets for extended job information (BLU spells, Automaton, Monstrosity)
void SendExtendedJobPackets(CCharEntity* PChar)
{
    // A Monipulator is MON on both jobs, and retail describes each.
    if (PChar->m_PMonstrosity)
    {
        PChar->pushPacket<GP_SERV_COMMAND_EXTENDED_JOB::MON>(PChar, GP_SERV_COMMAND_EXTENDED_JOB::MON::IsSubJob::No);
        PChar->pushPacket<GP_SERV_COMMAND_EXTENDED_JOB::MON>(PChar, GP_SERV_COMMAND_EXTENDED_JOB::MON::IsSubJob::Yes);
    }
    else
    {
        switch (PChar->GetMJob())
        {
            case xi::Job::PUP:
            {
                PChar->pushPacket<GP_SERV_COMMAND_EXTENDED_JOB::PUP>(PChar, true);
                break;
            }
            case xi::Job::BLU:
            {
                PChar->pushPacket<GP_SERV_COMMAND_EXTENDED_JOB::BLU>(PChar, true);
                break;
            }
            default:
                // TODO: Retail actually sends a packet in this case but content is unknown/unused
                break;
        }

        switch (PChar->GetSJob())
        {
            case xi::Job::PUP:
            {
                PChar->pushPacket<GP_SERV_COMMAND_EXTENDED_JOB::PUP>(PChar, false);
                break;
            }
            case xi::Job::BLU:
            {
                PChar->pushPacket<GP_SERV_COMMAND_EXTENDED_JOB::BLU>(PChar, false);
                break;
            }
            default:
                // TODO: Retail actually sends a packet in this case but content is unknown/unused
                break;
        }
    }
}

// Server sends a specific set of packets when certain player information change.
void SendLocalPlayerPackets(CCharEntity* PChar)
{
    PChar->pushPacket<GP_SERV_COMMAND_GROUP_ATTR>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_ABIL_RECAST>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MERITS>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY1>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::JOB_POINTS>(PChar);
}

/************************************************************************
 *                                                                       *
 *  Check the availability of the item from the character                *
 *                                                                       *
 ************************************************************************/

auto HasItem(CCharEntity* PChar, uint16 ItemID, IncludeRecycleBin includeRecycleBin) -> bool
{
    if (ItemID == 0)
    {
        return false;
    }
    for (uint8 LocID = 0; LocID < MAX_CONTAINER_ID; ++LocID)
    {
        if (!includeRecycleBin && LocID == static_cast<uint8>(xi::Container::RecycleBin))
        {
            continue;
        }

        if (PChar->getStorage(static_cast<xi::Container>(LocID))->SearchItem(ItemID) != ERROR_SLOTID)
        {
            return true;
        }
    }
    return false;
}

auto getItemCount(CCharEntity* PChar, uint16 ItemID) -> uint32
{
    if (ItemID == 0)
    {
        return 0;
    }

    uint32 itemCount = 0;
    for (uint8 LocID = 0; LocID < MAX_CONTAINER_ID; ++LocID)
    {
        CItemContainer* PItemContainer = PChar->getStorage(static_cast<xi::Container>(LocID));
        // clang-format off
            PItemContainer->ForEachItem([&ItemID, &itemCount](CItem* PItem)
            {
                if (PItem->getID() == ItemID)
                {
                    itemCount += PItem->getQuantity();
                }
            });
        // clang-format on
    }

    return itemCount;
}

void UpdateSubJob(CCharEntity* PChar)
{
    jobpointutils::RefreshGiftMods(PChar);
    charutils::BuildingCharSkillsTable(PChar);
    charutils::CalculateStats(PChar);
    charutils::CheckValidEquipment(PChar);
    PChar->PRecastContainer->ChangeJob();
    charutils::BuildingCharAbilityTable(PChar);
    charutils::BuildingCharTraitsTable(PChar);

    PChar->UpdateHealth();
    PChar->health.hp = PChar->GetMaxHP();
    PChar->health.mp = PChar->GetMaxMP();

    charutils::SaveCharStats(PChar);
    charutils::SaveCharJob(PChar, PChar->GetMJob());
    charutils::SaveCharExp(PChar, PChar->GetMJob());
    PChar->updatemask |= UPDATE_HP;

    PChar->pushPacket<GP_SERV_COMMAND_JOB_INFO>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_ABIL_RECAST>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
    PChar->pushPacket<CCharStatusPacket>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MERITS>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY1>(PChar);
    PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY2>(PChar);
    PChar->pushPacket<CCharSyncPacket>(PChar);
}

/************************************************************************
 *                                                                       *
 *  Move the object to the specified cells or the first empty            *
 *                                                                       *
 ************************************************************************/

auto MoveItem(CCharEntity* PChar, xi::Container LocationID, uint8 SlotID, uint8 NewSlotID) -> uint8
{
    CItemContainer* PItemContainer = PChar->getStorage(LocationID);

    if (PItemContainer->GetFreeSlotsCount() == 0)
    {
        ShowError("charutils::MoveItem: item can't be moved");
        return ERROR_SLOTID;
    }

    if (NewSlotID != ERROR_SLOTID && PItemContainer->GetItem(NewSlotID) != nullptr)
    {
        ShowError("charutils::MoveItem: item can't be moved");
        return ERROR_SLOTID;
    }

    auto PMoving = PItemContainer->RemoveItem(SlotID);
    if (PMoving == nullptr)
    {
        ShowError("charutils::MoveItem: item can't be moved");
        return ERROR_SLOTID;
    }

    NewSlotID = (NewSlotID == ERROR_SLOTID)
                    ? PItemContainer->InsertItem(std::move(PMoving))
                    : PItemContainer->InsertItem(std::move(PMoving), NewSlotID);

    if (NewSlotID == ERROR_SLOTID)
    {
        ShowError("charutils::MoveItem: item can't be moved");
        return ERROR_SLOTID;
    }

    const auto rset = db::preparedStmt("UPDATE char_inventory "
                                       "SET slot = ? "
                                       "WHERE charid = ? AND location = ? AND slot = ? LIMIT 1",
                                       NewSlotID,
                                       PChar->id,
                                       LocationID,
                                       SlotID);

    if (!rset || !rset->rowsAffected())
    {
        PItemContainer->MoveItemTo(NewSlotID, *PItemContainer, SlotID);
        ShowError("charutils::MoveItem: item can't be moved");
        return ERROR_SLOTID;
    }

    PChar->pushPacket<GP_SERV_COMMAND_ITEM_ATTR>(nullptr, LocationID, SlotID, PItemContainer->GetItem(NewSlotID));
    PChar->pushPacket<GP_SERV_COMMAND_ITEM_ATTR>(PItemContainer->GetItem(NewSlotID), LocationID, NewSlotID);
    return NewSlotID;
}

void DropItem(CCharEntity* PChar, xi::Container container, uint8 slotID, int32 quantity, uint16 ItemID)
{
    auto transaction = ItemClaimTransaction::start(PChar);
    if (!transaction || !transaction->take(container, slotID, static_cast<uint32>(quantity)) || !transaction->commit())
    {
        return;
    }

    ShowInfo("Player %s DROPPING itemID: %s (%u) quantity: %u", PChar->getName(), xi::items::lookup(ItemID)->getName(), ItemID, quantity);
    PChar->pushPacket<GP_SERV_COMMAND_MESSAGE>(nullptr, ItemID, quantity, MsgStd::ThrowAway);
    PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(PChar);
}

/************************************************************************
 *                                                                       *
 *  Remove equipped item from character without updating the external    *
 *  species (used as an auxiliary function in a bundle with others)      *
 *                                                                       *
 ************************************************************************/

void UnequipItem(CCharEntity* PChar, uint8 equipSlotID, Recalculate recalculate, bool isDelevel /* = false */)
{
    if (PChar == nullptr)
    {
        ShowWarning("PChar was null.");
        return;
    }

    if (equipSlotID > 15)
    {
        ShowWarning("Invalid slot ID. Must be between 0 and 15.");
        return;
    }

    CItem* PItem = PChar->getEquip((SLOTTYPE)equipSlotID);

    if ((PItem != nullptr) && PItem->isType(ITEM_EQUIPMENT))
    {
        // if removeSlotLookID is available it should be prioritized as it will encompass a larger set of slots
        auto removeSlotLookID = static_cast<CItemEquipment*>(PItem)->getRemoveSlotLookId();
        auto removeSlotID     = removeSlotLookID > 0 ? removeSlotLookID : static_cast<CItemEquipment*>(PItem)->getRemoveSlotId();

        // When unequipping an item, revert all associated look slots to either default or the item which is equipped
        for (auto i = 0u; i < sizeof(removeSlotID) * 8; ++i)
        {
            if (removeSlotID & (1 << i))
            {
                if (i >= SLOT_HEAD && i <= SLOT_FEET)
                {
                    int             itemLook     = 0;
                    CItemEquipment* equippedItem = PChar->getEquip((SLOTTYPE)i);
                    if (equippedItem)
                    {
                        itemLook = equippedItem->getModelId();
                    }

                    switch (i)
                    {
                        case SLOT_HEAD:
                            PChar->look.head = itemLook;
                            break;
                        case SLOT_BODY:
                            PChar->look.body = itemLook;
                            break;
                        case SLOT_HANDS:
                            PChar->look.hands = itemLook;
                            break;
                        case SLOT_LEGS:
                            PChar->look.legs = itemLook;
                            break;
                        case SLOT_FEET:
                            PChar->look.feet = itemLook;
                            break;
                    }
                }
            }
        }

        // todo: issues as item 0 reference is being handled as a real equipment piece
        //      thought to be source of nin bug
        PChar->clearEquip(equipSlotID);

        if (static_cast<CItemEquipment*>(PItem)->getScriptType() & SCRIPT_EQUIP)
        {
            PChar->m_EquipFlag = 0;
            for (uint8 i = 0; i < 16; ++i)
            {
                CItem* PSlotItem = PChar->getEquip(static_cast<SLOTTYPE>(i));

                if ((PSlotItem != nullptr) && PSlotItem->isType(ITEM_EQUIPMENT))
                {
                    PChar->m_EquipFlag |= (static_cast<CItemEquipment*>(PSlotItem))->getScriptType();
                }
            }
        }

        if (PItem->isSubType(ITEM_CHARGED))
        {
            PChar->PRecastContainer->Del(xi::RecastType::Item, static_cast<xi::Recast>(PItem->getSlotID() << 8 | PItem->getLocationID())); // Also remove item from the xi::Recast List no matter what bag its in
        }

        if (equipSlotID == SLOT_SUB)
        {
            // Removed sub item, if main hand is empty, then possibly eligible for H2H weapon
            if (!PChar->getEquip(SLOT_MAIN) || !PChar->getEquip(SLOT_MAIN)->isType(ITEM_EQUIPMENT))
            {
                CheckUnarmedWeapon(PChar);
            }
            PChar->m_dualWield = false;
        }
        PChar->delEquipModifiers(static_cast<CItemEquipment*>(PItem), isDelevel);
        PChar->PLatentEffectContainer->DelLatentEffects(static_cast<CItemEquipment*>(PItem)->getReqLvl(), equipSlotID);
        PChar->delPetModifiers(&static_cast<CItemEquipment*>(PItem)->petModList);

        switch (equipSlotID)
        {
            case SLOT_HEAD:
                PChar->look.head = 0;
                break;
            case SLOT_BODY:
                PChar->look.body = 0;
                break;
            case SLOT_HANDS:
                PChar->look.hands = 0;
                break;
            case SLOT_LEGS:
                PChar->look.legs = 0;
                break;
            case SLOT_FEET:
                PChar->look.feet = 0;
                break;
            case SLOT_SUB:
            {
                PChar->look.sub            = 0;
                PChar->m_Weapons[SLOT_SUB] = xi::items::unarmed(); // << equips "nothing" in the sub slot to prevent multi attack exploit
                PChar->health.tp           = 0;
                PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Aftermath);
                BuildingCharWeaponSkills(PChar);
                UpdateWeaponStyle(PChar, equipSlotID, nullptr);
            }
            break;
            case SLOT_AMMO:
            {
                if (!PChar->getEquip(SLOT_RANGED))
                {
                    PChar->look.ranged = 0;
                }
                PChar->m_Weapons[SLOT_AMMO] = nullptr;
                UpdateWeaponStyle(PChar, equipSlotID, nullptr);
            }
            break;
            case SLOT_RANGED:
            {
                if (!PChar->getEquip(SLOT_RANGED))
                {
                    PChar->look.ranged = 0;
                }
                PChar->m_Weapons[SLOT_RANGED] = nullptr;

                // Instruments and Handbells being unequipped does not necessarily mean TP must be reset.
                // The incoming item (or lack of) decides it.
                const auto rangedSkill        = static_cast<CItemWeapon*>(PItem)->getSkillType();
                const bool isRangedInstrument = rangedSkill == xi::SkillType::StringInstrument || rangedSkill == xi::SkillType::WindInstrument || rangedSkill == xi::SkillType::Handbell;
                if (recalculate || !isRangedInstrument)
                {
                    PChar->health.tp = 0;
                    PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Aftermath);
                }
                BuildingCharWeaponSkills(PChar);
                UpdateWeaponStyle(PChar, equipSlotID, nullptr);
            }
            break;
            case SLOT_MAIN:
            {
                if (PItem->isType(ITEM_WEAPON))
                {
                    CItemEquipment* PSub = PChar->getEquip(SLOT_SUB);

                    if (static_cast<CItemWeapon*>(PItem)->getSkillType() == xi::SkillType::HandToHand || !PSub)
                    {
                        PChar->look.sub = 0;
                    }
                }

                // If main hand is empty, figure out which UnarmedItem to give the player.
                if (!PChar->getEquip(SLOT_MAIN) || !PChar->getEquip(SLOT_MAIN)->isType(ITEM_EQUIPMENT))
                {
                    CheckUnarmedWeapon(PChar);
                }

                PChar->health.tp = 0;
                PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Aftermath);
                BuildingCharWeaponSkills(PChar);
                UpdateWeaponStyle(PChar, equipSlotID, nullptr);
            }
            break;
        }

        luautils::OnItemUnequip(PChar, PItem);

        PChar->inventorySyncState().queueEquipChange(xi::Container::Inventory, 0, static_cast<SLOTTYPE>(equipSlotID), PItem, Equipping::No);

        PChar->setPersist(CharPersist::Equip | CharPersist::Look);

        if (recalculate)
        {
            charutils::BuildingCharSkillsTable(PChar);
            PChar->UpdateHealth();
            PChar->updatemask |= UPDATE_HP;
            PChar->updatemask |= UPDATE_LOOK;
        }

        // Racing silks change a personal chocobo's speed while worn; the client reads its own speed from 0x037.
        if (mountutils::isPersonalChocobo(PChar))
        {
            PChar->pushPacket<CCharStatusPacket>(PChar);
        }
    }
}

auto hasSlotEquipped(CCharEntity* PChar, uint8 equipSlotID) -> bool
{
    CItem* PItem = PChar->getEquip((SLOTTYPE)equipSlotID);
    return PItem != nullptr && PItem->isType(ITEM_EQUIPMENT);
}

void RemoveSub(CCharEntity* PChar)
{
    CItemEquipment* PItem = PChar->getEquip(SLOT_SUB);

    if (PItem != nullptr && PItem->isType(ITEM_EQUIPMENT))
    {
        UnequipItem(PChar, SLOT_SUB);
    }
}

/************************************************************************
 *                                                                       *
 *  Try to equip the subject in compliance with all conditions           *
 *                                                                       *
 ************************************************************************/

auto EquipArmor(CCharEntity* PChar, uint8 slotID, uint8 equipSlotID, xi::Container containerID) -> bool
{
    CItemEquipment* PItem = dynamic_cast<CItemEquipment*>(PChar->getStorage(containerID)->GetItem(slotID));

    if (PItem == nullptr)
    {
        ShowDebug("No item in inventory slot %u", slotID);
        return false;
    }

    if ((PChar->m_EquipBlock & (1 << equipSlotID)) || !(PItem->getJobs() & (1 << (static_cast<uint8>(PChar->GetMJob()) - 1))) ||
        (PItem->getSuperiorLevel() > PChar->getMod(xi::Mod::SUPERIOR_LEVEL)) ||
        (PItem->getReqLvl() > (settings::get<bool>("map.DISABLE_GEAR_SCALING") ? PChar->GetMLevel() : PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())])) ||
        !PItem->isEquippableByRace(PChar->look.race))
    {
        return false;
    }

    UnequipItem(PChar, equipSlotID, Recalculate::No);

    // When equipping PItem - Remove all equip in slots which are also restricted by PItem
    // e.g. Equipping a Black Cloak should remove head equipment
    if (PItem->getEquipSlotId() & (1 << equipSlotID))
    {
        auto removeSlotID = PItem->getRemoveSlotId();

        for (auto i = 0u; i < sizeof(removeSlotID) * 8; ++i)
        {
            if (removeSlotID & (1 << i))
            {
                UnequipItem(PChar, i, Recalculate::No);
                if (i >= SLOT_HEAD && i <= SLOT_FEET)
                {
                    switch (i)
                    {
                        case SLOT_HEAD:
                            PChar->look.head = PItem->getModelId();
                            break;
                        case SLOT_BODY:
                            PChar->look.body = PItem->getModelId();
                            break;
                        case SLOT_HANDS:
                            PChar->look.hands = PItem->getModelId();
                            break;
                        case SLOT_LEGS:
                            PChar->look.legs = PItem->getModelId();
                            break;
                        case SLOT_FEET:
                            PChar->look.feet = PItem->getModelId();
                            break;
                    }
                }
            }
        }

        // When equipping PItem into a slot - Remove equip in other slots which may have restricted equip in this slot
        // e.g. Equipping head equipment should result in the removal of an equipped Black Cloak
        for (uint8 i = 0; i < SLOT_BACK; ++i)
        {
            CItemEquipment* armor = PChar->getEquip((SLOTTYPE)i);
            if (armor && armor->isType(ITEM_EQUIPMENT) && armor->getRemoveSlotId() & PItem->getEquipSlotId())
            {
                UnequipItem(PChar, i, Recalculate::No);
            }
        }

        switch (equipSlotID)
        {
            case SLOT_MAIN:
            {
                if (PItem->isType(ITEM_WEAPON))
                {
                    switch (static_cast<CItemWeapon*>(PItem)->getSkillType())
                    {
                        case xi::SkillType::HandToHand:
                        case xi::SkillType::GreatSword:
                        case xi::SkillType::GreatAxe:
                        case xi::SkillType::Scythe:
                        case xi::SkillType::Polearm:
                        case xi::SkillType::GreatKatana:
                        case xi::SkillType::Staff:
                        {
                            CItemEquipment* sub = PChar->getEquip(SLOT_SUB);
                            if (sub != nullptr && sub->isType(ITEM_EQUIPMENT))
                            {
                                if (sub->isType(ITEM_WEAPON))
                                {
                                    CItemWeapon* PWeapon = static_cast<CItemWeapon*>(sub);
                                    if (PWeapon->getSkillType() != xi::SkillType::None || static_cast<CItemWeapon*>(PItem)->getSkillType() == xi::SkillType::HandToHand)
                                    {
                                        UnequipItem(PChar, SLOT_SUB, Recalculate::No);
                                    }
                                }
                                else
                                {
                                    UnequipItem(PChar, SLOT_SUB, Recalculate::No);
                                }
                            }
                            if (static_cast<CItemWeapon*>(PItem)->getSkillType() == xi::SkillType::HandToHand)
                            {
                                PChar->look.sub = PItem->getModelId() + 0x1000;
                            }
                        }
                        break;
                        default:
                        {
                            // one-handed main: keep a dual-wield weapon or shield, but drop a grip
                            auto*      PSubWeapon = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_SUB));
                            const bool subIsGrip  = PSubWeapon != nullptr && PSubWeapon->getSkillType() == xi::SkillType::None;
                            if (subIsGrip)
                            {
                                UnequipItem(PChar, SLOT_SUB, Recalculate::No);
                            }
                        }
                        break;
                    }
                    PChar->m_Weapons[SLOT_MAIN] = PItem;
                }
                PChar->look.main = PItem->getModelId();
                UpdateWeaponStyle(PChar, equipSlotID, static_cast<CItemWeapon*>(PItem));
            }
            break;
            case SLOT_SUB:
            {
                CItemWeapon* weapon = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_MAIN));
                // NULL weapon can be unarmed weapon that just got unequipped
                if (!weapon)
                {
                    if (PItem->IsShield())
                    {
                        PChar->look.sub = PItem->getModelId();
                        UpdateWeaponStyle(PChar, equipSlotID, PItem);
                        break;
                    }
                    else
                    {
                        return false;
                    }
                }
                else
                {
                    switch (weapon->getSkillType())
                    {
                        case xi::SkillType::HandToHand:
                        {
                            if (!PItem->isType(ITEM_WEAPON))
                            {
                                UnequipItem(PChar, SLOT_MAIN, Recalculate::No);
                            }
                            break;
                        }
                        case xi::SkillType::Dagger:
                        case xi::SkillType::Sword:
                        case xi::SkillType::Axe:
                        case xi::SkillType::Katana:
                        case xi::SkillType::Club:
                        {
                            CItemWeapon* PNewItemWeapon = dynamic_cast<CItemWeapon*>(PItem);
                            bool         isWeapon       = PItem->isType(ITEM_WEAPON);

                            if (isWeapon && (!charutils::hasTrait(PChar, xi::Trait::DualWield) || (PNewItemWeapon && PNewItemWeapon->getSkillType() == xi::SkillType::None)))
                            {
                                return false;
                            }
                            PChar->m_Weapons[SLOT_SUB] = PItem;
                            // only set m_dualWield if equipping a weapon (not for example a shield)
                            if (isWeapon)
                            {
                                PChar->m_dualWield = true;
                            }
                        }
                        break;
                        default:
                        {
                            if (!PItem->isType(ITEM_WEAPON))
                            {
                                UnequipItem(PChar, SLOT_MAIN, Recalculate::No);
                            }
                            else if (static_cast<CItemWeapon*>(PItem)->getSkillType() != xi::SkillType::None)
                            {
                                // allow Grips to be equipped
                                return false;
                            }
                        }
                    }
                }
                PChar->look.sub = PItem->getModelId();
                UpdateWeaponStyle(PChar, equipSlotID, PItem);
            }
            break;
            case SLOT_RANGED:
            {
                if (PItem->isType(ITEM_WEAPON))
                {
                    CItemWeapon* weapon = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_AMMO));
                    if (weapon)
                    {
                        // If the subtype of the ranged weapon is not compatible with the ammo, unequip it, except for Archery where Longbow and Shortbow both use arrows
                        if (static_cast<CItemWeapon*>(PItem)->getSkillType() != weapon->getSkillType() ||
                            (weapon->getSkillType() != xi::SkillType::Archery && static_cast<CItemWeapon*>(PItem)->getSubSkillType() != weapon->getSubSkillType()))
                        {
                            UnequipItem(PChar, SLOT_AMMO, Recalculate::No);
                        }
                    }
                    PChar->m_Weapons[SLOT_RANGED] = PItem;
                }
                PChar->look.ranged = PItem->getModelId();
                UpdateWeaponStyle(PChar, equipSlotID, PItem);
            }
            break;
            case SLOT_AMMO:
            {
                if (PItem->isType(ITEM_WEAPON))
                {
                    CItemWeapon* weapon = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_RANGED));
                    if (weapon)
                    {
                        // If the subtype of the ammo is not compatible with the ranged weapon, unequip it, except for Archery where Longbow and Shortbow both use arrows
                        if (static_cast<CItemWeapon*>(PItem)->getSkillType() != weapon->getSkillType() ||
                            (weapon->getSkillType() != xi::SkillType::Archery && static_cast<CItemWeapon*>(PItem)->getSubSkillType() != weapon->getSubSkillType()))
                        {
                            UnequipItem(PChar, SLOT_RANGED, Recalculate::No);
                        }
                    }
                    if (!PChar->getEquip(SLOT_RANGED))
                    {
                        PChar->look.ranged = PItem->getModelId();
                    }
                    PChar->m_Weapons[SLOT_AMMO] = PItem;
                    UpdateWeaponStyle(PChar, equipSlotID, PItem);
                }
            }
            break;
            case SLOT_HEAD:
            {
                PChar->look.head = PItem->getModelId();
            }
            break;
            case SLOT_BODY:
            {
                PChar->look.body = PItem->getModelId();
            }
            break;
            case SLOT_HANDS:
            {
                PChar->look.hands = PItem->getModelId();
            }
            break;
            case SLOT_LEGS:
            {
                PChar->look.legs = PItem->getModelId();
            }
            break;
            case SLOT_FEET:
            {
                PChar->look.feet = PItem->getModelId();
            }
            break;
        }

        if (!PChar->bindEquip(equipSlotID, PItem))
        {
            return false;
        }

        // Changed visible equipment
        if (equipSlotID >= SLOT_HEAD && equipSlotID <= SLOT_FEET)
        {
            UpdateRemovedSlotsLook(PChar);
        }
    }
    else
    {
        ShowWarning("Item %i is not equipable in equip slot %i", PItem->getID(), equipSlotID);
        return false;
    }
    return true;
}

auto canEquipItemOnAnyJob(CCharEntity* PChar, const CItemEquipment* PItem) -> bool
{
    if (PItem == nullptr)
    {
        return true;
    }

    for (uint8 i = 1; i < MAX_JOBTYPE; i++)
    {
        if (PItem->getJobs() & (1 << (i - 1)) && PItem->getReqLvl() <= PChar->jobs.job[i])
        {
            // TODO: Check for Su level for the player's job, and apply to the condition.
            return true;
        }
    }
    return false;
}

auto hasValidStyle(CCharEntity* PChar, const CItemEquipment* PItem, const CItemEquipment* AItem) -> bool
{
    if (AItem && PItem)
    {
        // Shield special case
        if (AItem->IsShield() && PItem->IsShield())
        {
            return HasItem(PChar, AItem->getID()) && canEquipItemOnAnyJob(PChar, AItem);
        }

        const auto* PWeapon = dynamic_cast<const CItemWeapon*>(PItem);
        const auto* AWeapon = dynamic_cast<const CItemWeapon*>(AItem);

        // Marvelous Cheer special case
        // It is not technically a Wind Instrument, but it can lockstyle one.
        if (PWeapon && AItem->getID() == MARVELOUS_CHEER && PWeapon->getSkillType() == xi::SkillType::WindInstrument)
        {
            return HasItem(PChar, AItem->getID());
        }

        if (PWeapon && AWeapon && PWeapon->getSkillType() == AWeapon->getSkillType())
        {
            return HasItem(PChar, AItem->getID()) && canEquipItemOnAnyJob(PChar, AItem);
        }
    }
    return false;
}

void SetStyleLock(CCharEntity* PChar, bool isStyleLocked)
{
    if (isStyleLocked)
    {
        for (uint8 i = 0; i < SLOT_LINK1; i++)
        {
            auto* PItem          = PChar->getEquip((SLOTTYPE)i);
            PChar->styleItems[i] = (PItem == nullptr) ? 0 : PItem->getID();
        }
        std::memcpy(&PChar->mainlook, &PChar->look, sizeof(PChar->look));
    }
    else
    {
        for (unsigned short& styleItem : PChar->styleItems)
        {
            styleItem = 0;
        }
    }

    if (PChar->getStyleLocked() != isStyleLocked)
    {
        PChar->pushPacket<GP_SERV_COMMAND_MESSAGE>(isStyleLocked ? MsgStd::StyleLockOn : MsgStd::StyleLockOff);
    }
    PChar->setStyleLocked(isStyleLocked);
}

void UpdateWeaponStyle(CCharEntity* PChar, uint8 equipSlotID, CItemEquipment* PItem)
{
    if (!PChar->getStyleLocked())
    {
        return;
    }

    const CItemEquipment* appearance      = xi::items::lookup<CItemEquipment>(PChar->styleItems[equipSlotID]);
    uint16                appearanceModel = 0;
    if (appearance)
    {
        appearanceModel = appearance->getModelId();
    }

    switch (equipSlotID)
    {
        case SLOT_MAIN:
            if (hasValidStyle(PChar, PItem, appearance))
            {
                PChar->mainlook.main = appearanceModel;
            }
            else
            {
                PChar->mainlook.main = PChar->look.main;
            }

            if (PItem == nullptr)
            {
                PChar->mainlook.sub = PChar->look.sub;
            }
            else
            {
                CItemWeapon* PWeapon = dynamic_cast<CItemWeapon*>(PItem);
                if (PWeapon)
                {
                    switch (PWeapon->getSkillType())
                    {
                        case xi::SkillType::HandToHand:
                            if (hasValidStyle(PChar, PItem, appearance))
                            {
                                PChar->mainlook.sub = appearanceModel + 0x1000;
                            }
                            else
                            {
                                PChar->mainlook.sub = PChar->look.sub;
                            }

                            break;
                        case xi::SkillType::GreatSword:
                        case xi::SkillType::GreatAxe:
                        case xi::SkillType::Scythe:
                        case xi::SkillType::Polearm:
                        case xi::SkillType::GreatKatana:
                        case xi::SkillType::Staff:
                            PChar->mainlook.sub = PChar->look.sub;
                            break;
                        default:
                            break;
                    }
                }
            }
            break;
        case SLOT_SUB:
            if (hasValidStyle(PChar, PItem, appearance))
            {
                PChar->mainlook.sub = appearanceModel;
            }
            else
            {
                PChar->mainlook.sub = PChar->look.sub;
            }
            break;
        case SLOT_RANGED:
            if (hasValidStyle(PChar, PItem, appearance))
            {
                PChar->mainlook.ranged = appearanceModel;
            }
            else
            {
                PChar->mainlook.ranged = PChar->look.ranged;
            }

            break;
        case SLOT_AMMO:
            if (!PChar->getEquip(SLOT_RANGED))
            {
                if (hasValidStyle(PChar, PItem, appearance))
                {
                    PChar->mainlook.ranged = appearanceModel;
                }
                else
                {
                    PChar->mainlook.ranged = PChar->look.ranged;
                }
            }

            break;
        default:
            break;
    }
}

void UpdateArmorStyle(CCharEntity* PChar, uint8 equipSlotID)
{
    if (!PChar->getStyleLocked())
    {
        return;
    }

    uint16                itemID          = PChar->styleItems[equipSlotID];
    const CItemEquipment* appearance      = xi::items::lookup<CItemEquipment>(itemID);
    uint16                appearanceModel = 0;

    if (appearance && HasItem(PChar, itemID))
    {
        appearanceModel = appearance->getModelId();
    }

    if (!canEquipItemOnAnyJob(PChar, appearance))
    {
        return;
    }

    switch (equipSlotID)
    {
        case SLOT_HEAD:
            PChar->mainlook.head = appearanceModel;
            break;
        case SLOT_BODY:
            PChar->mainlook.body = appearanceModel;
            break;
        case SLOT_HANDS:
            PChar->mainlook.hands = appearanceModel;
            break;
        case SLOT_LEGS:
            PChar->mainlook.legs = appearanceModel;
            break;
        case SLOT_FEET:
            PChar->mainlook.feet = appearanceModel;
            break;
    }
}

/// <summary>
/// Updates the Char's lockstyle look to account for gear that occupies multiple slots
/// This includes items like Black Cloak which restricts the equip AND look of headgear.
/// This also incluses items like Onca Suit which restricts equip and look of legs, but only look of hands and feet.
/// </summary>
/// <param name="PChar">Character to have Lockstyle look updated</param>
void UpdateRemovedSlotsLookForLockStyle(CCharEntity* PChar)
{
    if (!PChar || !PChar->getStyleLocked())
    {
        return;
    }

    auto items = PChar->styleItems;
    for (auto i = 0; i < 16; i++)
    {
        if (items[i] == 0)
        {
            continue;
        }

        const auto* PItem = xi::items::lookup<CItemEquipment>(items[i]);
        if (!PItem)
        {
            continue;
        }

        auto removeSlotID = PItem->getRemoveSlotLookId();
        // Some of the items don't have rslotlook set so we fall back on rslot to know which part to hide
        if (removeSlotID == 0)
        {
            removeSlotID = PItem->getRemoveSlotId();
        }
        if (removeSlotID > 0)
        {
            for (auto i = 4u; i <= 8u; i++)
            {
                if (removeSlotID & (1 << i))
                {
                    switch (i)
                    {
                        case SLOT_HEAD:
                            PChar->mainlook.head = PItem->getModelId();
                            break;
                        case SLOT_BODY:
                            PChar->mainlook.body = PItem->getModelId();
                            break;
                        case SLOT_HANDS:
                            PChar->mainlook.hands = PItem->getModelId();
                            break;
                        case SLOT_LEGS:
                            PChar->mainlook.legs = PItem->getModelId();
                            break;
                        case SLOT_FEET:
                            PChar->mainlook.feet = PItem->getModelId();
                            break;
                    }
                }
            }
        }
    }
}

/// <summary>
/// Updates the Char's look to account for gear that occupies multiple slots
/// This includes items like Black Cloak which restricts the equip AND look of headgear.
/// This also incluses items like Onca Suit which restricts equip and look of legs, but only look of hands and feet.
/// </summary>
/// <param name="PChar">Character to have look updated</param>
void UpdateRemovedSlotsLook(CCharEntity* PChar)
{
    if (!PChar)
    {
        return;
    }

    for (int i = SLOT_HEAD; i < SLOT_FEET; i++)
    {
        CItemEquipment* armor = PChar->getEquip((SLOTTYPE)i);
        if (armor && armor->isType(ITEM_EQUIPMENT) && armor->getRemoveSlotLookId())
        {
            auto removeSlotID = armor->getRemoveSlotLookId();
            for (int j = SLOT_HEAD; j <= SLOT_FEET; j++)
            {
                if (removeSlotID & (1 << j))
                {
                    switch (j)
                    {
                        case SLOT_HEAD:
                            PChar->look.head = armor->getModelId();
                            break;
                        case SLOT_BODY:
                            PChar->look.body = armor->getModelId();
                            break;
                        case SLOT_HANDS:
                            PChar->look.hands = armor->getModelId();
                            break;
                        case SLOT_LEGS:
                            PChar->look.legs = armor->getModelId();
                            break;
                        case SLOT_FEET:
                            PChar->look.feet = armor->getModelId();
                            break;
                    }
                }
            }
        }
    }
}

void AddItemToRecycleBin(CCharEntity* PChar, uint32 container, uint8 slotID, uint8 quantity)
{
    auto* RecycleBin     = PChar->getStorage(xi::Container::RecycleBin);
    auto* OtherContainer = PChar->getStorage(static_cast<xi::Container>(container));

    auto* PSrcItem = OtherContainer->GetItem(slotID);
    if (PSrcItem == nullptr)
    {
        return;
    }

    if (PSrcItem->isBusy())
    {
        ShowWarningFmt("AddItemToRecycleBin: refusing to move busy item {} (state={}, char={})",
                       PSrcItem->getID(),
                       magic_enum::enum_name(PSrcItem->state()),
                       PChar->getName());
        return;
    }

    const uint16 itemID   = PSrcItem->getID();
    const auto   itemName = PSrcItem->getName();

    if (RecycleBin->GetFreeSlotsCount() > 0)
    {
        const uint8 NewSlotID = OtherContainer->MoveItemTo(slotID, *RecycleBin);
        if (NewSlotID == ERROR_SLOTID)
        {
            return;
        }

        const auto rset = db::preparedStmt("UPDATE char_inventory SET location = ?, slot = ? WHERE charid = ? AND location = ? AND slot = ? LIMIT 1",
                                           xi::Container::RecycleBin,
                                           NewSlotID,
                                           PChar->id,
                                           container,
                                           slotID);
        if (!rset || !rset->rowsAffected())
        {
            RecycleBin->MoveItemTo(NewSlotID, *OtherContainer, slotID);
            return;
        }

        auto* PInserted = RecycleBin->GetItem(NewSlotID);
        PChar->pushPacket<GP_SERV_COMMAND_ITEM_ATTR>(nullptr, static_cast<xi::Container>(container), slotID);
        PChar->pushPacket<GP_SERV_COMMAND_ITEM_ATTR>(PInserted, xi::Container::RecycleBin, NewSlotID);
        PChar->pushPacket<GP_SERV_COMMAND_MESSAGE>(nullptr, itemID, quantity, MsgStd::ThrowAway);
        luautils::OnItemDrop(PChar, PInserted, IsRecycleBin::Yes);
    }
    else // Bin is full
    {
        // Evict recycle bin slot 1
        auto PEvictedItem = RecycleBin->RemoveItem(1);
        db::preparedStmt("DELETE FROM char_inventory WHERE charid = ? AND location = ? AND slot = ? LIMIT 1",
                         PChar->id,
                         xi::Container::RecycleBin,
                         1);

        if (PEvictedItem)
        {
            luautils::OnItemDrop(PChar, PEvictedItem.get());
        }

        // Slide slots 2..10 down to 1..9
        for (int i = 2; i <= 10; ++i)
        {
            if (RecycleBin->GetItem(i) == nullptr)
            {
                continue;
            }
            RecycleBin->MoveItemTo(i, *RecycleBin, i - 1);

            const auto rset = db::preparedStmt("UPDATE char_inventory SET location = ?, slot = ? WHERE charid = ? AND location = ? AND slot = ? LIMIT 1", xi::Container::RecycleBin, i - 1, PChar->id, xi::Container::RecycleBin, i);
            if (!rset || !rset->rowsAffected())
            {
                ShowError("Problem moving Recycle Bin items! (%s - %s)", PChar->getName(), itemName);
            }
        }

        // Move new item from source container into freed slot 10
        OtherContainer->MoveItemTo(slotID, *RecycleBin, 10);
        auto* PInserted = RecycleBin->GetItem(10);

        const auto rset = db::preparedStmt("UPDATE char_inventory SET location = ?, slot = ? WHERE charid = ? AND location = ? AND slot = ? LIMIT 1",
                                           xi::Container::RecycleBin,
                                           10,
                                           PChar->id,
                                           container,
                                           slotID);
        if (!rset || !rset->rowsAffected())
        {
            ShowError("Problem moving Recycle Bin items! (%s - %s)", PChar->getName(), itemName);
        }

        PChar->pushPacket<GP_SERV_COMMAND_ITEM_ATTR>(nullptr, static_cast<xi::Container>(container), slotID);
        for (int i = 1; i <= 10; ++i)
        {
            CItem* PUpdatedItem = RecycleBin->GetItem(i);
            PChar->pushPacket<GP_SERV_COMMAND_ITEM_ATTR>(PUpdatedItem, xi::Container::RecycleBin, i);
        }
        PChar->pushPacket<GP_SERV_COMMAND_MESSAGE>(nullptr, itemID, quantity, MsgStd::ThrowAway);
        luautils::OnItemDrop(PChar, PInserted, IsRecycleBin::Yes);
    }
    PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(PChar);
}

void EmptyRecycleBin(CCharEntity* PChar)
{
    TracyZoneScoped;

    CItemContainer* recycleBin = PChar->getStorage(xi::Container::RecycleBin);

    recycleBin->ForEachItem(
        [&](CItem* PItem)
        {
            luautils::OnItemDrop(PChar, PItem);
        });

    db::preparedStmt("DELETE FROM char_inventory WHERE charid = ? AND location = 17", PChar->id);
    recycleBin->Clear();
}

void SaveJobChangeGear(CCharEntity* PChar)
{
    if (PChar == nullptr)
    {
        return;
    }

    auto getEquipIdFromSlot = [](CCharEntity* PChar, SLOTTYPE slot) -> uint16
    {
        return (PChar->getEquip(slot) != nullptr) ? PChar->getEquip(slot)->getID() : 0;
    };

    uint16 main   = getEquipIdFromSlot(PChar, SLOT_MAIN);
    uint16 sub    = getEquipIdFromSlot(PChar, SLOT_SUB);
    uint16 ranged = getEquipIdFromSlot(PChar, SLOT_RANGED);
    uint16 ammo   = getEquipIdFromSlot(PChar, SLOT_AMMO);
    uint16 head   = getEquipIdFromSlot(PChar, SLOT_HEAD);
    uint16 body   = getEquipIdFromSlot(PChar, SLOT_BODY);
    uint16 hands  = getEquipIdFromSlot(PChar, SLOT_HANDS);
    uint16 legs   = getEquipIdFromSlot(PChar, SLOT_LEGS);
    uint16 feet   = getEquipIdFromSlot(PChar, SLOT_FEET);
    uint16 neck   = getEquipIdFromSlot(PChar, SLOT_NECK);
    uint16 waist  = getEquipIdFromSlot(PChar, SLOT_WAIST);
    uint16 ear1   = getEquipIdFromSlot(PChar, SLOT_EAR1);
    uint16 ear2   = getEquipIdFromSlot(PChar, SLOT_EAR2);
    uint16 ring1  = getEquipIdFromSlot(PChar, SLOT_RING1);
    uint16 ring2  = getEquipIdFromSlot(PChar, SLOT_RING2);
    uint16 back   = getEquipIdFromSlot(PChar, SLOT_BACK);

    db::preparedStmt(
        "INSERT INTO char_equip_saved SET "
        "charid = ?, "
        "jobid = ?, "
        "main = ?, "
        "sub = ?, "
        "ranged = ?, "
        "ammo = ?, "
        "head = ?, "
        "body = ?, "
        "hands = ?, "
        "legs = ?, "
        "feet = ?, "
        "neck = ?, "
        "waist = ?, "
        "ear1 = ?, "
        "ear2 = ?, "
        "ring1 = ?, "
        "ring2 = ?, "
        "back = ? "
        "ON DUPLICATE KEY UPDATE "
        "main = VALUES(main), "
        "sub = VALUES(sub), "
        "ranged = VALUES(ranged), "
        "ammo = VALUES(ammo), "
        "head = VALUES(head), "
        "body = VALUES(body), "
        "hands = VALUES(hands), "
        "legs = VALUES(legs), "
        "feet = VALUES(feet), "
        "neck = VALUES(neck), "
        "waist = VALUES(waist), "
        "ear1 = VALUES(ear1), "
        "ear2 = VALUES(ear2), "
        "ring1 = VALUES(ring1), "
        "ring2 = VALUES(ring2), "
        "back = VALUES(back)",
        PChar->id,
        PChar->GetMJob(),
        main,
        sub,
        ranged,
        ammo,
        head,
        body,
        hands,
        legs,
        feet,
        neck,
        waist,
        ear1,
        ear2,
        ring1,
        ring2,
        back);
}

void LoadJobChangeGear(CCharEntity* PChar)
{
    if (PChar == nullptr)
    {
        return;
    }

    const auto rset = db::preparedStmt("SELECT main, sub, ranged, ammo, head, body, hands, legs, feet, neck, waist, ear1, ear2, ring1, ring2, back "
                                       "FROM char_equip_saved AS equip "
                                       "WHERE charid = ? AND jobid = ? LIMIT 1",
                                       PChar->id,
                                       PChar->GetMJob());
    FOR_DB_SINGLE_RESULT(rset)
    {
        const std::vector<xi::Container> validContainers = { xi::Container::Inventory, xi::Container::Wardrobe, xi::Container::Wardrobe2, xi::Container::Wardrobe3, xi::Container::Wardrobe4, xi::Container::Wardrobe5, xi::Container::Wardrobe6, xi::Container::Wardrobe7, xi::Container::Wardrobe8 };

        for (uint8 equipSlot = SLOT_MAIN; equipSlot <= SLOT_BACK; equipSlot++)
        {
            const auto itemId = rset->get<uint16>(equipSlot);

            if (itemId > 0)
            {
                CItemEquipment* compareItem = nullptr;

                // Get item that theoretically could be equipped an adjacent slot
                if (equipSlot == SLOT_MAIN || equipSlot == SLOT_EAR1 || equipSlot == SLOT_RING1)
                {
                    // Check one item to the "right"
                    compareItem = PChar->getEquip(static_cast<SLOTTYPE>(equipSlot + 1));
                }
                else if (equipSlot == SLOT_SUB || equipSlot == SLOT_EAR2 || equipSlot == SLOT_RING2)
                {
                    // Check one item to the "left"
                    compareItem = PChar->getEquip(static_cast<SLOTTYPE>(equipSlot - 1));
                }

                for (const auto container : validContainers)
                {
                    auto* PContainer = PChar->getStorage(container);

                    const auto* PEquip = PContainer->FindItem(
                        [&](CItem* PItem)
                        {
                            // ensure this is the item we actually want from the db
                            // Validate that we're not trying to equip the same item to two different slots
                            return dynamic_cast<CItemEquipment*>(PItem) && PItem->getID() == itemId && PItem != compareItem;
                        });

                    if (PEquip)
                    {
                        charutils::EquipItem(PChar, PEquip->getSlotID(), equipSlot, container);
                        break;
                    }
                }
            }
        }
    }
}

void EquipItem(CCharEntity* PChar, uint8 slotID, uint8 equipSlotID, xi::Container containerID)
{
    if (PChar == nullptr || PChar->getStorage(containerID) == nullptr)
    {
        return;
    }

    CItemEquipment* PItem = dynamic_cast<CItemEquipment*>(PChar->getStorage(containerID)->GetItem(slotID));

    if (PItem && PItem == PChar->getEquip(static_cast<SLOTTYPE>(equipSlotID)))
    {
        return;
    }

    // slotID of zero = unequip
    if (slotID > 0)
    {
        // skip the rest of the function if we are trying to equip the same item to a different slot
        switch (static_cast<SLOTTYPE>(equipSlotID))
        {
            case SLOT_MAIN:
            {
                auto PSub = PChar->getEquip(SLOT_SUB);
                if (PItem == PSub)
                {
                    return;
                }
                break;
            }
            case SLOT_SUB:
            {
                auto PMain = PChar->getEquip(SLOT_MAIN);
                if (PItem == PMain)
                {
                    return;
                }
                break;
            }
            case SLOT_EAR1:
            {
                auto PEar2 = PChar->getEquip(SLOT_EAR2);
                if (PItem == PEar2)
                {
                    return;
                }
                break;
            }
            case SLOT_EAR2:
            {
                auto PEar1 = PChar->getEquip(SLOT_EAR1);
                if (PItem == PEar1)
                {
                    return;
                }
                break;
            }
            case SLOT_RING1:
            {
                auto PRing2 = PChar->getEquip(SLOT_RING2);
                if (PItem == PRing2)
                {
                    return;
                }
                break;
            }
            case SLOT_RING2:
            {
                auto PRing1 = PChar->getEquip(SLOT_RING1);
                if (PItem == PRing1)
                {
                    return;
                }
                break;
            }
            default:
                break;
        }
    }

    // if player attempts to change their ranged weapon during a ranged state then prevent equip
    // this prevents players from starting a RA with short delay x-bow and ending with high dmg longbow
    if (equipSlotID == SLOT_RANGED || (equipSlotID == SLOT_AMMO && !PChar->getEquip(SLOT_RANGED)))
    {
        if (PChar->PAI && PChar->PAI->IsCurrentState<CRangeState>())
        {
            return;
        }
    }

    if (equipSlotID == SLOT_MAIN || equipSlotID == SLOT_SUB || equipSlotID == SLOT_RANGED || equipSlotID == SLOT_AMMO)
    {
        if (PChar->PAI && PChar->PAI->IsCurrentState<CWeaponSkillState>())
        {
            return;
        }
    }

    if (equipSlotID == SLOT_SUB && PItem && !PItem->IsShield())
    {
        auto PItemWeapon = dynamic_cast<CItemWeapon*>(PItem);
        auto PMainItem   = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_MAIN));

        if (PItemWeapon && PItemWeapon->getSkillType() == xi::SkillType::None && (!PMainItem || !PMainItem->isTwoHanded()))
        {
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::Requires2HForGrip);
            return;
        }

        if (PItemWeapon && PItemWeapon->getSkillType() != xi::SkillType::None)
        {
            // Don't attempt to equip item in equip menu if you don't have dual wield trait (client sees BLU, THF, DNC, NIN, /DNC or /NIN etc as able to equip sub weapons even if sub is too low or no trait on BLU)
            if (!PChar->hasTrait(xi::Trait::DualWield))
            {
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, PItemWeapon->getID(), 0, xi::MsgBasic::NeedDualWield);
                return;
            }

            // Don't allow Dual Wield injections to offhand when you dont have a mainahdn (this was visual only)
            // Don't allow non-shields in offhand with no weapon
            if ((PMainItem && PMainItem->isTwoHanded()) || !PMainItem)
            {
                return;
            }
        }

        // Disallow everything but shields if you're using H2H
        // Equipping a shield will unequip the H2H weapon and you will go barefisted with a shield
        if (PMainItem && PMainItem->getSkillType() == xi::SkillType::HandToHand)
        {
            return;
        }
    }

    bool equipSucceeded = false;

    if (slotID == 0)
    {
        CItemEquipment* PSubItem = PChar->getEquip(SLOT_SUB);

        UnequipItem(PChar, equipSlotID);

        if (equipSlotID == 0 && PSubItem && !PSubItem->IsShield())
        {
            RemoveSub(PChar);
        }
    }
    else
    {
        if ((PItem != nullptr) && PItem->isType(ITEM_EQUIPMENT))
        {
            if (!PItem->isBusy() && EquipArmor(PChar, slotID, equipSlotID, containerID))
            {
                equipSucceeded = true;

                if (PItem->getScriptType() & SCRIPT_EQUIP)
                {
                    PChar->m_EquipFlag |= PItem->getScriptType();
                }

                if (PItem->isType(ITEM_USABLE) && ((CItemUsable*)PItem)->getCurrentCharges() != 0)
                {
                    PItem->setAssignTime(timer::now());
                    // add recast timer to Recast List from any bag
                    PChar->PRecastContainer->Add(xi::RecastType::Item, static_cast<xi::Recast>(slotID << 8 | static_cast<uint8>(containerID)), PItem->getReuseTime());

                    // Do not forget to update the timer when equipping the subject

                    PChar->pushPacket<GP_SERV_COMMAND_ITEM_ATTR>(PItem, containerID, slotID);
                }

                if (equipSlotID == SLOT_SUB)
                {
                    // If main hand is empty, check which UnarmedItem to use.
                    if (!PChar->getEquip(SLOT_MAIN) || !PChar->getEquip(SLOT_MAIN)->isType(ITEM_EQUIPMENT))
                    {
                        CheckUnarmedWeapon(PChar);
                    }
                }

                PChar->addEquipModifiers(PItem);
                PChar->PLatentEffectContainer->AddLatentEffects(PItem->latentList, PItem->getReqLvl(), equipSlotID);
                PChar->PLatentEffectContainer->CheckLatentsEquip(equipSlotID);
                PChar->addPetModifiers(&PItem->petModList);

                // Only call the lua onEquip if it's a valid equip - e.g. has passed EquipArmor and other checks above
                luautils::OnItemEquip(PChar, PItem);

                // queue look update on valid equip
                if (PItem != nullptr && PItem->isType(ITEM_EQUIPMENT))
                {
                    PChar->inventorySyncState().queueEquipChange(containerID, slotID, static_cast<SLOTTYPE>(equipSlotID), PItem, Equipping::Yes);
                }
            }
        }
    }

    if (equipSlotID == SLOT_MAIN || equipSlotID == SLOT_RANGED || equipSlotID == SLOT_SUB)
    {
        bool isRangedInstrument = false;

        // Instruments and Handbells swapping keeps TP.
        // The outgoing instruments should have saved the TP in UnequipItem before getting here.
        if (auto* PRangedInstrument = dynamic_cast<CItemWeapon*>(PChar->getEquip(static_cast<SLOTTYPE>(equipSlotID))); PRangedInstrument)
        {
            if (PRangedInstrument->getSkillType() == xi::SkillType::StringInstrument ||
                PRangedInstrument->getSkillType() == xi::SkillType::WindInstrument ||
                PRangedInstrument->getSkillType() == xi::SkillType::Handbell)
            {
                isRangedInstrument = true;
            }
        }

        if (equipSucceeded && !isRangedInstrument)
        {
            PChar->health.tp = 0;
            PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Aftermath);
        }

        if (!PChar->getEquip(SLOT_MAIN) || !PChar->getEquip(SLOT_MAIN)->isType(ITEM_EQUIPMENT) ||
            PChar->m_Weapons[SLOT_MAIN] == xi::items::unarmedH2H())
        {
            CheckUnarmedWeapon(PChar);
        }

        BuildingCharWeaponSkills(PChar);
    }

    charutils::BuildingCharSkillsTable(PChar);
    PChar->UpdateHealth();

    PChar->updatemask |= UPDATE_HP;
    PChar->updatemask |= UPDATE_LOOK;

    // Racing silks change a personal chocobo's speed while worn; the client reads its own speed from 0x037.
    if (mountutils::isPersonalChocobo(PChar))
    {
        PChar->pushPacket<CCharStatusPacket>(PChar);
    }

    PChar->setPersist(CharPersist::Equip | CharPersist::Look);
}

/************************************************************************
 *                                                                       *
 *  Check the feature of the character wearing the items equipped on it  *
 *                                                                       *
 ************************************************************************/

void CheckValidEquipment(CCharEntity* PChar, bool isDelevel /* = false */)
{
    CItemEquipment* PItem = nullptr;

    for (uint8 slotID = 0; slotID < 16; ++slotID)
    {
        PItem = PChar->getEquip((SLOTTYPE)slotID);
        if (PItem == nullptr || !PItem->isType(ITEM_EQUIPMENT))
        {
            continue;
        }

        if (PItem->getReqLvl() > (settings::get<bool>("map.DISABLE_GEAR_SCALING") ? PChar->GetMLevel() : PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())]))
        {
            UnequipItem(PChar, slotID, Recalculate::Yes, isDelevel);
            continue;
        }

        if (slotID == SLOT_SUB && !PItem->IsShield())
        {
            // Unequip if no main weapon or a non-grip subslot without DW
            if (!PChar->getEquip(SLOT_MAIN) || (!charutils::hasTrait(PChar, xi::Trait::DualWield) && !(static_cast<CItemWeapon*>(PItem)->getSkillType() == xi::SkillType::None)))
            {
                UnequipItem(PChar, SLOT_SUB, Recalculate::Yes, isDelevel);
                continue;
            }
        }

        if ((PItem->getJobs() & (1 << (static_cast<uint8>(PChar->GetMJob()) - 1))) && (PItem->getEquipSlotId() & (1 << slotID)))
        {
            continue;
        }

        UnequipItem(PChar, slotID, Recalculate::Yes, isDelevel);
    }
    // Unarmed H2H weapon check
    if (!PChar->getEquip(SLOT_MAIN) || !PChar->getEquip(SLOT_MAIN)->isType(ITEM_EQUIPMENT) || PChar->m_Weapons[SLOT_MAIN] == xi::items::unarmedH2H())
    {
        CheckUnarmedWeapon(PChar);
    }

    BuildingCharWeaponSkills(PChar);
}

void RemoveAllEquipment(CCharEntity* PChar)
{
    CItemEquipment* PItem = nullptr;

    for (uint8 slotID = 0; slotID < 16; ++slotID)
    {
        PItem = PChar->getEquip((SLOTTYPE)slotID);

        if ((PItem != nullptr) && PItem->isType(ITEM_EQUIPMENT))
        {
            UnequipItem(PChar, slotID);
        }
    }
    // Determines the UnarmedItem to use, since all slots are empty now.
    CheckUnarmedWeapon(PChar);

    BuildingCharWeaponSkills(PChar);
}

/************************************************************************
 *                                                                       *
 *  Load the Characters weapon skill list                                *
 *                                                                       *
 ************************************************************************/

void BuildingCharWeaponSkills(CCharEntity* PChar)
{
    std::memset(&PChar->m_WeaponSkills, 0, sizeof(PChar->m_WeaponSkills));

    CItemWeapon* PItem    = nullptr;
    int          main_ws  = 0;
    int          range_ws = 0;

    for (auto&& slot : { std::make_tuple(SLOT_MAIN, std::ref(main_ws)), std::make_tuple(SLOT_RANGED, std::ref(range_ws)) })
    {
        if (PChar->m_Weapons[std::get<0>(slot)])
        {
            PItem = dynamic_cast<CItemWeapon*>(PChar->m_Weapons[std::get<0>(slot)]);

            // As of writing, the only unlockable weapons are: wsnm, ksnm, nyzul vigil weapons
            if (PItem && (!PItem->isUnlockable() || PItem->isUnlocked()))
            {
                std::get<1>(slot) = battleutils::GetScaledItemModifier(PChar, PItem, xi::Mod::ADDS_WEAPONSKILL);
            }
        }
    }

    // add in melee ws
    PItem       = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_MAIN));
    uint8 skill = PItem ? static_cast<uint8>(PItem->getSkillType()) : (uint8)xi::SkillType::HandToHand;

    const auto& MeleeWeaponSkillList = battleutils::GetWeaponSkills(skill);
    for (auto&& PSkill : MeleeWeaponSkillList)
    {
        if (battleutils::CanUseWeaponskill(PChar, PSkill) || PSkill->getID() == main_ws)
        {
            addWeaponSkill(PChar, PSkill->getID());
        }
    }

    // add in ranged ws
    PItem = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_RANGED));
    if (PItem != nullptr && PItem->isType(ITEM_WEAPON) && PItem->getSkillType() != xi::SkillType::Throwing)
    {
        skill                             = PItem ? static_cast<uint8>(PItem->getSkillType()) : 0;
        const auto& RangedWeaponSkillList = battleutils::GetWeaponSkills(skill);
        for (auto&& PSkill : RangedWeaponSkillList)
        {
            if ((battleutils::CanUseWeaponskill(PChar, PSkill)) || PSkill->getID() == range_ws)
            {
                addWeaponSkill(PChar, PSkill->getID());
            }
        }
    }
}

void BuildingCharPetAbilityTable(CCharEntity* PChar, CPetEntity* PPet, uint32 PetID)
{
    if (PPet == nullptr || PChar == nullptr)
    {
        ShowWarning("PPet or PChar was null.");
        return;
    }

    std::memset(&PChar->m_PetCommands, 0, sizeof(PChar->m_PetCommands));

    if (PetID == 0)
    { // technically Fire Spirit but we're using this to null the abilities shown
        PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
        return;
    }

    if (PChar->GetMJob() == xi::Job::SMN || PChar->GetSJob() == xi::Job::SMN)
    {
        std::vector<CAbility*> AbilitiesList = ability::GetAbilities(xi::Job::SMN);

        for (auto PAbility : AbilitiesList)
        {
            if (PPet->GetMLevel() >= PAbility->getLevel() && ((PetID >= PETID_CARBUNCLE && PetID <= PETID_CAIT_SITH) || PetID == PETID_SIREN) && CheckAbilityAddtype(PChar, PAbility))
            {
                if (PetID == PETID_CARBUNCLE)
                {
                    if (PAbility->getID() >= ABILITY_HEALING_RUBY && PAbility->getID() <= ABILITY_SOOTHING_RUBY)
                    {
                        addPetAbility(PChar, PAbility->getID() - ABILITY_HEALING_RUBY);
                    }
                    else if (PAbility->getID() == ABILITY_PACIFYING_RUBY)
                    {
                        addPetAbility(PChar, 261);
                    }
                }
                else if (PetID >= PETID_FENRIR && PetID <= PETID_RAMUH)
                {
                    if (PAbility->getID() >= (ABILITY_HEALING_RUBY + ((PetID - 8) * 16)) && PAbility->getID() < (ABILITY_HEALING_RUBY + ((PetID - 7) * 16)))
                    {
                        addPetAbility(PChar, PAbility->getID() - ABILITY_HEALING_RUBY);
                    }
                }
                else if (PetID == PETID_DIABOLOS)
                {
                    if (PAbility->getID() >= ABILITY_CAMISADO && PAbility->getID() <= ABILITY_BLINDSIDE)
                    {
                        addPetAbility(PChar, PAbility->getID() - ABILITY_HEALING_RUBY);
                    }
                }
                else if (PetID == PETID_CAIT_SITH)
                {
                    if (PAbility->getID() > ABILITY_SOOTHING_RUBY && PAbility->getID() < ABILITY_MOONLIT_CHARGE)
                    {
                        addPetAbility(PChar, PAbility->getID() - ABILITY_HEALING_RUBY);
                    }
                }
                else if (PetID == PETID_SIREN)
                {
                    if (PAbility->getID() >= ABILITY_CLARSACH_CALL && PAbility->getID() <= ABILITY_HYSTERIC_ASSAULT)
                    {
                        uint16 sirenAbilltyPacketOffset = 0x1C0;
                        uint16 sirenAbilityPacketBit    = (PAbility->getID() - ABILITY_CLARSACH_CALL) + sirenAbilltyPacketOffset;
                        addPetAbility(PChar, sirenAbilityPacketBit);
                    }
                }
            }
        }
    }
    if (PPet->getPetType() == PET_TYPE::JUG_PET && !hasAbility(PChar, ABILITY_SIC) && PChar->GetMLevel() >= 25)
    {
        auto skillList{ battleutils::GetMobSkillList(PPet->m_MobSkillList) };
        for (auto&& abilityid : skillList)
        {
            addPetAbility(PChar, abilityid - ABILITY_HEALING_RUBY);
        }
    }

    PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
}

/************************************************************************
 *                                                                       *
 *  Collect the work table of the character's abilities.With zero level  *
 *  There must be 2H abilities .On this condition, sift them for SJOB    *
 *                                                                       *
 ************************************************************************/

void BuildingCharAbilityTable(CCharEntity* PChar)
{
    if (PChar == nullptr)
    {
        ShowWarning("charutils::BuildingCharAbilityTable() - PChar was null.");
        return;
    }

    std::memset(&PChar->m_Abilities, 0, sizeof(PChar->m_Abilities));

    const auto learn = [&](CAbility* PAbility)
    {
        addAbility(PChar, PAbility->getID());
        const auto* charge     = ability::GetCharge(PChar, static_cast<uint16>(PAbility->getRecastId()));
        auto        chargeTime = timer::duration{ 0s };
        auto        maxCharges = 0;
        if (charge)
        {
            chargeTime = charge->chargeTime - std::chrono::seconds(PChar->PMeritPoints->GetMeritValue(static_cast<xi::Merit>(charge->merit), PChar));
            maxCharges = charge->maxCharges;
        }
        if (charge || !PChar->PRecastContainer->Has(xi::RecastType::Ability, PAbility->getRecastId()))
        {
            PChar->PRecastContainer->Add(xi::RecastType::Ability, PAbility->getRecastId(), 0s, chargeTime, maxCharges);
        }
    };

    // A Monipulator learns its species' main job abilities except Provoke, none from its sub job, and Relinquish.
    if (PChar->m_PMonstrosity)
    {
        for (const auto job : { PChar->m_PMonstrosity->MainJob, xi::Job::MON })
        {
            for (auto* PAbility : ability::GetAbilities(job))
            {
                if (PAbility == nullptr)
                {
                    continue;
                }

                if (PChar->GetMLevel() < PAbility->getLevel())
                {
                    break;
                }

                if (PAbility->getID() < ABILITY_HEALING_RUBY && PAbility->getID() != ABILITY_PET_COMMANDS && PAbility->getID() != ABILITY_PROVOKE && CheckAbilityAddtype(PChar, PAbility))
                {
                    learn(PAbility);
                }
            }
        }

        return;
    }

    for (auto PAbility : ability::GetAbilities(PChar->GetMJob()))
    {
        if (PAbility == nullptr)
        {
            continue;
        }

        if (PChar->GetMLevel() >= PAbility->getLevel())
        {
            if (PAbility->getID() < ABILITY_HEALING_RUBY && PAbility->getID() != ABILITY_PET_COMMANDS && CheckAbilityAddtype(PChar, PAbility))
            {
                learn(PAbility);
            }
        }
        else
        {
            break;
        }
    }

    // To stop a character with no SJob to receive the traits with job = 0 in the DB.
    if (PChar->GetSJob() == xi::Job::NONE)
    {
        return;
    }

    for (auto PAbility : ability::GetAbilities(PChar->GetSJob()))
    {
        if (!PAbility)
        {
            continue;
        }

        if (PChar->GetSLevel() >= PAbility->getLevel())
        {
            if (PAbility->getLevel() != 0 && PAbility->getID() < ABILITY_HEALING_RUBY)
            {
                if (PAbility->getID() != ABILITY_PET_COMMANDS && CheckAbilityAddtype(PChar, PAbility) && !(PAbility->getAddType() & ADDTYPE_MAIN_ONLY))
                {
                    learn(PAbility);
                }
            }
        }
        else
        {
            break;
        }
    }
}

// determines if this player has bonus for this skill based on the active sch arts
auto isArtsBonusActive(CCharEntity* PChar, xi::SkillType SkillID) -> bool
{
    return (SkillID >= xi::SkillType::DivineMagic && SkillID <= xi::SkillType::EnfeeblingMagic &&
            PChar->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::LightArts, xi::StatusEffect::AddendumWhite })) ||
           (SkillID >= xi::SkillType::EnfeeblingMagic && SkillID <= xi::SkillType::DarkMagic &&
            PChar->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::DarkArts, xi::StatusEffect::AddendumBlack }));
}

// calculates the bonus skill based on active sch arts
auto ArtsBonusSkill(CCharEntity* PChar, xi::SkillType SkillID) -> int16
{
    int16 skillBonus = 0;

    uint16 maxMainSkill = battleutils::GetMaxSkill(SkillID, PChar->GetMJob(), PChar->GetMLevel());
    uint16 maxSubSkill  = battleutils::GetMaxSkill(SkillID, PChar->GetSJob(), PChar->GetSLevel());

    uint16 artsSkill    = battleutils::GetMaxSkill(xi::SkillType::EnhancingMagic, xi::Job::RDM, PChar->GetMLevel());                  // B+ skill
    uint16 skillCapD    = battleutils::GetMaxSkill(SkillID, xi::Job::SCH, PChar->GetMLevel());                                        // D skill cap
    uint16 skillCapE    = battleutils::GetMaxSkill(xi::SkillType::DarkMagic, xi::Job::RDM, PChar->GetMLevel());                       // E skill cap
    auto   currentSkill = std::clamp<uint16>((PChar->RealSkills.skill[(int32)SkillID] / 10), 0, std::max(maxMainSkill, maxSubSkill)); // working skill before bonuses
    uint16 artsBaseline = 0;                                                                                                          // Level based baseline to which to raise skills
    uint8  mLevel       = PChar->GetMLevel();
    if (mLevel < 51)
    {
        artsBaseline = (uint16)(5 + 2.7 * (mLevel - 1));
    }
    else if (mLevel < 61)
    {
        artsBaseline = (uint16)(137 + 4.7 * (mLevel - 50));
    }
    else if (mLevel < 71)
    {
        artsBaseline = (uint16)(184 + 3.7 * (mLevel - 60));
    }
    else if (mLevel < 75)
    {
        artsBaseline = (uint16)(221 + 5.0 * (mLevel - 70));
    }
    else // >= 75
    {
        artsBaseline = skillCapD + 36;
    }

    if (currentSkill < skillCapE)
    {
        // If the player's skill is below the E cap
        // give enough bonus points to raise it to the arts baseline
        skillBonus += std::max(artsBaseline - currentSkill, 0);
    }
    else if (currentSkill < skillCapD)
    {
        // if the skill is at or above the E cap but below the D cap
        // raise it up to the B+ skill cap minus the difference between the current skill rank and the scholar base skill cap (D)
        // i.e. give a bonus of the difference between the B+ skill cap and the D skill cap
        skillBonus += std::max((artsSkill - skillCapD), 0);
    }
    else if (currentSkill < artsSkill)
    {
        // If the player's skill is at or above the D cap but below the B+ cap
        // give enough bonus points to raise it to the B+ cap
        skillBonus += std::max(artsSkill - currentSkill, 0);
    }

    if (PChar->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::LightArts, xi::StatusEffect::AddendumWhite }))
    {
        skillBonus += PChar->getMod(xi::Mod::LIGHT_ARTS_SKILL);
    }
    else
    {
        skillBonus += PChar->getMod(xi::Mod::DARK_ARTS_SKILL);
    }

    return skillBonus;
}

/************************************************************************
 *                                                                       *
 *  Collect the work table of the character skills based on real.        *
 *  Add restrictions, note the skills of the main job (rank! = 0)        *
 *                                                                       *
 ************************************************************************/

// TODO: This whole thing should eventually get a refactored to be less dependent on arbitrary ordering of modifier IDs and conditionals on skill ranges.
void BuildingCharSkillsTable(CCharEntity* PChar)
{
    bool automatonSkillUpdated = false;

    // Iterate over skill IDs (offsetting by 79 to get modifier ID)
    for (int32 i = 1; i < 48; ++i)
    {
        // ignore unused skills
        if ((i >= 13 && i <= 21) || (i >= 46 && i <= 47))
        {
            PChar->WorkingSkills.skill[i] = 0x8000;
            continue;
        }
        uint16 maxMainSkill = battleutils::GetMaxSkill((xi::SkillType)i, PChar->GetMJob(), PChar->GetMLevel());
        uint16 maxSubSkill  = battleutils::GetMaxSkill((xi::SkillType)i, PChar->GetSJob(), PChar->GetSLevel());
        int16  skillBonus   = 0;

        // apply arts bonuses
        if (isArtsBonusActive(PChar, static_cast<xi::SkillType>(i)))
        {
            skillBonus += ArtsBonusSkill(PChar, static_cast<xi::SkillType>(i));
        }
        else if (i >= static_cast<int32>(xi::SkillType::AutomatonMelee) && i <= static_cast<int32>(xi::SkillType::AutomatonMagic))
        {
            // TODO: does this need to change if you are /PUP?
            maxMainSkill = battleutils::GetMaxSkill(1, PChar->GetMLevel()); // A+ capped down to the Automaton's rating
        }

        if (const auto skillMerit = meritNameSpace::GetSkillMerit(static_cast<xi::SkillType>(i)))
        {
            skillBonus += PChar->PMeritPoints->GetMeritValue(*skillMerit, PChar);
        }

        // Add 79 to get the modifier ID
        skillBonus += PChar->getMod(static_cast<xi::Mod>(i + 79)); // This can be a negative value. Example: Shiva's Shotel.

        uint8 mainSkillRank = battleutils::GetSkillRank((xi::SkillType)i, PChar->GetMJob());
        uint8 subSkillRank  = battleutils::GetSkillRank((xi::SkillType)i, PChar->GetSJob());

        PChar->WorkingSkills.rank[i] = mainSkillRank;

        if (mainSkillRank != 0)
        {
            PChar->RealSkills.rank[i] = mainSkillRank;
        }
        else
        {
            PChar->RealSkills.rank[i] = subSkillRank;
        }

        uint16 currentSkill = PChar->RealSkills.skill[i] / 10;

        // Main Job Skills.
        if (maxMainSkill != 0)
        {
            currentSkill = std::min(currentSkill, maxMainSkill);

            int16 newSkillValue = currentSkill + skillBonus;
            newSkillValue       = std::max<int16>(newSkillValue, 0);

            PChar->WorkingSkills.skill[i] = static_cast<uint16>(newSkillValue);

            if (currentSkill >= maxMainSkill)
            {
                PChar->WorkingSkills.skill[i] |= 0x8000; // Blue text.
            }
        }

        // Sub Job Skills.
        else if (maxSubSkill != 0)
        {
            currentSkill = std::min(currentSkill, maxSubSkill);

            int16 newSkillValue = currentSkill + skillBonus;
            newSkillValue       = std::max<int16>(newSkillValue, 0);

            PChar->WorkingSkills.skill[i] = static_cast<uint16>(newSkillValue);

            if (currentSkill >= maxSubSkill)
            {
                PChar->WorkingSkills.skill[i] |= 0x8000; // Blue text.
            }
        }

        // Job setup doesn't have this skill.
        else
        {
            skillBonus                    = std::max<int16>(skillBonus, 0);
            PChar->WorkingSkills.skill[i] = static_cast<uint16>(skillBonus) | 0x8000; // New value AND Blue text.
        }

        // Automaton skills are special (especially with magic...)
        if (i >= static_cast<int32>(xi::SkillType::AutomatonMelee) && i <= static_cast<int32>(xi::SkillType::AutomatonMagic))
        {
            if (auto PAutomaton = dynamic_cast<CAutomatonEntity*>(PChar->PPet))
            {
                // Recalculate skills
                auto& tempSkills = puppetutils::CalculateAutomatonSkills(PChar, PAutomaton->GetMLevel());

                switch (static_cast<xi::SkillType>(i))
                {
                    case xi::SkillType::AutomatonMagic:
                        PChar->WorkingSkills.skill[i] = tempSkills.skill[i];

                        PAutomaton->WorkingSkills.skill[i] = PChar->WorkingSkills.skill[i];

                        PAutomaton->WorkingSkills.skill[static_cast<uint8>(xi::SkillType::HealingMagic)]    = PChar->WorkingSkills.skill[i];
                        PAutomaton->WorkingSkills.skill[static_cast<uint8>(xi::SkillType::EnhancingMagic)]  = PChar->WorkingSkills.skill[i];
                        PAutomaton->WorkingSkills.skill[static_cast<uint8>(xi::SkillType::EnfeeblingMagic)] = PChar->WorkingSkills.skill[i];
                        PAutomaton->WorkingSkills.skill[static_cast<uint8>(xi::SkillType::ElementalMagic)]  = PChar->WorkingSkills.skill[i];
                        PAutomaton->WorkingSkills.skill[static_cast<uint8>(xi::SkillType::DarkMagic)]       = PChar->WorkingSkills.skill[i];
                        break;

                    default:
                        PChar->WorkingSkills.skill[i] = tempSkills.skill[i];

                        PAutomaton->WorkingSkills.skill[i] = PChar->WorkingSkills.skill[i];
                        break;
                }

                automatonSkillUpdated = true;
            }
        }
    }

    // A Monipulator casts like a mob of its species: capped skill from its main job, else its sub job.
    if (const auto* PMonipulator = monstrosity::AsMonipulator(PChar))
    {
        const auto species = monstrosity::GetSpeciesJobs(PMonipulator);
        for (auto i = static_cast<int32>(xi::SkillType::DivineMagic); i <= static_cast<int32>(xi::SkillType::BlueMagic); ++i)
        {
            const auto type     = static_cast<xi::SkillType>(i);
            const auto maxSkill = [&]() -> uint16
            {
                if (const auto mainSkill = battleutils::GetMaxSkill(type, species.mainJob, species.level); mainSkill != 0)
                {
                    return mainSkill;
                }

                return battleutils::GetMaxSkill(type, species.subJob, species.level);
            }();

            PChar->WorkingSkills.skill[i] = static_cast<uint16>(std::max(maxSkill + PChar->getMod(static_cast<xi::Mod>(i + 79)), 0));
        }
    }

    for (int32 i = 48; i < 58; ++i)
    {
        PChar->WorkingSkills.skill[i] = (PChar->RealSkills.skill[i] / 10) * 0x20 + PChar->RealSkills.rank[i];

        if ((PChar->RealSkills.rank[i] + 1) * 100 <= PChar->RealSkills.skill[i])
        {
            PChar->WorkingSkills.skill[i] += 0x8000;
        }
    }

    for (int32 i = 58; i < 64; ++i)
    {
        PChar->WorkingSkills.skill[i] = 0xFFFF;
    }

    // Update skills menu
    if (automatonSkillUpdated)
    {
        charutils::SendExtendedJobPackets(PChar);
    }
}

void BuildingCharTraitsTable(CCharEntity* PChar)
{
    for (std::size_t i = 0; i < PChar->TraitList.size(); ++i)
    {
        CTrait* PTrait = PChar->TraitList.at(i);
        PChar->delModifier(PTrait->getMod(), PTrait->getValue());
    }
    PChar->TraitList.clear();
    std::memset(&PChar->m_TraitList, 0, sizeof(PChar->m_TraitList));

    auto mjob = PChar->GetMJob();
    auto sjob = PChar->GetSJob();
    auto mlvl = PChar->GetMLevel();
    auto slvl = PChar->GetSLevel();

    if (PChar->m_PMonstrosity != nullptr)
    {
        const auto species = monstrosity::GetSpeciesJobs(PChar);
        mjob               = species.mainJob;
        sjob               = species.subJob;
        mlvl               = species.level;
        slvl               = species.level;
    }

    battleutils::AddTraits(PChar, traits::GetTraits(mjob), mlvl);
    battleutils::AddTraits(PChar, traits::GetTraits(sjob), slvl);

    if (mjob == xi::Job::BLU || sjob == xi::Job::BLU)
    {
        blueutils::CalculateTraits(PChar);
    }

    PChar->delModifier(xi::Mod::MEVA, PChar->m_magicEvasion);

    PChar->m_magicEvasion = battleutils::GetMaxSkill(12, mlvl); // Player MEVA is Rank G
    PChar->addModifier(xi::Mod::MEVA, PChar->m_magicEvasion);
}

/************************************************************************
 *                                                                       *
 *  Try to increase the value of the skill                               *
 *                                                                       *
 ************************************************************************/

void TrySkillUP(CCharEntity* PChar, xi::SkillType SkillID, uint8 lvl, bool forceSkillUp, bool useSubSkill)
{
    TracyZoneScoped;

    // This usually happens after a crash
    uint8 rawSkillID = static_cast<uint8>(SkillID);
    if (rawSkillID >= MAX_SKILLTYPE)
    {
        ShowWarning("SkillID (%d) exceeds MAX_SKILLTYPE.", rawSkillID);
        return;
    }

    if (((PChar->WorkingSkills.rank[rawSkillID] != 0) && !(PChar->WorkingSkills.skill[rawSkillID] & 0x8000)) || useSubSkill)
    {
        uint16 CurSkill     = PChar->RealSkills.skill[rawSkillID];
        uint16 MainCapSkill = battleutils::GetMaxSkill(SkillID, PChar->GetMJob(), PChar->GetMLevel());
        uint16 SubCapSkill  = battleutils::GetMaxSkill(SkillID, PChar->GetSJob(), PChar->GetSLevel());
        uint16 MainMaxSkill = battleutils::GetMaxSkill(SkillID, PChar->GetMJob(), std::min(PChar->GetMLevel(), lvl));
        uint16 SubMaxSkill  = battleutils::GetMaxSkill(SkillID, PChar->GetSJob(), std::min(PChar->GetSLevel(), lvl));
        uint16 MaxSkill     = 0;
        uint16 CapSkill     = 0;

        if (useSubSkill)
        {
            if (MainCapSkill > SubCapSkill)
            {
                CapSkill = MainCapSkill;
                MaxSkill = MainMaxSkill;
            }
            else
            {
                CapSkill = SubCapSkill;
                MaxSkill = SubMaxSkill;
            }
        }
        else
        {
            CapSkill = MainCapSkill;
            MaxSkill = MainMaxSkill;
        }
        // Max skill this victim level will allow.
        // Note this is no longer retail accurate, since now 'decent challenge' mobs allow to cap any skill.

        int16  Diff          = MaxSkill - CurSkill / 10;
        uint16 skillTier     = CurSkill / 100;
        double SkillUpChance = Diff / 5.0 + settings::get<double>("map.SKILLUP_CHANCE_MULTIPLIER") * (2.0 - log10(1.0 + skillTier));

        double random = xirand::GetRandomNumber(1.);

        SkillUpChance = std::min(SkillUpChance, 0.5);

        // Check for skillup% bonus. https://www.bg-wiki.com/bg/Category:Skill_Up_Food
        // Assuming multiplicative even though rate is already a % because 0.5 + 0.8 would be > 1.
        if ((rawSkillID >= 1 && rawSkillID <= 12) || (rawSkillID >= 25 && rawSkillID <= 31))
        // if should effect automaton replace the above with: (SkillID >= 1 && SkillID <= 31)
        {
            SkillUpChance *= ((100.0f + PChar->getMod(xi::Mod::COMBAT_SKILLUP_RATE)) / 100.0f);
        }
        else if (rawSkillID >= 32 && rawSkillID <= 44)
        {
            SkillUpChance *= ((100.0f + PChar->getMod(xi::Mod::MAGIC_SKILLUP_RATE)) / 100.0f);
        }

        if (Diff > 0 && (random < SkillUpChance || forceSkillUp))
        {
            double chance      = 0;
            uint8  SkillAmount = 1;
            uint8  tier        = std::min(1 + (Diff / 5), 5);

            for (uint8 i = 0; i < 4; ++i) // 1 + 4 possible additional ones (maximum 5)
            {
                random = xirand::GetRandomNumber(1.);

                switch (tier)
                {
                    case 5:
                        chance = 0.900;
                        break;
                    case 4:
                        chance = 0.700;
                        break;
                    case 3:
                        chance = 0.500;
                        break;
                    case 2:
                        chance = 0.300;
                        break;
                    case 1:
                        chance = 0.200;
                        break;
                    default:
                        chance = 0.000;
                        break;
                }

                if (chance < random || SkillAmount == 5)
                {
                    break;
                }

                tier -= 1;
                SkillAmount += 1;
            }
            // convert to 10th units
            CapSkill = CapSkill * 10;

            const auto rovBonus = static_cast<int16>(1 + std::ranges::count_if(skillupIncreaseKeyItems,
                                                                               [&](const auto skillupIncreaseKeyItem)
                                                                               {
                                                                                   return hasKeyItem(PChar, skillupIncreaseKeyItem);
                                                                               }));

            SkillAmount *= rovBonus;
            SkillAmount = std::min<uint8>(SkillAmount, 9);

            // Do skill amount multiplier (Will only be applied if default setting is changed)
            if (settings::get<uint8>("map.SKILLUP_AMOUNT_MULTIPLIER") > 1)
            {
                SkillAmount += (uint8)(SkillAmount * settings::get<uint8>("map.SKILLUP_AMOUNT_MULTIPLIER"));
                SkillAmount = std::min<uint8>(SkillAmount, 9);
            }

            if (SkillAmount + CurSkill >= CapSkill)
            {
                // skill is capped. set blue flag
                SkillAmount = CapSkill - CurSkill;
                PChar->WorkingSkills.skill[rawSkillID] |= 0x8000;
            }

            // check if skillup changed the bonus from sch arts
            int16 skillBonus = 0;
            if (isArtsBonusActive(PChar, SkillID))
            {
                skillBonus = ArtsBonusSkill(PChar, SkillID);
            }

            PChar->RealSkills.skill[rawSkillID] += SkillAmount;
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, rawSkillID, SkillAmount, xi::MsgBasic::SkillGain);

            if ((CurSkill / 10) < (CurSkill + SkillAmount) / 10) // if gone up a level
            {
                // Light/Dark Arts artificially boost certain skills
                // if skillup happens when real skill is below the base for active arts, don't increment the shown skill
                if (isArtsBonusActive(PChar, SkillID))
                {
                    // if the bonus is the same, our real skill was already past the base bonus, so increment the shown skill from skillup
                    if (skillBonus == ArtsBonusSkill(PChar, SkillID))
                    {
                        PChar->WorkingSkills.skill[rawSkillID] += 1;
                    }
                }
                else
                {
                    PChar->WorkingSkills.skill[rawSkillID] += 1;
                }
                PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, rawSkillID, (CurSkill + SkillAmount) / 10, xi::MsgBasic::SkillLevelUp);

                CheckWeaponSkill(PChar, rawSkillID);
                /* ignoring this for now
                if (SkillID >= 1 && SkillID <= 12)
                {
                PChar->addModifier(Mod::ATT, 1);
                PChar->addModifier(Mod::ACC, 1);
                }
                */
            }
            SaveCharSkills(PChar, rawSkillID);
        }
    }
}

/************************************************************************
 *                                                                       *
 *  When skill level gained check for weapon skill                       *
 *                                                                       *
 ************************************************************************/

void CheckWeaponSkill(CCharEntity* PChar, uint8 skill)
{
    auto* weapon       = dynamic_cast<CItemWeapon*>(PChar->m_Weapons[SLOT_MAIN]);
    auto* rangedWeapon = dynamic_cast<CItemWeapon*>(PChar->m_Weapons[SLOT_RANGED]);

    bool noOrInvalidMainWeapon   = !weapon || static_cast<uint8>(weapon->getSkillType()) != skill;
    bool noOrInvalidRangedWeapon = !rangedWeapon || static_cast<uint8>(rangedWeapon->getSkillType()) != skill;

    if (noOrInvalidMainWeapon && noOrInvalidRangedWeapon)
    {
        return;
    }

    const auto& WeaponSkillList = battleutils::GetWeaponSkills(skill);
    uint16      curSkill        = PChar->RealSkills.skill[skill] / 10;

    for (auto&& PSkill : WeaponSkillList)
    {
        if (curSkill == PSkill->getSkillLevel() && (battleutils::CanUseWeaponskill(PChar, PSkill)))
        {
            addWeaponSkill(PChar, PSkill->getID());
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, PSkill->getID(), PSkill->getID(), xi::MsgBasic::LearnsAbility);
            PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
        }
    }
}

/************************************************************************
 *                                                                       *
 *  Methods for working with key items                                   *
 *                                                                       *
 ************************************************************************/

auto hasKeyItem(const CCharEntity* PChar, const xi::KeyItem keyItemId) -> bool
{
    const auto keyItemTable = static_cast<uint16_t>(keyItemId) / 512;
    const auto keyItemIndex = static_cast<uint16_t>(keyItemId) % 512;

    if (keyItemTable >= PChar->keys.tables.size())
    {
        ShowErrorFmt("charutils::hasKeyItem() - Index {} exceeds key items table capacity.", keyItemTable);
        return false;
    }

    return PChar->keys.tables[keyItemTable].keyList[keyItemIndex];
}

auto seenKeyItem(CCharEntity* PChar, xi::KeyItem keyItemId) -> bool
{
    const auto keyItemTable = static_cast<uint16_t>(keyItemId) / 512;
    const auto keyItemIndex = static_cast<uint16_t>(keyItemId) % 512;

    if (keyItemTable >= PChar->keys.tables.size())
    {
        ShowErrorFmt("charutils::seenKeyItem() - Index {} exceeds key items table capacity.", keyItemTable);
        return false;
    }

    return PChar->keys.tables[keyItemTable].seenList[keyItemIndex];
}

void markSeenKeyItem(CCharEntity* PChar, xi::KeyItem keyItemId)
{
    const auto keyItemTable = static_cast<uint16_t>(keyItemId) / 512;
    const auto keyItemIndex = static_cast<uint16_t>(keyItemId) % 512;

    if (keyItemTable >= PChar->keys.tables.size())
    {
        ShowErrorFmt("charutils::markSeenKeyItem() - Index {} exceeds key items table capacity.", keyItemTable);
        return;
    }

    PChar->keys.tables[keyItemTable].seenList[keyItemIndex] = true;
}

void unseenKeyItem(CCharEntity* PChar, xi::KeyItem keyItemId)
{
    const auto keyItemTable = static_cast<uint16_t>(keyItemId) / 512;
    const auto keyItemIndex = static_cast<uint16_t>(keyItemId) % 512;

    if (keyItemTable >= PChar->keys.tables.size())
    {
        ShowErrorFmt("charutils::unseenKeyItem() - Index {} exceeds key items table capacity.", keyItemTable);
        return;
    }

    PChar->keys.tables[keyItemTable].seenList[keyItemIndex] = false;
}

void addKeyItem(CCharEntity* PChar, xi::KeyItem keyItemId)
{
    const auto keyItemTable = static_cast<uint16_t>(keyItemId) / 512;
    const auto keyItemIndex = static_cast<uint16_t>(keyItemId) % 512;

    if (keyItemTable >= PChar->keys.tables.size())
    {
        ShowErrorFmt("charutils::addKeyItem() - Index {} exceeds key items table capacity.", keyItemTable);
        return;
    }

    PChar->keys.tables[keyItemTable].keyList[keyItemIndex] = true;
}

void delKeyItem(CCharEntity* PChar, xi::KeyItem keyItemId)
{
    const auto keyItemTable = static_cast<uint16_t>(keyItemId) / 512;
    const auto keyItemIndex = static_cast<uint16_t>(keyItemId) % 512;

    if (keyItemTable >= PChar->keys.tables.size())
    {
        ShowErrorFmt("charutils::delKeyItem() - Index {} exceeds key items table capacity.", keyItemTable);
        return;
    }

    PChar->keys.tables[keyItemTable].keyList[keyItemIndex] = false;
}

/************************************************************************
 *                                                                       *
 *  Methods for working with spells                                      *
 *                                                                       *
 ************************************************************************/

auto hasSpell(CCharEntity* PChar, uint16 spellId) -> int32
{
    return PChar->m_SpellList[spellId];
}

auto addSpell(CCharEntity* PChar, uint16 spellID) -> int32
{
    auto* PSpell = spell::GetSpell(static_cast<xi::Spell>(spellID));
    if (PSpell && !hasSpell(PChar, spellID))
    {
        PChar->m_SpellList[spellID] = true;
        return 1;
    }
    return 0;
}

auto delSpell(CCharEntity* PChar, uint16 spellID) -> int32
{
    auto* PSpell = spell::GetSpell(static_cast<xi::Spell>(spellID));
    if (PSpell && hasSpell(PChar, spellID))
    {
        PChar->m_SpellList[spellID] = false;
        return 1;
    }
    return 0;
}

/************************************************************************
 *                                                                       *
 *  Learned abilities (corsair rolls)                                    *
 *                                                                       *
 ************************************************************************/

auto hasLearnedAbility(CCharEntity* PChar, uint16 AbilityID) -> int32
{
    return hasBit(AbilityID, PChar->m_LearnedAbilities, sizeof(PChar->m_LearnedAbilities));
}

auto addLearnedAbility(CCharEntity* PChar, uint16 AbilityID) -> int32
{
    return addBit(AbilityID, PChar->m_LearnedAbilities, sizeof(PChar->m_LearnedAbilities));
}

auto delLearnedAbility(CCharEntity* PChar, uint16 AbilityID) -> int32
{
    return delBit(AbilityID, PChar->m_LearnedAbilities, sizeof(PChar->m_LearnedAbilities));
}

/************************************************************************
 *                                                                       *
 *  Learned weaponskills                                                 *
 *                                                                       *
 ************************************************************************/

auto hasLearnedWeaponskill(CCharEntity* PChar, uint8 wsUnlockId) -> bool
{
    if (PChar == nullptr)
    {
        ShowError("PChar is null.");
        return false;
    }

    if (wsUnlockId > PChar->m_LearnedWeaponskills.size() - 1)
    {
        ShowError("wsUnlockId is greater than learned weaponskill bitset.");
        return false;
    }

    return PChar->m_LearnedWeaponskills[wsUnlockId];
}

void addLearnedWeaponskill(CCharEntity* PChar, uint8 wsUnlockId)
{
    if (PChar == nullptr)
    {
        ShowError("PChar is null.");
        return;
    }

    if (wsUnlockId > PChar->m_LearnedWeaponskills.size() - 1)
    {
        ShowError("wsUnlockId is greater than learned weaponskill bitset.");
        return;
    }

    PChar->m_LearnedWeaponskills[wsUnlockId] = true;
}

void delLearnedWeaponskill(CCharEntity* PChar, uint8 wsUnlockId)
{
    if (PChar == nullptr)
    {
        ShowError("PChar is null.");
        return;
    }

    if (wsUnlockId > PChar->m_LearnedWeaponskills.size() - 1)
    {
        ShowError("wsUnlockId is greater than learned weaponskill bitset.");
        return;
    }

    PChar->m_LearnedWeaponskills[wsUnlockId] = false;
}

/************************************************************************
 *                                                                       *
 *  Methods for working with titles                                      *
 *                                                                       *
 ************************************************************************/

auto hasTitle(CCharEntity* PChar, const xi::Title Title) -> int32
{
    return hasBit(std::to_underlying(Title), PChar->m_TitleList, sizeof(PChar->m_TitleList));
}

auto addTitle(CCharEntity* PChar, const xi::Title Title) -> int32
{
    return addBit(std::to_underlying(Title), PChar->m_TitleList, sizeof(PChar->m_TitleList));
}

auto delTitle(CCharEntity* PChar, const xi::Title Title) -> int32
{
    return delBit(std::to_underlying(Title), PChar->m_TitleList, sizeof(PChar->m_TitleList));
}

void setTitle(CCharEntity* PChar, const xi::Title Title)
{
    PChar->profile.title = Title;
    PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS>(PChar);

    addTitle(PChar, Title);
    SaveTitles(PChar);
}

/************************************************************************
 *                                                                       *
 *  Methods for working with basic abilities                             *
 *                                                                       *
 ************************************************************************/

auto hasAbility(CCharEntity* PChar, uint16 AbilityID) -> int32
{
    return hasBit(AbilityID, PChar->m_Abilities, sizeof(PChar->m_Abilities));
}

auto addAbility(CCharEntity* PChar, uint16 AbilityID) -> int32
{
    return addBit(AbilityID, PChar->m_Abilities, sizeof(PChar->m_Abilities));
}

auto delAbility(CCharEntity* PChar, uint16 AbilityID) -> int32
{
    return delBit(AbilityID, PChar->m_Abilities, sizeof(PChar->m_Abilities));
}

/************************************************************************
 *                                                                       *
 *  Weapon Skill functions                                               *
 *                                                                       *
 ************************************************************************/

auto hasWeaponSkill(CCharEntity* PChar, uint16 WeaponSkillID) -> int32
{
    return hasBit(WeaponSkillID, PChar->m_WeaponSkills, sizeof(PChar->m_WeaponSkills));
}

auto addWeaponSkill(CCharEntity* PChar, uint16 WeaponSkillID) -> int32
{
    return addBit(WeaponSkillID, PChar->m_WeaponSkills, sizeof(PChar->m_WeaponSkills));
}

auto delWeaponSkill(CCharEntity* PChar, uint16 WeaponSkillID) -> int32
{
    return delBit(WeaponSkillID, PChar->m_WeaponSkills, sizeof(PChar->m_WeaponSkills));
}

auto canUseWeaponSkill(CCharEntity* PChar, uint16 wsid) -> bool
{
    CWeaponSkill* PWeaponSkill = battleutils::GetWeaponSkill(wsid);

    if (PWeaponSkill == nullptr)
    {
        ShowError("Invalid Weaponskill ID passed to function.");
        return false;
    }

    return PChar->GetSkill(static_cast<xi::SkillType>(PWeaponSkill->getType())) >= PWeaponSkill->getSkillLevel();
}

/************************************************************************
 *                                                                       *
 *  Trait Functions                                                      *
 *                                                                       *
 ************************************************************************/

auto hasTrait(CCharEntity* PChar, const xi::Trait trait) -> int32
{
    return hasBit(std::to_underlying(trait), PChar->m_TraitList, sizeof(PChar->m_TraitList));
}

auto addTrait(CCharEntity* PChar, const xi::Trait trait) -> int32
{
    return addBit(std::to_underlying(trait), PChar->m_TraitList, sizeof(PChar->m_TraitList));
}

auto delTrait(CCharEntity* PChar, const xi::Trait trait) -> int32
{
    return delBit(std::to_underlying(trait), PChar->m_TraitList, sizeof(PChar->m_TraitList));
}

/************************************************************************
 *                                                                       *
 *  Pet Command Functions                                                *
 *                                                                       *
 ************************************************************************/

auto hasPetAbility(CCharEntity* PChar, uint16 AbilityID) -> int32
{
    return hasBit(AbilityID, PChar->m_PetCommands, sizeof(PChar->m_PetCommands));
}

auto addPetAbility(CCharEntity* PChar, uint16 AbilityID) -> int32
{
    return addBit(AbilityID, PChar->m_PetCommands, sizeof(PChar->m_PetCommands));
}

auto delPetAbility(CCharEntity* PChar, uint16 AbilityID) -> int32
{
    return delBit(AbilityID, PChar->m_PetCommands, sizeof(PChar->m_PetCommands));
}

/************************************************************************
 *                                                                       *
 *  Initialize the experience (exp) table                                *
 *                                                                       *
 ************************************************************************/

void LoadExpTable()
{
    TracyZoneScoped;

    // Base experience by level difference, from scripts/globals/experience_points.lua.
    if (const auto baseTable = luautils::SetupExperiencePoints())
    {
        g_ExpTable = *baseTable;
    }

    // pre-load exp tables
    experience();

    // Load the /check experience difficulty curve
    auto expDifficultyCurveFunction = lua["xi"]["expDifficultyCurve"]["loadExpDifficultyCurve"];

    if (!expDifficultyCurveFunction.valid())
    {
        ShowError("xi.expDifficultyCurve.loadExpDifficultyCurve function is not valid.");
    }
    else
    {
        auto res = expDifficultyCurveFunction();
        if (!res.valid())
        {
            ShowError("xi.expDifficultyCurve.loadExpDifficultyCurve function failed to execute.");
        }
    }
}

void SetExpDifficultyCurve(std::vector<std::pair<uint16, EMobDifficulty>>& curve, std::pair<uint16, uint8>& incrediblyEasyPreyData)
{
    ExpToDifficultyTable    = curve;
    IncrediblyEasyPreyCheck = incrediblyEasyPreyData;
}

/************************************************************************
 *                                                                       *
 *  Return mob difficulty according to level difference                  *
 *                                                                       *
 ************************************************************************/

auto CheckMob(uint8 charlvl, CBattleEntity* PMob) -> EMobDifficulty
{
    auto moblvl = PMob ? PMob->GetMLevel() + PMob->getMod(xi::Mod::EXP_LVL_MOD) : -1;

    uint32 baseExp = GetBaseExp(charlvl, moblvl);

    if (baseExp == 0)
    {
        return EMobDifficulty::TooWeak;
    }

    // Iterate over exp  difficulty table, populated similarly to
    // { 400, EMobDifficulty::IncrediblyTough }
    // { 350, EMobDifficulty::EMobDifficulty::VeryTough }
    for (auto& entry : ExpToDifficultyTable)
    {
        auto exp = entry.first;

        if (baseExp >= exp)
        {
            auto difficulty = entry.second;
            return difficulty;
        }
    }

    auto IEPLevel = IncrediblyEasyPreyCheck.first;
    auto IEPExp   = IncrediblyEasyPreyCheck.second;

    if (baseExp >= IEPExp && moblvl >= IEPLevel)
    {
        return EMobDifficulty::IncrediblyEasyPrey;
    }

    return EMobDifficulty::TooWeak;
}

/************************************************************************
 *                                                                       *
 *  Unmodified EXP that the character will receive from the target       *
 *                                                                       *
 ************************************************************************/

auto GetBaseExp(uint8 charlvl, int16 moblvl) -> uint32
{
    // Pets can surpass level 99, but they do not count against the player for EXP calculations.
    charlvl = std::min<uint8>(charlvl, 99);

    const int32 levelDif = moblvl - charlvl + 44;

    if (charlvl > 0)
    {
        return g_ExpTable[std::clamp(levelDif, 0, ExpTableRowCount - 1)][(charlvl - 1) / 5];
    }

    return 0;
}

/************************************************************************
 *                                                                       *
 *  Calculate the amount of experience required to get the next level    *
 *                                                                       *
 ************************************************************************/

auto GetExpNEXTLevel(const uint8 charlvl) -> uint32
{
    if (charlvl < xi::data::kGrowthLevels)
    {
        return experience().NextLevel[charlvl];
    }
    return 0;
}

auto GetExpNEXTLevelForChar(const CCharEntity* PChar, const uint8 charlvl) -> uint32
{
    if (PChar->m_PMonstrosity)
    {
        return monstrosity::GetExpNEXTLevel(charlvl);
    }

    return GetExpNEXTLevel(charlvl);
}

/************************************************************************
 *                                                                       *
 *  Level used to calculate EXP.                                         *
 *                                                                       *
 ************************************************************************/

auto GetExpLevel(CBattleEntity* PMember) -> uint8
{
    if (auto* PChar = dynamic_cast<CCharEntity*>(PMember))
    {
        CStatusEffect* PRestriction = PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::LevelRestriction);
        if (PRestriction && PRestriction->GetSubPower() == 1) // subPower 1 means EXP rate based on the player's true level
        {
            return PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())];
        }
    }

    return PMember->GetMLevel();
}

/************************************************************************
 *                                                                       *
 *  Distributes gil to party members.                                    *
 *                                                                       *
 ************************************************************************/

// TODO: REALISATION MUST BE IN TREASUREPOOL

void DistributeGil(CCharEntity* PChar, CMobEntity* PMob)
{
    TracyZoneScoped;

    // work out the amount of gil to give (guessed; replace with testing)
    uint32 gil    = PMob->GetRandomGil();
    uint32 gBonus = 0;

    if (gil && settings::get<float>("map.MOB_GIL_MULTIPLIER") >= 0.0f)
    {
        gil = static_cast<uint32>(gil * settings::get<float>("map.MOB_GIL_MULTIPLIER"));
    }

    if (settings::get<uint8>("map.ALL_MOBS_GIL_BONUS"))
    {
        gBonus = settings::get<uint8>("map.ALL_MOBS_GIL_BONUS") * PMob->GetMLevel();
        gil += std::clamp<uint32>(gBonus, 1, settings::get<uint32>("map.MAX_GIL_BONUS"));
    }

    // TODO: pin down moghancement money which seems to be a % bonus applied individually?
    // Gilfinder bonus is 1 + (128 + 0..GF level * 16)/256
    // https://docs.google.com/spreadsheets/d/134YjiVWoqn9UKOFrJFXZPHZChNa6heWzY0xXOGIteC8/edit
    if (PMob->m_GilfinderLevel > 0)
    {
        double multiplier = 1 + ((128 + xirand::GetRandomNumber<uint16_t>(0, PMob->m_GilfinderLevel * 16)) / 256.);

        gil = gil * multiplier;
    }

    int16 killshotBonus = PChar->getMod(xi::Mod::MOGHANCEMENT_GIL_BONUS_P);
    if (killshotBonus > 0)
    {
        double multiplier = (100.0 + killshotBonus) / 100.0;

        gil = gil * multiplier;
    }

    // Distribute gil to player/party/alliance
    if (PChar->PParty != nullptr)
    {
        std::vector<CCharEntity*> members;

        // First gather all valid party members
        // clang-format off
            PChar->ForAlliance([PMob, &members](CBattleEntity* PPartyMember)
            {
                if (PPartyMember->getZone() == PMob->getZone() && isWithinDistance(PPartyMember->loc.p, PMob->loc.p, 100.0f)) // TODO: verify range
                {
                    members.emplace_back(static_cast<CCharEntity*>(PPartyMember));
                }
            });
        // clang-format on

        // all members might not be in range
        if (!members.empty())
        {
            // Calculate gil for each party member.
            uint32 gilPerPerson = static_cast<uint32>(gil / members.size());

            for (auto PMember : members)
            {
                auto transaction = ItemClaimTransaction::start(PMember);
                if (!transaction || !transaction->earn(gilPerPerson) || !transaction->commit())
                {
                    ShowErrorFmt("DistributeGil: {} did not receive {} gil", PMember->getName(), gilPerPerson);
                    continue;
                }

                PMember->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PMember, PMember, gilPerPerson, 0, xi::MsgBasic::Obtains);
            }
        }
    }
    else if (isWithinDistance(PChar->loc.p, PMob->loc.p, 100.0f))
    {
        auto transaction = ItemClaimTransaction::start(PChar);
        if (!transaction || !transaction->earn(gil) || !transaction->commit())
        {
            ShowErrorFmt("DistributeGil: {} did not receive {} gil", PChar->getName(), gil);
            return;
        }

        PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, static_cast<int32>(gil), 0, xi::MsgBasic::Obtains);
    }
}

void DistributeItem(CCharEntity* PChar, CBaseEntity* PEntity, uint16 itemid, uint16 dropRate)
{
    TracyZoneScoped;

    auto   thDropRateFunction = lua["xi"]["combat"]["treasureHunter"]["getDropRate"];
    uint16 thDropRate         = dropRate * 10;

    if (auto* PMob = dynamic_cast<CMobEntity*>(PEntity))
    {
        thDropRate = thDropRateFunction(PMob->m_THLvl, thDropRate);
    }

    if (thDropRate > 0 && (1 + xirand::GetRandomNumber(10000)) <= thDropRate * settings::get<float>("map.DROP_RATE_MULTIPLIER"))
    {
        PChar->PTreasurePool->addItem(itemid, PEntity);
    }
}

/************************************************************************
 *                                                                       *
 *  Allocate experience points                                           *
 *                                                                       *
 ************************************************************************/

void DistributeExperiencePoints(CCharEntity* PChar, CMobEntity* PMob)
{
    TracyZoneScoped;

    uint8      pcinzone = 0;
    uint8      minlevel = 0;
    uint8      maxlevel = GetExpLevel(PChar);
    xi::Region region   = PChar->loc.zone->GetRegionID();

    if (PChar->PParty)
    {
        if (PChar->PParty->GetSyncTarget())
        {
            if (distance(PMob->loc.p, PChar->PParty->GetSyncTarget()->loc.p) >= 100 || PChar->PParty->GetSyncTarget()->health.hp == 0)
            {
                // clang-format off
                    PChar->ForParty([&PMob](CBattleEntity* PMember)
                    {
                        if (PMember->getZone() == PMob->getZone() && distance(PMember->loc.p, PMob->loc.p) < 100)
                        {
                            if (CCharEntity* PChar = dynamic_cast<CCharEntity*>(PMember))
                            {
                                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, 0, xi::MsgBasic::LevelSyncNoExp);
                            }
                        }
                    });
                // clang-format on

                return;
            }
        }
    }

    // clang-format off
        PChar->ForAlliance([&pcinzone, &PMob, &minlevel, &maxlevel](CBattleEntity* PMember)
        {
            if (PMember->getZone() == PMob->getZone() && distance(PMember->loc.p, PMob->loc.p) < 100)
            {
                if (PMember->PPet != nullptr && PMember->PPet->GetMLevel() > maxlevel && PMember->PPet->objtype != TYPE_PET)
                {
                    maxlevel = PMember->PPet->GetMLevel();
                }
                const uint8 memberExpLevel = GetExpLevel(PMember);
                if (memberExpLevel > maxlevel)
                {
                    maxlevel = memberExpLevel;
                }
                else if (memberExpLevel < minlevel)
                {
                    minlevel = memberExpLevel;
                }
                pcinzone++;
            }
        });
    // clang-format on

    pcinzone            = std::max(pcinzone, PMob->m_HiPartySize);
    maxlevel            = std::min<uint8>(std::max(maxlevel, PMob->m_HiPCLvl), 99);
    PMob->m_HiPartySize = pcinzone;
    PMob->m_HiPCLvl     = maxlevel;

    // clang-format off
        PChar->ForAlliance([&PMob, &region, &maxlevel, &pcinzone](CBattleEntity* PPartyMember)
        {
            CCharEntity* PMember = dynamic_cast<CCharEntity*>(PPartyMember);
            if (!PMember || PMember->isDead())
            {
                return;
            }

            const int16 moblevel    = PMob->GetMLevel() + PMob->getMod(xi::Mod::EXP_LVL_MOD);
            const uint8 memberlevel = GetExpLevel(PMember);

            EMobDifficulty mobCheck = CheckMob(maxlevel, PMob);

            if (mobCheck == EMobDifficulty::TooWeak || PMember->getZone() != PMob->getZone())
            {
                return;
            }

            if (distance(PMember->loc.p, PMob->loc.p) > 100)
            {
                PMember->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PMember, PMember, 0, 0, xi::MsgBasic::TooFarForExp);
                return;
            }

            const bool chainActive = PMember->expChain.chainTime > timer::now() || PMember->expChain.chainTime == timer::time_point::min();

            luautils::CalcExpInput input{};
            input.baseExp            = GetBaseExp(maxlevel, moblevel);
            input.mobDifficulty      = static_cast<uint8>(mobCheck);
            input.memberLevel        = memberlevel;
            input.highestMemberLevel = maxlevel;
            input.partySize          = pcinzone;
            // Monipulators only party with each other, so the whole party shares one curve.
            input.memberTNL          = GetExpNEXTLevelForChar(PMember, memberlevel);
            input.highestMemberTNL   = GetExpNEXTLevelForChar(PMember, maxlevel);
            input.regionId           = static_cast<uint8>(region);
            input.chainNumber        = PMember->expChain.chainNumber;
            input.chainActive        = chainActive;

            const auto calcExpResult = luautils::CalculateExperiencePoints(PMember, PMob, input);
            if (!calcExpResult)
            {
                return;
            }

            const uint32 exp         = calcExpResult->exp;
            const bool   wasChained  = calcExpResult->wasChained;
            const uint16 chainWindow = calcExpResult->chainWindow;

            if (chainWindow > 0)
            {
                PMember->expChain.chainTime = timer::now() + std::chrono::seconds(chainWindow);
                if (!wasChained)
                {
                    PMember->expChain.chainNumber = 1;
                }
            }

            charutils::AddExperiencePoints(false, true, false, PMember, PMob, exp, mobCheck, wasChained);
        });
    // clang-format on
}

/************************************************************************
 *                                                                       *
 *  Allocate capacity points                                             *
 *                                                                       *
 ************************************************************************/

void DistributeCapacityPoints(CCharEntity* PChar, CMobEntity* PMob)
{
    TracyZoneScoped;

    // TODO: Capacity Points cannot be gained in Abyssea or Reives.  In addition, Gates areas,
    //       Ra'Kaznar, Escha, and Reisenjima reduce party penalty for capacity points earned.
    xi::ZoneId zone     = PChar->loc.zone->GetID();
    uint8      mobLevel = PMob->GetMLevel();

    PChar->ForAlliance(
        [&PMob, &zone, &mobLevel](CBattleEntity* PPartyMember)
        {
            CCharEntity* PMember = dynamic_cast<CCharEntity*>(PPartyMember);

            if (!PMember || PMember->isDead() || (PMember->loc.zone->GetID() != zone))
            {
                // Do not grant Capacity points if null, Dead, or in a different area
                return;
            }

            // FFXIclopedia: Monipulators earn no capacity points.
            if (PMember->m_PMonstrosity != nullptr || !hasKeyItem(PMember, xi::KeyItem::JobBreaker) || PMember->GetMLevel() < 99)
            {
                // Do not grant Capacity points without Job Breaker or Level 99
                return;
            }

            bool  chainActive = false;
            int16 levelDiff   = mobLevel - 99; // Passed previous 99 check, no need to calculate

            // Capacity Chains are only granted for Mobs level 100+
            // Ref: https://www.bg-wiki.com/ffxi/Job_Points
            float capacityPoints = 0;

            if (mobLevel > 99)
            {
                // Base Capacity Point formula derived from the table located at:
                // https://ffxiclopedia.fandom.com/wiki/Job_Points#Capacity_Points
                capacityPoints = 0.0089 * std::pow(levelDiff, 3) + 0.0533 * std::pow(levelDiff, 2) + 3.7439 * levelDiff + 89.7;

                if (PMember->capacityChain.chainTime > timer::now() || PMember->capacityChain.chainTime == timer::time_point::min())
                {
                    chainActive = true;

                    // TODO: Needs verification, pulled from: https://www.bluegartr.com/threads/120445-Job-Points-discussion?p=6138288&viewfull=1#post6138288
                    // Assumption: Chain0 is no bonus, Chains 10+ capped at 1.5 value, f(chain) = 1 + 0.05 * chain
                    float chainModifier = std::min(1 + 0.05 * PMember->capacityChain.chainNumber, 1.5);
                    capacityPoints *= chainModifier;
                }
                else
                {
                    // TODO: Capacity Chain Timer is reduced after Chain 30
                    PMember->capacityChain.chainTime   = timer::now() + 30s;
                    PMember->capacityChain.chainNumber = 1;
                }

                if (chainActive)
                {
                    PMember->capacityChain.chainTime = timer::now() + 30s;
                }

                capacityPoints = AddCapacityBonus(PMember, capacityPoints);
                AddCapacityPoints(PMember, PMob, capacityPoints, levelDiff, chainActive);
            }
        });
}

/************************************************************************
 *                                                                       *
 *  Return adjusted Capacity point value based on bonuses                *
 *  Note: rawBonus uses whole number percentage values until returning   *
 *                                                                       *
 ************************************************************************/

auto AddCapacityBonus(CCharEntity* PChar, uint16 capacityPoints) -> uint16
{
    TracyZoneScoped;

    float rawBonus = 0;

    // COMMITMENT from Capacity Bands

    if (PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Commitment) && PChar->loc.zone->GetRegionID() != xi::Region::Abyssea)
    {
        CStatusEffect* commitment = PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::Commitment);
        int16          percentage = commitment->GetPower();
        int16          cap        = commitment->GetSubPower();
        rawBonus += std::clamp<int32>(((capacityPoints * percentage) / 100), 0, cap);
        commitment->SetSubPower(cap -= rawBonus);

        if (cap <= 0)
        {
            PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Commitment);
        }
    }

    // Mod::CAPACITY_BONUS is currently used for JP Gifts, and can easily be used elsewhere
    // This value is stored as uint, as a whole number percentage value
    rawBonus += PChar->getMod(xi::Mod::CAPACITY_BONUS);

    // Unity Concord Ranking: 2 * (Unity Ranking - 1)
    uint8 unity = PChar->profile.unity_leader;
    if (unity >= 1 && unity <= 11)
    {
        rawBonus += 2 * (roeutils::RoeSystem.unityLeaderRank[unity - 1] - 1);
    }

    // RoE Objectives
    for (const auto& recordValue : roeCapacityBonusRecords)
    {
        if (roeutils::GetEminenceRecordCompletion(PChar, recordValue.first))
        {
            rawBonus += recordValue.second;
        }
    }

    // RoV Key Items - Fuchsia, Puce, Ochre (30%)
    for (auto capacityBonusKeyItem : capacityBonusKeyItems)
    {
        if (hasKeyItem(PChar, capacityBonusKeyItem))
        {
            rawBonus += 30;
        }
    }

    capacityPoints *= 1.0f + rawBonus / 100;
    return capacityPoints;
}

/************************************************************************
 *                                                                       *
 *  Add Capacity Points to an individual player                          *
 *                                                                       *
 ************************************************************************/

void AddCapacityPoints(CCharEntity* PChar, CBaseEntity* PMob, uint32 capacityPoints, int16 levelDiff, bool isCapacityChain)
{
    TracyZoneScoped;

    if (PChar->isDead())
    {
        return;
    }

    capacityPoints = (uint32)(capacityPoints * settings::get<float>("map.EXP_RATE"));

    if (capacityPoints > 0)
    {
        // Capacity Chains start at lv100 mobs
        if (levelDiff >= 1 && isCapacityChain)
        {
            if (PChar->capacityChain.chainNumber != 0)
            {
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE2>(PChar, PChar, capacityPoints, PChar->capacityChain.chainNumber, xi::MsgBasic::CapacityChain);
            }
            else
            {
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE2>(PChar, PChar, capacityPoints, 0, xi::MsgBasic::CapacityPointsGained);
            }
            PChar->capacityChain.chainNumber++;
        }
        else
        {
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE2>(PChar, PChar, capacityPoints, 0, xi::MsgBasic::CapacityPointsGained);
        }

        // Add capacity points
        if (PChar->PJobPoints->AddCapacityPoints(capacityPoints))
        {
            PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE2>(PChar, PMob, PChar->PJobPoints->GetJobPoints(), 0, xi::MsgBasic::JobPointGained));
        }
        PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::JOB_POINTS>(PChar);

        if (PMob != PChar) // Only mob kills count for gain EXP records
        {
            roeutils::event(ROE_EXPGAIN, PChar, RoeDatagram("capacity", capacityPoints));
        }
    }
}

/************************************************************************
 *                                                                       *
 *  Losing exp on death. retainPercent is the amount of exp to be        *
 *  saved on death, e.g. 0.05 = retain 5% of lost exp. A value of        *
 *  1 means no exp loss. A value of 0 means full exp loss.               *
 *                                                                       *
 ************************************************************************/

void DelExperiencePoints(CCharEntity* PChar, float retainPercent, uint16 forcedXpLoss)
{
    TracyZoneScoped;

    if (retainPercent > 1.0f || retainPercent < 0.0f)
    {
        ShowWarning("Invalid retainPercent value (%f) received.", retainPercent);
        return;
    }

    if (settings::get<uint8>("map.EXP_LOSS_LEVEL") > 99 || settings::get<uint8>("map.EXP_LOSS_LEVEL") < 1)
    {
        ShowWarning("Invalid EXP_LOSS_LEVEL setting value was obtained (%d).", settings::get<uint8>("map.EXP_LOSS_LEVEL"));
        return;
    }

    if (PChar->GetMLevel() < settings::get<uint8>("map.EXP_LOSS_LEVEL") && forcedXpLoss == 0)
    {
        return;
    }

    // MONs don't lose exp on death
    if (PChar->m_PMonstrosity != nullptr)
    {
        return;
    }

    uint8  mLevel  = (PChar->m_LevelRestriction != 0 && PChar->m_LevelRestriction < PChar->GetMLevel()) ? PChar->m_LevelRestriction : PChar->GetMLevel();
    uint16 exploss = mLevel <= 67 ? (GetExpNEXTLevel(mLevel) * 8) / 100 : 2400;

    if (mLevel <= 24 && settings::get<bool>("map.USE_PRE_ABYSSEA_EXP_LOSS_TIERS"))
    {
        exploss = (GetExpNEXTLevel(mLevel) * 10) / 100;
    }

    if (forcedXpLoss > 0)
    {
        // Override normal XP loss with specified value.
        exploss = forcedXpLoss;
    }
    else
    {
        // Apply retention percent
        exploss = (uint16)(exploss * (1 - retainPercent));
        exploss = (uint16)(exploss * settings::get<float>("map.EXP_LOSS_RATE"));
    }

    // Save exp lost.
    PChar->setCharVar("expLost", exploss);

    // Handle deleveling
    if (PChar->jobs.exp[static_cast<uint8>(PChar->GetMJob())] < exploss)
    {
        if (PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())] > 1)
        {
            // de-level!
            int32 lowerLevelMaxExp = GetExpNEXTLevel(PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())] - 1);
            exploss -= PChar->jobs.exp[static_cast<uint8>(PChar->GetMJob())];
            PChar->jobs.exp[static_cast<uint8>(PChar->GetMJob())] = std::max(0, lowerLevelMaxExp - exploss);
            PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())] -= 1;

            if (PChar->m_LevelRestriction == 0 || PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())] < PChar->m_LevelRestriction)
            {
                PChar->SetMLevel(PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())]);
                PChar->SetSLevel(PChar->jobs.job[static_cast<uint8>(PChar->GetSJob())]);
            }

            jobpointutils::RefreshGiftMods(PChar);
            BuildingCharSkillsTable(PChar);
            CalculateStats(PChar);
            CheckValidEquipment(PChar, true);

            BuildingCharAbilityTable(PChar);
            BuildingCharTraitsTable(PChar);
            BuildingCharWeaponSkills(PChar);

            PChar->pushPacket<GP_SERV_COMMAND_JOB_INFO>(PChar);
            PChar->pushPacket<CCharStatusPacket>(PChar);
            PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
            PChar->pushPacket<GP_SERV_COMMAND_ABIL_RECAST>(PChar);
            PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
            PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MERITS>(PChar);
            PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY1>(PChar);
            PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY2>(PChar);
            charutils::SendExtendedJobPackets(PChar);
            PChar->pushPacket<CCharSyncPacket>(PChar);

            PChar->UpdateHealth();

            SaveCharStats(PChar);
            SaveCharJob(PChar, PChar->GetMJob());

            if (PChar->PParty != nullptr)
            {
                if (PChar->PParty->GetSyncTarget() == PChar)
                {
                    PChar->PParty->RefreshSync();
                }
                PChar->PParty->ReloadParty();
            }

            PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE2>(PChar, PChar, PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())], 0, xi::MsgBasic::LevelDown));
            luautils::OnPlayerLevelDown(PChar);
            PChar->updatemask |= UPDATE_HP;
        }
        else
        {
            PChar->jobs.exp[static_cast<uint8>(PChar->GetMJob())] = 0;
        }
    }
    else
    {
        PChar->jobs.exp[static_cast<uint8>(PChar->GetMJob())] -= exploss;
    }

    SaveCharExp(PChar, PChar->GetMJob());
    PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS>(PChar);
}

/************************************************************************
 *                                                                       *
 *  Add experience points to the specified character                     *
 *                                                                       *
 ************************************************************************/

void AddExperiencePoints(bool expFromRaise, bool awardRegionPoints, bool fromScripts, CCharEntity* PChar, CBaseEntity* PMob, uint32 exp, EMobDifficulty mobCheck, bool isexpchain, bool allowLimitPoints)
{
    TracyZoneScoped;

    if (PChar->isDead() && !expFromRaise)
    {
        return;
    }

    // Scripts have their own settings in main.lua settings. This is for exp from combat.
    if (!expFromRaise && !fromScripts)
    {
        exp = (uint32)(exp * settings::get<float>("map.EXP_RATE"));
    }
    uint16 currentExp  = PChar->jobs.exp[static_cast<uint8>(PChar->GetMJob())];
    bool   onLimitMode = false;

    // Incase player de-levels to 74 on the field
    if (PChar->MeritMode && PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())] > 74 && !expFromRaise)
    {
        onLimitMode = true;
    }

    // we check if the player is level capped and max exp..
    if (PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())] > 74 && PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())] >= PChar->jobs.genkai &&
        PChar->jobs.exp[static_cast<uint8>(PChar->GetMJob())] == GetExpNEXTLevelForChar(PChar, PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())]) - 1)
    {
        onLimitMode = true;
    }

    // EXP scrolls and Monipulators cannot gain limit points.
    if (!allowLimitPoints || PChar->m_PMonstrosity)
    {
        onLimitMode = false;
    }

    // exp added from raise shouldn't display a message. Don't need a message for zero exp either
    // EXP scrolls send the gain message in the item action.
    if (!expFromRaise && exp > 0 && allowLimitPoints)
    {
        if (mobCheck >= EMobDifficulty::EvenMatch && isexpchain)
        {
            if (PChar->expChain.chainNumber != 0)
            {
                if (onLimitMode)
                {
                    PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE2>(PChar, PChar, exp, PChar->expChain.chainNumber, xi::MsgBasic::LimitChain);
                }
                else
                {
                    PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE2>(PChar, PChar, exp, PChar->expChain.chainNumber, xi::MsgBasic::ExpChain);
                }
            }
            else
            {
                if (onLimitMode)
                {
                    PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE2>(PChar, PChar, exp, 0, xi::MsgBasic::LimitPointsGained);
                }
                else
                {
                    PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE2>(PChar, PChar, exp, 0, xi::MsgBasic::ExperiencePointsGained);
                }
            }
            PChar->expChain.chainNumber++;
        }
        else
        {
            if (onLimitMode)
            {
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE2>(PChar, PChar, exp, 0, xi::MsgBasic::LimitPointsGained);
            }
            else
            {
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE2>(PChar, PChar, exp, 0, xi::MsgBasic::ExperiencePointsGained);
            }
        }
    }

    if (onLimitMode)
    {
        // add limit points
        if (PChar->PMeritPoints->AddLimitPoints(exp))
        {
            PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE2>(PChar, PMob, PChar->PMeritPoints->GetMeritPoints(), 0, xi::MsgBasic::MeritPointGained));
        }
    }
    else
    {
        // add normal exp
        PChar->jobs.exp[static_cast<uint8>(PChar->GetMJob())] += exp;
    }

    if (!expFromRaise && !fromScripts && awardRegionPoints)
    {
        xi::Region region = PChar->loc.zone->GetRegionID();

        // Should this user be awarded conquest points..
        if (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Signet) && (region >= xi::Region::Ronfaure && region <= xi::Region::Jeuno))
        {
            // Add CP to the player.
            conquest::AddConquestPoints(PChar, exp);

            // Add influence for the player's region.
            // TODO: Chain exp should not affect influence.
            conquest::GainInfluencePoints(PChar, exp);
        }

        // Should this user be awarded imperial standing..
        if (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Sanction) && (region >= xi::Region::WestAhtUrhgan && region <= xi::Region::Alzadaal))
        {
            charutils::AddPoints(PChar, "imperial_standing", (int32)(exp * 0.1f));
            PChar->pushPacket<GP_SERV_COMMAND_CONQUEST>(PChar);
        }

        // TODO: WOTG Expansion Sigil

        // Cruor Drops in Abyssea zones.
        const auto Pzone = PChar->getZone();
        if (zoneutils::GetCurrentRegion(Pzone) == xi::Region::Abyssea)
        {
            uint16 TextID = luautils::GetTextIDVariable(Pzone, "CRUOR_OBTAINED");
            // uint32 Total  = charutils::GetPoints(PChar, "cruor");
            // uint32 Cruor  = 0; // Need to work out how to do cruor chains, until then no cruor will drop unless this line is customized for non retail play.

            if (TextID == 0)
            {
                ShowWarning("Failed to fetch Cruor Message ID for zone: %i", Pzone);
            }

            // TODO: Implement this once formula for Cruor attainment is implemented
            // if (Cruor >= 1)
            // {
            //     PChar->pushPacket<CMessageSpecialPacket>(PChar, TextID, Cruor, Total + Cruor, 0, 0);
            //     charutils::AddPoints(PChar, "cruor", Cruor);
            // }
        }
    }

    PChar->PAI->EventHandler.triggerListener("EXPERIENCE_POINTS", PChar, PMob, exp);

    // Only kills pay infamy and prestige.
    if (!expFromRaise && !fromScripts)
    {
        if (PChar->m_PMonstrosity != nullptr)
        {
            monstrosity::AddInfamy(PChar, exp);
        }
        else
        {
            monstrosity::AddPrestige(PChar, exp);
        }
    }

    // Player levels up
    if ((currentExp + exp) >= GetExpNEXTLevelForChar(PChar, PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())]) && !onLimitMode)
    {
        if (PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())] >= PChar->jobs.genkai)
        {
            PChar->jobs.exp[static_cast<uint8>(PChar->GetMJob())] = GetExpNEXTLevelForChar(PChar, PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())]) - 1;
            if (PChar->PParty && PChar->PParty->GetSyncTarget() == PChar)
            {
                PChar->PParty->SetSyncTarget("", MsgStd::LevelSyncRemoveIneligibleExp);
            }
        }
        else
        {
            PChar->jobs.exp[static_cast<uint8>(PChar->GetMJob())] -= GetExpNEXTLevelForChar(PChar, PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())]);
            if (PChar->jobs.exp[static_cast<uint8>(PChar->GetMJob())] >= GetExpNEXTLevelForChar(PChar, PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())] + 1))
            {
                PChar->jobs.exp[static_cast<uint8>(PChar->GetMJob())] = GetExpNEXTLevelForChar(PChar, PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())] + 1) - 1;
            }
            PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())] += 1;
            if (PChar->m_PMonstrosity)
            {
                monstrosity::HandleLevelUp(PChar);
            }

            if (PChar->m_LevelRestriction == 0 || PChar->m_LevelRestriction > PChar->GetMLevel())
            {
                PChar->SetMLevel(PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())]);
                PChar->SetSLevel(PChar->jobs.job[static_cast<uint8>(PChar->GetSJob())]);

                jobpointutils::RefreshGiftMods(PChar);
                BuildingCharSkillsTable(PChar);
                CalculateStats(PChar);
                BuildingCharAbilityTable(PChar);
                BuildingCharTraitsTable(PChar);
                BuildingCharWeaponSkills(PChar);
                puppetutils::LoadAutomaton(PChar);
            }
            PChar->PLatentEffectContainer->CheckLatentsJobLevel();

            if (PChar->PParty != nullptr)
            {
                if (PChar->PParty->GetSyncTarget() == PChar)
                {
                    PChar->PParty->RefreshSync();
                }
                PChar->PParty->ReloadParty();
            }

            PChar->UpdateHealth();

            if (!expFromRaise)
            {
                // Level up animation and message
                PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_BATTLE_MESSAGE2>(PChar, PMob, PChar->jobs.job[static_cast<uint8>(PChar->GetMJob())], 0, xi::MsgBasic::LevelUp));
                // Set HP and MP to max range
                PChar->health.hp = PChar->GetMaxHP();
                PChar->health.mp = PChar->GetMaxMP();
            }

            SaveCharStats(PChar);
            SaveCharJob(PChar, PChar->GetMJob());
            SaveCharExp(PChar, PChar->GetMJob());

            PChar->pushPacket<GP_SERV_COMMAND_JOB_INFO>(PChar);
            PChar->pushPacket<CCharStatusPacket>(PChar);
            PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
            PChar->pushPacket<GP_SERV_COMMAND_ABIL_RECAST>(PChar);
            PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
            PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MERITS>(PChar);
            PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY1>(PChar);
            PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY2>(PChar);
            charutils::SendExtendedJobPackets(PChar);
            PChar->pushPacket<CCharSyncPacket>(PChar);
            PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS>(PChar);

            luautils::OnPlayerLevelUp(PChar);
            roeutils::event(ROE_EVENT::ROE_LEVELUP, PChar, RoeDatagramList{});
            PChar->updatemask |= UPDATE_HP;
            return;
        }
    }

    SaveCharStats(PChar);
    SaveCharJob(PChar, PChar->GetMJob());
    SaveCharExp(PChar, PChar->GetMJob());
    PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS>(PChar);

    if (PChar->m_PMonstrosity != nullptr)
    {
        // Retail refreshes the infamy shown in the Monstrosity menu on every gain.
        PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MERITS>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY1>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::JOB_POINTS>(PChar);
    }
    else if (onLimitMode)
    {
        PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MERITS>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY1>(PChar);
        PChar->pushPacket<GP_SERV_COMMAND_MISCDATA::MONSTROSITY2>(PChar);
    }

    if (PMob != PChar) // Only mob kills count for gain EXP records
    {
        roeutils::event(ROE_EXPGAIN, PChar, RoeDatagram("exp", exp));
    }
}

/************************************************************************
 *                                                                       *
 *  Establish a restriction of character level                           *
 *                                                                       *
 ************************************************************************/

void SetLevelRestriction(CCharEntity* PChar, uint8 lvl)
{
    TracyZoneScoped;

    // The effect script does the recapping. A zero duration lasts until removed.
    PChar->StatusEffectContainer->AddStatusEffect(xi::StatusEffect::LevelRestriction,
                                                  std::to_underlying(xi::StatusEffect::LevelRestriction),
                                                  lvl,
                                                  0s,
                                                  0s);

    // The match reapplies the cap on the way back in, so it is never saved. No OnZone: a level sync strips those.
    if (auto* PEffect = PChar->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::LevelRestriction))
    {
        PEffect->SetEffectFlags(PEffect->GetEffectFlags() | xi::StatusEffectFlag::Logout);
    }
}

void SaveCharPosition(CCharEntity* PChar)
{
    TracyZoneScoped;

    if (PChar->status == xi::Status::Disappear)
    {
        return;
    }

    db::preparedStmt("UPDATE chars "
                     "SET "
                     "pos_rot = ?,"
                     "pos_x = ?,"
                     "pos_y = ?,"
                     "pos_z = ?,"
                     "boundary = ? "
                     "WHERE charid = ?",
                     PChar->loc.p.rotation,
                     PChar->loc.p.x,
                     PChar->loc.p.y,
                     PChar->loc.p.z,
                     PChar->loc.boundary,
                     PChar->id);
}

void PersistCharVars(const std::vector<CharVarChange>& rows)
{
    TracyZoneScoped;

    if (rows.empty())
    {
        return;
    }

    db::transaction(
        [&]()
        {
            for (const auto& row : rows)
            {
                PersistCharVar(row.charid, row.name, row.value, row.expiry);
            }
        });
}

void SaveCharPositions(const std::vector<CharPosition>& rows)
{
    TracyZoneScoped;

    if (rows.empty())
    {
        return;
    }

    db::transaction(
        [&]()
        {
            // not an upsert: `chars` has a BEFORE INSERT trigger that fires even on update
            db::executeBulk(
                "UPDATE chars SET pos_rot = ?, pos_x = ?, pos_y = ?, pos_z = ?, boundary = ? WHERE charid = ?",
                rows,
                [](const CharPosition& row)
                {
                    return std::make_tuple(row.rotation, row.x, row.y, row.z, row.boundary, row.charid);
                });
        });
}

void SaveQuestsList(CCharEntity* PChar)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE chars "
                     "SET "
                     "quests = ? "
                     "WHERE charid = ? "
                     "LIMIT 1",
                     PChar->m_questLog,
                     PChar->id);
}

void SaveFame(CCharEntity* PChar)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE char_profile "
                     "SET "
                     "fame_sandoria = ?,"
                     "fame_bastok = ?,"
                     "fame_windurst = ?,"
                     "fame_norg = ?,"
                     "fame_aby_konschtat = ?,"
                     "fame_aby_tahrongi = ?,"
                     "fame_aby_latheine = ?,"
                     "fame_aby_misareaux = ?,"
                     "fame_aby_vunkerl = ?,"
                     "fame_aby_attohwa = ?,"
                     "fame_aby_altepa = ?,"
                     "fame_aby_grauberg = ?,"
                     "fame_aby_uleguerand = ?,"
                     "fame_adoulin = ? "
                     "WHERE charid = ?",
                     PChar->profile.fame.Sandoria,
                     PChar->profile.fame.Bastok,
                     PChar->profile.fame.Windurst,
                     PChar->profile.fame.Norg,
                     PChar->profile.fame.AbysseaKonschtat,
                     PChar->profile.fame.AbysseaTahrongi,
                     PChar->profile.fame.AbysseaLaTheine,
                     PChar->profile.fame.AbysseaMisareaux,
                     PChar->profile.fame.AbysseaVunkerl,
                     PChar->profile.fame.AbysseaAttohwa,
                     PChar->profile.fame.AbysseaAltepa,
                     PChar->profile.fame.AbysseaGrauberg,
                     PChar->profile.fame.AbysseaUleguerand,
                     PChar->profile.fame.Adoulin,
                     PChar->id);
}

/************************************************************************
 *                                                                       *
 *  Save Character Missions                                              *
 *                                                                       *
 ************************************************************************/

void SaveMissionsList(CCharEntity* PChar)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE chars "
                     "LEFT JOIN char_profile USING(charid) "
                     "SET "
                     "missions = ?, "
                     "assault = ?, "
                     "campaign = ?, "
                     "rank_points = ?, "
                     "rank_sandoria = ?, "
                     "rank_bastok = ?, "
                     "rank_windurst = ? "
                     "WHERE charid = ? "
                     "LIMIT 1",
                     PChar->m_missionLog,
                     PChar->m_assaultLog,
                     PChar->m_campaignLog,
                     PChar->profile.rankpoints,
                     PChar->profile.rank[0],
                     PChar->profile.rank[1],
                     PChar->profile.rank[2],
                     PChar->id);
}

/************************************************************************
 *                                                                       *
 *  Save Eminence Records                                                *
 *                                                                       *
 ************************************************************************/

void SaveEminenceData(CCharEntity* PChar)
{
    TracyZoneScoped;

    if (!settings::get<bool>("main.ENABLE_ROE"))
    {
        return;
    }

    db::preparedStmt("UPDATE chars "
                     "SET "
                     "eminence = ? "
                     "WHERE charid = ? "
                     "LIMIT 1",
                     PChar->m_eminenceLog,
                     PChar->id);

    PChar->m_eminenceCache.lastWriteout = timer::now();
}

void SaveCharInventoryCapacity(CCharEntity* PChar)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE char_storage "
                     "SET "
                     "inventory = ?,"
                     "safe = ?,"
                     "locker = ?,"
                     "satchel = ?,"
                     "sack = ?, "
                     "`case` = ?, "
                     "wardrobe = ?, "
                     "wardrobe2 = ?, "
                     "wardrobe3 = ?, "
                     "wardrobe4 = ?, "
                     "wardrobe5 = ?, "
                     "wardrobe6 = ?, "
                     "wardrobe7 = ?, "
                     "wardrobe8 = ? "
                     "WHERE charid = ?",
                     PChar->getStorage(xi::Container::Inventory)->GetSize(),
                     PChar->getStorage(xi::Container::MogSafe)->GetSize(),
                     PChar->getStorage(xi::Container::MogLocker)->GetSize(),
                     PChar->getStorage(xi::Container::MogSatchel)->GetSize(),
                     PChar->getStorage(xi::Container::MogSack)->GetSize(),
                     PChar->getStorage(xi::Container::MogCase)->GetSize(),
                     PChar->getStorage(xi::Container::Wardrobe)->GetSize(),
                     PChar->getStorage(xi::Container::Wardrobe2)->GetSize(),
                     PChar->getStorage(xi::Container::Wardrobe3)->GetSize(),
                     PChar->getStorage(xi::Container::Wardrobe4)->GetSize(),
                     PChar->getStorage(xi::Container::Wardrobe5)->GetSize(),
                     PChar->getStorage(xi::Container::Wardrobe6)->GetSize(),
                     PChar->getStorage(xi::Container::Wardrobe7)->GetSize(),
                     PChar->getStorage(xi::Container::Wardrobe8)->GetSize(),
                     PChar->id);
}

/************************************************************************
 *                                                                       *
 *  Save list of key items                                               *
 *                                                                       *
 ************************************************************************/

void SaveKeyItems(CCharEntity* PChar)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE chars SET keyitems = ? WHERE charid = ? LIMIT 1",
                     PChar->keys,
                     PChar->id);
}

void SaveSpell(CCharEntity* PChar, uint16 spellID)
{
    TracyZoneScoped;

    db::preparedStmt("INSERT IGNORE INTO char_spells "
                     "VALUES (?, ?) LIMIT 1",
                     PChar->id,
                     spellID);
}

void DeleteSpell(CCharEntity* PChar, uint16 spellID)
{
    TracyZoneScoped;

    db::preparedStmt("DELETE FROM char_spells "
                     "WHERE charid = ? AND spellid = ? LIMIT 1",
                     PChar->id,
                     spellID);
}

void SaveLearnedAbilities(CCharEntity* PChar)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE chars SET "
                     "abilities = ?, "
                     "weaponskills = ? "
                     "WHERE charid = ? "
                     "LIMIT 1",
                     PChar->m_LearnedAbilities,
                     PChar->m_LearnedWeaponskills,
                     PChar->id);
}

void SaveTitles(CCharEntity* PChar)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE chars "
                     "LEFT JOIN char_stats USING(charid) "
                     "SET "
                     "titles = ?, "
                     "title = ? "
                     "WHERE charid = ? "
                     "LIMIT 1",
                     PChar->m_TitleList,
                     std::to_underlying(PChar->profile.title),
                     PChar->id);
}

void SaveZonesVisited(CCharEntity* PChar)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE chars "
                     "SET zones = ? "
                     "WHERE charid = ? "
                     "LIMIT 1",
                     PChar->m_ZonesVisitedList,
                     PChar->id);
}

void SavePrevZoneLineID(CCharEntity* PChar, uint32 ZoneLineID)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE chars "
                     "SET pos_prevzonelineid = ? "
                     "WHERE charid = ? "
                     "LIMIT 1",
                     ZoneLineID,
                     PChar->id);
}

auto BuildCharEquipSlots(const CCharEntity* PChar) -> std::vector<CharEquipSlot>
{
    std::vector<CharEquipSlot> rows;

    for (uint8 i = 0; i < 18; ++i)
    {
        if (const auto eloc = PChar->equipLocation(i))
        {
            rows.push_back({ .charid = PChar->id, .equipSlotId = i, .slotId = eloc->Slot, .containerId = static_cast<uint8>(eloc->Container) });
        }
    }

    return rows;
}

void SaveCharEquip(CCharEntity* PChar)
{
    TracyZoneScoped;

    SaveCharEquips({ PChar->id }, BuildCharEquipSlots(PChar));
}

void SaveCharEquips(const std::vector<uint32>& replaceFor, const std::vector<CharEquipSlot>& rows)
{
    TracyZoneScoped;

    if (replaceFor.empty())
    {
        return;
    }

    db::transaction(
        [&]()
        {
            db::executeBulk(
                "DELETE FROM char_equip WHERE charid = ?",
                replaceFor,
                [](uint32 charid)
                {
                    return std::make_tuple(charid);
                });

            db::executeBulk(
                "INSERT INTO char_equip (charid, equipslotid, slotid, containerid) VALUES (?,?,?,?)",
                rows,
                [](const CharEquipSlot& row)
                {
                    return std::make_tuple(row.charid, row.equipSlotId, row.slotId, row.containerId);
                });
        });
}

auto BuildCharAppearance(const CCharEntity* PChar) -> CharAppearance
{
    const look_t* look = [&]()
    {
        if (PChar->getStyleLocked())
        {
            return &PChar->mainlook;
        }

        return &PChar->look;
    }();

    return {
        .charid      = PChar->id,
        .look        = { look->head, look->body, look->hands, look->legs, look->feet, look->main, look->sub, look->ranged },
        .styleItems  = { PChar->styleItems[SLOT_HEAD], PChar->styleItems[SLOT_BODY], PChar->styleItems[SLOT_HANDS], PChar->styleItems[SLOT_LEGS], PChar->styleItems[SLOT_FEET], PChar->styleItems[SLOT_MAIN], PChar->styleItems[SLOT_SUB], PChar->styleItems[SLOT_RANGED] },
        .styleLocked = PChar->getStyleLocked(),
    };
}

void SaveCharAppearances(const std::vector<CharAppearance>& rows)
{
    TracyZoneScoped;

    if (rows.empty())
    {
        return;
    }

    const auto slotRow = [](uint32 charid, const std::array<uint16, 8>& slots)
    {
        return std::make_tuple(charid, slots[0], slots[1], slots[2], slots[3], slots[4], slots[5], slots[6], slots[7]);
    };

    db::transaction(
        [&]()
        {
            // upsert, not update: char_look rows aren't created by the char_insert trigger
            db::executeBulk(
                "INSERT INTO char_look (charid, head, body, hands, legs, feet, main, sub, ranged) VALUES (?,?,?,?,?,?,?,?,?) "
                "ON DUPLICATE KEY UPDATE head = VALUES(head), body = VALUES(body), hands = VALUES(hands), "
                "legs = VALUES(legs), feet = VALUES(feet), main = VALUES(main), sub = VALUES(sub), ranged = VALUES(ranged)",
                rows,
                [&](const CharAppearance& row)
                {
                    return slotRow(row.charid, row.look);
                });

            db::executeBulk(
                "UPDATE chars SET isstylelocked = ? WHERE charid = ?",
                rows,
                [](const CharAppearance& row)
                {
                    return std::make_tuple(row.styleLocked, row.charid);
                });

            db::executeBulk(
                "INSERT INTO char_style (charid, head, body, hands, legs, feet, main, sub, ranged) VALUES (?,?,?,?,?,?,?,?,?) "
                "ON DUPLICATE KEY UPDATE head = VALUES(head), body = VALUES(body), hands = VALUES(hands), "
                "legs = VALUES(legs), feet = VALUES(feet), main = VALUES(main), sub = VALUES(sub), ranged = VALUES(ranged)",
                rows,
                [&](const CharAppearance& row)
                {
                    return slotRow(row.charid, row.styleItems);
                });
        });
}

/************************************************************************
 *                                                                       *
 *  Save some of the current characteristics of the character            *
 *                                                                       *
 ************************************************************************/

void SaveCharStats(CCharEntity* PChar)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE char_stats "
                     "SET hp = ?, mp = ?, mhflag = ?, mjob = ?, sjob = ?, "
                     "pet_id = ?, pet_type = ?, pet_hp = ?, pet_mp = ?, pet_level = ? "
                     "WHERE charid = ?",
                     PChar->health.hp,
                     PChar->health.mp,
                     PChar->profile.mhflag,
                     PChar->GetMJob(),
                     PChar->GetSJob(true),
                     PChar->petZoningInfo.petID,
                     static_cast<uint8>(PChar->petZoningInfo.petType),
                     PChar->petZoningInfo.petHP,
                     PChar->petZoningInfo.petMP,
                     PChar->petZoningInfo.petLevel,
                     PChar->id);

    // These two are jug only variables. We should probably move pet char stats into its own table, but in the meantime
    // we use charvars for jug specific things.
    // setPetZoningInfo never populates jugSpawnTime unless the setting is on, and LoadChar clears
    // the jugpet- vars as it reads them, so there is nothing to write or clear when it is off.
    if (settings::get<bool>("map.KEEP_JUGPET_THROUGH_ZONING"))
    {
        if (PChar->petZoningInfo.jugSpawnTime > timer::time_point{})
        {
            const auto jugTimestamp = earth_time::timestamp(timer::to_utc(PChar->petZoningInfo.jugSpawnTime));
            PChar->setCharVar("jugpet-spawn-time", jugTimestamp);
            PChar->setCharVar("jugpet-duration-seconds", static_cast<int32>(timer::count_seconds(PChar->petZoningInfo.jugDuration)));
        }
        else if (PChar->getCharVar("jugpet-spawn-time") != 0)
        {
            PChar->setCharVar("jugpet-spawn-time", 0);
            PChar->setCharVar("jugpet-duration-seconds", 0);
        }
    }
}

/************************************************************************
 *                                                                       *
 *  Save the char's GM level                                             *
 *                                                                       *
 ************************************************************************/

void SaveCharGMLevel(CCharEntity* PChar)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE chars "
                     "SET gmlevel = ? "
                     "WHERE charid = ? "
                     "LIMIT 1",
                     PChar->m_GMlevel,
                     PChar->id);

    db::preparedStmt("UPDATE char_flags "
                     "SET gmModeEnabled = ? "
                     "WHERE charid = ? "
                     "LIMIT 1",
                     PChar->visibleGmLevel >= 3 ? 1 : 0,
                     PChar->id);
}

void SavePlayerSettings(CCharEntity* PChar)
{
    TracyZoneScoped;

    uint32_t playerSettings = {};
    std::memcpy(&playerSettings, &PChar->playerConfig, sizeof(uint32_t));

    db::preparedStmt("UPDATE chars "
                     "SET "
                     "settings = ? "
                     "WHERE charid = ? "
                     "LIMIT 1",
                     playerSettings,
                     PChar->id);
}

void SaveJobMasterDisplay(CCharEntity* PChar)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE chars "
                     "SET "
                     "job_master = ? "
                     "WHERE charid = ? "
                     "LIMIT 1",
                     PChar->m_jobMasterDisplay,
                     PChar->id);
}

void SaveChatFilterFlags(CCharEntity* PChar)
{
    TracyZoneScoped;

    const auto filters1 = std::bit_cast<uint32_t>(PChar->playerConfig.MessageFilter);
    const auto filters2 = std::bit_cast<uint32_t>(PChar->playerConfig.MessageFilter2);

    db::preparedStmt("UPDATE chars "
                     "SET "
                     "chatfilters_1 = ?, "
                     "chatfilters_2 = ? "
                     "WHERE charid = ? "
                     "LIMIT 1",
                     filters1,
                     filters2,
                     PChar->id);
}

/************************************************************************
 *                                                                       *
 *  Save the char's language preference                                  *
 *                                                                       *
 ************************************************************************/

void SaveLanguages(CCharEntity* PChar)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE chars SET languages = ? WHERE charid = ?", PChar->search.language, PChar->id);
}

/************************************************************************
 *                                                                       *
 *  Save character's nation changes                                      *
 *                                                                       *
 ************************************************************************/

void SaveCharNation(CCharEntity* PChar)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE chars "
                     "SET nation = ? "
                     "WHERE charid = ?",
                     PChar->profile.nation,
                     PChar->id);
}

/************************************************************************
 *                                                                       *
 *  Save character's current campaign allegiance                         *
 *                                                                       *
 ************************************************************************/

void SaveCampaignAllegiance(const CCharEntity* PChar)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE chars "
                     "SET campaign_allegiance = ? "
                     "WHERE charid = ?",
                     PChar->profile.campaign_allegiance,
                     PChar->id);
}

/************************************************************************
 *                                                                       *
 *  Saves character's current moghancement                               *
 *                                                                       *
 ************************************************************************/

void SaveCharMoghancement(const CCharEntity* PChar)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE chars "
                     "SET moghancement = ? "
                     "WHERE charid = ?",
                     PChar->m_moghancementID,
                     PChar->id);
}

/************************************************************************
 *                                                                       *
 *  Save the current levels of the character's jobs                      *
 *                                                                       *
 ************************************************************************/

void SaveCharJob(const CCharEntity* PChar, const xi::Job job)
{
    TracyZoneScoped;

    if (job == xi::Job::NONE || static_cast<uint8>(job) >= MAX_JOBTYPE)
    {
        ShowWarningFmt("Attempt to save Invalid Job with JOBTYPE {}.", static_cast<uint8>(job));
        return;
    }

    const auto query = [&]() -> Maybe<db::Query>
    {
        switch (job)
        {
            case xi::Job::WAR:
                return db::Query("UPDATE char_jobs SET unlocked = ?, war = ? WHERE charid = ? LIMIT 1");
            case xi::Job::MNK:
                return db::Query("UPDATE char_jobs SET unlocked = ?, mnk = ? WHERE charid = ? LIMIT 1");
            case xi::Job::WHM:
                return db::Query("UPDATE char_jobs SET unlocked = ?, whm = ? WHERE charid = ? LIMIT 1");
            case xi::Job::BLM:
                return db::Query("UPDATE char_jobs SET unlocked = ?, blm = ? WHERE charid = ? LIMIT 1");
            case xi::Job::RDM:
                return db::Query("UPDATE char_jobs SET unlocked = ?, rdm = ? WHERE charid = ? LIMIT 1");
            case xi::Job::THF:
                return db::Query("UPDATE char_jobs SET unlocked = ?, thf = ? WHERE charid = ? LIMIT 1");
            case xi::Job::PLD:
                return db::Query("UPDATE char_jobs SET unlocked = ?, pld = ? WHERE charid = ? LIMIT 1");
            case xi::Job::DRK:
                return db::Query("UPDATE char_jobs SET unlocked = ?, drk = ? WHERE charid = ? LIMIT 1");
            case xi::Job::BST:
                return db::Query("UPDATE char_jobs SET unlocked = ?, bst = ? WHERE charid = ? LIMIT 1");
            case xi::Job::BRD:
                return db::Query("UPDATE char_jobs SET unlocked = ?, brd = ? WHERE charid = ? LIMIT 1");
            case xi::Job::RNG:
                return db::Query("UPDATE char_jobs SET unlocked = ?, rng = ? WHERE charid = ? LIMIT 1");
            case xi::Job::SAM:
                return db::Query("UPDATE char_jobs SET unlocked = ?, sam = ? WHERE charid = ? LIMIT 1");
            case xi::Job::NIN:
                return db::Query("UPDATE char_jobs SET unlocked = ?, nin = ? WHERE charid = ? LIMIT 1");
            case xi::Job::DRG:
                return db::Query("UPDATE char_jobs SET unlocked = ?, drg = ? WHERE charid = ? LIMIT 1");
            case xi::Job::SMN:
                return db::Query("UPDATE char_jobs SET unlocked = ?, smn = ? WHERE charid = ? LIMIT 1");
            case xi::Job::BLU:
                return db::Query("UPDATE char_jobs SET unlocked = ?, blu = ? WHERE charid = ? LIMIT 1");
            case xi::Job::COR:
                return db::Query("UPDATE char_jobs SET unlocked = ?, cor = ? WHERE charid = ? LIMIT 1");
            case xi::Job::PUP:
                return db::Query("UPDATE char_jobs SET unlocked = ?, pup = ? WHERE charid = ? LIMIT 1");
            case xi::Job::DNC:
                return db::Query("UPDATE char_jobs SET unlocked = ?, dnc = ? WHERE charid = ? LIMIT 1");
            case xi::Job::SCH:
                return db::Query("UPDATE char_jobs SET unlocked = ?, sch = ? WHERE charid = ? LIMIT 1");
            case xi::Job::GEO:
                return db::Query("UPDATE char_jobs SET unlocked = ?, geo = ? WHERE charid = ? LIMIT 1");
            case xi::Job::RUN:
                return db::Query("UPDATE char_jobs SET unlocked = ?, run = ? WHERE charid = ? LIMIT 1");
            case xi::Job::MON:
                return db::Query("UPDATE char_jobs SET unlocked = ?, mon = ? WHERE charid = ? LIMIT 1");
            default:
                return std::nullopt;
        }
    }();

    if (!query)
    {
        return;
    }

    db::preparedStmt(db::selected(*query), PChar->jobs.unlocked, PChar->jobs.job[static_cast<uint8>(job)], PChar->id);
}

void SaveCharExp(const CCharEntity* PChar, const xi::Job job)
{
    TracyZoneScoped;

    if (job == xi::Job::NONE || static_cast<uint8>(job) >= MAX_JOBTYPE)
    {
        ShowWarningFmt("Attempt to save Char XP with invalid JOBTYPE {}.", static_cast<uint8>(job));
        return;
    }

    const auto query = [&]() -> Maybe<db::Query>
    {
        switch (job)
        {
            case xi::Job::WAR:
                return db::Query("UPDATE char_exp SET war = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::MNK:
                return db::Query("UPDATE char_exp SET mnk = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::WHM:
                return db::Query("UPDATE char_exp SET whm = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::BLM:
                return db::Query("UPDATE char_exp SET blm = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::RDM:
                return db::Query("UPDATE char_exp SET rdm = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::THF:
                return db::Query("UPDATE char_exp SET thf = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::PLD:
                return db::Query("UPDATE char_exp SET pld = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::DRK:
                return db::Query("UPDATE char_exp SET drk = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::BST:
                return db::Query("UPDATE char_exp SET bst = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::BRD:
                return db::Query("UPDATE char_exp SET brd = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::RNG:
                return db::Query("UPDATE char_exp SET rng = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::SAM:
                return db::Query("UPDATE char_exp SET sam = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::NIN:
                return db::Query("UPDATE char_exp SET nin = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::DRG:
                return db::Query("UPDATE char_exp SET drg = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::SMN:
                return db::Query("UPDATE char_exp SET smn = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::BLU:
                return db::Query("UPDATE char_exp SET blu = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::COR:
                return db::Query("UPDATE char_exp SET cor = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::PUP:
                return db::Query("UPDATE char_exp SET pup = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::DNC:
                return db::Query("UPDATE char_exp SET dnc = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::SCH:
                return db::Query("UPDATE char_exp SET sch = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::GEO:
                return db::Query("UPDATE char_exp SET geo = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::RUN:
                return db::Query("UPDATE char_exp SET run = ?, merits = ?, limits = ? WHERE charid = ?");
            case xi::Job::MON:
                return db::Query("UPDATE char_exp SET mon = ?, merits = ?, limits = ? WHERE charid = ?");
            default:
                return std::nullopt;
        }
    }();

    if (!query)
    {
        return;
    }

    db::preparedStmt(db::selected(*query), PChar->jobs.exp[static_cast<uint8>(job)], PChar->PMeritPoints->GetMeritPoints(), PChar->PMeritPoints->GetLimitPoints(), PChar->id);
}

void SaveCharSkills(const CCharEntity* PChar, const uint8 skillID)
{
    TracyZoneScoped;

    if (skillID >= MAX_SKILLTYPE)
    {
        ShowWarningFmt("charutils::SaveCharSkills() - skillID >= MAX_SKILLTYPE.");
        return;
    }

    db::preparedStmt("INSERT INTO char_skills "
                     "SET charid = ?, skillid = ?, value = ?, rank = ? "
                     "ON DUPLICATE KEY UPDATE value = ?, rank = ?",
                     PChar->id,
                     skillID,
                     PChar->RealSkills.skill[skillID],
                     PChar->RealSkills.rank[skillID],
                     PChar->RealSkills.skill[skillID],
                     PChar->RealSkills.rank[skillID]);
}

/************************************************************************
 *                                                                       *
 *  Save Teleports - (homepoints, outposts, maws, etc)                   *
 *                                                                       *
 ************************************************************************/

void SaveTeleport(CCharEntity* PChar, TELEPORT_TYPE type)
{
    TracyZoneScoped;

    switch (type)
    {
        case TELEPORT_TYPE::OUTPOST_SANDY:
        {
            db::preparedStmt("UPDATE char_unlocks SET outpost_sandy = ? WHERE charid = ? LIMIT 1",
                             PChar->teleport.outpostSandy,
                             PChar->id);
        }
        break;
        case TELEPORT_TYPE::OUTPOST_BASTOK:
        {
            db::preparedStmt("UPDATE char_unlocks SET outpost_bastok = ? WHERE charid = ? LIMIT 1",
                             PChar->teleport.outpostBastok,
                             PChar->id);
        }
        break;
        case TELEPORT_TYPE::OUTPOST_WINDY:
        {
            db::preparedStmt("UPDATE char_unlocks SET outpost_windy = ? WHERE charid = ? LIMIT 1",
                             PChar->teleport.outpostWindy,
                             PChar->id);
        }
        break;
        case TELEPORT_TYPE::RUNIC_PORTAL:
        {
            db::preparedStmt("UPDATE char_unlocks SET runic_portal = ? WHERE charid = ? LIMIT 1",
                             PChar->teleport.runicPortal,
                             PChar->id);
        }
        break;
        case TELEPORT_TYPE::PAST_MAW:
        {
            db::preparedStmt("UPDATE char_unlocks SET maw = ? WHERE charid = ? LIMIT 1",
                             PChar->teleport.pastMaw,
                             PChar->id);
        }
        break;
        case TELEPORT_TYPE::CAMPAIGN_SANDY:
        {
            db::preparedStmt("UPDATE char_unlocks SET campaign_sandy = ? WHERE charid = ? LIMIT 1",
                             PChar->teleport.campaignSandy,
                             PChar->id);
        }
        break;
        case TELEPORT_TYPE::CAMPAIGN_BASTOK:
        {
            db::preparedStmt("UPDATE char_unlocks SET campaign_bastok = ? WHERE charid = ? LIMIT 1",
                             PChar->teleport.campaignBastok,
                             PChar->id);
        }
        break;
        case TELEPORT_TYPE::CAMPAIGN_WINDY:
        {
            db::preparedStmt("UPDATE char_unlocks SET campaign_windy = ? WHERE charid = ? LIMIT 1",
                             PChar->teleport.campaignWindy,
                             PChar->id);
        }
        break;
        case TELEPORT_TYPE::HOMEPOINT:
        {
            db::preparedStmt("UPDATE char_unlocks SET homepoints = ? WHERE charid = ? LIMIT 1",
                             PChar->teleport.homepoint,
                             PChar->id);
        }
        break;
        case TELEPORT_TYPE::SURVIVAL:
        {
            db::preparedStmt("UPDATE char_unlocks SET survivals = ? WHERE charid = ? LIMIT 1",
                             PChar->teleport.survival,
                             PChar->id);
        }
        break;
        case TELEPORT_TYPE::ABYSSEA_CONFLUX:
        {
            db::preparedStmt("UPDATE char_unlocks SET abyssea_conflux = ? WHERE charid = ? LIMIT 1",
                             PChar->teleport.abysseaConflux,
                             PChar->id);
        }
        break;
        case TELEPORT_TYPE::WAYPOINT:
        {
            db::preparedStmt("UPDATE char_unlocks SET waypoints = ? WHERE charid = ? LIMIT 1",
                             PChar->teleport.waypoints,
                             PChar->id);
        }
        break;
        case TELEPORT_TYPE::ESCHAN_PORTAL:
        {
            db::preparedStmt("UPDATE char_unlocks SET eschan_portals = ? WHERE charid = ? LIMIT 1",
                             PChar->teleport.eschanPortal,
                             PChar->id);
        }
        break;
        default:
        {
            ShowError("charutils:SaveTeleport: Unknown type parameter.");
        }
        break;
    }
}

void SaveMazeUnlocks(CCharEntity* PChar)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE char_unlocks SET maze_vouchers = ?, maze_runes = ? WHERE charid = ? LIMIT 1",
                     PChar->maze().vouchers,
                     PChar->maze().runes,
                     PChar->id);

    PChar->pushPacket<GP_SERV_COMMAND_DUNGEON>(PChar);
}

void SaveLastLogout(const CCharEntity* PChar)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE chars "
                     "SET last_logout = CURRENT_TIMESTAMP "
                     "WHERE charid = ?",
                     PChar->id);
}

auto hasMogLockerAccess(const CCharEntity* PChar) -> bool
{
    TracyZoneScoped;

    const auto tstamp     = PChar->getCharVar("mog-locker-expiry-timestamp");
    const auto accessType = static_cast<uint32>(PChar->getCharVar("mog-locker-access-type"));
    if (tstamp > 0 && earth_time::vanadiel_timestamp() < static_cast<uint32>(tstamp))
    {
        const auto curZone = PChar->loc.zone;
        switch (accessType)
        {
            case 1: // All areas
                // Allowed if in a zone with a Nomad Moogle or in your own Mog House
                return curZone->CanUseMisc(xi::ZoneMisc::Mogmenu) || PChar->m_moghouseID == PChar->id;
            case 0: // Al Zahbi only
            default:
                const auto zoneId = curZone->GetID();

                // Either in your own MH in Al Zahbi or Whitegate
                if (PChar->m_moghouseID == PChar->id &&
                    (zoneId == xi::ZoneId::AlZahbi || zoneId == xi::ZoneId::AhtUrhganWhitegate))
                {
                    return true;
                }

                // Or in Nashmau where a Nomad Moogle is present.
                if (zoneId == xi::ZoneId::Nashmau)
                {
                    return true;
                }
        };
    }

    return false;
}

auto getQuestStatus(CCharEntity* PChar, uint8 log, uint8 quest) -> uint8
{
    uint8 current  = PChar->m_questLog[log].current[quest / 8] & (1 << (quest % 8));
    uint8 complete = PChar->m_questLog[log].complete[quest / 8] & (1 << (quest % 8));

    return (complete != 0 ? 2 : (current != 0 ? 1 : 0));
}

/************************************************************************
 *                                                                       *
 *  Record now as when the character has died and save it to the db.     *
 *                                                                       *
 ************************************************************************/

void SaveDeathTime(CCharEntity* PChar)
{
    TracyZoneScoped;

    uint32 secondsSinceDeath = static_cast<uint32>(timer::count_seconds(PChar->GetTimeSinceDeath()));
    db::preparedStmt("UPDATE char_stats SET death = ? WHERE charid = ? LIMIT 1", secondsSinceDeath, PChar->id);
}

void SavePlayTime(CCharEntity* PChar)
{
    TracyZoneScoped;

    const timer::duration playDuration = PChar->GetPlayTime();
    const uint32          playtime     = static_cast<uint32>(timer::count_seconds(playDuration));

    db::preparedStmt("UPDATE chars SET playtime = ? WHERE charid = ? LIMIT 1", playtime, PChar->id);

    // Removes new player icon if played for more than the configured number of hours
    const uint32 playtimeLimit = settings::get<uint32>("main.NEW_ADVENTURER_PLAYTIME_LIMIT");
    if (PChar->isNewPlayer() && playDuration >= std::chrono::hours(playtimeLimit))
    {
        PChar->playerConfig.NewAdventurerOffFlg = true;
        PChar->updatemask |= UPDATE_HP;

        SavePlayerSettings(PChar);
    }
}

/************************************************************************
 *                                                                       *
 *  Checks which UnarmedItem to grant when SLOT_MAIN is empty.           *
 *                                                                       *
 ************************************************************************/

void CheckUnarmedWeapon(CCharEntity* PChar)
{
    TracyZoneScoped;

    CItem* PSubslot = PChar->getEquip(SLOT_SUB);

    const auto usesFists = [&]
    {
        // Only MNK species fight with fists.
        if (PChar->m_PMonstrosity != nullptr)
        {
            return PChar->m_PMonstrosity->MainJob == xi::Job::MNK;
        }

        // Main or sub job provides H2H skill, and sub slot is empty.
        return (battleutils::GetSkillRank(xi::SkillType::HandToHand, PChar->GetMJob()) > 0 || battleutils::GetSkillRank(xi::SkillType::HandToHand, PChar->GetSJob()) > 0) &&
               (!PSubslot || !PSubslot->isType(ITEM_EQUIPMENT));
    }();

    if (usesFists)
    {
        PChar->m_Weapons[SLOT_MAIN] = xi::items::unarmedH2H();
        PChar->look.main            = 21; // The secret to H2H animations.  setModelId for UnarmedH2H didn't work.
    }
    else
    {
        PChar->m_Weapons[SLOT_MAIN] = xi::items::unarmed();
        PChar->look.main            = 0;
    }
    BuildingCharWeaponSkills(PChar);
}

auto CheckAbilityAddtype(CCharEntity* PChar, const CAbility* PAbility) -> bool
{
    if (PAbility->getAddType() & ADDTYPE_MERIT)
    {
        if (!PChar->PMeritPoints->GetMerit(static_cast<xi::Merit>(PAbility->getMeritModID())))
        {
            ShowWarning("charutils::CheckAbilityAddtype: Attempt to add invalid Merit Ability (%d).", PAbility->getMeritModID());
            return false;
        }

        if (!(PChar->PMeritPoints->GetMerit(static_cast<xi::Merit>(PAbility->getMeritModID()))->count > 0))
        {
            return false;
        }
    }
    if (PAbility->getAddType() & ADDTYPE_ASTRAL_FLOW)
    {
        if (!PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::AstralFlow))
        {
            return false;
        }
    }
    if (PAbility->getAddType() & ADDTYPE_LEARNED)
    {
        if (!hasLearnedAbility(PChar, PAbility->getID()))
        {
            return false;
        }
    }
    if (PAbility->getAddType() & ADDTYPE_LIGHT_ARTS)
    {
        if (!PChar->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::LightArts, xi::StatusEffect::AddendumWhite }))
        {
            return false;
        }
    }
    if (PAbility->getAddType() & ADDTYPE_DARK_ARTS)
    {
        if (!PChar->StatusEffectContainer->HasStatusEffect({ xi::StatusEffect::DarkArts, xi::StatusEffect::AddendumBlack }))
        {
            return false;
        }
    }
    if ((PAbility->getAddType() & (ADDTYPE_JUGPET | ADDTYPE_CHARMPET)) == (ADDTYPE_JUGPET | ADDTYPE_CHARMPET))
    {
        if (!PChar->PPet || !(PChar->PPet->objtype == TYPE_MOB ||
                              (PChar->PPet->objtype == TYPE_PET && static_cast<CPetEntity*>(PChar->PPet)->getPetType() == PET_TYPE::JUG_PET)))
        {
            return false;
        }
    }
    if ((PAbility->getAddType() & (ADDTYPE_JUGPET | ADDTYPE_CHARMPET)) == ADDTYPE_JUGPET)
    {
        if (!PChar->PPet || PChar->PPet->objtype != TYPE_PET || static_cast<CPetEntity*>(PChar->PPet)->getPetType() != PET_TYPE::JUG_PET)
        {
            return false;
        }
    }
    if ((PAbility->getAddType() & (ADDTYPE_JUGPET | ADDTYPE_CHARMPET)) == ADDTYPE_CHARMPET)
    {
        if (!PChar->PPet || PChar->PPet->objtype != TYPE_MOB)
        {
            return false;
        }
    }
    if (PAbility->getAddType() & ADDTYPE_AVATAR)
    {
        if (!PChar->PPet || PChar->PPet->objtype != TYPE_PET || static_cast<CPetEntity*>(PChar->PPet)->getPetType() != PET_TYPE::AVATAR)
        {
            return false;
        }

        // Alexander, Odin and Atomos grant no abilities (Assault, Release...) to the master.
        const auto* petEntity = static_cast<CPetEntity*>(PChar->PPet);
        if (petEntity->petID() == PETID_ALEXANDER || petEntity->petID() == PETID_ODIN || petEntity->petID() == PETID_ATOMOS)
        {
            return false;
        }
    }
    if (PAbility->getAddType() & ADDTYPE_AUTOMATON)
    {
        if (!PChar->PPet || PChar->PPet->objtype != TYPE_PET || static_cast<CPetEntity*>(PChar->PPet)->getPetType() != PET_TYPE::AUTOMATON)
        {
            return false;
        }
    }
    return true;
}

void RemoveInvisible(const CCharEntity* PChar)
{
    if (PChar && PChar->StatusEffectContainer)
    {
        PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Invisible);
    }
}

void RemoveStratagems(CCharEntity* PChar, CSpell* PSpell)
{
    if (PSpell->getSpellGroup() == xi::SpellGroup::White)
    {
        // rapture to be deleted in applicable scripts
        PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Penury);
        PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Celerity);
        PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Enlightenment);
        PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Altruism);
        PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Tranquility);
        if (PSpell->getAOE() == xi::SpellAoe::RadialAcce)
        {
            PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Accession);
        }
        if (PSpell->getSkillType() == xi::SkillType::EnhancingMagic)
        {
            PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Perpetuance);
        }
    }
    else if (PSpell->getSpellGroup() == xi::SpellGroup::Black)
    {
        // ebullience to be deleted in applicable scripts
        PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Parsimony);
        PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Alacrity);
        PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Enlightenment);
        PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Focalization);
        PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Equanimity);
        if (PSpell->getAOE() == xi::SpellAoe::RadialMani)
        {
            PChar->StatusEffectContainer->DelStatusEffect(xi::StatusEffect::Manifestation);
        }
    }
}

void RemoveAllEquipMods(CCharEntity* PChar)
{
    for (uint8 slotID = 0; slotID < 16; ++slotID)
    {
        CItemEquipment* PItem = PChar->getEquip((SLOTTYPE)slotID);
        if (PItem)
        {
            PChar->delEquipModifiers(PItem);
            if (PItem->getReqLvl() <= PChar->GetMLevel())
            {
                PChar->PLatentEffectContainer->DelLatentEffects(PItem->getReqLvl(), slotID);
                PChar->PLatentEffectContainer->CheckLatentsEquip(slotID);
            }
        }
    }
}

void ApplyAllEquipMods(CCharEntity* PChar)
{
    for (uint8 slotID = 0; slotID < 16; ++slotID)
    {
        CItemEquipment* PItem = PChar->getEquip((SLOTTYPE)slotID);
        if (PItem)
        {
            PChar->addEquipModifiers(PItem);
            if (PItem->getReqLvl() <= PChar->GetMLevel())
            {
                PChar->PLatentEffectContainer->AddLatentEffects(PItem->latentList, PItem->getReqLvl(), slotID);
                PChar->PLatentEffectContainer->CheckLatentsEquip(slotID);
            }
        }
    }
}

void ClearTempItems(CCharEntity* PChar, const SendUpdate sendUpdate)
{
    TracyZoneScoped;

    CItemContainer* Temp = PChar->getStorage(xi::Container::TempItems);

    // Otherwise a clear while the player stays in zone leaves the items in the client's list.
    if (sendUpdate)
    {
        for (auto slotID = uint8{ 0 }; slotID < Temp->GetSize(); ++slotID)
        {
            if (Temp->GetItem(slotID) != nullptr)
            {
                PChar->pushPacket<GP_SERV_COMMAND_ITEM_NUM>(xi::Container::TempItems, slotID, 0);
            }
        }
    }

    db::preparedStmt("DELETE FROM char_inventory WHERE charid = ? AND location = 3", PChar->id);
    Temp->Clear();

    // A Ballista match narrows this container, so restore the character's real capacity.
    Temp->SetSize(static_cast<uint8>(Temp->GetBuff()));

    if (sendUpdate)
    {
        PChar->pushPacket<GP_SERV_COMMAND_ITEM_MAX>(PChar);
    }
}

void LeaveParty(CCharEntity* PChar)
{
    if (PChar->PParty == nullptr)
    {
        return;
    }

    // A party of one leaves its alliance before it disbands.
    if (PChar->PParty->m_PAlliance && PChar->PParty->HasOnlyOneMember())
    {
        if (PChar->PParty->m_PAlliance->hasOnlyOneParty())
        {
            PChar->PParty->m_PAlliance->dissolveAlliance();
        }
        else
        {
            PChar->PParty->m_PAlliance->removeParty(PChar->PParty);
        }
    }

    PChar->PParty->RemoveMember(PChar);
}

void ReloadParty(CCharEntity* PChar)
{
    TracyZoneScoped;

    const auto rset = db::preparedStmt("SELECT partyid, allianceid, partyflag & ? AS partyflag "
                                       "FROM accounts_sessions s JOIN accounts_parties p ON "
                                       "s.charid = p.charid "
                                       "WHERE p.charid = ? LIMIT 1",
                                       (PARTY_SECOND | PARTY_THIRD),
                                       PChar->id);
    FOR_DB_SINGLE_RESULT(rset)
    {
        auto       partyid     = rset->get<uint32>("partyid");
        auto       allianceid  = rset->get<uint32>("allianceid");
        const auto partynumber = rset->get<uint32>("partyflag");

        // first, parties and alliances must be created or linked if the character's current party has changed
        // for example, joining a party from another server
        if (PChar->PParty)
        {
            if (PChar->PParty->GetPartyID() != partyid)
            {
                PChar->PParty->SetPartyID(partyid);
            }
        }
        else
        {
            // find if party exists on this server already
            CParty* PParty = nullptr;
            // clang-format off
                zoneutils::ForEachZone([partyid, &PParty](CZone* PZone)
                {
                    PZone->ForEachChar([partyid, &PParty](const CCharEntity* PChar)
                    {
                        if (PChar->PParty && PChar->PParty->GetPartyID() == partyid)
                        {
                            PParty = PChar->PParty;
                        }
                    });
                });
            // clang-format on

            // create new party if it doesn't exist already
            if (!PParty)
            {
                PParty = new CParty(partyid);
            }

            PParty->PushMember(PChar);

            // A party saved before entering Monstrosity comes back here, after the job change.
            if (!monstrosity::CanParty(PChar))
            {
                LeaveParty(PChar);
                return;
            }

            // Joins accepted on another process land here instead of CParty::AddMember
            if (PChar->isSeekingParty())
            {
                RemoveSeekFlag(PChar);
            }
        }

        CBattleEntity* PSyncTarget = PChar->PParty->GetSyncTarget();
        if (PSyncTarget && PChar->getZone() == PSyncTarget->getZone() && !(PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::LevelSync)) &&
            PSyncTarget->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::LevelSync) &&
            PSyncTarget->StatusEffectContainer->GetStatusEffect(xi::StatusEffect::LevelSync)->GetDuration() == 0s)
        {
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, 0, PSyncTarget->GetMLevel(), xi::MsgBasic::LevelSyncActivated);
            PChar->StatusEffectContainer->DelStatusEffectsByFlag(xi::StatusEffectFlag::Dispelable);
            PChar->health.tp = 0;
            PChar->updatemask |= UPDATE_HP;
            PChar->StatusEffectContainer->AddStatusEffectSilent(xi::StatusEffect::LevelSync, static_cast<uint16>(xi::StatusEffect::LevelSync), PSyncTarget->GetMLevel(), 0s, 0s);
        }

        if (allianceid != 0)
        {
            if (PChar->PParty->m_PAlliance)
            {
                if (PChar->PParty->m_PAlliance->m_AllianceID != allianceid)
                {
                    PChar->PParty->m_PAlliance->m_AllianceID = allianceid;
                }
            }
            else
            {
                // find if the alliance exists on this server already
                // clang-format off
                    CAlliance* PAlliance = nullptr;
                    zoneutils::ForEachZone([allianceid, &PAlliance](CZone* PZone)
                    {
                        PZone->ForEachChar([allianceid, &PAlliance](CCharEntity* PChar)
                        {
                            if (PChar->PParty && PChar->PParty->m_PAlliance && PChar->PParty->m_PAlliance->m_AllianceID == allianceid)
                            {
                                PAlliance = PChar->PParty->m_PAlliance;
                            }
                        });
                    });
                // clang-format on

                // create new alliance if it doesn't exist on this server already
                if (!PAlliance)
                {
                    PAlliance = new CAlliance(allianceid);
                }

                PAlliance->pushParty(PChar->PParty, partynumber);
            }
        }
        else if (PChar->PParty->m_PAlliance)
        {
            PChar->PParty->m_PAlliance->delParty(PChar->PParty);
        }

        // once parties and alliances have been reassembled, reload the party/parties
        PChar->PParty->ReloadParty();
    }
    else
    {
        if (PChar->PParty)
        {
            PChar->PParty->DelMember(PChar);
        }
        PChar->ReloadPartyDec();
    }

    // A party that was created with trusts disbands if they get dismissed
    if (PChar->PParty && PChar->PParty->IsFormedByTrusts() && PChar->PTrusts.empty())
    {
        PChar->PParty->DisbandParty();
    }
}

void RemoveSeekFlag(CCharEntity* PChar)
{
    PChar->playerConfig.InviteFlg = false;
    PChar->updatemask |= UPDATE_HP;

    SaveCharStats(PChar);
    SavePlayerSettings(PChar);

    PChar->pushPacket<GP_SERV_COMMAND_CONFIG>(PChar);
    PChar->pushPacket<CCharStatusPacket>(PChar);
    PChar->pushPacket<CCharSyncPacket>(PChar);
}

auto IsAidBlocked(CCharEntity* PInitiator, CCharEntity* PTarget) -> bool
{
    if (PTarget->getBlockingAid())
    {
        // clang-format off
            bool inAlliance = false;
            PTarget->ForAlliance([&PInitiator, &inAlliance](CBattleEntity* PEntity)
            {
                if (PEntity->id == PInitiator->id)
                {
                    inAlliance = true;
                }
            });
        // clang-format on

        if (!inAlliance)
        {
            return true;
        }
    }
    return false;
}

void AddPoints(CCharEntity* PChar, const char* type, int32 amount, int32 max)
{
    TracyZoneScoped;

    // Clamped by the database, so a concurrent writer on another connection is not lost.
    if (!AddPointsByCharId(PChar->id, type, amount, max))
    {
        return;
    }

    onPointsChanged(PChar, type);

    if (strcmp(type, "unity_accolades") == 0 && amount > 0)
    {
        float evalPoints = static_cast<float>(amount) / 1000;

        AddPoints(PChar, "current_accolades", amount, std::numeric_limits<int32>::max()); // Do not cap current_accolades

        db::preparedStmt("UPDATE unity_system SET points_current = points_current + ? WHERE leader = ?", evalPoints, PChar->profile.unity_leader);

        roeutils::UpdateUnityTrust(PChar, true);

        PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS>(PChar);
    }
}

auto AddPointsByCharId(const uint32 charId, const char* type, const int32 amount, const int32 max) -> bool
{
    TracyZoneScoped;

    const auto* queries = findCharPointsQueries(type);
    if (queries == nullptr)
    {
        ShowErrorFmt("Invalid type {} for character {}", type, charId);
        return false;
    }

    // Strict mode refuses a value the column can't hold, so the cap never exceeds the column.
    const auto cap = std::clamp<int64>(max, 0, queries->column.max);
    if (!db::preparedStmt(db::selected(queries->add), amount, cap, charId))
    {
        ShowErrorFmt("Failed to award {} to character {}", type, charId);
        return false;
    }

    return true;
}

void SetPoints(CCharEntity* PChar, const char* type, int32 amount)
{
    TracyZoneScoped;

    const auto* queries = findCharPointsQueries(type);
    if (queries == nullptr)
    {
        ShowErrorFmt("charutils::SetPoints: Invalid type {} for {}", type, PChar->getName());
        return;
    }

    // Strict mode refuses a value the column can't hold, so clamp it as a non-strict server would.
    const auto value = static_cast<int32>(std::clamp<int64>(amount, queries->column.min, queries->column.max));
    if (value != amount)
    {
        ShowWarningFmt("Clamped {} for {} from {} to {}", type, PChar->getName(), amount, value);
    }

    if (!db::preparedStmt(db::selected(queries->update), value, PChar->id))
    {
        ShowErrorFmt("Failed to save {} for {}", type, PChar->getName());
    }

    onPointsChanged(PChar, type);
}

auto GetPoints(CCharEntity* PChar, const char* type) -> int32
{
    TracyZoneScoped;

    const auto* queries = findCharPointsQueries(type);
    if (queries == nullptr)
    {
        ShowErrorFmt("charutils::GetPoints: Invalid type {} for {}", type, PChar->getName());
        return 0;
    }

    const auto rset = db::preparedStmt(db::selected(queries->select), PChar->id);
    if (rset && rset->rowsCount() && rset->next())
    {
        return rset->get<int32>(0);
    }

    return 0;
}

void CheckCharPointsQueries()
{
    const auto tableColumns = db::getTableColumnNames("char_points");
    for (const auto& name : tableColumns)
    {
        if (name != "charid" && findCharPointsQueries(name) == nullptr)
        {
            ShowWarningFmt("char_points column {} has no query in char_points_queries.h and can't be read or written", name);
        }
    }

    for (const auto& column : charPointsColumns)
    {
        if (std::ranges::find(tableColumns, column.name) == tableColumns.end())
        {
            ShowWarningFmt("char_points_queries.h names {}, which char_points doesn't have", column.name);
        }
    }
}

void SetUnityLeader(CCharEntity* PChar, uint8 leaderID)
{
    TracyZoneScoped;

    if (leaderID < 1 || leaderID > 11)
    {
        return;
    }

    PChar->profile.unity_leader = leaderID;
    if (PChar->PUnityChat)
    {
        unitychat::DelOnlineMember(PChar, PChar->PUnityChat->getLeader());
    }
    unitychat::AddOnlineMember(PChar, PChar->profile.unity_leader);

    db::preparedStmt("UPDATE char_profile SET unity_leader = ? WHERE charid = ?", PChar->profile.unity_leader, PChar->id);
}

auto GetConquestPointsName(CCharEntity* PChar) -> std::string
{
    switch (PChar->profile.nation)
    {
        case xi::Nation::Sandoria:
            return "sandoria_cp";
        case xi::Nation::Bastok:
            return "bastok_cp";
        case xi::Nation::Windurst:
            return "windurst_cp";
        default:
            ShowError("Invalid nation received, returning nothing.");
            return "";
    }
}

auto SendToZone(CCharEntity* PChar, const xi::ZoneId zoneId) -> bool
{
    TracyZoneScoped;

    if (PChar->PSession->blowfish.status == BLOWFISH_PENDING_ZONE)
    {
        return false;
    }

    auto ipp = IPP(zoneutils::GetZoneIPP(zoneId));
    if (ipp.getIP() == 0)
    {
        ShowErrorFmt("charutils::SendToZone : Invalid zoneId {}", zoneId);
        return false;
    }

    if (zoneutils::IsZoneAtPlayerCap(zoneId, PChar->m_GMlevel > 0))
    {
        ShowInfoFmt("charutils::SendToZone : zone {} at player cap, denying {} (gm={})", zoneId, PChar->name, PChar->m_GMlevel);
        return false;
    }

    db::preparedStmt("UPDATE chars "
                     "SET pos_zone = ?, pos_prevzone = ?, pos_rot = ?,"
                     "pos_x = ?, pos_y = ?, pos_z = ?,"
                     "moghouse = ?, boundary = ? "
                     "WHERE charid = ?",
                     PChar->loc.destination,
                     (PChar->inMogHouse() || PChar->loc.destination == PChar->getZone()) ? PChar->loc.prevzone : PChar->getZone(),
                     PChar->loc.p.rotation,
                     PChar->loc.p.x,
                     PChar->loc.p.y,
                     PChar->loc.p.z,
                     PChar->m_moghouseID,
                     PChar->loc.boundary,
                     PChar->id);

    if (PChar->shouldPetPersistThroughZoning())
    {
        PChar->setPetZoningInfo();
    }
    else
    {
        PChar->resetPetZoningInfo();
    }

    // If player somehow gets zoned, force crit fail their synth
    if (PChar->activeTransaction<SynthTransaction>())
    {
        charutils::forceSynthCritFail("SendToZone", PChar);
    }

    PChar->requestedZoneChange = true;
    PChar->requestedWarp       = WarpRequest::None; // a previous warp can get us here, which could infinitely loop. So un-request warp.

    PChar->PSession->zone_ipp = {};
    PChar->pushPacket<GP_SERV_COMMAND_LOGOUT>(GP_GAME_LOGOUT_STATE::ZONECHANGE, IPP(ipp));

    PChar->status = xi::Status::Disappear;

    // Save pet if any
    if (PChar->shouldPetPersistThroughZoning())
    {
        PChar->setPetZoningInfo();
    }

    return true;
}

void SendDisconnect(CCharEntity* PChar)
{
    TracyZoneScoped;

    SaveCharPosition(PChar);
    PChar->clearPacketList();

    PChar->loc.destination     = ZONE_NO_DESTINATION;
    PChar->status              = xi::Status::Shutdown;
    PChar->requestedZoneChange = true;

    // Save pet if any
    if (PChar->shouldPetPersistThroughZoning())
    {
        PChar->setPetZoningInfo();
    }

    PChar->pushPacket<GP_SERV_COMMAND_LOGOUT>(GP_GAME_LOGOUT_STATE::LOGOUT, IPP());
}

// This is just an alias for SendDisconnect?
void ForceLogout(CCharEntity* PChar)
{
    charutils::SendDisconnect(PChar);
}

void ForceRezone(CCharEntity* PChar)
{
    PChar->loc.destination = PChar->getZone();
    PChar->status          = xi::Status::Disappear;
    PChar->loc.boundary    = 0;

    PChar->clearPacketList();

    PChar->requestedZoneChange = true;

    // Save pet if any
    if (PChar->shouldPetPersistThroughZoning())
    {
        PChar->setPetZoningInfo();
    }
}

auto HomePoint(CCharEntity* PChar, bool resetHPMP) -> bool
{
    TracyZoneScoped;

    if (zoneutils::IsZoneAtPlayerCap(PChar->profile.home_point.destination, PChar->m_GMlevel > 0))
    {
        PChar->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(0, 0, MsgStd::CouldNotEnter);
        PChar->requestedWarp = WarpRequest::None;
        return false;
    }

    // player initiated warp/warp 2 or otherwise
    if (resetHPMP)
    {
        // remove weakness on homepoint
        PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::Weakness);
        PChar->StatusEffectContainer->DelStatusEffectSilent(xi::StatusEffect::LevelSync);

        PChar->SetDeathTime(timer::time_point::min());

        PChar->health.hp = PChar->GetMaxHP();
        PChar->health.mp = PChar->GetMaxMP();

        // Homepointing increases beastmen influence.
        const xi::Region deathRegion = PChar->loc.zone->GetRegionID();
        if (deathRegion <= xi::Region::TavnazianArchipelago &&
            PChar->GetMLevel() >= settings::get<uint8>("map.MINIMUM_LEVEL_CONQUEST_INFUENCE_LOSS"))
        {
            conquest::AddPlayerHomepoints(1, deathRegion);
        }
    }

    PChar->loc.boundary    = 0;
    PChar->loc.p           = PChar->profile.home_point.p;
    PChar->loc.destination = PChar->profile.home_point.destination;

    PChar->status    = xi::Status::Disappear;
    PChar->animation = xi::Animation::None;
    PChar->updatemask |= UPDATE_HP;

    PChar->clearPacketList();
    return SendToZone(PChar, PChar->loc.destination);
}

auto AddWeaponSkillPoints(CCharEntity* PChar, SLOTTYPE slotid, int wspoints) -> bool
{
    TracyZoneScoped;

    CItemWeapon* PWeapon = dynamic_cast<CItemWeapon*>(PChar->m_Weapons[slotid]);

    if (PWeapon && PWeapon->isUnlockable() && !PWeapon->isUnlocked())
    {
        if (PWeapon->addWsPoints(wspoints))
        {
            // weapon is now broken
            charutils::BuildingCharWeaponSkills(PChar);
            PChar->PLatentEffectContainer->CheckLatentsWeaponBreak(slotid);
            PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS>(PChar);
            PChar->pushPacket<GP_SERV_COMMAND_COMMAND_DATA>(PChar);
        }

        return true;
    }
    return false;
}

auto GetCharVar(CCharEntity* PChar, const std::string& var) -> int32
{
    if (PChar == nullptr)
    {
        return 0;
    }

    return PChar->getCharVar(var);
}

void SetCharVar(uint32 charId, const std::string& var, int32 value, uint32 expiry /* = 0 */)
{
    if (auto player = zoneutils::GetChar(charId))
    {
        player->setCharVar(var, value, expiry);
        return;
    }

    PersistCharVar(charId, var, value, expiry);

    message::send(ipc::CharVarUpdate{
        .charId  = charId,
        .value   = value,
        .expiry  = expiry,
        .varName = var,
    });
}

void SetCharVar(CCharEntity* PChar, const std::string& var, int32 value, uint32 expiry /* = 0 */)
{
    if (PChar == nullptr)
    {
        return;
    }

    return PChar->setCharVar(var, value, expiry);
}

auto ClearCharVarsWithPrefix(CCharEntity* PChar, const std::string& prefix) -> int32
{
    if (PChar == nullptr)
    {
        return 0;
    }

    PChar->clearCharVarsWithPrefix(prefix);
    return 0;
}

void ClearCharVarFromAll(const std::string& varName, bool localOnly)
{
    if (!localOnly)
    {
        db::preparedStmt("DELETE FROM char_vars WHERE varname = ?", varName);
    }

    // clang-format off
        zoneutils::ForEachZone([varName](CZone* PZone)
        {
            PZone->ForEachChar([varName](CCharEntity* PChar)
            {
                PChar->updateCharVarCache(varName, 0);
            });
        });
    // clang-format on
}

void IncrementCharVar(uint32 charId, const std::string& var, int32 value)
{
    db::preparedStmt("INSERT INTO char_vars SET charid = ?, varname = ?, value = ? ON DUPLICATE KEY UPDATE value = value + ?", charId, var, value, value);
}

void IncrementCharVar(CCharEntity* PChar, const std::string& var, int32 value)
{
    if (PChar == nullptr)
    {
        return;
    }

    IncrementCharVar(PChar->id, var, value);

    PChar->removeFromCharVarCache(var);
}

auto FetchCharVar(uint32 charId, const std::string& varName) -> std::pair<int32, uint32>
{
    const auto rset = db::preparedStmt("SELECT value, expiry FROM char_vars WHERE charid = ? AND varname = ? LIMIT 1", charId, varName);

    int32  value  = 0;
    uint32 expiry = 0;

    if (rset && rset->rowsCount() && rset->next())
    {
        value  = rset->get<int32>(0);
        expiry = rset->get<uint32>(1);

        if (expiry > 0 && expiry <= earth_time::timestamp())
        {
            value = 0;
            db::preparedStmt("DELETE FROM char_vars WHERE charid = ? AND varname = ?", charId, varName);
        }
    }

    return { value, expiry };
}

void PersistCharVar(uint32 charId, const std::string& var, int32 value, uint32 expiry /* = 0 */)
{
    if (value == 0)
    {
        db::preparedStmt("DELETE FROM char_vars WHERE charid = ? AND varname = ? LIMIT 1", charId, var);
    }
    else
    {
        db::preparedStmt("INSERT INTO char_vars SET charid = ?, varname = ?, value = ?, expiry = ? ON DUPLICATE KEY UPDATE value = ?, expiry = ?", charId, var, value, expiry, value, expiry);
    }
}

auto getWideScanRange(xi::Job job, uint8 level) -> uint16
{
    // Set Widescan range
    // Distances need verified, based current values off what we had in traits.sql and data at http://wiki.ffxiclopedia.org/wiki/Wide_Scan
    // NOTE: Widescan was formerly piggy backed onto traits (resist slow) but is not a real trait, any attempt to give it a trait will place a dot on
    // characters trait menu.

    // Limit to BST and RNG, and try to use old distance values for tiers
    if (job == xi::Job::RNG)
    {
        // Range for RNG >=80 needs verification.
        if (level >= 80)
        {
            return 350;
        }
        else if (level >= 60)
        {
            return 300;
        }
        else if (level >= 40)
        {
            return 250;
        }
        else if (level >= 20)
        {
            return 200;
        }
        else
        {
            return 150;
        }
    }
    else if (job == xi::Job::BST)
    {
        if (level >= 80)
        {
            return 300;
        }
        else if (level >= 60)
        {
            return 250;
        }
        else if (level >= 40)
        {
            return 200;
        }
        else if (level >= 20 || settings::get<bool>("map.ALL_JOBS_WIDESCAN"))
        {
            return 150;
        }
        else
        {
            return 50;
        }
    }

    // Default to base widescan if not RNG or BST
    if (settings::get<bool>("map.ALL_JOBS_WIDESCAN"))
    {
        return 150;
    }
    else
    {
        return 0;
    }
}

auto getWideScanRange(CCharEntity* PChar) -> uint16
{
    // Get maximum widescan range from main job or sub job
    return std::max(getWideScanRange(PChar->GetMJob(), PChar->GetMLevel()), getWideScanRange(PChar->GetSJob(), PChar->GetSLevel()));
}

void SendTimerPacket(CCharEntity* PChar, uint32 seconds)
{
    PChar->pushPacket<GP_SERV_COMMAND_BATTLEFIELD>(seconds);
}

void SendTimerPacket(CCharEntity* PChar, timer::duration dur)
{
    auto timeLimitSeconds = static_cast<uint32>(timer::count_seconds(dur));
    SendTimerPacket(PChar, timeLimitSeconds);
}

void SendClearTimerPacket(CCharEntity* PChar)
{
    PChar->pushPacket<GP_SERV_COMMAND_BATTLEFIELD>();
}

auto getTraverserEpoch(CCharEntity* PChar) -> earth_time::time_point
{
    TracyZoneScoped;

    const auto rset = db::preparedStmt("SELECT UNIX_TIMESTAMP(traverser_start) AS start FROM char_unlocks WHERE charid = ? LIMIT 1", PChar->id);
    FOR_DB_SINGLE_RESULT(rset)
    {
        return earth_time::time_point(std::chrono::seconds(rset->getOrDefault<uint32>("start", 0)));
    }

    return earth_time::time_point(std::chrono::seconds(0));
}

// TODO: Perhaps allow for optional argument to support GM Commands
void setTraverserEpoch(CCharEntity* PChar)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE char_unlocks SET traverser_start = CURRENT_TIMESTAMP() WHERE charid = ?", PChar->id);
}

auto getClaimedTraverserStones(CCharEntity* PChar) -> uint32
{
    TracyZoneScoped;

    const auto rset = db::preparedStmt("SELECT traverser_claimed FROM char_unlocks WHERE charid = ? LIMIT 1", PChar->id);
    FOR_DB_SINGLE_RESULT(rset)
    {
        return rset->get<uint32>("traverser_claimed");
    }

    return 0;
}

void addClaimedTraverserStones(CCharEntity* PChar, uint16 numStones)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE char_unlocks SET traverser_claimed = traverser_claimed + ? WHERE charid = ?", numStones, PChar->id);
}

void setClaimedTraverserStones(CCharEntity* PChar, uint16 stoneTotal)
{
    TracyZoneScoped;

    db::preparedStmt("UPDATE char_unlocks SET traverser_claimed = ? WHERE charid = ?", stoneTotal, PChar->id);
}

auto getAvailableTraverserStones(CCharEntity* PChar) -> uint32
{
    TracyZoneScoped;

    earth_time::time_point traverserEpoch   = earth_time::time_point::min();
    uint32                 traverserClaimed = 0;

    const auto rset = db::preparedStmt("SELECT UNIX_TIMESTAMP(traverser_start) AS start, traverser_claimed FROM char_unlocks WHERE charid = ? LIMIT 1", PChar->id);
    FOR_DB_SINGLE_RESULT(rset)
    {
        traverserEpoch   = earth_time::time_point(std::chrono::seconds(rset->getOrDefault<uint32>("start", 0)));
        traverserClaimed = rset->get<uint32>("traverser_claimed");
    }

    if (traverserEpoch == earth_time::time_point(std::chrono::seconds(0)))
    {
        // Players cannot accrue Traverser Stones until the epoch has been set.  This is not possible
        // in quests, but is always displayed in player currencies.
        return 0;
    }

    // Handle reduction for Celerity Key Items
    earth_time::duration stoneWaitHours = 20h;
    for (const auto traverserStoneReductionKeyItem : traverserStoneReductionKeyItems)
    {
        if (hasKeyItem(PChar, traverserStoneReductionKeyItem))
        {
            stoneWaitHours -= 4h;
        }
    }

    earth_time::duration elapsedSinceEpoch = earth_time::now() - traverserEpoch;
    uint32               stonesGenerated   = std::chrono::floor<std::chrono::hours>(elapsedSinceEpoch) / stoneWaitHours;

    return stonesGenerated - traverserClaimed;
}

void ReadHistory(CCharEntity* PChar)
{
    TracyZoneScoped;

    if (PChar == nullptr)
    {
        return;
    }

    const auto rset = db::preparedStmt("SELECT enemies_defeated, times_knocked_out, mh_entrances, " // 2
                                       "joined_parties, joined_alliances, spells_cast, "
                                       "abilities_used, ws_used, items_used, "
                                       "chats_sent, npc_interactions, battles_fought, "
                                       "gm_calls, distance_travelled "
                                       "FROM char_history "
                                       "WHERE charid = ? LIMIT 1",
                                       PChar->id);
    FOR_DB_SINGLE_RESULT(rset)
    {
        PChar->m_charHistory.enemiesDefeated   = rset->get<uint32>("enemies_defeated");
        PChar->m_charHistory.timesKnockedOut   = rset->get<uint32>("times_knocked_out");
        PChar->m_charHistory.mhEntrances       = rset->get<uint32>("mh_entrances");
        PChar->m_charHistory.joinedParties     = rset->get<uint32>("joined_parties");
        PChar->m_charHistory.joinedAlliances   = rset->get<uint32>("joined_alliances");
        PChar->m_charHistory.spellsCast        = rset->get<uint32>("spells_cast");
        PChar->m_charHistory.abilitiesUsed     = rset->get<uint32>("abilities_used");
        PChar->m_charHistory.wsUsed            = rset->get<uint32>("ws_used");
        PChar->m_charHistory.itemsUsed         = rset->get<uint32>("items_used");
        PChar->m_charHistory.chatsSent         = rset->get<uint32>("chats_sent");
        PChar->m_charHistory.npcInteractions   = rset->get<uint32>("npc_interactions");
        PChar->m_charHistory.battlesFought     = rset->get<uint32>("battles_fought");
        PChar->m_charHistory.gmCalls           = rset->get<uint32>("gm_calls");
        PChar->m_charHistory.distanceTravelled = rset->get<uint32>("distance_travelled");
    }
}

void WriteHistory(const CCharEntity* PChar)
{
    TracyZoneScoped;

    if (PChar == nullptr)
    {
        return;
    }

    db::preparedStmt(
        "INSERT INTO char_history SET "
        "charid = ?, "
        "enemies_defeated = ?, "
        "times_knocked_out = ?, "
        "mh_entrances = ?, "
        "joined_parties = ?, "
        "joined_alliances = ?, "
        "spells_cast = ?, "
        "abilities_used = ?, "
        "ws_used = ?, "
        "items_used = ?, "
        "chats_sent = ?, "
        "npc_interactions = ?, "
        "battles_fought = ?, "
        "gm_calls = ?, "
        "distance_travelled = ? "
        "ON DUPLICATE KEY UPDATE "
        "enemies_defeated = VALUES(enemies_defeated), "
        "times_knocked_out = VALUES(times_knocked_out), "
        "mh_entrances = VALUES(mh_entrances), "
        "joined_parties = VALUES(joined_parties), "
        "joined_alliances = VALUES(joined_alliances), "
        "spells_cast = VALUES(spells_cast), "
        "abilities_used = VALUES(abilities_used), "
        "ws_used = VALUES(ws_used), "
        "items_used = VALUES(items_used), "
        "chats_sent = VALUES(chats_sent), "
        "npc_interactions = VALUES(npc_interactions), "
        "battles_fought = VALUES(battles_fought), "
        "gm_calls = VALUES(gm_calls), "
        "distance_travelled = VALUES(distance_travelled)",
        PChar->id,
        PChar->m_charHistory.enemiesDefeated,
        PChar->m_charHistory.timesKnockedOut,
        PChar->m_charHistory.mhEntrances,
        PChar->m_charHistory.joinedParties,
        PChar->m_charHistory.joinedAlliances,
        PChar->m_charHistory.spellsCast,
        PChar->m_charHistory.abilitiesUsed,
        PChar->m_charHistory.wsUsed,
        PChar->m_charHistory.itemsUsed,
        PChar->m_charHistory.chatsSent,
        PChar->m_charHistory.npcInteractions,
        PChar->m_charHistory.battlesFought,
        PChar->m_charHistory.gmCalls,
        PChar->m_charHistory.distanceTravelled);
}

auto getMaxItemLevel(CCharEntity* PChar) -> uint8
{
    uint8 maxItemLevel = 0;

    for (uint8 slotID = 0; slotID < 16; ++slotID)
    {
        CItemEquipment* PItem = PChar->getEquip((SLOTTYPE)slotID);

        if (PItem && PItem->getILvl() > maxItemLevel)
        {
            maxItemLevel = PItem->getILvl();
        }
    }

    return maxItemLevel;
}

auto getItemLevelDifference(CCharEntity* PChar) -> uint8
{
    float itemLevelDiff = 0;
    uint8 highestItem   = 0;

    // Find the highest iLevel in weapons, this is 50% of the iLvl diff value
    for (uint8 slotID = 0; slotID < 4; ++slotID)
    {
        CItemEquipment* PItem = PChar->getEquip((SLOTTYPE)slotID);

        if (PItem && PItem->getILvl() > highestItem)
        {
            highestItem = PItem->getILvl();
        }
    }

    if (highestItem > 99)
    {
        itemLevelDiff += (highestItem - 99) / 2.0f;
    }

    for (uint8 slotID = 4; slotID < 9; ++slotID)
    {
        CItemEquipment* PItem = PChar->getEquip((SLOTTYPE)slotID);

        if (PItem && PItem->getILvl() > 99)
        {
            itemLevelDiff += (PItem->getILvl() - 99) / 10.0f;
        }
    }

    return floor(itemLevelDiff);
}

auto getMainhandItemLevel(CCharEntity* PChar) -> uint8
{
    CItemEquipment* PItem = PChar->getEquip(SLOTTYPE::SLOT_MAIN);

    if (PItem)
    {
        return PItem->getILvl();
    }

    return 0;
}

// Return Ranged Weapon Item Level; If ranged slot exists use that, else use Ammo
auto getRangedItemLevel(CCharEntity* PChar) -> uint8
{
    CItemEquipment* PItem = PChar->getEquip(SLOTTYPE::SLOT_RANGED);
    if (PItem)
    {
        return PItem->getILvl();
    }

    PItem = PChar->getEquip(SLOTTYPE::SLOT_AMMO);
    if (PItem)
    {
        return PItem->getILvl();
    }

    return 0;
}

auto hasEntitySpawned(CCharEntity* PChar, CBaseEntity* entity) -> bool
{
    SpawnIDList_t* spawnlist = nullptr;

    if (!entity)
    {
        return false;
    }

    if (entity->objtype == TYPE_MOB)
    {
        spawnlist = &PChar->SpawnMOBList;
    }
    else if (entity->objtype == TYPE_NPC)
    {
        spawnlist = &PChar->SpawnNPCList;
    }
    else if (dynamic_cast<const CCharEntity*>(entity) != nullptr)
    {
        spawnlist = &PChar->SpawnPCList;
    }
    else if (entity->objtype == TYPE_PET)
    {
        spawnlist = &PChar->SpawnPETList;
    }
    else if (entity->objtype == TYPE_TRUST)
    {
        spawnlist = &PChar->SpawnTRUSTList;
    }
    else
    {
        return false;
    }

    return spawnlist->find(entity->id) != spawnlist->end();
}

auto getCharIdFromName(const std::string& name) -> uint32
{
    TracyZoneScoped;

    const auto rset = db::preparedStmt("SELECT charid FROM chars WHERE charname = ? LIMIT 1", name);
    FOR_DB_SINGLE_RESULT(rset)
    {
        return rset->get<uint32>("charid");
    }

    return 0;
}

auto getAccountIdFromName(const std::string& name) -> uint32
{
    TracyZoneScoped;

    const auto rset = db::preparedStmt("SELECT accid FROM chars WHERE charname = ? LIMIT 1", name);
    FOR_DB_SINGLE_RESULT(rset)
    {
        return rset->get<uint32>("accid");
    }

    return 0;
}

auto getCharIdAndAccountIdFromName(const std::string& name) -> std::pair<uint32, uint32>
{
    TracyZoneScoped;

    const auto rset = db::preparedStmt("SELECT charid, accid FROM chars WHERE charname = ? LIMIT 1", name);
    FOR_DB_SINGLE_RESULT(rset)
    {
        return { rset->get<uint32>("charid"), rset->get<uint32>("accid") };
    }

    return { 0, 0 };
}

void forceSynthCritFail(const std::string& sourceFunction, CCharEntity* PChar)
{
    // NOTE:
    // Supposed non-losable items are reportedly lost if this condition is met:
    // https://ffxiclopedia.fandom.com/wiki/Lu_Shang%27s_Fishing_Rod
    // The broken rod can never be lost in a normal failed synth. It will only be lost if the synth is
    // interrupted in some way, such as by being attacked or moving to another area (e.g. ship docking).

    ShowWarning("%s: Force crit-failing %s synthesis!", sourceFunction, PChar->getName());
    synthutils::doSynthCriticalFail(PChar);
}

void removeCharFromZone(CCharEntity* PChar)
{
    // Store old blowfish, recalculate expected new blowfish
    if (PChar->PSession)
    {
        PChar->PSession->blowfish.status = BLOWFISH_PENDING_ZONE;
    }

    if (auto* tradeTransaction = PChar->activePlayerTradeTransaction())
    {
        tradeTransaction->abort(PChar);
    }

    // an offer left open would keep its claim on the goods
    if (auto* npcTrade = PChar->activeTransaction<NpcTradeTransaction>())
    {
        PChar->removeTransaction(npcTrade);
        PChar->TradeContainer->Clean();
    }

    PChar->TradePending.clean();
    PChar->InvitePending.clean();

    if (PChar->loc.zone != nullptr)
    {
        PChar->loc.zone->nominateManager().onCharLeavingZone(PChar);
    }

    PChar->WideScanTarget = std::nullopt;

    if (PChar->animation == xi::Animation::Attack)
    {
        PChar->animation = xi::Animation::None;
        PChar->updatemask |= UPDATE_HP;
    }

    if (!PChar->PTrusts.empty())
    {
        PChar->ClearTrusts();
    }

    // The char wont tick again so ReloadParty needs to end the trust party here
    if (PChar->PParty && PChar->PParty->IsFormedByTrusts())
    {
        PChar->PParty->DisbandParty();
    }

    if (PChar->status == xi::Status::Shutdown)
    {
        if (PChar->PParty != nullptr)
        {
            if (PChar->PParty->m_PAlliance != nullptr)
            {
                if (PChar->PParty->GetLeader() == PChar)
                {
                    if (PChar->PParty->HasOnlyOneMember())
                    {
                        if (PChar->PParty->m_PAlliance->hasOnlyOneParty())
                        {
                            PChar->PParty->m_PAlliance->dissolveAlliance();
                        }
                        else
                        {
                            PChar->PParty->m_PAlliance->removeParty(PChar->PParty);
                        }
                    }
                    else
                    { // party leader logged off - will pass party lead
                        PChar->PParty->RemoveMember(PChar);
                    }
                }
                else
                { // not party leader - just drop from party
                    PChar->PParty->RemoveMember(PChar);
                }
            }
            else
            {
                // normal party - just drop group
                PChar->PParty->RemoveMember(PChar);
            }
        }

        if (PChar->shouldPetPersistThroughZoning())
        {
            PChar->setPetZoningInfo();
        }
        else
        {
            PChar->resetPetZoningInfo();
        }

        // accepting party requests does not survive a logout
        if (PChar->playerConfig.RecruitFlg)
        {
            PChar->playerConfig.RecruitFlg = false;
            SavePlayerSettings(PChar);
        }

        PChar->PSession->shuttingDown = 1;
        db::preparedStmt("UPDATE char_stats SET zoning = 0 WHERE charid = ?", PChar->id);
    }
    else
    {
        PChar->PSession->shuttingDown = 2;
        db::preparedStmt("UPDATE char_stats SET zoning = 1 WHERE charid = ?", PChar->id);
    }

    if (PChar->loc.zone != nullptr)
    {
        PChar->loc.zone->DecreaseZoneCounter(PChar);
    }

    persist::flush(PChar, IsLogout(PChar->PSession->shuttingDown == 1));
    charutils::SavePlayTime(PChar);
    charutils::SaveCharStats(PChar);
    charutils::SaveCharExp(PChar, PChar->GetMJob());
    charutils::SaveEminenceData(PChar);
    charutils::SaveLastLogout(PChar);

    PChar->status = xi::Status::Disappear;
}

void updateSession(MapSession* PSession, CCharEntity* PChar, CZone* currentZone)
{
    db::preparedStmt("UPDATE accounts_sessions SET targid = ?, server_addr = ?, client_addr = ?, client_port = ?, last_zoneout_time = 0 WHERE charid = ? LIMIT 1",
                     PChar->targid,
                     currentZone->GetIP(),
                     PSession->client_ipp.getIP(),
                     PSession->client_ipp.getPort(),
                     PChar->id);
}

void loadDeathTimestamp(CCharEntity* PChar)
{
    const auto rset = db::preparedStmt("SELECT death FROM char_stats WHERE charid = ? LIMIT 1", PChar->id);
    if (rset && rset->rowsCount() && rset->next())
    {
        // Update the character's death timestamp based off of how long they were previously dead
        const auto secondsSinceDeath = std::chrono::seconds(rset->get<uint32>("death"));
        if (PChar->health.hp == 0)
        {
            PChar->SetDeathTime(timer::time_point(timer::now() - secondsSinceDeath));
            PChar->Die(CCharEntity::death_duration - secondsSinceDeath);
        }
    }
}

auto IsHomeNation(const xi::Nation nation, const xi::Region region) -> bool
{
    switch (region)
    {
        case xi::Region::Sandoria:
            return nation == xi::Nation::Sandoria;
        case xi::Region::Bastok:
            return nation == xi::Nation::Bastok;
        case xi::Region::Windurst:
            return nation == xi::Nation::Windurst;
        default:
            return false;
    }
}

auto isOrchestrionPlaced(CCharEntity* PChar) -> bool
{
    for (auto safeContainerId : { xi::Container::MogSafe, xi::Container::MogSafe2 })
    {
        auto* PContainer = PChar->getStorage(safeContainerId);

        const auto* POrchestrion = PContainer->FindItem(
            [](CItem* PItem)
            {
                return PItem->isType(ITEM_FURNISHING) && PItem->getID() == 426 && static_cast<CItemFurnishing*>(PItem)->isInstalled();
            });

        if (POrchestrion)
        {
            return true;
        }
    }

    return false;
}

void updateMannequins(CCharEntity* PChar)
{
    auto* POwner = PChar->moghouse().host();
    if (POwner == nullptr)
    {
        return;
    }

    for (auto safeContainerId : { xi::Container::MogSafe, xi::Container::MogSafe2 })
    {
        // Visitors have the owner's installed furniture at slots 1..N, see SendInventory
        uint8 visitorSlotID = 1;
        auto* PContainer    = POwner->getStorage(safeContainerId);
        PContainer->ForEachItem(
            [&](CItem* PItem)
            {
                if (!PItem->isType(ITEM_FURNISHING))
                {
                    return;
                }

                auto* PFurnishing = static_cast<CItemFurnishing*>(PItem);
                if (!PFurnishing->isInstalled())
                {
                    return;
                }

                uint8 slotID = PItem->getSlotID();
                if (POwner != PChar)
                {
                    slotID = visitorSlotID++;
                }

                if (PFurnishing->isMannequin())
                {
                    auto& mannequin = PFurnishing->exdata<Exdata::Mannequin>();

                    if (mannequin.Race == 0)
                    {
                        ShowWarning("Invalid Mannequin placed (race of 0 in exdata, when races start at 1). It will be unusable.");
                    }

                    PChar->pushPacket<GP_SERV_COMMAND_ITEM_SUBCONTAINER>(POwner, safeContainerId, slotID, mannequin);
                }
            });
    }
}

auto raceChange(CCharEntity* PChar, CharRace newRace, CharFace newFace, CharSize newSize) -> bool
{
    if (!PChar)
    {
        return false;
    }

    if (newRace < CharRace::HumeMale ||
        newRace > CharRace::Galka ||
        newFace > CharFace::Face8B ||
        newSize > CharSize::Large)
    {
        ShowError("charutils::raceChange: Arguments out of bounds for charid: %u", PChar->id);
        return false;
    }

    if (!db::preparedStmt("UPDATE char_look SET "
                          "face = ?, race = ?, size = ? "
                          "WHERE charid = ?",
                          newFace,
                          newRace,
                          newSize,
                          PChar->id))
    {
        ShowError("charutils::raceChange: Failed to update char_look for charid: %u", PChar->id);
        return false;
    }

    for (uint8 slotId = SLOT_MAIN; slotId <= SLOT_BACK; ++slotId)
    {
        if (auto* PItem = PChar->getEquip(static_cast<SLOTTYPE>(slotId)))
        {
            if (!PItem->isEquippableByRace(static_cast<uint8>(newRace)))
            {
                charutils::UnequipItem(PChar, slotId);
            }
        }
    }

    ForceRezone(PChar);
    return true;
}

void ApplyAbilityRecast(CCharEntity* PChar, const CAbility* PAbility, const Charge_t* charge, const timer::duration baseChargeTime, const timer::duration recastTime)
{
    if (charge)
    {
        PChar->PRecastContainer->Add(xi::RecastType::Ability, PAbility->getRecastId(), recastTime, baseChargeTime, charge->maxCharges);
    }
    else
    {
        PChar->PRecastContainer->Add(xi::RecastType::Ability, PAbility->getRecastId(), recastTime);
    }

    const auto recastId = PAbility->getRecastId();
    if (settings::get<bool>("map.BLOOD_PACT_SHARED_TIMER") && (recastId == xi::Recast::BloodPactRage || recastId == xi::Recast::BloodPactWard))
    {
        PChar->PRecastContainer->Add(xi::RecastType::Ability, (recastId == xi::Recast::BloodPactRage ? xi::Recast::BloodPactWard : xi::Recast::BloodPactRage), recastTime);
    }

    // Yonin (recastId 146) and Innin share a server-side timer via the SQL recastId update.
    // Also add Innin's original client-facing recast ID (147) so the client greys out Innin.
    if (recastId == static_cast<xi::Recast>(146))
    {
        PChar->PRecastContainer->Add(xi::RecastType::Ability, static_cast<xi::Recast>(147), recastTime);
    }

    PChar->pushPacket<GP_SERV_COMMAND_ABIL_RECAST>(PChar);
}

void TrackArrowUsageForScavenge(CCharEntity* PChar, CItemWeapon* PAmmo)
{
    TracyZoneScoped;

    // Check if local has been set yet
    if (PChar->GetLocalVar("ArrowsUsed") == 0)
    {
        // Local not set yet so set
        PChar->SetLocalVar("ArrowsUsed", PAmmo->getID() * 10000 + 1);
    }
    else
    {
        // Local exists now check if arrow used is same as last time
        if ((floor(PChar->GetLocalVar("ArrowsUsed") / 10000)) == PAmmo->getID())
        {
            // Same arrow used as last time now check that arrows used do not go above 1980
            if (!(floor(PChar->GetLocalVar("ArrowsUsed") % 10000) >= 1980))
            {
                // Safe to increment arrows used
                PChar->SetLocalVar("ArrowsUsed", PChar->GetLocalVar("ArrowsUsed") + 1);
            }
        }
        else
        {
            // Different arrow is being used so remake local
            PChar->SetLocalVar("ArrowsUsed", PAmmo->getID() * 10000 + 1);
        }
    }
}

}; // namespace charutils
