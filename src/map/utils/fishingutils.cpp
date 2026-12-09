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

#include "fishingutils.h"

#include "common/database.h"
#include "common/logging.h"
#include "common/timer.h"
#include "common/utils.h"
#include "common/vana_time.h"

#include "packets/char_status.h"
#include "packets/char_sync.h"
#include "packets/s2c/0x009_message.h"
#include "packets/s2c/0x017_chat_std.h"
#include "packets/s2c/0x01d_item_same.h"
#include "packets/s2c/0x027_talknumwork2.h"
#include "packets/s2c/0x02a_talknumwork.h"
#include "packets/s2c/0x036_talknum.h"
#include "packets/s2c/0x038_schedulor.h"
#include "packets/s2c/0x043_talknumname.h"
#include "packets/s2c/0x052_eventucoff.h"
#include "packets/s2c/0x053_systemmes.h"
#include "packets/s2c/0x062_clistatus2.h"
#include "packets/s2c/0x115_fish.h"

#include "entities/battle_entity.h"
#include "entities/mob_entity.h"
#include "entities/npc_entity.h"

#include "ai/ai_container.h"

#include "battleutils.h"
#include "charutils.h"
#include "data/enums/detects.h"
#include "data/enums/key_item.h"
#include "data/enums/mob_mod.h"
#include "data/enums/msg_basic.h"
#include "data/enums/weather.h"
#include "enums/chat_message_type.h"
#include "enums/four_cc.h"
#include "enums/msg_std.h"
#include "item_container.h"
#include "items.h"
#include "items/exdata/fish.h"
#include "items/transactions/item_claim.h"
#include "itemutils.h"
#include "lua/luautils.h"
#include "packets/c2s/0x110_fishing_2.h"
#include "packets/s2c/0x029_battle_message.h"
#include "status_effect_container.h"
#include "zoneutils.h"

namespace fishingutils
{

namespace
{

std::map<xi::ZoneId, uint16>                          MessageOffset;
std::map<uint32, fish_t*>                             FishList;
std::map<xi::ZoneId, std::vector<uint32>>             ChestList;
std::map<uint16, rod_t*>                              FishingRods;
std::map<uint16, bait_t*>                             FishingBaits;
std::map<xi::ZoneId, std::map<uint32, fishmob_t*>>    FishZoneMobList;       // zoneid, mobid, mob
std::map<xi::ZoneId, std::map<uint8, fishingarea_t*>> FishingAreaList;       // zoneid, areaid, area
std::map<xi::ZoneId, std::map<uint8, uint16>>         FishingCatchLists;     // zoneid, areaid, groupid
std::map<uint16, std::map<uint32, uint16>>            FishingGroups;         // groupid, fishid, rarity
std::map<uint16, std::map<uint32, uint8>>             FishingBaitAffinities; // baitid, fishid, power

constexpr auto superLegendaryFish = std::array<uint16, 4>{ ITEMID::GUGRUSAURUS, ITEMID::LIK, ITEMID::MATSYA, ITEMID::ABAIA };

auto findRod(const uint16 rodId) -> rod_t*
{
    const auto it = FishingRods.find(rodId);
    if (it == FishingRods.end())
    {
        return nullptr;
    }
    return it->second;
}

auto findBait(const uint16 baitId) -> bait_t*
{
    const auto it = FishingBaits.find(baitId);
    if (it == FishingBaits.end())
    {
        return nullptr;
    }
    return it->second;
}

auto findFishingArea(const xi::ZoneId zoneId, const uint8 areaId) -> fishingarea_t*
{
    const auto zoneIt = FishingAreaList.find(zoneId);
    if (zoneIt == FishingAreaList.end())
    {
        return nullptr;
    }
    const auto areaIt = zoneIt->second.find(areaId);
    if (areaIt == zoneIt->second.end())
    {
        return nullptr;
    }
    return areaIt->second;
}

auto findFishMob(const xi::ZoneId zoneId, const uint32 mobId) -> fishmob_t*
{
    const auto zoneIt = FishZoneMobList.find(zoneId);
    if (zoneIt == FishZoneMobList.end())
    {
        return nullptr;
    }
    const auto mobIt = zoneIt->second.find(mobId);
    if (mobIt == zoneIt->second.end())
    {
        return nullptr;
    }
    return mobIt->second;
}

auto rollMobRespawnDuration(const fishmob_t& mob) -> std::chrono::seconds
{
    if (mob.maxRespawn > mob.minRespawn)
    {
        return std::chrono::seconds{ xirand::GetRandomNumber<uint32>(mob.minRespawn, mob.maxRespawn) };
    }

    return std::chrono::seconds{ mob.maxRespawn };
}

auto isFishMobAvailable(const CMobEntity* PMob, const timer::time_point now) -> bool
{
    return PMob != nullptr && PMob->status == xi::Status::Disappear && now >= PMob->m_FishingRespawnAt;
}

auto canHookFishMob(CMobEntity* PMob, const timer::time_point now) -> bool
{
    return isFishMobAvailable(PMob, now) && PMob->GetLocalVar("hooked") == 0;
}

auto hasFishMobHook(CMobEntity* PMob, const CCharEntity* PChar) -> bool
{
    return PMob != nullptr && PMob->GetLocalVar("hookedBy") == PChar->id;
}

// Fishing meters reset at JST midnight
void addFishingMeter(CCharEntity* PChar, const std::string& varName, const int32 amount)
{
    if (amount == 0)
    {
        return;
    }

    PChar->setCharVar(varName, PChar->getCharVar(varName) + amount, luautils::JstMidnight());
}

// Must run before the rod can break, since the equipped rod sets the fatigue discount
void chargeFishing(CCharEntity* PChar, const int32 daily, const int32 fatigue)
{
    const auto* rod = PChar->getEquip(SLOT_RANGED);

    const auto owed = [&]() -> int32
    {
        if (rod == nullptr)
        {
            return fatigue;
        }

        return RodFatigue(rod->getID(), fatigue);
    }();

    addFishingMeter(PChar, "[Fish]DailyPoints", daily);
    addFishingMeter(PChar, "[Fish]Fatigue", owed);
}

// The 2006-04-18 update named coral fragment, rusty cap and rusty pick, and 97 gil is the cheapest of the three
auto itemFatigue(const fishresponse_t& hooked) -> int32
{
    const auto* item = xi::items::lookup(static_cast<uint16>(hooked.catchid));

    if (item == nullptr || item->getBasePrice() == 0)
    {
        return 0;
    }

    if (item->getBasePrice() >= 97)
    {
        return 400;
    }

    return 25;
}

void chargeCatch(CCharEntity* PChar)
{
    const auto& hooked = *PChar->hookedFish;

    if (hooked.catchtype == FISHINGCATCHTYPE_ITEM)
    {
        const auto fatigue = itemFatigue(hooked);

        if (fatigue > 0)
        {
            chargeFishing(PChar, 1, fatigue);
        }

        return;
    }

    chargeFishing(PChar, 1, CatchFatigue(GetFishingSkill(PChar), hooked));
}

// A loss adds fatigue but doesn't count toward the 200 daily catches
void chargeFailedCatch(CCharEntity* PChar)
{
    const auto isChargedCatch = [](const fishresponse_t& hooked) -> bool
    {
        return hooked.catchtype == FISHINGCATCHTYPE_SMALLFISH || hooked.catchtype == FISHINGCATCHTYPE_BIGFISH || hooked.catchtype == FISHINGCATCHTYPE_ITEM;
    };

    if (PChar->hookedFish == nullptr || !PChar->hookedFish->hooked || !isChargedCatch(*PChar->hookedFish))
    {
        return;
    }

    const auto& hooked = *PChar->hookedFish;
    const auto  skill  = GetFishingSkill(PChar);

    if (hooked.catchtype == FISHINGCATCHTYPE_ITEM)
    {
        const auto fatigue = [&]() -> int32
        {
            if (hooked.catchlevel >= skill + 40)
            {
                return 1000;
            }

            return itemFatigue(hooked);
        }();

        if (fatigue > 0)
        {
            chargeFishing(PChar, 0, fatigue);
        }

        return;
    }

    chargeFishing(PChar, 0, FailedCatchFatigue(skill, hooked));
}

} // namespace

auto RodFatigue(const uint16 rodId, const int32 fatigue) -> int32
{
    if (rodId == EBISU || rodId == EBISU_1)
    {
        return fatigue * 85 / 100;
    }

    if (rodId == LU_SHANG || rodId == LU_SHANG_1)
    {
        return fatigue * 95 / 100;
    }

    return fatigue;
}

auto CatchFatigue(const uint8 fishingSkill, const fishresponse_t& hooked) -> int32
{
    const bool large = hooked.catchtype == FISHINGCATCHTYPE_BIGFISH;

    if (hooked.legendary)
    {
        if (std::ranges::contains(superLegendaryFish, hooked.catchid))
        {
            return 780;
        }

        return 140;
    }

    if (hooked.catchlevel >= fishingSkill + 17)
    {
        if (large)
        {
            return 200;
        }

        return 100;
    }

    if (large)
    {
        return 50;
    }

    return 25;
}

auto FailedCatchFatigue(const uint8 fishingSkill, const fishresponse_t& hooked) -> int32
{
    if (hooked.catchlevel >= fishingSkill + 40)
    {
        return 1000;
    }

    return CatchFatigue(fishingSkill, hooked);
}

/************************************************************************
 *                                                                       *
 *                             CALCULATIONS                              *
 *                                                                       *
 ************************************************************************/

auto GetMoonPhase() -> uint8
{
    vanadiel_time::time_point vanaTime  = vanadiel_time::now();
    uint8                     phase     = static_cast<uint8>(vanadiel_time::moon::get_phase(vanaTime));
    uint8                     direction = vanadiel_time::moon::get_direction(vanaTime);

    if (phase <= 5 || (phase <= 10 && direction == 1)) // New Moon
    {
        return MOONPHASE_NEW;
    }
    else if (phase >= 7 && phase <= 38 && direction == 2) // Waxing Crescent
    {
        return MOONPHASE_WAXING_CRESCENT;
    }
    else if (phase >= 40 && phase <= 55 && direction == 2) // First Quarter
    {
        return MOONPHASE_FIRST_QUARTER;
    }
    else if (phase >= 57 && phase <= 88 && direction == 2) // Waxing Gibbous
    {
        return MOONPHASE_WAXING_GIBBOUS;
    }
    else if (phase >= 95 || (phase >= 90 && direction == 2)) // Full Moon
    {
        return MOONPHASE_FULL;
    }
    else if (phase >= 62 && phase <= 93 && direction == 1) // Waning Gibbous
    {
        return MOONPHASE_WANING_GIBBOUS;
    }
    else if (phase >= 45 && phase <= 60 && direction == 1) // Last Quarter
    {
        return MOONPHASE_LAST_QUARTER;
    }
    else if (phase >= 12 && phase < 43 && direction == 1) // Waning Crescent
    {
        return MOONPHASE_WANING_CRESCENT;
    }
    return 0;
}

auto GetHookTime(CCharEntity* PChar) -> uint8
{
    uint8          waitTime  = 13;
    uint8          moonPhase = GetMoonPhase();
    uint8          hour      = static_cast<uint8>(vanadiel_time::get_hour());
    fishing_gear_t gear      = GetFishingGear(PChar);

    if (moonPhase == MOONPHASE_NEW || moonPhase == MOONPHASE_FULL)
    {
        waitTime -= 4;
    }

    if (hour == 5 || hour == 17)
    {
        waitTime -= 1;
    }

    if (gear.waist == FISHERS_ROPE)
    {
        waitTime -= 1;
    }

    return std::max<uint16>(7, waitTime);
}

auto GetMonthlyTidalInfluence(fish_t* fish) -> float // 0.25 to 1.25
{
    float modifier = 0.5f;
    uint8 month    = static_cast<uint8>(vanadiel_time::get_month() - 1);

    switch (fish->monthPattern)
    {
        case 1:
            modifier = MONTHPATTERN_1(month);
            break;
        case 2:
            modifier = MONTHPATTERN_2(month);
            break;
        case 3:
            modifier = MONTHPATTERN_3(month);
            break;
        case 4:
            modifier = MONTHPATTERN_4(month);
            break;
        case 5:
            modifier = MONTHPATTERN_5(month);
            break;
        case 6:
            modifier = MONTHPATTERN_6(month);
            break;
        case 7:
            modifier = MONTHPATTERN_7(month);
            break;
        case 8:
            modifier = MONTHPATTERN_8(month);
            break;
        case 9:
            modifier = MONTHPATTERN_9(month);
            break;
        case 10:
            modifier = MONTHPATTERN_10(month);
            break;
    }

    return modifier + 0.25f;
}

auto GetHourlyModifier(fish_t* fish) -> float
{ // 0.25 to 1.25
    float modifier = 0.5f;
    uint8 hour     = static_cast<uint8>(vanadiel_time::get_hour());

    switch (fish->hourPattern)
    {
        case 1:
            modifier = HOURPATTERN_1(hour);
            break;
        case 2:
            if (hour != 5 && hour != 17)
            {
                modifier = 1.0f;
            }
            break;
        case 3:
            if (hour == 5 || hour == 17)
            {
                modifier = 1.0f;
            }
            break;
        case 4:
            if (hour > 19 || hour < 4)
            {
                modifier = 1.0f;
            }
            break;
        case 5:
            modifier = HOURPATTERN_2(hour);
            break;
        case 6:
            modifier = HOURPATTERN_3(hour);
            break;
        case 7:
            modifier = HOURPATTERN_4(hour);
            break;
    }

    return modifier + 0.25f;
}

auto GetMoonModifier(fish_t* fish) -> float // 0.25 to 1.25
{
    float modifier  = 1.0f;
    uint8 moonPhase = GetMoonPhase();

    switch (fish->moonPattern)
    {
        case 1:
            modifier = MOONPATTERN_1(moonPhase);
            break;
        case 2:
            modifier = MOONPATTERN_2(moonPhase);
            break;
        case 3:
            modifier = MOONPATTERN_3(moonPhase);
            break;
        case 4:
            modifier = MOONPATTERN_4(moonPhase);
            break;
        case 5:
            modifier = MOONPATTERN_5(moonPhase);
            break;
    }

    return modifier + 0.25f;
}

auto GetLuckyMoonModifier() -> uint8
{
    uint8 moonPhase = GetMoonPhase();
    uint8 modifier  = 1 + (uint8)std::floor(MOONPATTERN_1(moonPhase) * 3);

    return modifier;
}

auto GetWeatherModifier(const CCharEntity* PChar) -> float
{
    const auto* PZone = zoneutils::GetZone(PChar->getZone());
    if (PZone == nullptr)
    {
        return 1.0f;
    }

    const auto weather    = PZone->weather().current();
    float      weatherMod = 1.0f;

    if (weather == xi::Weather::Rain)
    {
        weatherMod = 1.1f;
    }
    else if (weather == xi::Weather::Squall)
    {
        weatherMod = 1.2f;
    }

    return weatherMod;
}

auto CalculateStamina(int skill, uint8 count) -> uint16
{
    float multiplier = 1.0f + (0.1f * (count - 1));
    int   modSkill   = (int)std::floor(multiplier * skill);

    return (uint16)std::floor(xirand::GetRandomNumber(95, 105) * ((modSkill + 36) / 2));
}

auto CalculateAttack(Legendary legendary, uint8 difficulty, rod_t* rod) -> uint16
{
    uint8 bonusAdd = (legendary) ? rod->lgdBonusAtk : 0;

    return (uint16)std::floor(difficulty * (((static_cast<float>(rod->fishAttack) + bonusAdd) / 100.0f)) * 20.0f);
}

auto CalculateHeal(Legendary legendary, uint8 difficulty, rod_t* rod) -> uint16
{
    uint16 attack = CalculateAttack(legendary, difficulty, rod);

    return (uint16)std::floor((static_cast<float>(attack) / 20.0f) * (static_cast<float>(rod->fishRecovery) / 100.0f)) * 10.0f;
}

auto CalculateRegen(uint8 fishingSkill, rod_t* rod, FISHINGCATCHTYPE catchType, uint8 sizeType, uint8 catchSkill, Legendary legendaryCatch, IsNM NM) -> uint8
{
    uint8 regen     = 128;
    uint8 drainDiff = 12;
    uint8 regenDiff = 24;
    uint8 regenMod  = 0;

    if (rod->rodID == EBISU)
    {
        regenMod = 11;
    }

    // +1 for large fish/items/mobs if not using Ebisu
    regen += (sizeType > FISHINGSIZETYPE_SMALL && rod->rodID != EBISU) ? 1 : 0;

    // legendary rod bonuses
    if (rod->rodID == LU_SHANG || rod->rodID == EBISU || rod->rodID == LU_SHANG_1 || rod->rodID == EBISU_1)
    {
        if (legendaryCatch)
        {
            regen -= (rod->rodID == LU_SHANG || rod->rodID == LU_SHANG_1) ? 1 : 2;
        }

        regen -= (catchType == FISHINGCATCHTYPE_MOB) ? 3 : 0;
    }

    // skill bonus/penalty
    if (catchType <= FISHINGCATCHTYPE_MOB && !NM)
    {
        if (catchSkill <= (fishingSkill + regenMod - drainDiff))
        {
            float divMod = 1.5f;

            if (rod->rodID == LU_SHANG || rod->rodID == LU_SHANG_1)
            {
                divMod = 1.4f;
            }

            if (rod->rodID == EBISU || rod->rodID == EBISU_1)
            {
                divMod = 1.3f;
            }

            regen -= std::min<uint8>((1 + (uint8)std::floor(((fishingSkill + regenMod) - drainDiff - catchSkill) / divMod)), regen);
        }

        if (catchType < FISHINGCATCHTYPE_ITEM && catchSkill - regenMod >= (fishingSkill + regenDiff))
        {
            float multMod = 0.5f;

            if (rod->rodID == LU_SHANG || rod->rodID == LU_SHANG_1)
            {
                multMod = 0.45f;
            }

            if (rod->rodID == EBISU || rod->rodID == EBISU_1)
            {
                multMod = 0.4f;
            }

            regen += (1 + (uint8)std::floor((catchSkill - regenMod - (fishingSkill + regenDiff)) * multMod));
        }
    }

    if (catchType == FISHINGCATCHTYPE_CHEST)
    {
        if (fishingSkill > catchSkill)
        {
            regen -= (uint8)std::floor((fishingSkill - catchSkill) / 5);
        }
    }

    return std::clamp<uint8>(regen, 0, 182);
}

auto CalculateHookTime(CCharEntity* PChar, Legendary legendary, uint32 legendary_flags, uint8 sizeType, rod_t* rod, bait_t* bait) -> uint8
{
    uint8 hookTime = rod->fishTime;

    if ((sizeType == FISHINGSIZETYPE_LARGE && rod->rodFlags & RODFLAG_LARGEPENALTY) || (sizeType == FISHINGSIZETYPE_SMALL && rod->rodFlags & RODFLAG_SMALLPENALTY))
    {
        hookTime -= 10;
    }

    if (legendary && rod->rodFlags & RODFLAG_LEGENDARYBONUS)
    {
        hookTime += 10;
    }

    if (charutils::hasKeyItem(PChar, xi::KeyItem::Mooching) && (bait->baitID == DRILL_CALAMARY || bait->baitID == DWARF_PUGIL))
    {
        hookTime += 30;
    }

    if (PChar->getMod(xi::Mod::ALBATROSS_RING_EFFECT) > 0)
    {
        hookTime += 30;
    }

    if (legendary)
    {
        if ((legendary_flags & FISHINGLEGENDARY_NORODTIMEBONUS) || (legendary_flags & FISHINGLEGENDARY_EBISU_TIME_BONUS_ONLY && rod->rodID == EBISU))
        {
            hookTime += rod->lgdBonusTime;
        }

        if (legendary_flags & FISHINGLEGENDARY_HALFTIME)
        {
            hookTime -= (uint8)std::floor(rod->fishTime / 2);
        }

        if (legendary_flags & FISHINGLEGENDARY_ADDTIMEBONUS)
        {
            hookTime += (rod->multiplier & 10);
        }
    }

    return hookTime;
}

auto CalculateLuckyTiming(CCharEntity* PChar, uint8 fishingSkill, uint8 catchSkill, uint8 sizeType, rod_t* rod, bait_t* bait, Legendary legendary) -> uint8
{
    uint8          luckyTiming  = 10;
    float          penalty      = 0;
    float          bonus        = 0;
    fishing_gear_t gear         = GetFishingGear(PChar);
    uint8          moonModifier = GetLuckyMoonModifier();

    // Skill modifier
    if (catchSkill > fishingSkill + 7)
    {
        penalty += (uint8)std::floor((catchSkill - (fishingSkill + 7)));
    }
    else if (fishingSkill + 10 > catchSkill)
    {
        bonus += (uint8)std::floor(((fishingSkill + 10) - catchSkill) / 20);
    }

    // Moon modifier
    bonus += (moonModifier * 5) + (moonModifier * xirand::GetRandomNumber(1, 5));

    // Time of Day modifier
    uint32 gameHour = vanadiel_time::get_hour();

    if ((gameHour == 6 || gameHour == 7) || (gameHour >= 16 && gameHour <= 18))
    {
        bonus += 9;
    }
    else if ((gameHour >= 8 && gameHour <= 15))
    {
        bonus += 3;
    }
    else
    {
        bonus += 6;
    }

    // Rod modifier
    if (legendary && rod->legendary)
    {
        if (rod->rodID == LU_SHANG)
        {
            bonus += 6;
        }
        else if (rod->rodID == EBISU)
        {
            bonus += 8;
        }
        else if (rod->sizeType == sizeType)
        {
            bonus += 4;
        }
        else if (rod->sizeType > sizeType)
        {
            bonus += 2;
        }
    }

    // Gear modifier
    switch (gear.body)
    {
        case FISHERMANS_TUNICA:
            bonus += 0.5f;
            break;
        case ANGLERS_TUNICA:
            bonus += 1;
            break;
        case FISHERMANS_APRON:
        case FISHERMANS_SMOCK:
            bonus += 3;
            break;
    }

    switch (gear.hands)
    {
        case FISHERMANS_GLOVES:
            bonus += 0.5f;
            break;
        case ANGLERS_GLOVES:
            bonus += 1;
            break;
    }

    switch (gear.legs)
    {
        case FISHERMANS_HOSE:
            bonus += 0.5f;
            break;
        case ANGLERS_HOSE:
            bonus += 1;
            break;
    }

    switch (gear.feet)
    {
        case FISHERMANS_BOOTS:
            bonus += 0.5f;
            break;
        case ANGLERS_BOOTS:
            bonus += 1;
            break;
        case WADERS:
            bonus += 2;
            break;
    }

    // Bait modifier
    if (bait->baitFlags & BAITFLAG_GOLD_ARROW_BONUS)
    {
        bonus *= 1.25;
    }

    luckyTiming += (uint8)std::floor(bonus);
    luckyTiming -= (uint8)std::floor(std::min<float>(penalty, luckyTiming));

    return std::max<uint8>(5, luckyTiming);
}

auto CalculateHookChance(uint8 fishingSkill, fish_t* fish, bait_t* bait, rod_t* rod) -> uint16
{
    uint16 hookChance    = 0;
    float  monthModifier = GetMonthlyTidalInfluence(fish);
    float  hourModifier  = GetHourlyModifier(fish) * 2;
    float  moonModifier  = GetMoonModifier(fish) * 3;
    float  modifier      = std::max<float>(0, (moonModifier + hourModifier + monthModifier) / 3);
    hookChance           = (uint16)std::floor(25 * modifier);

    // Bait power
    uint8 baitPower = GetBaitPower(bait, fish);
    switch (baitPower)
    {
        case 1:
            hookChance += (bait->baitType == FISHINGBAITTYPE_LURE) ? 30 : 35;
            break;
        case 2:
            hookChance += (bait->baitType == FISHINGBAITTYPE_LURE) ? 60 : 65;
            break;
        case 3:
            hookChance += (bait->baitType == FISHINGBAITTYPE_LURE) ? 75 : 80;
            break;
    }

    // Level penalty
    if (fish->maxSkill > fishingSkill)
    {
        hookChance -= std::clamp<uint16>((uint16)std::floor((fish->maxSkill - fishingSkill) * 0.25), 0, hookChance);
    }

    // Reverse level penalty
    if (fishingSkill - 10 > fish->maxSkill)
    {
        hookChance -= std::clamp<uint16>((uint16)std::floor((fishingSkill - 10 - fish->maxSkill) * 0.15), 0, hookChance);
    }

    // Rod penalty
    if (!rod->legendary)
    {
        if (fish->sizeType < rod->sizeType)
        {
            hookChance -= std::clamp<uint16>(3, 0, hookChance);
        }
        else if (rod->sizeType < fish->sizeType)
        {
            hookChance -= std::clamp<uint16>(5, 0, hookChance);
        }
    }

    // Bait bonus
    if (bait->baitFlags & BAITFLAG_SHELLFISH_AFFINITY && fish->fishFlags & FISHFLAG_SHELLFISH)
    {
        hookChance += 50;
    }

    // Fish rarity
    if (fish->rarity < 1000)
    {
        float multiplier = fish->rarity / 1000.0f;
        hookChance       = (uint16)std::floor(hookChance * multiplier);
    }

    return std::clamp<uint16>(hookChance, 20, 120);
}

auto CalculateDelay(CCharEntity* PChar, uint8 baseDelay, uint8 sizeType, rod_t* rod, uint8 count) -> uint8
{
    float multiplier = 1.0f + (0.1f * (count - 1.0f));
    uint8 delay      = (uint8)std::floor(baseDelay * multiplier);

    if (sizeType == FISHINGSIZETYPE_SMALL)
    {
        delay += rod->smDelayBonus;
    }
    else
    {
        delay += rod->lgDelayBonus;
    }

    if (PChar->getMod(xi::Mod::PENGUIN_RING_EFFECT) > 0)
    {
        delay += 2;
    }

    return std::min<uint8>(15, delay);
}

auto CalculateMovement(CCharEntity* PChar, uint8 baseMove, uint8 sizeType, rod_t* rod, uint8 count) -> uint8
{
    float multiplier = 1.0f + (0.1f * (count - 1.0f));
    uint8 movement   = (uint8)std::floor(baseMove * multiplier);

    if (sizeType == FISHINGSIZETYPE_SMALL)
    {
        movement += rod->smMoveBonus;
    }
    else
    {
        movement += rod->lgMoveBonus;
    }

    if (PChar->getMod(xi::Mod::PENGUIN_RING_EFFECT) > 0)
    {
        movement += 2;
    }

    return std::min<uint8>(15, movement);
}

auto CalculateLoseChance(uint8 catchType, uint8 fishingSkill, uint8 maxSkill, uint8 sizeType, bool legendary, uint8 ranking, rod_t* rod) -> lsbret_t
{
    lsbret_t lsb;
    uint8    tooBigChance   = 0;
    uint8    tooSmallChance = 0;
    uint8    lowSkillChance = 0;
    lsb.failReason          = FISHINGFAILTYPE_NONE;
    lsb.chance              = 0;

    if (!rod->legendary)
    {
        if (sizeType > rod->sizeType && ranking > rod->maxRank)
        {
            // Capped at 50 so the certain low-skill loss below always wins
            const auto skillGap = static_cast<int>(fishingSkill) - static_cast<int>(maxSkill);
            tooBigChance        = static_cast<uint8>(std::clamp(50 - skillGap, 0, 50));
        }
        else if (sizeType < rod->sizeType)
        {
            // Scales with the fish's level, the angler's skill doesn't reduce it
            tooSmallChance = static_cast<uint8>(std::min(90, static_cast<int>(std::floor(maxSkill * 1.8f))));
        }
    }

    if (catchType < FISHINGCATCHTYPE_ITEM && fishingSkill + 7 < maxSkill)
    {
        uint8 diff     = maxSkill - (fishingSkill + 7);
        float diffAdd  = diff * 0.8f;
        lowSkillChance = (uint8)std::floor(diffAdd);

        if (fishingSkill + 50 <= maxSkill)
        {
            lowSkillChance = 100;
        }
    }

    if (tooBigChance > 0 && tooBigChance > lowSkillChance)
    {
        lsb.failReason = FISHINGFAILTYPE_LOST_TOOBIG;
        lsb.chance     = tooBigChance;
    }
    else if (tooSmallChance > 0 && tooSmallChance > lowSkillChance)
    {
        lsb.failReason = FISHINGFAILTYPE_LOST_TOOSMALL;
        lsb.chance     = std::clamp<uint8>(tooSmallChance, 0, 100);
    }
    else if (catchType < FISHINGCATCHTYPE_ITEM && lowSkillChance > 0)
    {
        lsb.failReason = FISHINGFAILTYPE_LOST_LOWSKILL;
        lsb.chance     = std::clamp<uint8>(lowSkillChance, 0, 100);
    }

    return lsb;
}

auto CalculateSnapChance(uint8 catchType, uint8 fishingSkill, uint8 maxSkill, uint8 sizeType, bool legendary, uint8 ranking, rod_t* rod) -> lsbret_t
{
    lsbret_t lsb;
    uint8    sizePenalty     = 0;
    uint8    legendaryBonus  = 0;
    uint8    totalDurability = 0;
    lsb.failReason           = FISHINGFAILTYPE_NONE;
    lsb.chance               = 0;

    if (!rod->legendary && sizeType > rod->sizeType)
    {
        sizePenalty = 2;
    }

    if (legendary)
    {
        if (!rod->legendary)
        {
            sizePenalty += 3;
        }
        else
        {
            legendaryBonus = 1;
        }
    }

    totalDurability = rod->maxRank + legendaryBonus - sizePenalty;

    if (ranking > totalDurability)
    {
        uint8 strDuraDiff = ranking - totalDurability;
        lsb.failReason    = FISHINGFAILTYPE_LINESNAP;
        lsb.chance        = static_cast<uint8>(std::min(55, strDuraDiff * 19));
    }

    return lsb;
}

auto CalculateBreakChance(uint8 catchType, uint8 fishingSkill, uint8 maxSkill, uint8 sizeType, bool legendary, uint8 ranking, rod_t* rod) -> lsbret_t
{
    lsbret_t lsb;
    uint8    legendaryBonus = 0;
    uint8    sizePenalty    = 0;
    lsb.failReason          = FISHINGFAILTYPE_NONE;
    lsb.chance              = 0;

    if (!rod->breakable)
    {
        return lsb;
    }

    if (!rod->legendary && sizeType > rod->sizeType)
    {
        sizePenalty = 2;
    }
    else if (rod->legendary && sizeType == FISHINGSIZETYPE_LARGE)
    {
        legendaryBonus = 1;
    }

    if (!rod->legendary && legendary)
    {
        sizePenalty = 5;
    }

    if (ranking > rod->maxRank + legendaryBonus)
    {
        uint8 strDuraDiff = ranking - (rod->maxRank + legendaryBonus);
        lsb.failReason    = FISHINGFAILTYPE_RODBREAK;
        lsb.chance        = static_cast<uint8>(std::min(20, (strDuraDiff + sizePenalty) * 10));
    }

    return lsb;
}

// TODO: figure out how to pass mobs and items and chests here...

auto CalculateFishSense(CCharEntity* PChar, fishresponse_t* response, uint8 fishingSkill, uint8 catchType, uint8 sizeType, uint8 maxSkill, Legendary legendary, uint16 minLength, uint16 maxLength, uint8 ranking, rod_t* rod) -> uint8
{
    uint8 sense = FISHINGSENSETYPE_GOOD;

    if (catchType == FISHINGCATCHTYPE_BIGFISH)
    {
        big_fish_stats_t bigfishStats = CalculateBigFishStats(minLength, maxLength);
        response->length              = bigfishStats.length;
        response->weight              = bigfishStats.weight;
        response->epic                = bigfishStats.epic;
    }

    lsbret_t lose   = CalculateLoseChance(catchType, fishingSkill, maxSkill, sizeType, legendary, ranking, rod);
    lsbret_t lsnap  = CalculateSnapChance(catchType, fishingSkill, maxSkill, sizeType, legendary, ranking, rod);
    lsbret_t rbreak = CalculateBreakChance(catchType, fishingSkill, maxSkill, sizeType, legendary, ranking, rod);

    // Roll the outcome at the bite, in the same order ReelCheck checks them
    const bool lost     = xirand::GetRandomNumber(0, 100) < lose.chance;
    const bool snapped  = !lost && xirand::GetRandomNumber(0, 100) < lsnap.chance;
    const bool broken   = !lost && !snapped && xirand::GetRandomNumber(0, 100) < rbreak.chance;
    const bool willLand = !lost && !snapped && !broken;

    // Warn of the rolled outcome, and sometimes falsely on a catch that will land
    if (broken || (willLand && xirand::GetRandomNumber(0, 100) < rbreak.chance / 2))
    {
        sense = FISHINGSENSETYPE_TERRIBLE;
    }
    else if (snapped || (willLand && xirand::GetRandomNumber(0, 100) < lsnap.chance / 2))
    {
        sense = FISHINGSENSETYPE_BAD;
    }
    else if (lose.failReason == FISHINGFAILTYPE_LOST_LOWSKILL || lose.failReason == FISHINGFAILTYPE_LOST_TOOBIG)
    {
        // Based on the loss chance itself, so it can show on a catch that lands
        if (lose.chance < 20)
        {
            sense = FISHINGSENSETYPE_NOSKILL_FEELING + (uint8)xirand::GetRandomNumber<uint16>(0, 2);
        }
        else if (lose.chance < 45)
        {
            sense = FISHINGSENSETYPE_NOSKILL_SURE_FEELING;
        }
        else
        {
            sense = FISHINGSENSETYPE_NOSKILL_POSITIVEFEELING;
        }
    }

    // ReelCheck rolls against these again, so store the outcome as 100 or 0
    const auto asOutcome = [](const bool happened) -> uint8
    {
        if (happened)
        {
            return 100;
        }

        return 0;
    };

    lose.chance   = asOutcome(lost);
    lsnap.chance  = asOutcome(snapped);
    rbreak.chance = asOutcome(broken);

    response->lose   = lose;
    response->lsnap  = lsnap;
    response->rbreak = rbreak;
    return sense;
}

auto CalculateCriticalBite(uint8 fishingSkill, uint8 fishSkill, rod_t* rod) -> uint16
{
    // TODO: Does gear discerment really help with this?
    // https://wiki.ffo.jp/html/24002.html
    uint16 chance     = 0;
    uint8  ebisuBonus = 0;

    if (rod->rodID == EBISU)
    {
        ebisuBonus = 40;
    }

    if (fishSkill - 4 > fishingSkill + ebisuBonus)
    {
        return 0;
    }

    uint16 fishSkillCheck = (uint16)std::max(0, fishSkill - 4);

    // Base chance
    chance = 5 + (uint16)std::max((fishingSkill + ebisuBonus) - fishSkillCheck, 0) * 2;

    // Moon mod (max + 20)
    float moonModifier = 2 * MOONPATTERN_3(GetMoonPhase());
    chance += (uint16)(10 * (2 - moonModifier));

    return std::clamp<uint16>(chance, 0, 70);
}

auto CalculateBigFishStats(uint16 minLength, uint16 maxLength) -> big_fish_stats_t
{
    big_fish_stats_t stats;
    stats.epic   = false;
    stats.length = 0;
    stats.weight = 0;

    if (maxLength > 1)
    {
        float weightRandomizer = xirand::GetRandomNumber<float>(4.65f, 5.15f);
        stats.length           = (xirand::GetRandomNumber<uint16>(minLength, maxLength) + xirand::GetRandomNumber<uint16>(minLength, maxLength)) / 2;
        stats.weight           = (int16)std::floor(stats.length * weightRandomizer);

        if (stats.length > (minLength + maxLength) / 2 && weightRandomizer >= 5)
        {
            stats.epic = true;
        }
    }

    return stats;
}

auto CalculateMobModifiers(fishmob_t* mob) -> fishmob_modifiers_t
{
    fishmob_modifiers_t modifiers;
    modifiers.attackPenalty = 0;
    modifiers.healBonus     = 0;
    modifiers.regenBonus    = 0;

    // regen bonus
    if (mob->nmFlags & FISHINGNM_RANDOM_REGEN_EASY)
    {
        modifiers.regenBonus += xirand::GetRandomNumber<uint16>(0, 1);
    }

    if (mob->nmFlags & FISHINGNM_RANDOM_REGEN_DIFFICULT)
    {
        modifiers.regenBonus += xirand::GetRandomNumber<uint16>(1, 2);
    }

    // heal bonus
    if (mob->nmFlags & FISHINGNM_RANDOM_HEAL_EASY)
    {
        modifiers.healBonus += xirand::GetRandomNumber<uint16>(0, 10);
    }

    if (mob->nmFlags & FISHINGNM_RANDOM_HEAL_DIFFICULT)
    {
        modifiers.healBonus += xirand::GetRandomNumber<uint16>(15, 30);
    }

    // attack penalty
    if (mob->nmFlags & FISHINGNM_RANDOM_ATTACK_EASY)
    {
        modifiers.attackPenalty += xirand::GetRandomNumber<uint16>(0, 10);
    }

    if (mob->nmFlags & FISHINGNM_RANDOM_ATTACK_DIFFICULT)
    {
        modifiers.attackPenalty += xirand::GetRandomNumber<uint16>(15, 30);
    }

    return modifiers;
}

/************************************************************************
 *                                                                       *
 *                              DATA ACCESS                              *
 *                                                                       *
 ************************************************************************/
auto GetFishingGear(CCharEntity* PChar) -> fishing_gear_t
{
    fishing_gear_t gear;
    uint32         head  = (PChar->getEquip(SLOT_HEAD) != nullptr) ? PChar->getEquip(SLOT_HEAD)->getID() : 0;
    uint32         neck  = (PChar->getEquip(SLOT_NECK) != nullptr) ? PChar->getEquip(SLOT_NECK)->getID() : 0;
    uint32         body  = (PChar->getEquip(SLOT_BODY) != nullptr) ? PChar->getEquip(SLOT_BODY)->getID() : 0;
    uint32         hands = (PChar->getEquip(SLOT_HANDS) != nullptr) ? PChar->getEquip(SLOT_HANDS)->getID() : 0;
    uint32         waist = (PChar->getEquip(SLOT_WAIST) != nullptr) ? PChar->getEquip(SLOT_WAIST)->getID() : 0;
    uint32         legs  = (PChar->getEquip(SLOT_LEGS) != nullptr) ? PChar->getEquip(SLOT_LEGS)->getID() : 0;
    uint32         feet  = (PChar->getEquip(SLOT_FEET) != nullptr) ? PChar->getEquip(SLOT_FEET)->getID() : 0;
    gear.head            = (head == TLAHTLAMAH_GLASSES || head == TRAINEES_SPECTACLES) ? head : 0;
    gear.neck            = (neck == FISHERS_TORQUE) ? neck : 0;
    gear.body            = (body == FISHERMANS_TUNICA || body == ANGLERS_TUNICA || body == FISHERMANS_APRON || body == FISHERMANS_SMOCK) ? body : 0;
    gear.hands           = (hands == FISHERMANS_GLOVES || hands == ANGLERS_GLOVES) ? hands : 0;
    gear.waist           = (waist == FISHERS_ROPE) ? waist : 0;
    gear.legs            = (legs == FISHERMANS_HOSE || legs == ANGLERS_HOSE) ? legs : 0;
    gear.feet            = (feet == FISHERMANS_BOOTS || feet == ANGLERS_BOOTS || feet == WADERS) ? feet : 0;
    gear.ring1           = 0;
    gear.ring2           = 0;
    gear.ranged          = 0;
    gear.ammo            = 0;

    return gear;
}

auto IsLiveBait(bait_t* bait) -> bool
{
    return (bait->baitID == DRILL_CALAMARY || bait->baitID == DWARF_PUGIL);
}

auto GetFishingSkill(CCharEntity* PChar) -> uint8
{
    return static_cast<uint8>(std::floor(PChar->RealSkills.skill[static_cast<uint8>(xi::SkillType::Fishing)] / 10) + PChar->getMod(xi::Mod::FISH));
}

auto GetBaitPower(bait_t* bait, fish_t* fish) -> uint8
{
    if (FishingBaitAffinities[bait->baitID][fish->fishID])
    {
        return FishingBaitAffinities[bait->baitID][fish->fishID];
    }

    return 0;
}

auto GetFishPool(const xi::ZoneId zoneID, const uint8 areaID, const uint16 BaitID) -> std::map<fish_t*, uint16>
{
    std::map<fish_t*, uint16> pool;
    uint16                    groupId = FishingCatchLists[zoneID][areaID];

    for (auto fish : FishingGroups[groupId])
    {
        auto* fishEntry = GetFish(fish.first);
        if (fishEntry == nullptr)
        {
            continue;
        }

        if (!fishEntry->item && FishingBaitAffinities.contains(BaitID) && FishingBaitAffinities[BaitID].contains(fish.first))
        {
            pool.insert(std::make_pair(fishEntry, fish.second));
        }
    }

    return pool;
}

auto GetItemPool(const xi::ZoneId zoneID, const uint8 areaID) -> std::vector<fish_t*>
{
    std::vector<fish_t*> pool;
    uint16               groupId = FishingCatchLists[zoneID][areaID];

    for (auto fish : FishingGroups[groupId])
    {
        auto* fishEntry = GetFish(fish.first);
        if (fishEntry != nullptr && fishEntry->item)
        {
            pool.emplace_back(fishEntry);
        }
    }

    return pool;
}

auto GetMobPool(const xi::ZoneId zoneId) -> std::vector<fishmob_t*>
{
    std::vector<fishmob_t*> pool;

    if (!FishZoneMobList[zoneId].empty())
    {
        for (auto mob : FishZoneMobList[zoneId])
        {
            if (!mob.second->questOnly)
            {
                pool.emplace_back(mob.second);
            }
        }
    }

    return pool;
}

auto GetChestPool(const xi::ZoneId zoneId) -> std::vector<uint32>
{
    std::vector<uint32> pool;

    if (!ChestList[zoneId].empty())
    {
        for (uint32 chestId : ChestList[zoneId])
        {
            pool.emplace_back(chestId);
        }
    }

    return pool;
}

auto GetMessageOffset(const xi::ZoneId ZoneID) -> uint16
{
    const auto it = MessageOffset.find(ZoneID);
    return it != MessageOffset.end() ? it->second : 0;
}

auto IsFish(const CItem* fish) -> bool
{
    return fish && FishList.contains(fish->getID());
}

auto GetFish(const uint32 fishId) -> fish_t*
{
    const auto f = FishList.find(fishId);
    return f != FishList.end() ? f->second : nullptr;
}

/************************************************************************
 *                                                                       *
 *                         FISHING AREAS                                 *
 *                                                                       *
 ************************************************************************/
#define MAX_POINTS 10000

// Given three colinear areavector_ts p, q, r, the function checks if
// areavector_t q lies on line segment 'pr'
auto onSegment(areavector_t p, areavector_t q, areavector_t r) -> bool
{
    return q.x <= std::max(p.x, r.x) && q.x >= std::min(p.x, r.x) && q.z <= std::max(p.z, r.z) && q.z >= std::min(p.z, r.z);
}

// To find orientation of ordered triplet (p, q, r).
auto orientation(areavector_t p, areavector_t q, areavector_t r) -> int
{
    float val = std::round(q.z - p.z) * (r.x - q.x) - (q.x - p.x) * (r.z - q.z);

    if (val == 0)
    {
        return 0;
    }

    return (val > 0) ? 1 : 2;
}

// The function that returns true if line segment 'p1q1' and 'p2q2' intersect.
auto doIntersect(areavector_t p1, areavector_t q1, areavector_t p2, areavector_t q2) -> bool
{
    int o1 = orientation(p1, q1, p2);
    int o2 = orientation(p1, q1, q2);
    int o3 = orientation(p2, q2, p1);
    int o4 = orientation(p2, q2, q1);

    if (o1 != o2 && o3 != o4)
    {
        return true;
    }

    if (o1 == 0 && onSegment(p1, p2, q1))
    {
        return true;
    }

    if (o2 == 0 && onSegment(p1, q2, q1))
    {
        return true;
    }

    if (o3 == 0 && onSegment(p2, p1, q2))
    {
        return true;
    }

    if (o4 == 0 && onSegment(p2, q1, q2))
    {
        return true;
    }

    return false;
}

// Returns true if the areavector_t p lies inside the polygon[] with n vertices
auto isInsidePoly(areavector_t polygon[], int n, areavector_t p, float posy, uint8 height) -> bool
{
    const uint8 halfHeight = height / 2;
    if (p.y < (posy - halfHeight) || p.y > (posy + halfHeight))
    {
        return false;
    }

    if (n < 3)
    {
        return false;
    }

    areavector_t extreme = { MAX_POINTS, p.z, 0 }; // TODO: Verify this "extreme" variable, X = MAX_POINTS, Y = p.z and Z = 0.
    int          count = 0, i = 0;
    do
    {
        int next = (i + 1) % n;
        if (doIntersect(polygon[i], polygon[next], p, extreme))
        {
            if (orientation(polygon[i], p, polygon[next]) == 0)
            {
                return onSegment(polygon[i], p, polygon[next]);
            }

            count++;
        }
        i = next;
    } while (i != 0);

    return count & 1;
}

auto isInsideCylinder(areavector_t center, areavector_t p, uint16 radius, uint8 height) -> bool
{
    const uint8 halfHeight = height / 2;
    if (p.y < (center.y - halfHeight) || p.y > (center.y + halfHeight))
    {
        return false;
    }

    float dx = std::abs(p.x - center.x);

    if (dx > radius)
    {
        return false;
    }

    float dz = std::abs(p.z - center.z);

    if (dz > radius)
    {
        return false;
    }

    if (dx + dz <= radius)
    {
        return true;
    }

    return (dx * dx + dz * dz <= radius * radius);
}

auto GetFishingArea(CCharEntity* PChar) -> fishingarea_t*
{
    if (PChar->inMogHouse())
    {
        ShowWarning("fishingutils::GetFishingArea() - Player %s is attempting to fish from Mog House", PChar->name);
        return nullptr;
    }

    const auto   zoneId = PChar->getZone();
    position_t   p      = PChar->loc.p;
    areavector_t loc    = { p.x, p.y, p.z };

    for (auto area : FishingAreaList[zoneId])
    {
        fishingarea_t* fishingArea = area.second;

        switch (fishingArea->areatype)
        {
            case 0: // Whole Zone
                return fishingArea;
            case 1: // Radial Boundary
                if (isInsideCylinder(fishingArea->center, loc, fishingArea->radius, fishingArea->height))
                {
                    return fishingArea;
                }
                break;
            case 2: // Poly Boundary
                if (isInsidePoly(fishingArea->areaBounds, fishingArea->numBounds, loc, fishingArea->center.y, fishingArea->height))
                {
                    return fishingArea;
                }
                break;
        }
    }

    return nullptr;
}

auto BaitLoss(CCharEntity* PChar, RemoveFly removeFly, SendUpdate sendUpdate) -> bool
{
    CItemWeapon* PBait = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_AMMO));

    if (PBait != nullptr)
    {
        if (!PBait->isType(ITEM_WEAPON))
        {
            ShowWarning("PBait is not of Weapon Type.");
            return false;
        }

        if (PBait->getSkillType() != xi::SkillType::Fishing)
        {
            ShowWarning("PBait Skilltype is not Fishing.");
            return false;
        }

        if (!removeFly && (PBait->getStackSize() == 1))
        {
            return false;
        }

        if (PChar->hookedFish == nullptr)
        {
            ShowWarning("PChar->hookedFish was null.");
        }
        else
        {
            if (PChar->hookedFish->successtype != FISHINGSUCCESSTYPE_CATCHITEM)
            {
                if (PBait->getQuantity() == 1)
                {
                    charutils::UnequipItem(PChar, SLOT_AMMO);
                }
                const auto  baitLocation = static_cast<xi::Container>(PBait->getLocationID());
                const uint8 baitSlot     = PBait->getSlotID();

                if (auto transaction = ItemClaimTransaction::start(PChar); !transaction || !transaction->take(baitLocation, baitSlot, 1) || !transaction->commit())
                {
                    ShowErrorFmt("fishingutils: {} did not lose bait in slot {}", PChar->getName(), baitSlot);
                }
                else if (sendUpdate)
                {
                    PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(PChar);
                }
            }
        }
    }

    return true;
}

void RodBreak(CCharEntity* PChar)
{
    CItemWeapon* PRanged = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_RANGED));
    if (PRanged == nullptr)
    {
        ShowWarning("PRanged was null.");
        return;
    }

    rod_t* PRod = findRod(PRanged->getID());
    if (PRod == nullptr)
    {
        ShowWarning("PRod was null.");
        return;
    }

    if (PRod->breakable && PRod->brokenRodId > 0)
    {
        BaitLoss(PChar, RemoveFly::Yes, SendUpdate::No);
        charutils::UnequipItem(PChar, SLOT_RANGED);
        auto  location    = static_cast<xi::Container>(PRanged->getLocationID());
        uint8 rodSlot     = PRanged->getSlotID();
        auto  transaction = ItemClaimTransaction::start(PChar);
        if (!transaction ||
            !transaction->take(location, rodSlot, 1) ||
            !transaction->give(location, PRod->brokenRodId, 1) ||
            !transaction->commit())
        {
            ShowErrorFmt("fishingutils: {} kept an unbroken rod in slot {}", PChar->getName(), rodSlot);
        }
        PChar->pushPacket<GP_SERV_COMMAND_ITEM_SAME>(PChar);
    }
}

auto LoseCatch(CCharEntity* PChar, uint8 FailType) -> int32
{
    uint16 MessageOffset = GetMessageOffset(PChar->getZone());
    PChar->updatemask |= UPDATE_HP;

    switch (FailType)
    {
        case FISHINGFAILTYPE_LINESNAP:
            PChar->animation = xi::Animation::NewFishingLineBreak;
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_LINEBREAK);
            break;
        case FISHINGFAILTYPE_RODBREAK:
            PChar->animation = xi::Animation::NewFishingRodBreak;
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_RODBREAK);
            break;
        case FISHINGFAILTYPE_RODBREAK_TOOBIG:
            PChar->animation = xi::Animation::NewFishingRodBreak;
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_RODBREAK_TOOBIG);
            break;
        case FISHINGFAILTYPE_RODBREAK_TOOHEAVY:
            PChar->animation = xi::Animation::NewFishingRodBreak;
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_RODBREAK_TOOHEAVY);
            break;
        case FISHINGFAILTYPE_LOST_TOOSMALL:
            PChar->animation = xi::Animation::NewFishingStop;
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_LOST_TOOSMALL);
            break;
        case FISHINGFAILTYPE_LOST_LOWSKILL:
            PChar->animation = xi::Animation::NewFishingStop;
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_LOST_LOWSKILL);
            break;
        case FISHINGFAILTYPE_LOST_TOOBIG:
            PChar->animation = xi::Animation::NewFishingStop;
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_LOST_TOOBIG);
            break;
        case FISHINGFAILTYPE_LOST:
        case FISHINGFAILTYPE_NONE:
        default:
            PChar->animation = xi::Animation::NewFishingStop;
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_LOST);
            break;
    }

    return 1;
}

auto CatchNothing(CCharEntity* PChar, uint8 FailType) -> int32
{
    uint16 messageOffset = GetMessageOffset(PChar->getZone());
    PChar->animation     = xi::Animation::NewFishingStop;
    PChar->updatemask |= UPDATE_HP;

    PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, messageOffset + FISHMESSAGEOFFSET_NOCATCH);

    return 1;
}

auto CatchFish(CCharEntity* PChar, uint16 FishID, BigFish bigFish, uint16 length, uint16 weight, uint8 Count = 1) -> int32
{
    uint16 MessageOffset = GetMessageOffset(PChar->getZone());
    PChar->animation     = xi::Animation::NewFishingCaught;
    PChar->updatemask |= UPDATE_HP;

    if (PChar->getStorage(xi::Container::Inventory)->GetFreeSlotsCount() != 0)
    {
        auto Fish = GetFish(FishID);

        if (Fish == nullptr)
        {
            ShowError("Invalid ItemID %i for fished item", FishID);
            PChar->animation = xi::Animation::NewFishingStop;
            PChar->updatemask |= UPDATE_HP;
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_LOST);
            return 0;
        }

        // Check before the give, which would refuse it anyway but log an error
        if (Fish->hasFlag(xi::ItemFlag::Rare) && charutils::HasItem(PChar, FishID))
        {
            PChar->pushPacket<GP_SERV_COMMAND_MESSAGE>(PChar, FishID, 0, MsgStd::ItemEx);
            return 0;
        }

        if (bigFish && length > 1 && weight > 1)
        {
            auto& fishData  = Fish->exdata<Exdata::Fish>();
            fishData.Size   = length;
            fishData.Weight = weight;
        }

        Fish->setQuantity(Count);

        auto transaction = ItemClaimTransaction::start(PChar);
        if (!transaction || !transaction->give(xi::Container::Inventory, std::move(Fish)) || !transaction->commit())
        {
            ShowErrorFmt("fishingutils: {} did not receive the fish they caught", PChar->getName());
            return 0;
        }

        if (Count > 1)
        {
            PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_TALKNUMWORK2>(PChar, FishID, MessageOffset + FISHMESSAGEOFFSET_CATCH_MULTI, Count));
        }
        else
        {
            PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_TALKNUMWORK2>(PChar, FishID, MessageOffset + FISHMESSAGEOFFSET_CATCH, Count));
        }

        return 1;
    }
    else
    {
        PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_TALKNUMWORK2>(PChar, FishID, MessageOffset + FISHMESSAGEOFFSET_CATCH_INV_FULL, Count));
    }

    return 0;
}

auto CatchItem(CCharEntity* PChar, uint16 ItemID, uint8 Count = 1) -> int32
{
    uint16 MessageOffset = GetMessageOffset(PChar->getZone());
    PChar->animation     = xi::Animation::NewFishingCaught;
    PChar->updatemask |= UPDATE_HP;

    // Gil has no item entry and needs no free slot
    if (ItemID == ITEMID::GIL)
    {
        auto transaction = ItemClaimTransaction::start(PChar);
        if (!transaction || !transaction->earn(1) || !transaction->commit())
        {
            ShowErrorFmt("fishingutils: {} did not receive the gil they caught", PChar->getName());
            return 0;
        }

        // TODO: The text id matches the client, but the gil amount and packet params are guesses
        PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_TALKNUMWORK2>(PChar, 1, MessageOffset + FISHMESSAGEOFFSET_CATCH_GIL, 1));
        return 1;
    }

    if (PChar->getStorage(xi::Container::Inventory)->GetFreeSlotsCount() != 0)
    {
        const auto* PItem = xi::items::lookup(ItemID);
        if (PItem == nullptr)
        {
            ShowError("Invalid ItemID %i for fished item", ItemID);
            PChar->animation = xi::Animation::NewFishingStop;
            PChar->updatemask |= UPDATE_HP;
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_LOST);
            return 0;
        }

        if (PItem->hasFlag(xi::ItemFlag::Rare) && charutils::HasItem(PChar, ItemID))
        {
            PChar->pushPacket<GP_SERV_COMMAND_MESSAGE>(PChar, ItemID, 0, MsgStd::ItemEx);
            return 0;
        }

        auto transaction = ItemClaimTransaction::start(PChar);
        if (!transaction || !transaction->give(xi::Container::Inventory, ItemID, Count) || !transaction->commit())
        {
            ShowErrorFmt("fishingutils: {} did not receive item {} they caught", PChar->getName(), ItemID);
            return 0;
        }

        if (Count > 1)
        {
            PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_TALKNUMWORK2>(PChar, ItemID, MessageOffset + FISHMESSAGEOFFSET_CATCH_MULTI, Count));
        }
        else
        {
            PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_TALKNUMWORK2>(PChar, ItemID, MessageOffset + FISHMESSAGEOFFSET_CATCH, Count));
        }

        return 1;
    }
    else
    {
        PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_TALKNUMWORK2>(PChar, ItemID, MessageOffset + FISHMESSAGEOFFSET_CATCH_INV_FULL, Count));
    }

    return 0;
}

auto CatchMonster(CCharEntity* PChar, uint32 MobID) -> int32
{
    uint16      MessageOffset = GetMessageOffset(PChar->getZone());
    CMobEntity* PMob          = dynamic_cast<CMobEntity*>(zoneutils::GetEntity(MobID, TYPE_MOB));
    fishmob_t*  mob           = findFishMob(PChar->getZone(), MobID);

    if (!PMob || !mob)
    {
        ShowError("Invalid MobID %i for fished monster", MobID);
        PChar->animation = xi::Animation::NewFishingStop;
        PChar->updatemask |= UPDATE_HP;
        PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_LOST);
        return 0;
    }

    if (!isFishMobAvailable(PMob, timer::now()) || !hasFishMobHook(PMob, PChar))
    {
        PChar->animation = xi::Animation::NewFishingStop;
        PChar->updatemask |= UPDATE_HP;
        PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_LOST);
        return 0;
    }

    PChar->animation = xi::Animation::NewFishingMonster;
    PChar->updatemask |= UPDATE_HP;
    PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_TALKNUMNAME>(PChar, MessageOffset + FISHMESSAGEOFFSET_MONSTER));

    position_t p = PChar->loc.p;
    position_t m;
    double     Radians = p.rotation * M_PI / 128;
    m.x                = p.x - 2.0f * (float)cos(Radians);
    m.y                = p.y - 0.5f;
    m.z                = p.z + 2.0f * (float)sin(Radians);
    m.rotation         = worldAngle(m, p);

    PMob->m_SpawnPoint = m;
    PMob->Spawn();
    PMob->setMobMod(xi::MobMod::Charmable, 0);
    PMob->setMobMod(xi::MobMod::IdleDespawn, 180);
    PMob->SetDespawnTime(180s);
    PMob->SetLocalVar("hooked", 0);
    PMob->SetLocalVar("hookedBy", 0);

    if (mob->nm && mob->maxRespawn > 0)
    {
        PMob->m_FishingRespawnDuration = rollMobRespawnDuration(*mob);
    }

    // PMob->SetLocalVar("QuestBattleID", PChar->GetLocalVar("QuestBattleID"));
    // PChar->StatusEffectContainer->CopyConfrontationEffect(PMob);
    if ((mob->log < 255 && mob->quest < 255) || mob->questOnly || (PMob->m_TrueDetection && (static_cast<xi::Detects>(PMob->getMobMod(xi::MobMod::Detection)) & xi::Detects::Scent) != xi::Detects::None) || !PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Sneak))
    {
        PMob->PAI->Engage(PChar->entityId());
        battleutils::ClaimMob(PMob, (CBattleEntity*)PChar);
    }

    return 1;
}

auto CatchChest(CCharEntity* PChar, uint32 NpcID, uint8 distance, int8 angle) -> int32
{
    uint16      MessageOffset = GetMessageOffset(PChar->getZone());
    CNpcEntity* Chest         = dynamic_cast<CNpcEntity*>(zoneutils::GetEntity(NpcID, TYPE_NPC));

    if (Chest == nullptr)
    {
        ShowError("Invalid NpcID %i for fished chest", NpcID);
        PChar->animation = xi::Animation::NewFishingStop;
        PChar->updatemask |= UPDATE_HP;
        PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_LOST);
        return 0;
    }

    PChar->animation = xi::Animation::NewFishingCaught;
    PChar->updatemask |= UPDATE_HP;
    PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_TALKNUMNAME>(PChar, MessageOffset + FISHMESSAGEOFFSET_CATCH_CHEST));

    position_t p = PChar->loc.p;
    position_t m;
    double     Radians = (p.rotation + angle) * M_PI / 128;
    m.x                = p.x - distance * (float)cos(Radians);
    m.y                = p.y;
    m.z                = p.z + distance * (float)sin(Radians);
    m.rotation         = p.rotation; // getangle(m, p);

    Chest->loc.p  = m;
    Chest->status = xi::Status::Normal;
    Chest->SetLocalVar("owner", PChar->id);
    Chest->updatemask |= UPDATE_COMBAT;
    return 1;
}

/************************************************************************
 *                                                                       *
 *                             MESSAGING                                 *
 *                                                                       *
 ************************************************************************/
void SendSenseMessage(CCharEntity* PChar, fishresponse_t* response)
{
    uint16 MessageOffset = GetMessageOffset(PChar->getZone());

    switch (response->sense)
    {
        case FISHINGSENSETYPE_GOOD:
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_GOOD_FEELING);
            break;
        case FISHINGSENSETYPE_BAD:
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_BAD_FEELING);
            break;
        case FISHINGSENSETYPE_TERRIBLE:
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_TERRIBLE_FEELING);
            break;
        case FISHINGSENSETYPE_NOSKILL_FEELING:
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_NOSKILL_FEELING);
            break;
        case FISHINGSENSETYPE_NOSKILL_SURE_FEELING:
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_NOSKILL_SURE_FEELING);
            break;
        case FISHINGSENSETYPE_NOSKILL_POSITIVEFEELING:
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_NOSKILL_POSITIVE_FEELING);
            break;
        case FISHINGSENSETYPE_KEEN_ANGLERS_SENSE:
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUMWORK>(PChar, MessageOffset + FISHMESSAGEOFFSET_KEEN_ANGLERS_SENSE, response->catchid, 3, 3, 3);
            break;
        case FISHINGSENSETYPE_EPIC_CATCH:
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_EPIC_CATCH);
            break;
    }
}

auto SendHookResponse(CCharEntity* PChar, fishresponse_t* response, CancelOnMobLoadFailBait cancelOnMobLoadFailBait) -> bool
{
    uint16 MessageOffset = GetMessageOffset(PChar->getZone());

    switch (response->catchtype)
    {
        case FISHINGCATCHTYPE_SMALLFISH:
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_HOOKED_SMALL_FISH);
            break;
        case FISHINGCATCHTYPE_BIGFISH:
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_HOOKED_LARGE_FISH);
            break;
        case FISHINGCATCHTYPE_ITEM:
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_HOOKED_ITEM);
            break;
        case FISHINGCATCHTYPE_MOB:
        {
            CMobEntity* PMob = dynamic_cast<CMobEntity*>(zoneutils::GetEntity(response->catchid, TYPE_MOB));

            if (isFishMobAvailable(PMob, timer::now()) && hasFishMobHook(PMob, PChar))
            {
                PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_HOOKED_MONSTER);
            }
            else
            {
                if (cancelOnMobLoadFailBait)
                {
                    CatchNothing(PChar, FISHINGFAILTYPE_NONE);
                    return false;
                }
            }
        }
        break;
        case FISHINGCATCHTYPE_CHEST:
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_HOOKED_ITEM);
            break;
    }
    return true;
}

/************************************************************************
 *                                                                       *
 *                               SKILL UP                                *
 *                                                                       *
 ************************************************************************/

void FishingSkillup(CCharEntity* PChar, uint8 catchLevel, uint8 successType)
{
    if (successType == FISHINGSUCCESSTYPE_NONE)
    {
        return;
    }

    uint8        skillRank       = PChar->RealSkills.rank[static_cast<uint8>(xi::SkillType::Fishing)];
    uint16       maxSkill        = (skillRank + 1) * 100;
    int32        charSkill       = PChar->RealSkills.skill[static_cast<uint8>(xi::SkillType::Fishing)];
    int32        charSkillLevel  = (uint32)std::floor(PChar->RealSkills.skill[static_cast<uint8>(xi::SkillType::Fishing)] / 10);
    uint8        levelDifference = 0;
    int          maxSkillAmount  = 1;
    CItemWeapon* Rod             = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_RANGED));

    if (catchLevel > charSkillLevel)
    {
        levelDifference = catchLevel - charSkillLevel;
    }

    // No skillup if fish level not between char level and 50 levels higher
    if (catchLevel <= charSkillLevel || (levelDifference > 50))
    {
        return;
    }

    int skillRoll       = 90;
    int maxChance       = 0;
    int bonusChanceRoll = 8;

    // Lu shang rod under level 50 penalty
    if (Rod != nullptr && charSkillLevel < 50 && Rod->getID() == LU_SHANG)
    {
        skillRoll += 20;
    }

    // Generate a normal distribution favoring fish 10 levels higher in skill
    // with 5 levels of deviation on either side
    double normDist          = exp(-0.5 * log(2 * M_PI) - log(5) - pow(levelDifference - 11, 2) / 50);
    int    distMod           = (int)std::floor(normDist * 200);
    int    lowerLevelBonus   = (int)std::floor((100 - charSkillLevel) / 10);
    int    skillLevelPenalty = (int)std::floor(charSkillLevel / 10);

    // Minimum 4% chance
    maxChance = std::max(4, distMod + lowerLevelBonus - skillLevelPenalty);

    // Configuration multiplier.
    maxChance = maxChance * settings::get<float>("map.FISHING_SKILL_MULTIPLIER");

    // Not in City bonus
    CZone* PZone = zoneutils::GetZone(PChar->getZone());
    if (!(PZone && (PZone->GetTypeMask() & xi::ZoneType::City) != xi::ZoneType::Unknown))
    {
        skillRoll -= 10;
    }

    if (charSkillLevel < 50)
    {
        skillRoll -= (20 - (uint8)std::floor(charSkillLevel / 3));
    }

    // Max skill amount increases as level difference gets higher
    const int skillAmountAdd = 1 + (int)std::floor(levelDifference / 5);
    maxSkillAmount           = std::min(skillAmountAdd, 3);

    if (xirand::GetRandomNumber(skillRoll) < maxChance)
    {
        int32 skillAmount = 1;

        // Bonus points
        if (xirand::GetRandomNumber(bonusChanceRoll) == 1)
        {
            skillAmount = xirand::GetRandomNumber(1, maxSkillAmount);
        }

        if ((skillAmount + charSkill) > maxSkill)
        {
            skillAmount = maxSkill - charSkill;
        }

        if (skillAmount > 0)
        {
            PChar->RealSkills.skill[static_cast<uint8>(xi::SkillType::Fishing)] += skillAmount;
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, static_cast<uint8>(xi::SkillType::Fishing), skillAmount, xi::MsgBasic::SkillGain);

            if ((charSkill / 10) < (charSkill + skillAmount) / 10)
            {
                PChar->WorkingSkills.skill[static_cast<uint8>(xi::SkillType::Fishing)] += 0x20;

                if (PChar->RealSkills.skill[static_cast<uint8>(xi::SkillType::Fishing)] >= maxSkill)
                {
                    PChar->WorkingSkills.skill[static_cast<uint8>(xi::SkillType::Fishing)] |= 0x8000; // blue capped text
                }

                PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, static_cast<uint8>(xi::SkillType::Fishing), (charSkill + skillAmount) / 10, xi::MsgBasic::SkillLevelUp);
            }

            charutils::SaveCharSkills(PChar, static_cast<uint8>(xi::SkillType::Fishing));
        }
    }
}

/************************************************************************
 *                                                                       *
 *                              FISHING                                  *
 *                                                                       *
 ************************************************************************/
void InterruptFishing(CCharEntity* PChar)
{
    if (PChar->animation == xi::Animation::NewFishingFish)
    {
        BaitLoss(PChar, RemoveFly::No, SendUpdate::Yes);
    }
    PChar->animation = xi::Animation::None;
    PChar->updatemask |= UPDATE_ALL_CHAR;

    UnhookMob(PChar, Lost::No);

    if (PChar->hookedFish != nullptr)
    {
        destroy(PChar->hookedFish);
        PChar->hookedFish = nullptr;
    }

    PChar->pushPacket<GP_SERV_COMMAND_EVENTUCOFF>(PChar, GP_SERV_COMMAND_EVENTUCOFF_MODE::Fishing);
}

void StartFishing(CCharEntity* PChar)
{
    auto currentTime = earth_time::now();

    if (!settings::get<bool>("map.FISHING_ENABLE"))
    {
        ShowWarning("Fishing is currently disabled");
        PChar->pushPacket<GP_SERV_COMMAND_CHAT_STD>(PChar, CHAT_MESSAGE_TYPE::MESSAGE_SYSTEM_1, "Fishing is currently disabled");
        PChar->pushPacket<GP_SERV_COMMAND_EVENTUCOFF>(PChar, GP_SERV_COMMAND_EVENTUCOFF_MODE::Fishing);
        return;
    }

    if (PChar->GetMLevel() < settings::get<uint8>("map.FISHING_MIN_LEVEL"))
    {
        PChar->pushPacket<GP_SERV_COMMAND_CHAT_STD>(PChar, CHAT_MESSAGE_TYPE::MESSAGE_SYSTEM_1, "Your level is too low to fish.");
        PChar->pushPacket<GP_SERV_COMMAND_EVENTUCOFF>(PChar, GP_SERV_COMMAND_EVENTUCOFF_MODE::Fishing);
        return;
    }

    charutils::RemoveInvisible(PChar);
    uint16       MessageOffset = GetMessageOffset(PChar->getZone());
    CItemWeapon* Rod           = nullptr;
    CItemWeapon* Bait          = nullptr;
    uint8        FishingAreaID = 0;
    uint32       vanaTime      = earth_time::vanadiel_timestamp(currentTime);

    if (PChar->nextFishTime > vanaTime)
    {
        PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_CANNOTFISH_MOMENT);
        PChar->pushPacket<GP_SERV_COMMAND_EVENTUCOFF>(PChar, GP_SERV_COMMAND_EVENTUCOFF_MODE::Fishing);
        return;
    }
    else
    {
        PChar->setCharVar("[Fish]LastCastTime", earth_time::timestamp(currentTime));
        PChar->lastCastTime = vanaTime;
        PChar->nextFishTime = PChar->lastCastTime + 5;
    }

    fishingarea_t* Area = GetFishingArea(PChar);

    if (Area != nullptr)
    {
        FishingAreaID = Area->areaId;
    }

    if (FishingAreaID > 0)
    {
        // The previous cast left a fish on the line without sending an end packet
        if (PChar->hookedFish != nullptr && PChar->hookedFish->hooked && PChar->fishingToken != 0)
        {
            AbandonHook(PChar);
        }

        PChar->fishingToken = 1 + xirand::GetRandomNumber(9999);
        destroy(PChar->hookedFish);

        PChar->hookedFish              = new fishresponse_t();
        PChar->hookedFish->hooked      = false;
        PChar->hookedFish->successtype = FISHINGSUCCESSTYPE_NONE;

        // If in the middle of something else, can't fish
        if (PChar->animation != xi::Animation::None)
        {
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_CANNOTFISH_MOMENT);
            PChar->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(0, 0, MsgStd::CannotUseCommandAtTheMoment);
            PChar->pushPacket<GP_SERV_COMMAND_EVENTUCOFF>(PChar, GP_SERV_COMMAND_EVENTUCOFF_MODE::Fishing);

            return;
        }

        Rod  = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_RANGED));
        Bait = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_AMMO));

        // If no rod, then can't fish
        if ((Rod == nullptr) || !(Rod->isType(ITEM_WEAPON)) || (Rod->getSkillType() != xi::SkillType::Fishing))
        {
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_NOROD);
            PChar->pushPacket<GP_SERV_COMMAND_EVENTUCOFF>(PChar, GP_SERV_COMMAND_EVENTUCOFF_MODE::Fishing);

            return;
        }

        // If no bait, then can't fish
        if ((Bait == nullptr) || !(Bait->isType(ITEM_WEAPON)) || (Bait->getSkillType() != xi::SkillType::Fishing))
        {
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_NOBAIT);
            PChar->pushPacket<GP_SERV_COMMAND_EVENTUCOFF>(PChar, GP_SERV_COMMAND_EVENTUCOFF_MODE::Fishing);

            return;
        }

        rod_t*  rod  = findRod(Rod->getID());
        bait_t* bait = findBait(Bait->getID());

        if (rod != nullptr && bait != nullptr)
        {
            PChar->hookDelay = GetHookTime(PChar);
            PChar->animation = xi::Animation::NewFishingStart;
            PChar->updatemask |= UPDATE_HP;
        }
        else
        {
            PChar->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(0, 0, MsgStd::CannotUseCommandAtTheMoment);
            PChar->pushPacket<GP_SERV_COMMAND_EVENTUCOFF>(PChar, GP_SERV_COMMAND_EVENTUCOFF_MODE::Fishing);
        }
    }
    else
    {
        PChar->pushPacket<GP_SERV_COMMAND_SYSTEMMES>(0, 0, MsgStd::CannotUseCommandAtTheMoment);
        PChar->pushPacket<GP_SERV_COMMAND_EVENTUCOFF>(PChar, GP_SERV_COMMAND_EVENTUCOFF_MODE::Fishing);

        return;
    }
}

void ReelInCatch(CCharEntity* PChar)
{
    if (PChar->hookedFish != nullptr)
    {
        int32 landed = 0;

        switch (PChar->hookedFish->catchtype)
        {
            case FISHINGCATCHTYPE_NONE:
                PChar->hookedFish->successtype = FISHINGSUCCESSTYPE_NONE;
                CatchNothing(PChar, FISHINGFAILTYPE_NONE);
                break;
            case FISHINGCATCHTYPE_SMALLFISH:
                PChar->hookedFish->successtype = FISHINGSUCCESSTYPE_CATCHSMALL;
                landed                         = CatchFish(PChar, PChar->hookedFish->catchid, BigFish::No, 0, 0, PChar->hookedFish->count);
                break;
            case FISHINGCATCHTYPE_BIGFISH:
                PChar->hookedFish->successtype = FISHINGSUCCESSTYPE_CATCHLARGE;
                landed                         = CatchFish(PChar, PChar->hookedFish->catchid, BigFish::Yes, PChar->hookedFish->length, PChar->hookedFish->weight, PChar->hookedFish->count);
                break;
            case FISHINGCATCHTYPE_ITEM:
                PChar->hookedFish->successtype = FISHINGSUCCESSTYPE_CATCHITEM;
                landed                         = CatchItem(PChar, PChar->hookedFish->catchid, PChar->hookedFish->count);
                break;
            case FISHINGCATCHTYPE_MOB:
                if (CatchMonster(PChar, PChar->hookedFish->catchid))
                {
                    PChar->hookedFish->successtype = FISHINGSUCCESSTYPE_CATCHMOB;
                }
                else
                {
                    UnhookMob(PChar, Lost::No);
                }
                break;
            case FISHINGCATCHTYPE_CHEST:
                PChar->hookedFish->successtype = FISHINGSUCCESSTYPE_CATCHCHEST;
                CatchChest(PChar, PChar->hookedFish->catchid, PChar->hookedFish->distance, PChar->hookedFish->angle);
                break;
        }

        // No fatigue or skillup for a catch that didn't reach the inventory
        if (landed)
        {
            chargeCatch(PChar);
        }
        else if (PChar->hookedFish->catchtype == FISHINGCATCHTYPE_SMALLFISH || PChar->hookedFish->catchtype == FISHINGCATCHTYPE_BIGFISH)
        {
            PChar->hookedFish->successtype = FISHINGSUCCESSTYPE_NONE;
        }
    }
}

auto UnhookMob(CCharEntity* PChar, Lost lost) -> uint8
{
    if (PChar->hookedFish != nullptr && PChar->hookedFish->catchtype == FISHINGCATCHTYPE_MOB)
    {
        CMobEntity* PMob = dynamic_cast<CMobEntity*>(zoneutils::GetEntity(PChar->hookedFish->catchid, TYPE_MOB));

        // Only the angler who hooked the mob may clear it, or a stale cleanup could free someone else's hook
        if (hasFishMobHook(PMob, PChar))
        {
            PMob->SetLocalVar("hooked", 0);
            PMob->SetLocalVar("hookedBy", 0);

            const auto* mob = lost ? findFishMob(PMob->getZone(), PMob->id) : nullptr;
            if (mob && mob->nm && mob->maxRespawn > 0 && (mob->nmFlags & FISHINGNM_RESET_RESPAWN_ON_FAIL))
            {
                PMob->m_FishingRespawnAt = timer::now() + rollMobRespawnDuration(*mob);
            }
        }
    }

    return 0;
}

auto FishingCheck(CCharEntity* PChar, uint8 fishingSkill, rod_t* rod, bait_t* bait, fishingarea_t* area) -> fishresponse_t*
{
    fishresponse_t* response    = new fishresponse_t();
    response->angle             = 0;
    response->distance          = 2;
    response->catchdifficulty   = 0;
    response->catchsizeType     = 0;
    response->legendary         = 0;
    response->count             = 0;
    response->stamina           = 0;
    response->delay             = 0;
    response->regen             = 0;
    response->attackdmg         = 0;
    response->heal              = 0;
    response->timelimit         = 0;
    response->sense             = 0;
    response->hooksense         = 0;
    response->special           = 0;
    response->successtype       = 0;
    response->length            = 0;
    response->weight            = 0;
    response->ranking           = 0;
    response->epic              = 0;
    response->lose.failReason   = 0;
    response->lose.chance       = 0;
    response->rbreak.failReason = 0;
    response->rbreak.chance     = 0;
    response->lsnap.failReason  = 0;
    response->lsnap.chance      = 0;
    response->response          = 0;

    uint16 FishPoolWeight       = 0;
    uint16 ItemPoolWeight       = 0;
    uint16 MobPoolWeight        = 0;
    uint16 ChestPoolWeight      = 0;
    uint16 NoCatchWeight        = 0;
    float  fishPoolMoonModifier = MOONPATTERN_4(GetMoonPhase());
    float  itemPoolMoonModifier = MOONPATTERN_2(GetMoonPhase());
    float  mobPoolMoonModifier  = MOONPATTERN_3(GetMoonPhase());
    float  noCatchMoonModifier  = MOONPATTERN_5(GetMoonPhase());

    CZone* PZone = zoneutils::GetZone(PChar->getZone());
    if (PZone && (PZone->GetTypeMask() & xi::ZoneType::City) != xi::ZoneType::Unknown)
    {
        FishPoolWeight = (uint16)std::floor(15 * fishPoolMoonModifier);
        ItemPoolWeight = 25 + (uint16)std::floor(20 * itemPoolMoonModifier);
        MobPoolWeight  = 0;
        NoCatchWeight  = 30 + (uint16)std::floor(15 * noCatchMoonModifier);
    }
    else
    {
        FishPoolWeight = (uint16)std::floor(25 * fishPoolMoonModifier);
        ItemPoolWeight = 10 + (uint16)std::floor(15 * itemPoolMoonModifier);
        MobPoolWeight  = 15 + (uint16)std::floor(15 * mobPoolMoonModifier);
        NoCatchWeight  = 15 + (uint16)std::floor(20 * noCatchMoonModifier);
    }

    uint16 FishHookChanceTotal = 0;
    uint16 ItemHookChanceTotal = 0;

    std::map<fish_t*, uint16> FishHookPool;
    fish_t*                   FishSelection = nullptr;

    std::map<fish_t*, uint16> ItemHookPool;
    fish_t*                   ItemSelection = nullptr;

    std::map<fishmob_t*, uint16> MobHookPool;
    fishmob_t*                   MobSelection = nullptr;

    uint32 ChestSelection = 0;
    int8   ChestAngle     = 0;

    // Get Fish and Item Lists
    std::map<fish_t*, uint16> FishPool;
    std::vector<fish_t*>      ItemPool;
    std::vector<fishmob_t*>   MobPool;
    std::vector<uint32>       ChestPool;

    FishPool  = GetFishPool(PChar->getZone(), area->areaId, bait->baitID);
    ItemPool  = GetItemPool(PChar->getZone(), area->areaId);
    MobPool   = GetMobPool(PChar->getZone());
    ChestPool = GetChestPool(PChar->getZone());

    std::set<uint32> RemoveList;

    // Build Hookable Fish Pool
    if (!FishPool.empty())
    {
        uint16 maxChance = 0;

        for (auto fish : FishPool)
        {
            fish_t* fishIter = fish.first;

            if (RemoveList.contains(fishIter->fishID))
            {
                continue;
            }

            // uint16 baitPower = fish.second; //@TODO: implement this in later patch
            if ((fishingSkill >= fishIter->maxSkill || fishIter->maxSkill - fishingSkill <= 100) && (fishIter->reqKeyItem == xi::KeyItem::None || charutils::hasKeyItem(PChar, fishIter->reqKeyItem)))
            { // Key item okay
                uint16 hookChance = CalculateHookChance(fishingSkill, fishIter, bait, rod);
                FishHookPool.insert(std::make_pair(fishIter, hookChance));
                FishHookChanceTotal += hookChance;
                maxChance = std::max(maxChance, hookChance);
            }
        }

        FishPoolWeight = std::clamp<uint16>(maxChance + FishPoolWeight, 10, 120);
    }

    // Build Hookable Item Pool
    if (!ItemPool.empty())
    {
        for (auto* item : ItemPool)
        {
            if (RemoveList.contains(item->fishID))
            {
                continue;
            }

            if (item->quest_only || item->reqKeyItem == xi::KeyItem::None || charutils::hasKeyItem(PChar, item->reqKeyItem))
            { // Key item okay
                uint16 hookChance = 100;

                float  chanceMultiplier = static_cast<float>(item->rarity) / 1000.0f;
                uint16 actualHookChance = static_cast<uint16>(std::floor(hookChance * chanceMultiplier));
                ItemHookChanceTotal += actualHookChance;
                ItemHookPool.insert(std::make_pair(item, actualHookChance));
            }
        }
    }

    // Build Hookable Mob Pool
    const auto now = timer::now();
    if (!MobPool.empty())
    {
        for (auto* mob : MobPool)
        {
            if (RemoveList.contains(mob->mobId))
            {
                continue;
            }

            CMobEntity* PMob = dynamic_cast<CMobEntity*>(zoneutils::GetEntity(mob->mobId, TYPE_MOB));
            if (canHookFishMob(PMob, now))
            {
                if (mob->nm && (mob->areaId == 0 || mob->areaId == area->areaId) && ((mob->reqBaitId == 0 || mob->reqBaitId == bait->baitID) || (mob->altBaitId > 0 && mob->altBaitId == bait->baitID)))
                {
                    bool mobAdd = false;
                    if (mob->rarity < 1000)
                    {
                        uint16 randomizer = xirand::GetRandomNumber(1, 1000);
                        randomizer -= std::clamp<uint16>((uint16)std::floor((1 - MOONPATTERN_2(GetMoonPhase())) * 100), 0, randomizer);
                        if (randomizer <= mob->rarity)
                        {
                            mobAdd = true;
                            MobPoolWeight += 50;
                        }
                    }
                    else if (mob->maxRespawn > 0)
                    {
                        mobAdd = true;
                        MobPoolWeight += 50;
                    }
                    else
                    {
                        mobAdd = true;
                    }

                    if (mobAdd)
                    {
                        MobHookPool.insert(std::make_pair(mob, 100));
                    }
                }
                else if (!mob->nm && (mob->areaId == 0 || mob->areaId == area->areaId))
                {
                    MobHookPool.insert(std::make_pair(mob, 100));
                }
            }
        }
    }

    // Catches offered by interaction framework quests, as fishing_fish item ids or fishing_mob mob ids
    for (const auto catchId : luautils::OnFishingCheck(PChar, area->areaId))
    {
        if (auto* mob = findFishMob(PChar->getZone(), catchId))
        {
            // The quest decides when it bites, the fishing_mob row still decides the area and bait
            auto*      PMob   = dynamic_cast<CMobEntity*>(zoneutils::GetEntity(mob->mobId, TYPE_MOB));
            const bool inArea = mob->areaId == 0 || mob->areaId == area->areaId;
            const bool onBait = mob->reqBaitId == 0 || mob->reqBaitId == bait->baitID || (mob->altBaitId > 0 && mob->altBaitId == bait->baitID);

            if (canHookFishMob(PMob, now) && inArea && onBait && MobHookPool.insert(std::make_pair(mob, 100)).second)
            {
                MobPoolWeight += 1000;
            }

            continue;
        }

        auto* item = GetFish(catchId);
        if (item == nullptr)
        {
            ShowWarningFmt("fishingutils: onFishingCheck returned {} which is neither a fishing_fish catch nor a fishing_mob in this zone", catchId);
            continue;
        }

        if (item->quest_only)
        {
            if (ItemHookPool.insert(std::make_pair(item, 100)).second)
            {
                ItemPoolWeight += 1000;
            }
        }
        else
        {
            const auto hookChance = static_cast<uint16>(std::floor(100.0f * item->rarity / 1000.0f));
            if (ItemHookPool.insert(std::make_pair(item, hookChance)).second)
            {
                ItemHookChanceTotal += hookChance;
            }
        }
    }

    FishPoolWeight = (uint16)std::floor(FishPoolWeight * GetWeatherModifier(PChar));

    if (area->difficulty > 0)
    {
        NoCatchWeight += (area->difficulty * xirand::GetRandomNumber<uint16>(20, 30));
    }

    // Modify weights based on various factors

    /* @todo: UPDATE MOGHANCEMENT SYSTEM

    if (PChar->hasMoghancement(MOGHANCEMENT_FISHING_ITEM))
    {
        uint8 moghancementStrength = PChar->getMoghancementAuraStrength(
            PChar->getMoghancementElementStrength());
        switch (moghancementStrength)
        {
            case 0: // overwhelming
                ItemPoolWeight += (uint16)std::floor(ItemPoolWeight * 0.9f);
                break;
            case 1: // powerful
                ItemPoolWeight += (uint16)std::floor(ItemPoolWeight * 0.7f);
                break;
            case 2: // normal
                ItemPoolWeight += (uint16)std::floor(ItemPoolWeight * 0.5f);
                break;
        }
    }
    */

    fishing_gear_t gear = GetFishingGear(PChar);

    if ((gear.body == FISHERMANS_APRON || gear.body == FISHERMANS_SMOCK) && ItemPoolWeight > 0)
    {
        uint16 sub = (uint16)std::floor(ItemPoolWeight * 0.25f);

        if (sub > 0)
        {
            ItemPoolWeight -= sub;
            NoCatchWeight += sub;
        }
    }

    if (bait->baitFlags & BAITFLAG_POOR_FISH && FishPoolWeight > 0)
    {
        FishPoolWeight -= (uint16)std::floor(FishPoolWeight * 0.25f);
        ItemPoolWeight = FishPoolWeight + (uint16)std::floor(FishPoolWeight * 0.10f);
        NoCatchWeight += (uint16)std::floor(NoCatchWeight * 0.25f);
    }

    // Select fish
    if (!FishHookPool.empty())
    {
        uint16 hookChanceAggregate = 0;
        uint16 hookSelect          = xirand::GetRandomNumber<uint16>(FishHookChanceTotal);

        for (auto fishIter : FishHookPool)
        {
            fish_t* fish       = fishIter.first;
            uint16  hookChance = fishIter.second;
            hookChanceAggregate += hookChance;

            if (hookSelect < hookChanceAggregate)
            {
                FishSelection   = fish;
                uint8 skilldiff = 0;

                if ((rod->rodID == LU_SHANG || rod->rodID == EBISU) && fishingSkill > fish->maxSkill + 7)
                {
                    skilldiff             = fishingSkill - fish->maxSkill;
                    uint8 initialBonus    = (rod->rodID == LU_SHANG) ? 10 : 15;
                    uint8 divisor         = (rod->rodID == LU_SHANG) ? 15 : 13;
                    uint8 skillmultiplier = 1 + (uint8)std::floor<uint8>(skilldiff / divisor);
                    FishPoolWeight += initialBonus + (uint8)std::floor<uint8>((skilldiff * skillmultiplier) / (fish->sizeType + 1));
                }

                break;
            }
        }
    }
    else
    {
        NoCatchWeight += FishPoolWeight / 2;
        FishPoolWeight = 0;
    }

    // Select item
    if (!ItemHookPool.empty())
    {
        uint16 hookChanceAggregate = 0;
        uint16 hookSelect          = xirand::GetRandomNumber<uint16>(ItemHookChanceTotal);

        for (auto itemIter : ItemHookPool)
        {
            fish_t* item       = itemIter.first;
            uint16  hookChance = itemIter.second;
            hookChanceAggregate += hookChance;

            if (hookSelect < hookChanceAggregate)
            {
                ItemSelection = item;
                break;
            }
        }
    }
    else
    {
        NoCatchWeight += ItemPoolWeight / 2;
        ItemPoolWeight = 0;
    }

    if (PChar->getZone() == xi::ZoneId::BuburimuPeninsula && PChar->GetLocalVar("bChartActive") == 1)
    {
        MobHookPool.clear();

        for (auto fishmob : FishZoneMobList[PChar->getZone()])
        {
            if (fishmob.second->mobName == "Puffer_Pugil_Brigand")
            {
                CMobEntity* PMob = dynamic_cast<CMobEntity*>(zoneutils::GetEntity(fishmob.second->mobId, TYPE_MOB));
                if (canHookFishMob(PMob, now))
                {
                    auto* mob = fishmob.second;
                    MobHookPool.insert(std::make_pair(mob, 100));
                }

                break;
            }
        }
    }

    // Select mob
    if (!MobHookPool.empty())
    {
        uint16 hookSelect = xirand::GetRandomNumber((uint16)MobHookPool.size());
        auto   mobItr     = MobHookPool.begin();
        std::advance(mobItr, hookSelect);
        MobSelection = mobItr->first;
    }
    else
    {
        NoCatchWeight += MobPoolWeight / 2;
        MobPoolWeight = 0;
    }

    if (!ChestPool.empty())
    {
        // Brigand's Chart Quest
        if (PChar->getZone() == xi::ZoneId::BuburimuPeninsula && PChar->GetLocalVar("bChartActive") == 1)
        {
            for (uint32 chestId : ChestPool)
            {
                CNpcEntity* Chest = dynamic_cast<CNpcEntity*>(zoneutils::GetEntity(chestId, TYPE_NPC));
                if (Chest != nullptr && Chest->GetLocalVar("owner") == 0)
                {
                    ChestSelection = chestId;
                    break;
                }
            }
        }
    }
    else
    {
        NoCatchWeight += ChestPoolWeight;
        ChestPoolWeight = 0;
    }

    // Pirate's Chart quest pool weighting: Catch items.
    if (PChar->getZone() == xi::ZoneId::ValkurmDunes && PChar->GetLocalVar("pChartActive") == 1 && area->areaId == 2)
    {
        FishPoolWeight  = 0;
        ItemPoolWeight  = 100;
        MobPoolWeight   = 0;
        ChestPoolWeight = 0;
        NoCatchWeight   = 0;
    }

    // Brigand's Chart quest pool weighting: Catch chests.
    else if (PChar->getZone() == xi::ZoneId::BuburimuPeninsula && PChar->GetLocalVar("bChartActive") == 1)
    {
        FishPoolWeight  = 0;
        ItemPoolWeight  = 0;
        MobPoolWeight   = !MobHookPool.empty() ? 25 : 0;
        ChestPoolWeight = ChestSelection > 0 ? 75 : 0;
        NoCatchWeight   = 0;
    }

    if (FishPoolWeight == 0 && ItemPoolWeight == 0 && MobPoolWeight == 0 && ChestPoolWeight == 0)
    {
        NoCatchWeight = 1000;
    }

    uint16 totalWeight = FishPoolWeight + ItemPoolWeight + MobPoolWeight + ChestPoolWeight + NoCatchWeight;
    uint16 selector    = xirand::GetRandomNumber(totalWeight);

    // Pick what we're hooking
    if (FishSelection != nullptr && selector < FishPoolWeight)
    { // Hooked fish
        response->hooked          = true;
        response->catchid         = FishSelection->fishID;
        response->catchtype       = FishSelection->sizeType == FISHINGSIZETYPE_SMALL ? FISHINGCATCHTYPE_SMALLFISH : FISHINGCATCHTYPE_BIGFISH;
        response->catchlevel      = FishSelection->maxSkill;
        response->catchdifficulty = FishSelection->difficulty;
        response->catchsizeType   = FishSelection->sizeType;
        response->legendary       = FishSelection->legendary;

        if (FishSelection->maxhook > 1 && bait->maxhook > 1)
        {
            // GetRandomNumber excludes the upper bound
            response->count = (uint8)xirand::GetRandomNumber<uint16>(1, bait->maxhook + 1);
        }
        else
        {
            response->count = 1;
        }

        response->stamina   = CalculateStamina(FishSelection->maxSkill, response->count);
        response->delay     = CalculateDelay(PChar, FishSelection->baseDelay, FishSelection->sizeType, rod, response->count);
        response->regen     = CalculateRegen(fishingSkill, rod, (FISHINGCATCHTYPE)response->catchtype, FishSelection->sizeType, FishSelection->maxSkill, Legendary{ FishSelection->legendary }, IsNM::No);
        response->response  = CalculateMovement(PChar, FishSelection->baseMove, FishSelection->sizeType, rod, response->count);
        response->attackdmg = CalculateAttack(FishSelection->legendary ? Legendary::Yes : Legendary::No, FishSelection->difficulty, rod);
        response->heal      = CalculateHeal(FishSelection->legendary ? Legendary::Yes : Legendary::No, FishSelection->difficulty, rod);
        response->timelimit = CalculateHookTime(PChar, FishSelection->legendary ? Legendary::Yes : Legendary::No, FishSelection->legendary_flags, FishSelection->sizeType, rod, bait);
        response->sense     = CalculateFishSense(PChar, response, fishingSkill, (FISHINGCATCHTYPE)response->catchtype, FishSelection->sizeType, FishSelection->maxSkill, FishSelection->legendary ? Legendary::Yes : Legendary::No, FishSelection->minLength, FishSelection->maxLength, FishSelection->ranking, rod);
        response->hooksense = FishSelection->sizeType == FISHINGSIZETYPE_SMALL ? FISHINGHOOKSENSETYPE_SMALL : FISHINGHOOKSENSETYPE_LARGE;

        if (response->catchsizeType == FISHINGSIZETYPE_LARGE)
        {
            big_fish_stats_t bigFishStats = CalculateBigFishStats(FishSelection->minLength, FishSelection->maxLength);
            response->length              = bigFishStats.length;
            response->weight              = bigFishStats.weight;

            if (bigFishStats.epic)
            {
                response->sense = FISHINGSENSETYPE_EPIC_CATCH;
            }
        }

        if (response->sense == FISHINGSENSETYPE_GOOD)
        {
            if (xirand::GetRandomNumber<uint16>(100) < CalculateCriticalBite(fishingSkill, FishSelection->maxSkill, rod))
            {
                response->hooksense += 2;
                response->sense = FISHINGSENSETYPE_KEEN_ANGLERS_SENSE;
            }
        }

        response->special = CalculateLuckyTiming(PChar, fishingSkill, FishSelection->maxSkill, FishSelection->sizeType, rod, bait, FishSelection->legendary ? Legendary::Yes : Legendary::No);

        if (response->sense == FISHINGSENSETYPE_KEEN_ANGLERS_SENSE)
        {
            response->special += 50;
            response->heal = (uint16)std::floor(response->heal * 0.7f);
        }
    }
    else if (ItemSelection != nullptr && selector < ItemPoolWeight + FishPoolWeight)
    { // Hooked item
        response->hooked          = true;
        response->catchid         = ItemSelection->fishID;
        response->catchtype       = FISHINGCATCHTYPE_ITEM;
        response->catchlevel      = ItemSelection->maxSkill;
        response->catchdifficulty = ItemSelection->difficulty;
        response->catchsizeType   = ItemSelection->sizeType;
        response->legendary       = 0;
        response->count           = 1;
        response->stamina         = CalculateStamina(ItemSelection->maxSkill, 1);
        response->delay           = CalculateDelay(PChar, ItemSelection->baseDelay, ItemSelection->sizeType, rod, 1);
        response->regen           = CalculateRegen(fishingSkill, rod, (FISHINGCATCHTYPE)response->catchtype, ItemSelection->sizeType, ItemSelection->maxSkill, Legendary::No, IsNM::No);
        response->response        = CalculateMovement(PChar, ItemSelection->baseMove, ItemSelection->sizeType, rod, 1);
        response->attackdmg       = CalculateAttack(ItemSelection->legendary ? Legendary::Yes : Legendary::No, ItemSelection->difficulty, rod);
        response->heal            = CalculateHeal(ItemSelection->legendary ? Legendary::Yes : Legendary::No, ItemSelection->difficulty, rod);
        response->timelimit       = CalculateHookTime(PChar, ItemSelection->legendary ? Legendary::Yes : Legendary::No, ItemSelection->legendary_flags, ItemSelection->sizeType, rod, bait);
        response->sense           = CalculateFishSense(PChar, response, fishingSkill, (FISHINGCATCHTYPE)response->catchtype, ItemSelection->sizeType, ItemSelection->maxSkill, Legendary::No, ItemSelection->minLength, ItemSelection->maxLength, ItemSelection->ranking, rod);
        response->hooksense       = ItemSelection->sizeType == FISHINGSIZETYPE_SMALL ? FISHINGHOOKSENSETYPE_SMALL : FISHINGHOOKSENSETYPE_LARGE;
        response->special         = CalculateLuckyTiming(PChar, fishingSkill, ItemSelection->maxSkill, ItemSelection->sizeType, rod, bait, Legendary::No);
    }
    else if (MobSelection != nullptr && selector < ItemPoolWeight + FishPoolWeight + MobPoolWeight)
    { // Hooked mob
        CMobEntity* PMob = dynamic_cast<CMobEntity*>(zoneutils::GetEntity(MobSelection->mobId, TYPE_MOB));

        if (canHookFishMob(PMob, now))
        {
            PMob->SetLocalVar("hooked", 1);
            PMob->SetLocalVar("hookedBy", PChar->id);
            PMob->SetLocalVar("hookedTime", earth_time::timestamp());

            response->hooked              = true;
            response->catchid             = MobSelection->mobId;
            response->catchtype           = FISHINGCATCHTYPE_MOB;
            response->catchlevel          = MobSelection->level;
            response->catchdifficulty     = MobSelection->difficulty;
            response->catchsizeType       = FISHINGSIZETYPE_LARGE;
            response->legendary           = 0;
            response->count               = 1;
            response->stamina             = CalculateStamina(MobSelection->level, 1);
            response->delay               = CalculateDelay(PChar, MobSelection->baseDelay, response->catchsizeType, rod, 1);
            response->regen               = CalculateRegen(fishingSkill, rod, (FISHINGCATCHTYPE)response->catchtype, response->catchsizeType, MobSelection->level, Legendary::No, IsNM{ MobSelection->nm });
            response->response            = CalculateMovement(PChar, MobSelection->baseMove, response->catchsizeType, rod, 1);
            response->attackdmg           = CalculateAttack(Legendary::No, MobSelection->difficulty, rod);
            response->heal                = CalculateHeal(Legendary::No, MobSelection->difficulty, rod);
            response->timelimit           = CalculateHookTime(PChar, Legendary::No, 0, response->catchsizeType, rod, bait);
            response->sense               = CalculateFishSense(PChar, response, fishingSkill, FISHINGCATCHTYPE_MOB, FISHINGSIZETYPE_LARGE, MobSelection->level, Legendary::No, MobSelection->minLength, MobSelection->maxLength, MobSelection->ranking, rod);
            response->hooksense           = FISHINGHOOKSENSETYPE_LARGE;
            response->special             = CalculateLuckyTiming(PChar, fishingSkill, MobSelection->level, FISHINGSIZETYPE_LARGE, rod, bait, Legendary::No);
            fishmob_modifiers_t modifiers = CalculateMobModifiers(MobSelection);
            response->regen += modifiers.regenBonus;
            response->attackdmg -= modifiers.attackPenalty;
            response->heal += modifiers.healBonus;
        }
        else
        {
            response->hooked     = false;
            response->catchid    = 0;
            response->catchtype  = FISHINGCATCHTYPE_NONE;
            response->catchlevel = 0;
        }
    }
    else if (ChestSelection > 0 && selector < ItemPoolWeight + FishPoolWeight + MobPoolWeight + ChestPoolWeight)
    { // Hooked chest
        response->hooked          = true;
        response->catchid         = ChestSelection;
        response->catchtype       = FISHINGCATCHTYPE_CHEST;
        response->catchlevel      = 1;
        response->catchdifficulty = 1;
        response->catchsizeType   = FISHINGSIZETYPE_LARGE;
        response->legendary       = 0;
        response->count           = 1;
        response->stamina         = CalculateStamina(-14, 1);
        response->delay           = CalculateDelay(PChar, 10, response->catchsizeType, rod, 1);
        response->regen           = CalculateRegen(fishingSkill, rod, (FISHINGCATCHTYPE)response->catchtype, response->catchsizeType, 1, Legendary::No, IsNM::No);
        response->response        = CalculateMovement(PChar, 15, response->catchsizeType, rod, 1);
        response->attackdmg       = CalculateAttack(Legendary::No, 16, rod);
        response->heal            = CalculateHeal(Legendary::No, 16, rod);
        response->timelimit       = CalculateHookTime(PChar, Legendary::No, 0, response->catchsizeType, rod, bait);
        response->sense           = CalculateFishSense(PChar, response, fishingSkill, FISHINGCATCHTYPE_CHEST, FISHINGSIZETYPE_LARGE, 1, Legendary::No, 1, 1, 1, rod);
        response->angle           = ChestAngle;
        response->hooksense       = FISHINGHOOKSENSETYPE_LARGE;
        response->special         = CalculateLuckyTiming(PChar, fishingSkill, 16, FISHINGSIZETYPE_LARGE, rod, bait, Legendary::No);
    }
    else
    { // Hooked nothing
        response->hooked     = false;
        response->catchid    = 0;
        response->catchtype  = FISHINGCATCHTYPE_NONE;
        response->catchlevel = 0;
    }

    response->areaid       = area->areaId;
    response->fishingToken = PChar->fishingToken;

    return response;
}

auto ReelCheck(CCharEntity* PChar, fishresponse_t* fishResponse, rod_t* rod) -> catchresponse_t*
{
    catchresponse_t* catchResponse = new catchresponse_t();
    catchResponse->caught          = true;
    catchResponse->failReason      = FISHINGFAILTYPE_NONE;
    catchResponse->fishingToken    = fishResponse->fishingToken;
    catchResponse->linebreak       = false;
    catchResponse->rodbreak        = false;

    if (xirand::GetRandomNumber(100) < fishResponse->lose.chance)
    {
        catchResponse->caught     = false;
        catchResponse->failReason = fishResponse->lose.failReason;
    }
    else if (xirand::GetRandomNumber(100) < fishResponse->lsnap.chance)
    {
        catchResponse->caught     = false;
        catchResponse->linebreak  = true;
        catchResponse->failReason = fishResponse->lsnap.failReason;
    }
    else if (xirand::GetRandomNumber(100) < fishResponse->rbreak.chance)
    {
        catchResponse->caught     = false;
        catchResponse->rodbreak   = true;
        catchResponse->failReason = fishResponse->rbreak.failReason;
    }

    return catchResponse;
}

// Same cost as giving up in the minigame
void AbandonHook(CCharEntity* PChar)
{
    BaitLoss(PChar, RemoveFly::No, SendUpdate::Yes);
    UnhookMob(PChar, Lost::Yes);
}

void ReleaseFishing(CCharEntity* PChar)
{
    if (PChar->hookedFish != nullptr)
    {
        UnhookMob(PChar, Lost::No);

        // Only a landed fish can skill up
        if (PChar->hookedFish->successtype == FISHINGSUCCESSTYPE_CATCHSMALL || PChar->hookedFish->successtype == FISHINGSUCCESSTYPE_CATCHLARGE)
        {
            const uint16 skillUpChances = 1 + PChar->getMod(xi::Mod::PELICAN_RING_EFFECT);

            for (uint16 i = 0; i < skillUpChances; i++)
            {
                FishingSkillup(PChar, PChar->hookedFish->catchlevel, PChar->hookedFish->successtype);
            }
        }

        destroy(PChar->hookedFish);
        PChar->hookedFish = nullptr;
    }

    PChar->fishingToken = 0;
    PChar->animation    = xi::Animation::None;
    PChar->updatemask |= UPDATE_HP;
}

void FishingAction(CCharEntity* PChar, const GP_CLI_COMMAND_FISHING_2_MODE mode, const uint32 para, const uint32 para2)
{
    const uint32 stamina = para;
    const uint32 special = para2;

    if (!settings::get<bool>("map.FISHING_ENABLE") || PChar->GetMLevel() < settings::get<uint8>("map.FISHING_MIN_LEVEL"))
    {
        ShowWarning("Fishing is currently disabled, but somehow we have someone commencing a fishing action");
        // Unlikely anyone can get here legit, since we already disabled "startFishing"
        PChar->animation = xi::Animation::NewFishingStop;
        return;
    }

    uint16 MessageOffset = GetMessageOffset(PChar->getZone());
    uint32 vanaTime      = earth_time::vanadiel_timestamp();

    switch (mode)
    {
        case GP_CLI_COMMAND_FISHING_2_MODE::RequestCheckHook:
        {
            if (PChar->fishingToken == 0)
            {
                return;
            }

            // Ignore another check while a fish is on the line
            if (PChar->animation == xi::Animation::NewFishingFish)
            {
                return;
            }

            if (PChar->animation != xi::Animation::NewFishingStart)
            {
                CatchNothing(PChar, FISHINGFAILTYPE_NONE);
                return;
            }

            if (vanaTime < PChar->lastCastTime + PChar->hookDelay - 2)
            {
                CatchNothing(PChar, FISHINGFAILTYPE_NONE);
                return;
            }

            fishingarea_t*  fishingArea = GetFishingArea(PChar);
            fishresponse_t* response    = nullptr;
            bool            chartActive = false;

            if (PChar->getZone() == xi::ZoneId::ValkurmDunes && PChar->GetLocalVar("pChartActive") == 1)
            {
                fishingArea = findFishingArea(xi::ZoneId::ValkurmDunes, 2);
                chartActive = true;
            }
            else if (PChar->getZone() == xi::ZoneId::BuburimuPeninsula && PChar->GetLocalVar("bChartActive") == 1)
            {
                fishingArea = findFishingArea(xi::ZoneId::BuburimuPeninsula, 2);
                chartActive = true;
            }

            if (PChar->hookedFish != nullptr)
            {
                destroy(PChar->hookedFish);
                PChar->hookedFish = nullptr;
            }

            if (fishingArea != nullptr)
            {
                CItemWeapon* Rod  = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_RANGED));
                CItemWeapon* Bait = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_AMMO));

                if (Rod != nullptr && Bait != nullptr)
                {
                    rod_t*  FishingRod  = findRod(Rod->getID());
                    bait_t* FishingBait = findBait(Bait->getID());

                    const auto mayBite = [PChar, chartActive]() -> bool
                    {
                        // A chart quest that already used its chart ignores the daily limits
                        if (chartActive)
                        {
                            return true;
                        }

                        return PChar->getCharVar("[Fish]DailyPoints") < 200 && PChar->getCharVar("[Fish]Fatigue") < 20000; // Daily limits of 200 catches and 20000 fatigue
                    };

                    if (FishingRod != nullptr && FishingBait != nullptr && mayBite())
                    {
                        uint8 fishingSkill = GetFishingSkill(PChar);
                        response           = FishingCheck(PChar, fishingSkill, FishingRod, FishingBait, fishingArea);
                        PChar->hookedFish  = response;
                    }
                }
            }

            if (response == nullptr || fishingArea == nullptr || response->fishingToken != PChar->fishingToken)
            {
                CatchNothing(PChar, FISHINGFAILTYPE_NONE);
                PChar->pushPacket<CCharStatusPacket>(PChar);
                PChar->pushPacket<CCharSyncPacket>(PChar);
            }
            else if (response->hooked && response->catchtype > 0 && response->catchid > 0)
            {
                // send catch message
                if (!SendHookResponse(PChar, response, CancelOnMobLoadFailBait::Yes))
                {
                    // The angler saw nothing bite, so drop the hook before it can cost bait later
                    UnhookMob(PChar, Lost::No);
                    destroy(PChar->hookedFish);
                    PChar->hookedFish = nullptr;
                    return;
                }

                // send then response sense message
                SendSenseMessage(PChar, response);
                // play the sweating animation
                PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_SCHEDULOR>(PChar, PChar, FourCC::Sweating));
                PChar->updatemask |= UPDATE_HP;
                // send the fishing packet
                PChar->animation = xi::Animation::NewFishingFish;
                PChar->pushPacket<GP_SERV_COMMAND_FISH>(response->stamina, response->regen, response->response, response->attackdmg, response->delay, response->heal, response->timelimit, response->hooksense, response->special);
            }
            else
            {
                CatchNothing(PChar, FISHINGFAILTYPE_NONE);
            }
        }
        break;

        case GP_CLI_COMMAND_FISHING_2_MODE::RequestEndMiniGame:
        {
            if (PChar->fishingToken == 0)
            {
                return;
            }

            const bool reelInAttempt = stamina <= 4;
            if (reelInAttempt)
            {
                CItemWeapon* Rod        = dynamic_cast<CItemWeapon*>(PChar->getEquip(SLOT_RANGED));
                rod_t*       FishingRod = [&]() -> rod_t*
                {
                    if (Rod == nullptr)
                    {
                        return nullptr;
                    }

                    return findRod(Rod->getID());
                }();

                // Lose the catch if the rod was unequipped or isn't a known fishing rod
                if (PChar->hookedFish == nullptr || FishingRod == nullptr)
                {
                    LoseCatch(PChar, FISHINGFAILTYPE_NONE);
                    UnhookMob(PChar, Lost::Yes);
                    BaitLoss(PChar, RemoveFly::No, SendUpdate::Yes);
                }
                else
                {
                    catchresponse_t* response = ReelCheck(PChar, PChar->hookedFish, FishingRod);

                    if (response->fishingToken != PChar->fishingToken || PChar->hookedFish->special != special)
                    {
                        LoseCatch(PChar, FISHINGFAILTYPE_NONE);
                        UnhookMob(PChar, Lost::Yes);
                        BaitLoss(PChar, RemoveFly::No, SendUpdate::Yes);
                    }
                    else if (response->caught)
                    {
                        PChar->fishingToken = 0;
                        ReelInCatch(PChar);
                        BaitLoss(PChar, RemoveFly::No, SendUpdate::Yes);
                    }
                    else
                    {
                        chargeFailedCatch(PChar);

                        if (response->linebreak)
                        {
                            BaitLoss(PChar, RemoveFly::Yes, SendUpdate::Yes);
                            PChar->hookedFish->successtype = FISHINGSUCCESSTYPE_LINEBREAK;
                        }
                        else if (response->rodbreak)
                        {
                            RodBreak(PChar);
                            PChar->hookedFish->successtype = FISHINGSUCCESSTYPE_RODBREAK;
                        }

                        LoseCatch(PChar, response->failReason);
                        UnhookMob(PChar, Lost::Yes);
                    }

                    if (response != nullptr)
                    {
                        destroy(response);
                        response = nullptr;
                    }
                }
            }
            else if (stamina <= 0x14)
            {
                // you lost the catch due to lack of skill
                // lose bait but keep lure
                PChar->animation = xi::Animation::NewFishingLineBreak;
                PChar->updatemask |= UPDATE_HP;
                chargeFailedCatch(PChar);
                BaitLoss(PChar, RemoveFly::No, SendUpdate::Yes);
                PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_LOST_LOWSKILL);

                if (PChar->hookedFish)
                {
                    PChar->hookedFish->successtype = FISHINGSUCCESSTYPE_NONE;
                }
            }
            else if (stamina <= 0x64)
            {
                // message: "Your line breaks!"
                PChar->animation = xi::Animation::NewFishingLineBreak;
                PChar->updatemask |= UPDATE_HP;
                chargeFailedCatch(PChar);
                BaitLoss(PChar, RemoveFly::Yes, SendUpdate::Yes);
                PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_LINEBREAK);

                if (PChar->hookedFish)
                {
                    PChar->hookedFish->successtype = FISHINGSUCCESSTYPE_NONE;
                }
            }
            else if (stamina <= 0x100)
            {
                // message: "You give up!"
                PChar->animation = xi::Animation::NewFishingStop;
                PChar->updatemask |= UPDATE_HP;
                PChar->lastCastTime = 0;

                // Giving up costs bait but no fatigue
                if (PChar->hookedFish && PChar->hookedFish->hooked && BaitLoss(PChar, RemoveFly::No, SendUpdate::Yes))
                {
                    PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_GIVEUP_BAITLOSS);
                    PChar->hookedFish->successtype = FISHINGSUCCESSTYPE_NONE;
                }
                else if (PChar->hookedFish && !PChar->hookedFish->hooked)
                {
                    PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_GIVEUP);
                    PChar->hookedFish->successtype = FISHINGSUCCESSTYPE_NONE;
                }
            }
            else
            {
                // message: "You lost your catch!"
                PChar->animation = xi::Animation::NewFishingStop;
                PChar->updatemask |= UPDATE_HP;
                chargeFailedCatch(PChar);
                BaitLoss(PChar, RemoveFly::No, SendUpdate::Yes);
                PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_LOST);

                if (PChar->hookedFish)
                {
                    PChar->hookedFish->successtype = FISHINGSUCCESSTYPE_NONE;
                }
            }

            if (!reelInAttempt)
            {
                UnhookMob(PChar, Lost::Yes);
            }

            PChar->fishingToken = 0;
        }
        break;

        case GP_CLI_COMMAND_FISHING_2_MODE::RequestPotentialTimeout:
        {
            if (PChar->fishingToken == 0)
            {
                return;
            }

            // message: "You don't know how much longer you can keep this one on the line..."
            PChar->pushPacket<GP_SERV_COMMAND_TALKNUM>(PChar, MessageOffset + FISHMESSAGEOFFSET_WARNING);
            return;
        }

        // Sent after the minigame ends, when the token is already cleared
        case GP_CLI_COMMAND_FISHING_2_MODE::RequestRelease:
        {
            if (PChar->isFishing())
            {
                // A release mid-fight without an end packet counts as giving up
                if (PChar->hookedFish != nullptr && PChar->hookedFish->hooked && PChar->fishingToken != 0)
                {
                    AbandonHook(PChar);
                }

                ReleaseFishing(PChar);
            }
        }
        break;
    }
}

auto GetFish(uint16 itemid) -> std::unique_ptr<CItem>
{
    if (!FishList.contains(itemid))
    {
        return nullptr;
    }

    return xi::items::spawn(itemid);
}

/************************************************************************
 *                                                                       *
 *                            INITIALIZATION                             *
 *                                                                       *
 ************************************************************************/
void LoadFishingMessages()
{
    zoneutils::ForEachZone(
        [](const CZone* PZone)
        {
            MessageOffset[PZone->GetID()] = luautils::GetTextIDVariable(PZone->GetID(), "FISHING_MESSAGE_OFFSET");
        });
}

void LoadFishingAreas()
{
    const auto rset = db::preparedStmt("SELECT fa.areaid, fa.bound_type, fa.bound_height, fa.bounds, "
                                       "fa.center_x, fa.center_y, fa.center_z, fa.bound_radius, "
                                       "fa.name, fa.zoneid, fz.difficulty "
                                       "FROM `fishing_area` fa "
                                       "LEFT JOIN fishing_zone fz "
                                       "ON fz.zoneid = fa.zoneid");
    FOR_DB_MULTIPLE_RESULTS(rset)
    {
        auto* fishingArea = new fishingarea_t();

        fishingArea->areaId   = rset->get<uint8>("areaid");
        fishingArea->areatype = rset->get<uint8>("bound_type");
        fishingArea->height   = rset->get<uint8>("bound_height");

        fishingArea->numBounds  = 0;
        fishingArea->areaBounds = nullptr;

        if (!rset->isNull("bounds"))
        {
            constexpr size_t MAX_BOUNDS             = 32;
            areavector_t     tempBounds[MAX_BOUNDS] = {};
            size_t           actualBounds           = 0;

            db::extractFromBlob(rset, "bounds", tempBounds);

            for (size_t i = 0; i < MAX_BOUNDS; i++)
            {
                if (tempBounds[i].x != 0 || tempBounds[i].y != 0 || tempBounds[i].z != 0)
                {
                    actualBounds = i + 1;
                }
            }

            if (actualBounds > 0)
            {
                fishingArea->numBounds  = static_cast<uint8>(actualBounds);
                fishingArea->areaBounds = new areavector_t[actualBounds];
                std::memcpy(fishingArea->areaBounds, tempBounds, actualBounds * sizeof(areavector_t));
            }
        }

        fishingArea->center.x   = rset->get<float>("center_x");
        fishingArea->center.y   = rset->get<float>("center_y");
        fishingArea->center.z   = rset->get<float>("center_z");
        fishingArea->radius     = rset->get<uint8>("bound_radius");
        fishingArea->areaName   = rset->get<std::string>("name");
        fishingArea->zoneId     = rset->get<xi::ZoneId>("zoneid");
        fishingArea->difficulty = rset->get<uint8>("difficulty");

        FishingAreaList[fishingArea->zoneId][fishingArea->areaId] = fishingArea;
    }
}

void LoadFishItems()
{
    const auto rset = db::preparedStmt("SELECT distinct "
                                       "ff.fishid, ff.name, ff.skill_level, ff.difficulty, "
                                       "ff.base_delay, ff.base_move, ff.min_length, ff.max_length, "
                                       "ff.size_type, ff.water_type, ff.log, ff.quest, "
                                       "ff.flags, ff.legendary, ff.legendary_flags, ff.item, "
                                       "ff.max_hook, ff.rarity, ff.required_keyitem, ff.required_catches, "
                                       "ff.quest_status, ff.quest_only, ff.ranking, ff.contest "
                                       "FROM fishing_fish ff "
                                       "WHERE ff.disabled = 0 AND ff.ranking < 99");
    FOR_DB_MULTIPLE_RESULTS(rset)
    {
        auto* fish = new fish_t();

        fish->fishID          = rset->get<uint16>("fishid");
        fish->fishName        = rset->get<std::string>("name");
        fish->maxSkill        = rset->get<uint8>("skill_level");
        fish->difficulty      = rset->get<uint8>("difficulty");
        fish->baseDelay       = rset->get<uint8>("base_delay");
        fish->baseMove        = rset->get<uint8>("base_move");
        fish->minLength       = rset->get<uint16>("min_length");
        fish->maxLength       = rset->get<uint16>("max_length");
        fish->sizeType        = rset->get<uint8>("size_type");
        fish->waterType       = rset->get<uint8>("water_type");
        fish->log             = rset->get<uint8>("log");
        fish->quest           = rset->get<uint8>("quest");
        fish->fishFlags       = rset->get<uint32>("flags");
        fish->legendary       = rset->get<bool>("legendary");
        fish->legendary_flags = rset->get<uint32>("legendary_flags");
        fish->item            = rset->get<bool>("item");
        fish->maxhook         = rset->get<uint8>("max_hook");
        fish->rarity          = rset->get<uint16>("rarity");
        fish->reqKeyItem      = rset->get<xi::KeyItem>("required_keyitem");

        fish->reqFish = new std::vector<uint16>();

        constexpr size_t MAX_REQ_FISH              = 10;
        uint16           tempReqFish[MAX_REQ_FISH] = {};

        db::extractFromBlob(rset, "required_catches", tempReqFish);
        for (size_t i = 0; i < MAX_REQ_FISH; i++)
        {
            if (tempReqFish[i] != 0)
            {
                fish->reqFish->emplace_back(tempReqFish[i]);
            }
            else
            {
                break;
            }
        }

        fish->quest_status = rset->get<uint8>("quest_status");
        fish->quest_only   = rset->get<bool>("quest_only");
        fish->ranking      = rset->get<uint8>("ranking");
        fish->contest      = rset->get<bool>("contest");

        FishList[fish->fishID] = fish;
    }
}

void LoadChests()
{
    const auto rset = db::preparedStmt("SELECT distinct "
                                       "npcid, (npcid & 0xFFF000) >> 12 as zoneid "
                                       "FROM npc_list "
                                       "WHERE name = 'Jade_Etui'");
    FOR_DB_MULTIPLE_RESULTS(rset)
    {
        uint32 chestId = rset->get<uint32>("npcid");
        auto   zoneId  = rset->get<xi::ZoneId>("zoneid");
        ChestList[zoneId].emplace_back(chestId);
    }
}

void LoadFishMobs()
{
    const auto rset = db::preparedStmt("SELECT mobid, name, level, difficulty, "
                                       "base_delay, base_move, log, quest, "
                                       "nm, nm_flags, rarity, min_respawn, "
                                       "required_keyitem, required_baitid, areaid, zoneid, "
                                       "quest_only, min_length, max_length, ranking, "
                                       "max_respawn, alternative_baitid "
                                       "FROM fishing_mob "
                                       "WHERE disabled=0 "
                                       "ORDER BY mobid ASC");
    FOR_DB_MULTIPLE_RESULTS(rset)
    {
        auto* mob = new fishmob_t();

        mob->mobId      = rset->get<uint32>("mobid");
        mob->mobName    = rset->get<std::string>("name");
        mob->level      = rset->get<uint8>("level");
        mob->difficulty = rset->get<uint8>("difficulty");
        mob->baseDelay  = rset->get<uint8>("base_delay");
        mob->baseMove   = rset->get<uint8>("base_move");
        mob->log        = rset->get<uint8>("log");
        mob->quest      = rset->get<uint8>("quest");
        mob->nm         = rset->get<bool>("nm");
        mob->nmFlags    = rset->get<uint32>("nm_flags");
        mob->rarity     = rset->get<uint16>("rarity");
        mob->minRespawn = rset->get<uint16>("min_respawn");
        mob->reqKeyItem = rset->get<uint16>("required_keyitem");
        mob->reqBaitId  = rset->get<uint16>("required_baitid");
        mob->areaId     = rset->get<uint8>("areaid");
        mob->zoneId     = rset->get<xi::ZoneId>("zoneid");
        mob->questOnly  = rset->get<bool>("quest_only");
        mob->minLength  = rset->get<uint16>("min_length");
        mob->maxLength  = rset->get<uint16>("max_length");
        mob->ranking    = rset->get<uint8>("ranking");
        mob->maxRespawn = rset->get<uint16>("max_respawn");
        mob->altBaitId  = rset->get<uint16>("alternative_baitid");

        FishZoneMobList[mob->zoneId][mob->mobId] = mob;
    }
}

void LoadFishingRods()
{
    const auto rset = db::preparedStmt("SELECT rodid, name, material, size_type, "
                                       "fish_attack, lgd_bonus_attack, fish_recovery, fish_time, "
                                       "lgd_bonus_time, sm_delay_Bonus, sm_move_bonus, lg_delay_bonus, "
                                       "lg_move_bonus, multiplier, breakable, broken_rodid, "
                                       "mmm, flags, legendary, min_rank, max_rank "
                                       "FROM fishing_rod");
    FOR_DB_MULTIPLE_RESULTS(rset)
    {
        auto* rod = new rod_t();

        rod->rodID        = rset->get<uint16>("rodid");
        rod->rodName      = rset->get<std::string>("name");
        rod->material     = rset->get<uint8>("material");
        rod->sizeType     = rset->get<uint8>("size_type");
        rod->fishAttack   = rset->get<uint8>("fish_attack");
        rod->lgdBonusAtk  = rset->get<uint8>("lgd_bonus_attack");
        rod->fishRecovery = rset->get<uint8>("fish_recovery");
        rod->fishTime     = rset->get<uint8>("fish_time");
        rod->lgdBonusTime = rset->get<uint8>("lgd_bonus_time");
        rod->smDelayBonus = rset->get<uint8>("sm_delay_Bonus");
        rod->smMoveBonus  = rset->get<uint8>("sm_move_bonus");
        rod->lgDelayBonus = rset->get<uint8>("lg_delay_bonus");
        rod->lgMoveBonus  = rset->get<uint8>("lg_move_bonus");
        rod->multiplier   = rset->get<uint8>("multiplier");
        rod->breakable    = rset->get<bool>("breakable");
        rod->brokenRodId  = rset->get<uint16>("broken_rodid");
        rod->isMMM        = rset->get<bool>("mmm");
        rod->rodFlags     = rset->get<uint32>("flags");
        rod->legendary    = rset->get<bool>("legendary");
        rod->minRank      = rset->get<uint16>("min_rank");
        rod->maxRank      = rset->get<uint16>("max_rank");

        FishingRods[rod->rodID] = rod;
    }
}

void LoadFishingBaits()
{
    const auto rset = db::preparedStmt("SELECT baitid, name, type, maxhook, "
                                       "losable, flags, mmm, rankmod "
                                       "FROM fishing_bait");
    FOR_DB_MULTIPLE_RESULTS(rset)
    {
        auto* bait = new bait_t();

        bait->baitID    = rset->get<uint16>("baitid");
        bait->baitName  = rset->get<std::string>("name");
        bait->baitType  = rset->get<uint8>("type");
        bait->maxhook   = rset->get<uint8>("maxhook");
        bait->losable   = rset->get<bool>("losable");
        bait->baitFlags = rset->get<uint32>("flags");
        bait->isMMM     = rset->get<bool>("mmm");
        bait->rankMod   = rset->get<uint8>("rankmod");

        FishingBaits[bait->baitID] = bait;
    }
}

void LoadFishingBaitAffinities()
{
    const auto rset = db::preparedStmt("SELECT baitid, fishid, power "
                                       "FROM fishing_bait_affinity");
    FOR_DB_MULTIPLE_RESULTS(rset)
    {
        FishingBaitAffinities[rset->get<uint16>("baitid")]
                             [rset->get<uint32>("fishid")] = rset->get<uint8>("power");
    }
}

void LoadFishGroups()
{
    const auto rset = db::preparedStmt("SELECT groupid, fishid, rarity "
                                       "FROM fishing_group");
    FOR_DB_MULTIPLE_RESULTS(rset)
    {
        const auto groupId             = rset->get<uint16>("groupid");
        const auto fishId              = rset->get<uint32>("fishid");
        FishingGroups[groupId][fishId] = rset->get<uint16>("rarity");
    }
}

void LoadFishingCatchLists()
{
    const auto rset = db::preparedStmt("SELECT zoneid, areaid, groupid "
                                       "FROM fishing_catch");
    FOR_DB_MULTIPLE_RESULTS(rset)
    {
        const auto zoneId = rset->get<xi::ZoneId>("zoneid");
        const auto areaId = rset->get<uint8>("areaid");

        FishingCatchLists[zoneId][areaId] = rset->get<uint16>("groupid");
    }
}

void InitializeFishingSystem()
{
    LoadFishingMessages();
    LoadFishItems();
    LoadFishMobs();
    LoadChests();
    LoadFishingRods();
    LoadFishingBaits();
    LoadFishingBaitAffinities();
    LoadFishingAreas();
    LoadFishGroups();
    LoadFishingCatchLists();
}

void CleanupFishing()
{
    for (auto fish : FishList)
    {
        destroy(fish.second->reqFish);
        destroy(fish.second);
    }
    FishList.clear();

    for (auto rod : FishingRods)
    {
        destroy(rod.second);
    }
    FishingRods.clear();

    for (auto bait : FishingBaits)
    {
        destroy(bait.second);
    }
    FishingBaits.clear();

    for (auto fishmoblist : FishZoneMobList)
    {
        for (auto fishmob : fishmoblist.second)
        {
            destroy(fishmob.second);
        }
        fishmoblist.second.clear();
    }
    FishZoneMobList.clear();

    for (auto fishArealist : FishingAreaList)
    {
        for (auto fishArea : fishArealist.second)
        {
            destroy_arr(fishArea.second->areaBounds);
            destroy(fishArea.second);
        }
        fishArealist.second.clear();
    }
    FishingAreaList.clear();
};

} // namespace fishingutils
