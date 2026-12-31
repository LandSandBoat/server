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

#include "synthutils.h"

#include "charutils.h"
#include "common/earth_time.h"
#include "common/logging.h"
#include "common/timer.h"
#include "data/datasets/synth_recipes/dataset.h"
#include "data/enums/item.h"
#include "data/enums/key_item.h"
#include "data/enums/msg_basic.h"
#include "entities/battle_entity.h"
#include "enums/synthesis_effect.h"
#include "enums/synthesis_result.h"
#include "items.h"
#include "items/transactions/synth.h"
#include "itemutils.h"
#include "lua/luautils.h"
#include "map_session.h"
#include "packets/char_status.h"
#include "packets/s2c/0x029_battle_message.h"
#include "packets/s2c/0x030_effect.h"
#include "packets/s2c/0x062_clistatus2.h"
#include "packets/s2c/0x06f_combine_ans.h"
#include "packets/s2c/0x070_combine_inf.h"
#include "roe.h"
#include "utils/dataset_loader.h"
#include "zone.h"

#include <fmt/chrono.h>
#include <magic_enum/magic_enum.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <exception>
#include <map>
#include <ranges>
#include <string>
#include <tuple>
#include <utility>

// TODO: This largely overlaps with SynthesisOutcome and could be simplified.
#define RESULT_SUCCESS 0x00
#define RESULT_FAIL    0x01
#define RESULT_HQ      0x02

namespace synthutils
{

namespace
{

// Keyed by crystal element and ingredients.
std::map<std::pair<xi::Element, xi::data::RecipeIngredients>, xi::data::SynthRecipeData> synthRecipes;

struct CrystalProps
{
    xi::Element     element;
    SynthesisEffect effect;
};

auto crystalProps(uint16 itemId) -> CrystalProps
{
    switch (itemId)
    {
        case FIRE_CRYSTAL:
        case INFERNO_CRYSTAL:
        case PYRE_CRYSTAL:
            return { xi::Element::Fire, SynthesisEffect::Fire };
        case ICE_CRYSTAL:
        case GLACIER_CRYSTAL:
        case FROST_CRYSTAL:
            return { xi::Element::Ice, SynthesisEffect::Ice };
        case WIND_CRYSTAL:
        case CYCLONE_CRYSTAL:
        case VORTEX_CRYSTAL:
            return { xi::Element::Wind, SynthesisEffect::Wind };
        case EARTH_CRYSTAL:
        case TERRA_CRYSTAL:
        case GEO_CRYSTAL:
            return { xi::Element::Earth, SynthesisEffect::Earth };
        case LIGHTNING_CRYSTAL:
        case PLASMA_CRYSTAL:
        case BOLT_CRYSTAL:
            return { xi::Element::Thunder, SynthesisEffect::Lightning };
        case WATER_CRYSTAL:
        case TORRENT_CRYSTAL:
        case FLUID_CRYSTAL:
            return { xi::Element::Water, SynthesisEffect::Water };
        case LIGHT_CRYSTAL:
        case AURORA_CRYSTAL:
        case GLIMMER_CRYSTAL:
            return { xi::Element::Light, SynthesisEffect::Light };
        case DARK_CRYSTAL:
        case TWILIGHT_CRYSTAL:
        case SHADOW_CRYSTAL:
            return { xi::Element::Dark, SynthesisEffect::Dark };
    }
    return { xi::Element::None, SynthesisEffect::None };
}

} // namespace

void LoadSynthRecipes()
{
    TracyZoneScoped;

    try
    {
        auto recipes = xi::data::loadDataset<xi::data::datasets::synth_recipes::Dataset>();

        synthRecipes.clear();
        for (auto& recipe : recipes)
        {
            synthRecipes.try_emplace({ recipe.Crystal, recipe.Ingredients }, std::move(recipe));
        }
    }
    catch (const std::exception&)
    {
        ShowError("Failed to load synth recipes");
    }
}

auto getMenuRecipes(const uint16 craft, const uint8 minLevel, const uint8 maxLevel) -> std::vector<const xi::data::SynthRecipeData*>
{
    // Uppercase item names sort letters before underscores.
    std::map<std::tuple<uint8, std::string, std::string>, const xi::data::SynthRecipeData*> ordered;

    for (const auto& recipe : synthRecipes | std::views::values)
    {
        const auto level = recipe.Skills.at(craft - 1);
        if (recipe.Desynth || level < std::ranges::max(recipe.Skills) || level < minLevel || level > maxLevel)
        {
            continue;
        }

        const auto* PItem = xi::items::lookup(std::to_underlying(recipe.Results.front().Item));
        if (PItem == nullptr)
        {
            continue;
        }

        auto resultName = PItem->getName();
        std::ranges::transform(resultName, resultName.begin(), ::toupper);
        ordered.try_emplace({ level, std::move(resultName), recipe.Key }, &recipe);
    }

    return ordered | std::views::values | std::ranges::to<std::vector>();
}

namespace
{

// Finds the recipe for an offer, checks that the player can attempt it and stores it in the craft state.
// Refuses a recipe more than 15 levels above the player's skill in any craft it needs.
// Used in: startSynth
auto resolveRecipe(CCharEntity* PChar, const SynthOffer& offer) -> bool
{
    TracyZoneScoped;

    xi::data::RecipeIngredients ingredients{};
    for (size_t i = 0; i < ingredients.size(); ++i)
    {
        ingredients[i] = static_cast<xi::Item>(offer.ingredients[i].itemId);
    }

    const auto it = synthRecipes.find({ crystalProps(offer.crystal.itemId).element, ingredients });
    if (it == synthRecipes.end())
    {
        PChar->pushPacket<GP_SERV_COMMAND_COMBINE_ANS>(PChar, SynthesisResult::CancelBadRecipe);
        return false;
    }

    const auto& recipe   = it->second;
    const auto  resultId = std::to_underlying(recipe.Results.front().Item);

    if (!luautils::IsContentEnabled(recipe.Content))
    {
        PChar->pushPacket<GP_SERV_COMMAND_COMBINE_ANS>(PChar, SynthesisResult::CancelBadRecipe);
        return false;
    }

    const CItem* PItem = xi::items::lookup(resultId);
    if (PItem && PItem->hasFlag(xi::ItemFlag::Rare) && charutils::HasItem(PChar, resultId))
    {
        PChar->pushPacket<GP_SERV_COMMAND_COMBINE_ANS>(PChar, SynthesisResult::CancelRareItem);
        return false;
    }

    if (recipe.KeyItem != xi::KeyItem::None && !charutils::hasKeyItem(PChar, recipe.KeyItem))
    {
        PChar->pushPacket<GP_SERV_COMMAND_COMBINE_ANS>(PChar, SynthesisResult::CancelBadRecipe);
        return false;
    }

    CCraftState::Init data{
        .recipeKey     = recipe.Key,
        .craftMode     = static_cast<CRAFT_TYPE>(recipe.Desynth),
        .crystalItemId = offer.crystal.itemId,
        .element       = static_cast<uint8>(std::to_underlying(recipe.Crystal) - std::to_underlying(xi::Element::Fire)),
    };

    for (size_t tier = 0; tier < recipe.Results.size(); ++tier)
    {
        data.results[tier + 1] = { std::to_underlying(recipe.Results[tier].Item), recipe.Results[tier].Quantity };
    }

    for (size_t i = 0; i < offer.ingredients.size(); ++i)
    {
        data.ingredientItemIds[i] = offer.ingredients[i].itemId;
    }

    for (uint8 skillID = static_cast<uint8>(xi::SkillType::Woodworking); skillID <= static_cast<uint8>(xi::SkillType::Cooking); ++skillID)
    {
        const uint16 skillValue   = recipe.Skills[skillID - static_cast<uint8>(xi::SkillType::Woodworking)];
        const uint16 currentSkill = PChar->RealSkills.skill[skillID];

        data.skillRequired[skillID - static_cast<uint8>(xi::SkillType::Woodworking)] = static_cast<uint8>(skillValue);

        if (currentSkill < (skillValue * 10 - 150))
        {
            PChar->pushPacket<GP_SERV_COMMAND_COMBINE_ANS>(PChar, SynthesisResult::CancelSkillTooLow);
            return false;
        }
    }

    PChar->craftState().populate(data);
    return true;
}

// Used in: LOCAL handleSynthResult
auto getSynthDifficulty(CCharEntity* PChar, uint8 skillID) -> int16
{
    xi::Mod ModID = xi::Mod::NONE;

    switch (static_cast<xi::SkillType>(skillID))
    {
        case xi::SkillType::Woodworking:
            ModID = xi::Mod::WOOD;
            break;
        case xi::SkillType::Smithing:
            ModID = xi::Mod::SMITH;
            break;
        case xi::SkillType::Goldsmithing:
            ModID = xi::Mod::GOLDSMITH;
            break;
        case xi::SkillType::Clothcraft:
            ModID = xi::Mod::CLOTH;
            break;
        case xi::SkillType::Leathercraft:
            ModID = xi::Mod::LEATHER;
            break;
        case xi::SkillType::Bonecraft:
            ModID = xi::Mod::BONE;
            break;
        case xi::SkillType::Alchemy:
            ModID = xi::Mod::ALCHEMY;
            break;
        case xi::SkillType::Cooking:
            ModID = xi::Mod::COOK;
            break;
        default:
            break;
    }

    const uint8 charSkill  = static_cast<uint8>(PChar->RealSkills.skill[skillID] / 10); // Player skill level is truncated before synth difficulty is calculated
    const int16 difficulty = static_cast<int16>(PChar->craftState().skillRequired(skillID - static_cast<uint8>(xi::SkillType::Woodworking)) - charSkill - PChar->getMod(ModID));

    return difficulty;
}

// Used in: LOCAL handleSynthResult
auto canSynthesizeHQ(CCharEntity* PChar, uint8 skillID) -> bool
{
    xi::Mod ModID = xi::Mod::NONE;

    switch (static_cast<xi::SkillType>(skillID))
    {
        case xi::SkillType::Woodworking:
            ModID = xi::Mod::SYNTH_ANTI_HQ_WOODWORKING;
            break;
        case xi::SkillType::Smithing:
            ModID = xi::Mod::SYNTH_ANTI_HQ_SMITHING;
            break;
        case xi::SkillType::Goldsmithing:
            ModID = xi::Mod::SYNTH_ANTI_HQ_GOLDSMITHING;
            break;
        case xi::SkillType::Clothcraft:
            ModID = xi::Mod::SYNTH_ANTI_HQ_CLOTHCRAFT;
            break;
        case xi::SkillType::Leathercraft:
            ModID = xi::Mod::SYNTH_ANTI_HQ_LEATHERCRAFT;
            break;
        case xi::SkillType::Bonecraft:
            ModID = xi::Mod::SYNTH_ANTI_HQ_BONECRAFT;
            break;
        case xi::SkillType::Alchemy:
            ModID = xi::Mod::SYNTH_ANTI_HQ_ALCHEMY;
            break;
        case xi::SkillType::Cooking:
            ModID = xi::Mod::SYNTH_ANTI_HQ_COOKING;
            break;
        default:
            break;
    }

    return (PChar->getMod(ModID) == 0);
}

auto calculateSynthResult(CCharEntity* PChar) -> SynthesisOutcome
{
    auto   synthResult     = SynthesisOutcome::NQ;
    uint8  skillID         = 0;
    uint8  finalHQTier     = 4;
    uint8  currentHQTier   = 0;
    int16  synthDifficulty = 0;
    double successRate     = 0.0;
    bool   canHQ           = true;

    //------------------------------
    // Section 2: Break handling
    //------------------------------
    for (skillID = static_cast<uint8>(xi::SkillType::Woodworking); skillID <= static_cast<uint8>(xi::SkillType::Cooking); ++skillID)
    {
        // Skip current iteration if skill isn't involved.
        if (PChar->craftState().skillRequired(skillID - static_cast<uint8>(xi::SkillType::Woodworking)) == 0)
        {
            continue;
        }

        // Skill is involved. Get synth difficulty for current skill.
        synthDifficulty = getSynthDifficulty(PChar, skillID);
        successRate     = 95.0;
        currentHQTier   = 0;

        if (synthDifficulty >= 4)
        {
            successRate = 80.0 - 10.0 * static_cast<double>(synthDifficulty - 3);
            canHQ       = false;
        }
        else if (synthDifficulty >= 1)
        {
            successRate = 95.0 - 5.0 * static_cast<double>(synthDifficulty);
            canHQ       = false;
        }
        else if (synthDifficulty >= -10) // 0-10 levels over recipe.
        {
            currentHQTier = 1;
        }
        else if (synthDifficulty >= -30) // 11-30 levels over recipe.
        {
            currentHQTier = 2;
        }
        else if (synthDifficulty >= -50) // 31-50 levels over recipe.
        {
            currentHQTier = 3;
        }
        else // 51 or more levels over recipe.
        {
            currentHQTier = 4;
        }

        // Set final HQ Tier available if needed.
        if (currentHQTier < finalHQTier)
        {
            finalHQTier = currentHQTier;
        }

        successRate = successRate + static_cast<double>(PChar->getMod(xi::Mod::SYNTH_SUCCESS_RATE));

        // Crafting ring handling.
        if (!canSynthesizeHQ(PChar, skillID))
        {
            canHQ       = false;             // Assuming here that if a crafting ring is used matching a recipe's subsynth, overall HQ will still be blocked
            successRate = successRate + 1.0; // The crafting rings that block HQ synthesis all also increase their respective craft's success rate by 1%
        }

        // Clamp success rate to 99%
        // https://www.bluegartr.com/threads/120352-CraftyMath
        // http://www.ffxiah.com/item/5781/kitron-macaron
        successRate = std::min(successRate, 99.0);

        if (xirand::GetRandomNumber(0.0, 100.0) > successRate) // Synthesis broke. This is not a mistake, the break check HAS to be done per craft skill involved.
        {
            // Keep the skill because of which the synthesis failed.
            PChar->craftState().setFailingSkill(skillID);
            synthResult = SynthesisOutcome::Fail;

            break;
        }
    }

    // Early return: We broke the synth.
    if (synthResult == SynthesisOutcome::Fail)
    {
        return SynthesisOutcome::Fail;
    }

    // Early return: We cannot HQ.
    if (!canHQ)
    {
        return SynthesisOutcome::NQ;
    }

    double chanceHQ = 0.0;
    switch (finalHQTier)
    {
        case 4: // 1 in 2
            chanceHQ = 50.0;
            break;
        case 3: // 1 in 4
            chanceHQ = 25.0;
            break;
        case 2: // 1 in 16
            chanceHQ = 6.25;
            break;
        case 1: // 1 in 64
            chanceHQ = 1.5625;
            break;
        default: // No chance
            chanceHQ = 0.0;
            break;
    }

    // See: https://www.bluegartr.com/threads/130586-CraftyMath-v2-Post-September-2017-Update page 3.
    chanceHQ = (chanceHQ + 100.0 * static_cast<double>(PChar->getMod(xi::Mod::SYNTH_HQ_RATE)) / 512.0) * settings::get<double>("map.CRAFT_HQ_CHANCE_MULTIPLIER");

    // Limit max hq chance
    chanceHQ = std::min(chanceHQ, 80.0);

    // Early return: We fail HQ check.
    if (xirand::GetRandomNumber(0.0, 100.0) > chanceHQ)
    {
        return SynthesisOutcome::NQ;
    }

    // Early return: T0 cannot upgrade HQ.
    if (finalHQTier <= 1)
    {
        return SynthesisOutcome::HQ1;
    }

    // Calculate HQ2 and HQ3 upgrades.
    uint8 allowedUpgrades = (finalHQTier == 2 ? 1 : 2);
    uint8 upgradeHQ       = 0;
    for (uint8 tries = 0; tries < allowedUpgrades; ++tries)
    {
        if (xirand::GetRandomNumber(0.0, 100.0) <= 25.0) // 25% Chance to upgrade HQ
        {
            upgradeHQ = upgradeHQ + 1;
        }
        else
        {
            break;
        }
    }

    return static_cast<SynthesisOutcome>(static_cast<uint8>(SynthesisOutcome::HQ1) + upgradeHQ);
}

auto calculateDesynthResult(CCharEntity* PChar) -> SynthesisOutcome
{
    auto   synthResult     = SynthesisOutcome::NQ;
    uint8  skillID         = 0;
    int16  synthDifficulty = 0;
    double successRate     = 0.0;
    bool   canHQ           = true;

    // Calculate success or break.
    for (skillID = static_cast<uint8>(xi::SkillType::Woodworking); skillID <= static_cast<uint8>(xi::SkillType::Cooking); ++skillID)
    {
        // Skip current iteration if skill isn't involved.
        if (PChar->craftState().skillRequired(skillID - static_cast<uint8>(xi::SkillType::Woodworking)) == 0)
        {
            continue;
        }

        // Skill is involved. Get synth difficulty for current skill.
        synthDifficulty = getSynthDifficulty(PChar, skillID);

        if (synthDifficulty >= 8)
        {
            successRate = 10.0 - 10.0 * static_cast<double>(synthDifficulty - 7) / 3.0;
        }
        else if (synthDifficulty >= 1)
        {
            successRate = 40.0 - 5.0 * static_cast<double>(synthDifficulty - 1);
        }
        else
        {
            successRate = 40.0;
        }

        successRate = successRate + static_cast<double>(PChar->getMod(xi::Mod::SYNTH_SUCCESS_RATE_DESYNTHESIS));

        // Crafting ring handling.
        if (!canSynthesizeHQ(PChar, skillID))
        {
            successRate = successRate + 1.0; // The crafting rings that block HQ synthesis all also increase their respective craft's success rate by 1%
            canHQ       = false;             // Assuming here that if a crafting ring is used matching a recipe's subsynth, overall HQ will still be blocked
        }

        if (xirand::GetRandomNumber(0.0, 100.0) > successRate) // Synthesis broke. This is not a mistake, the break check HAS to be done per craft skill involved.
        {
            // Keep the skill because of which the synthesis failed.
            PChar->craftState().setFailingSkill(skillID);
            synthResult = SynthesisOutcome::Fail;

            break;
        }
    }

    // Early return: We broke the synth.
    if (synthResult == SynthesisOutcome::Fail)
    {
        return SynthesisOutcome::Fail;
    }

    // Early return: We cannot HQ.
    if (!canHQ)
    {
        return SynthesisOutcome::NQ;
    }

    // See: https://www.bluegartr.com/threads/130586-CraftyMath-v2-Post-September-2017-Update page 3.
    double chanceHQ = (60.0 + 100.0 * static_cast<double>(PChar->getMod(xi::Mod::SYNTH_HQ_RATE)) / 512.0) * settings::get<double>("map.CRAFT_HQ_CHANCE_MULTIPLIER");

    // Limit max hq chance
    chanceHQ = std::min(chanceHQ, 80.0);

    // Early return: We fail HQ check.
    if (xirand::GetRandomNumber(0.0, 100.0) > chanceHQ)
    {
        return SynthesisOutcome::NQ;
    }

    // Calculate HQ2 and HQ3 upgrades.
    uint8 upgradeHQ = 0;

    // https://www.bluegartr.com/threads/135055-Extensive-Desynthesis-Rate-Research?p=7789195&viewfull=1#post7789195
    // https://wiki.ffo.jp/html/401.html
    // In order to achieve a desynth HQ rate distribution of
    // (NQ , HQ1, HQ2, HQ3)
    // (40%, 30%, 20%, 10%)
    // roll a 50% HQ2 rate, then a 33.33(...)% rate for HQ3
    if (xirand::GetRandomNumber(0.0, 100.0) < 50.0)
    {
        upgradeHQ = 1;

        if (xirand::GetRandomNumber(0.0, 100.0) < (100.0 / 3.0))
        {
            upgradeHQ = 2;
        }
    }

    return static_cast<SynthesisOutcome>(static_cast<uint8>(SynthesisOutcome::HQ1) + upgradeHQ);
}

// Used in: startSynth
auto handleSynthResult(CCharEntity* PChar) -> uint8
{
    // Calculate synthesis result based on synthesis type.
    const auto outcome = [&]() -> SynthesisOutcome
    {
        if (PChar->craftState().craftMode() == CRAFT_DESYNTHESIS)
        {
            return calculateDesynthResult(PChar);
        }

        return calculateSynthResult(PChar);
    }();

    PChar->craftState().setResult(outcome);

    switch (outcome)
    {
        case SynthesisOutcome::Fail:
            return RESULT_FAIL;
        case SynthesisOutcome::NQ:
            return RESULT_SUCCESS;
        case SynthesisOutcome::HQ1:
        case SynthesisOutcome::HQ2:
        case SynthesisOutcome::HQ3:
            return RESULT_HQ;
    }

    XI_UNREACHABLE();
}

// Base chance (percent) an ingredient is lost when a synth breaks, keyed by item id. Unlisted materials use 50% break rate
// 0 means the material always survives
const FlatHashMap<uint16, uint8> materialLossRates = {
    { 489, 0 },    // Broken Lu Shang's Fishing Rod
    { 722, 100 },  // Divine Log
    { 860, 100 },  // Behemoth Hide
    { 1288, 100 }, // Wooden Hakutaku Eye
    { 1289, 100 }, // Burning Hakutaku Eye
    { 1290, 100 }, // Earthen Hakutaku Eye
    { 1291, 100 }, // Golden Hakutaku Eye
    { 1292, 100 }, // Damp Hakutaku Eye
    { 1409, 100 }, // Spool of Siren's Macrame
    { 2169, 100 }, // Cerberus Hide
    { 9091, 0 },   // Broken Lu Shang's Fishing Rod +1
};

auto materialLossRate(const uint16 itemId) -> uint8
{
    const auto entry = materialLossRates.find(itemId);
    if (entry == materialLossRates.end())
    {
        return 50;
    }

    return entry->second;
}

// Used in: LOCAL handleSynthFail
void handleMaterialLoss(CCharEntity* PChar)
{
    auto& craftState       = PChar->craftState();
    auto& synthTransaction = *PChar->activeTransaction<SynthTransaction>();

    const uint8 currentCraft = craftState.failingSkill();

    const int16 breakGlobalReduction    = PChar->getMod(xi::Mod::SYNTH_MATERIAL_LOSS);
    const int16 breakElementalReduction = PChar->getMod(static_cast<xi::Mod>(static_cast<int32>(xi::Mod::SYNTH_MATERIAL_LOSS_FIRE) + craftState.element()));
    const int16 breakTypeReduction      = PChar->getMod(static_cast<xi::Mod>(static_cast<int32>(xi::Mod::SYNTH_MATERIAL_LOSS_WOODWORKING) + currentCraft - static_cast<uint8>(xi::SkillType::Woodworking)));
    const int16 breakReduction          = breakGlobalReduction + breakElementalReduction + breakTypeReduction;

    for (uint8 idx = 0; idx < SynthMaxIngredients; ++idx)
    {
        const uint16 itemId = craftState.ingredientItemId(idx);
        if (itemId == 0)
        {
            continue;
        }

        const uint8 baseLossRate = materialLossRate(itemId);
        if (baseLossRate == 0)
        {
            synthTransaction.markSaved(idx);
            continue;
        }

        // Clamp note: https://wiki-ffo-jp.translate.goog/html/36626.html?_x_tr_sl=ja&_x_tr_tl=en&_x_tr_hl=en&_x_tr_pto=sc
        const int16 breakChance = static_cast<int16>(std::clamp(baseLossRate - breakReduction, 20, 100));

        const uint8 random = static_cast<uint8>(1 + xirand::GetRandomNumber(100));
        if (random <= breakChance)
        {
            craftState.markBroken(idx);
        }
        else
        {
            synthTransaction.markSaved(idx);
        }
    }
}

// Used in: sendSynthDone
void handleSynthSuccess(CCharEntity* PChar)
{
    auto&       craftState       = PChar->craftState();
    auto&       synthTransaction = *PChar->activeTransaction<SynthTransaction>();
    const auto& result           = craftState.resultTier(craftState.result());

    synthTransaction.setResultDelivery(result);

    // Use appropiate message (Regular or desynthesis)
    const auto message = craftState.craftMode() == CRAFT_DESYNTHESIS ? SynthesisResult::SuccessDesynth : SynthesisResult::Success;

    PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE, std::make_unique<GP_SERV_COMMAND_COMBINE_INF>(PChar, message, result));
    PChar->pushPacket<GP_SERV_COMMAND_COMBINE_ANS>(PChar, message, result);

    // Calculate what craft this recipe "belongs" to based on highest skill required
    uint32 skillType    = 0;
    uint32 highestSkill = 0;
    for (uint8 skillID = static_cast<uint8>(xi::SkillType::Woodworking); skillID <= static_cast<uint8>(xi::SkillType::Cooking); ++skillID)
    {
        uint8 skillRequired = craftState.skillRequired(skillID - static_cast<uint8>(xi::SkillType::Woodworking));
        if (skillRequired > highestSkill)
        {
            skillType    = skillID;
            highestSkill = skillRequired;
        }
    }

    RoeDatagram     roeItemId    = RoeDatagram("itemid", result.itemId);
    RoeDatagram     roeSkillType = RoeDatagram("skillType", skillType);
    RoeDatagramList roeSynthResult({ roeItemId, roeSkillType });

    roeutils::event(ROE_EVENT::ROE_SYNTHSUCCESS, PChar, roeSynthResult);
}

// Used in: sendSynthDone
void handleSynthFail(CCharEntity* PChar)
{
    handleMaterialLoss(PChar);

    // Push "Synthesis failed" messages.
    const auto currentZone = PChar->loc.zone->GetID();

    if (currentZone != xi::ZoneId::Unknown &&
        currentZone != xi::ZoneId::None &&
        static_cast<uint16>(currentZone) < MAX_ZONEID)
    {
        PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE, std::make_unique<GP_SERV_COMMAND_COMBINE_INF>(PChar, SynthesisResult::Failed));
    }

    PChar->pushPacket<GP_SERV_COMMAND_COMBINE_ANS>(PChar, SynthesisResult::Failed, CCraftState::Result{ MANGLED_MESS, 0 });
}

// Percent chance of a +0.1 through +0.5 skill up given one occurred, indexed by floor distance (recipe level - charSkill / 10).
// Derived from retail skill-up logs. Each row sums to 100.
constexpr std::array<std::array<uint8, 5>, 15> skillUpAmountWeights = { {
    { 85, 15, 0, 0, 0 },   // 0 (and over-cap)
    { 85, 15, 0, 0, 0 },   // 1
    { 85, 15, 0, 0, 0 },   // 2
    { 80, 20, 0, 0, 0 },   // 3
    { 80, 20, 0, 0, 0 },   // 4
    { 70, 30, 0, 0, 0 },   // 5
    { 70, 30, 0, 0, 0 },   // 6
    { 60, 40, 0, 0, 0 },   // 7
    { 60, 40, 0, 0, 0 },   // 8
    { 50, 40, 10, 0, 0 },  // 9
    { 40, 40, 20, 0, 0 },  // 10
    { 40, 40, 20, 0, 0 },  // 11
    { 15, 45, 30, 10, 0 }, // 12
    { 10, 40, 25, 25, 0 }, // 13
    { 0, 40, 30, 20, 10 }, // 14+
} };

// Used in: sendSynthDone
void doSynthSkillUp(CCharEntity* PChar)
{
    for (uint8 skillID = static_cast<uint8>(xi::SkillType::Woodworking); skillID <= static_cast<uint8>(xi::SkillType::Cooking); ++skillID) // Check for all skills involved in a recipe, to check for skill up
    {
        //------------------------------
        // Section 1: Checks
        //------------------------------

        // We don't Skill Up if the recipe doesn't involve the currently checked skill.
        if (PChar->craftState().skillRequired(skillID - static_cast<uint8>(xi::SkillType::Woodworking)) == 0)
        {
            continue; // Break current loop iteration.
        }

        uint16 maxSkill  = (PChar->RealSkills.rank[skillID] + 1) * 100; // Skill cap, depending on rank
        uint16 charSkill = PChar->RealSkills.skill[skillID];            // Compare against real character skill, without image support, gear or moghancements

        // We don't skill Up if the involved skill is caped (As a fail-safe measure, we also check if a naughty GM has set its skill over cap aswell)
        if (charSkill >= maxSkill)
        {
            continue; // Break current loop iteration.
        }

        const bool modernSystem = settings::get<bool>("map.CRAFT_MODERN_SYSTEM");
        const bool isDesynth    = PChar->craftState().craftMode() == CRAFT_DESYNTHESIS;

        // We don't Skill Up if the recipe isn't difficult enough.
        // Era -> Char lvl must be bellow recipe level. Retail -> Char level myst be bellow recipe level + 10.
        // Char level does NOT count the effects of image support/gear.
        const int16 baseDiff = static_cast<int16>(PChar->craftState().skillRequired(skillID - static_cast<uint8>(xi::SkillType::Woodworking)) - charSkill / 10);
        const int8  minDiff  = modernSystem ? -11 : 0;
        if (baseDiff <= minDiff)
        {
            continue; // Break current loop iteration.
        }

        // We don't Skill Up if the synth breaks outside the [-5, 0) interval
        if (PChar->craftState().result() == SynthesisOutcome::Fail && (baseDiff > 5 || baseDiff <= 0))
        {
            continue; // Break current loop iteration.
        }

        //------------------------------
        // Section 2: Skill up chance calculation
        //------------------------------
        double skillUpChance = 0.0;

        if (isDesynth)
        {
            // Retail desynth logs (2833 synths, recipe 1-5 levels over skill 0-10): flat ~5%, identical on break and success.
            skillUpChance = 0.05;
        }
        else if (modernSystem)
        {
            if (baseDiff > 1)
            {
                skillUpChance = static_cast<double>(baseDiff) * (3.0 - std::log(1.2 + static_cast<double>(charSkill) / 100.0)) / 5.0; // Original skill up equation with "x2 chance" applied.
            }
            else
            {
                skillUpChance = (3.0 - std::log(1.2 + static_cast<double>(charSkill) / 100.0)) / static_cast<double>(6 - baseDiff); // Equation used when over cap.
            }
        }
        else
        {
            // No data supports skill up chance scaling with the recipe level gap, so era rates are flat.
            // This data has been taken mostly from this: https://www.bluegartr.com/threads/57123-Before-you-ask-a-stupid-crafting-question-read-this!
            // Took the low of both ranges so 60% skillup below 50 and 25% skillup above 50.
            // The data is not perfect but it is unfortunately the best we have for old rates.
            if (charSkill < 500) // 0-49.9
            {
                skillUpChance = 0.6;
            }
            else // 50.0 and above
            {
                skillUpChance = 0.25;
            }
        }

        // Apply synthesis skill gain rate modifier before synthesis fail modifier
        const double modSynthSkillGain = static_cast<double>(PChar->getMod(xi::Mod::SYNTH_SKILL_GAIN)) / 100.0;
        skillUpChance                  = skillUpChance + modSynthSkillGain;

        // Apply setting multiplier.
        const double craftChanceMultiplier = settings::get<double>("map.CRAFT_CHANCE_MULTIPLIER");
        skillUpChance                      = skillUpChance * craftChanceMultiplier;

        // Chance penalties. The retail desynth rate was measured with breaks included, so it takes none.
        uint8 penalty = 1;

        if (!isDesynth && PChar->craftState().result() == SynthesisOutcome::Fail) // If synth breaks, lower skill up rate
        {
            penalty += 1;
        }

        skillUpChance = skillUpChance / static_cast<double>(penalty); // Lower skill up chance if synth breaks

        //------------------------------
        // Section 3: Skill Up or break loop
        //------------------------------
        const double random = xirand::GetRandomNumber(1.0);

        if (random >= skillUpChance) // If character doesn't skill up
        {
            continue; // Break current loop iteration.
        }

        //------------------------------
        // Section 4: Calculate Skill Up Amount
        //------------------------------
        uint8 skillUpAmount = 1;
        if (charSkill < 600) // No skill ups over 0.1 happen over level 60.
        {
            const auto& weights          = skillUpAmountWeights[std::clamp<int16>(baseDiff, 0, 14)];
            const auto  roll             = xirand::GetRandomNumber(100);
            int32       cumulativeWeight = 0;

            for (size_t amount = 1; amount <= weights.size(); ++amount)
            {
                cumulativeWeight += weights[amount - 1];
                if (roll < cumulativeWeight)
                {
                    skillUpAmount = static_cast<uint8>(amount);
                    break;
                }
            }
        }

        // Cap skill gain amount if character hits the current cap
        skillUpAmount = static_cast<uint8>(std::min<uint16>(skillUpAmount, maxSkill - charSkill));

        //------------------------------
        // Section 5: Spezialization System (Craft delevel system over certain point)
        //------------------------------
        uint16 craftCommonCap    = settings::get<uint16>("map.CRAFT_COMMON_CAP");
        uint16 skillCumulation   = skillUpAmount;
        uint8  skillHighest      = skillID; // Default to lowering current skill in use, since we have to lower something if it's going past the limit... (AKA, badly configurated server)
        uint16 skillHighestValue = settings::get<uint16>("map.CRAFT_COMMON_CAP");

        if ((charSkill + skillUpAmount) > craftCommonCap) // If server is using the specialization system
        {
            for (uint8 i = static_cast<uint8>(xi::SkillType::Woodworking); i <= static_cast<uint8>(xi::SkillType::Cooking); i++) // Cycle through all skills
            {
                if (PChar->RealSkills.skill[i] > craftCommonCap) // If the skill being checked is above the cap from wich spezialitation points start counting.
                {
                    skillCumulation += (PChar->RealSkills.skill[i] - craftCommonCap); // Add to the ammount of specialization points in use.

                    if (skillID != i && PChar->RealSkills.skill[i] > skillHighestValue) // Set the ID of the highest craft UNLESS it's the craft currently in use and if it's the highest skill.
                    {
                        skillHighest      = i;
                        skillHighestValue = PChar->RealSkills.skill[i];
                    }
                }
            }
        }

        //------------------------------
        // Section 6: Handle messages and save results.
        //------------------------------

        // Skill Up addition:
        PChar->RealSkills.skill[skillID] += skillUpAmount;
        PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, skillID, skillUpAmount, xi::MsgBasic::SkillGain);

        if ((charSkill / 10) < (charSkill + skillUpAmount) / 10)
        {
            PChar->WorkingSkills.skill[skillID] += 0x20;

            if (PChar->RealSkills.skill[skillID] >= maxSkill)
            {
                PChar->WorkingSkills.skill[skillID] |= 0x8000; // blue capped text
            }

            PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, skillID, (charSkill + skillUpAmount) / 10, xi::MsgBasic::SkillLevelUp);
        }

        charutils::SaveCharSkills(PChar, skillID);

        // Skill Up removal if using spezialization system
        if (skillCumulation > settings::get<uint16>("map.CRAFT_SPECIALIZATION_POINTS"))
        {
            PChar->RealSkills.skill[skillHighest] -= skillUpAmount;
            PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, skillHighest, skillUpAmount, xi::MsgBasic::SkillDrop);

            if ((PChar->RealSkills.skill[skillHighest] + skillUpAmount) / 10 > (PChar->RealSkills.skill[skillHighest]) / 10)
            {
                PChar->WorkingSkills.skill[skillHighest] -= 0x20;
                PChar->pushPacket<GP_SERV_COMMAND_CLISTATUS2>(PChar);
                PChar->pushPacket<GP_SERV_COMMAND_BATTLE_MESSAGE>(PChar, PChar, skillHighest, (PChar->RealSkills.skill[skillHighest] - skillUpAmount) / 10, xi::MsgBasic::SkillLevelUp);
            }

            charutils::SaveCharSkills(PChar, skillHighest);
        }
    }
}

// DATETIME text in UTC, so the stored time never depends on the database's time zone
auto toUtcDatetime(const earth_time::time_point timePoint) -> std::string
{
    const auto seconds = std::chrono::floor<std::chrono::seconds>(timePoint);
    const auto millis  = std::chrono::duration_cast<std::chrono::milliseconds>(timePoint - seconds).count();

    return fmt::format("{:%Y-%m-%d %H:%M:%S}.{:03}", earth_time::to_utc_tm(seconds), millis);
}

void auditSynth(CCharEntity* PChar, const std::string_view result)
{
    if (!settings::get<bool>("map.AUDIT_PLAYER_CRAFT") || !PChar->PSession || !PChar->PSession->scheduler)
    {
        return;
    }

    PChar->PSession->scheduler->postToWorkerThread(
        [result    = std::string(result),
         charId    = PChar->id,
         charName  = PChar->getName(),
         recipeKey = PChar->craftState().recipeKey(),
         startTime = toUtcDatetime(timer::to_utc(PChar->m_LastSynthTime)),
         endTime   = toUtcDatetime(earth_time::now())]()
        {
            if (!db::preparedStmt("INSERT INTO audit_craft(charid, char_name, recipe_name, result, start_time, end_time) "
                                  "VALUES (?, ?, ?, ?, ?, ?)",
                                  charId,
                                  charName,
                                  recipeKey,
                                  result,
                                  startTime,
                                  endTime))
            {
                ShowErrorFmt("Failed to log craft (char: {}, recipe: {}, result: {})", charId, recipeKey, result);
            }
        });
}

} // namespace

/************************
 * Public functions     *
 ************************/
void startSynth(CCharEntity* PChar, const SynthOffer& offer)
{
    if (!resolveRecipe(PChar, offer))
    {
        return;
    }

    auto synthTransaction = SynthTransaction::start(PChar, offer);
    if (!synthTransaction)
    {
        ShowWarningFmt("startSynth: failed to claim ingredients for {}", PChar->getName());
        PChar->pushPacket<GP_SERV_COMMAND_COMBINE_ANS>(PChar, SynthesisResult::CancelBadRecipe);
        return;
    }

    PChar->m_LastSynthTime = timer::now();

    const auto effect = crystalProps(offer.crystal.itemId).effect;

    auto* transaction = PChar->addTransaction(std::move(synthTransaction));
    if (!transaction)
    {
        ShowWarningFmt("startSynth: {} could not start a synth", PChar->getName());
        PChar->pushPacket<GP_SERV_COMMAND_COMBINE_ANS>(PChar, SynthesisResult::CancelBadRecipe);
        return;
    }

    transaction->consumeCrystal();

    uint8 result = handleSynthResult(PChar);

    // Calculate what craft this recipe "belongs" to based on highest skill required
    uint32 skillType    = 0;
    uint32 highestSkill = 0;
    for (uint8 skillID = static_cast<uint8>(xi::SkillType::Woodworking); skillID <= static_cast<uint8>(xi::SkillType::Cooking); ++skillID)
    {
        if (const uint8 skillRequired = PChar->craftState().skillRequired(skillID - static_cast<uint8>(xi::SkillType::Woodworking)); skillRequired > highestSkill)
        {
            skillType    = skillID;
            highestSkill = skillRequired;
        }
    }

    PChar->animation = xi::Animation::Synth;
    PChar->updatemask |= UPDATE_HP;
    PChar->pushPacket<CCharStatusPacket>(PChar);
    PChar->startSynth(static_cast<xi::SkillType>(skillType));

    PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE_SELF, std::make_unique<GP_SERV_COMMAND_EFFECT>(PChar, effect, result));
}

void sendSynthDone(CCharEntity* PChar)
{
    // forceSynthCritFail already ran, the transaction is gone -- clear the xi::Animation::Synth flag and bail.
    auto* synthTransaction = PChar->activeTransaction<SynthTransaction>();
    if (!synthTransaction)
    {
        PChar->animation = xi::Animation::None;
        PChar->updatemask |= UPDATE_HP;
        PChar->pushPacket<CCharStatusPacket>(PChar);
        return;
    }

    if (PChar->craftState().result() == SynthesisOutcome::Fail)
    {
        handleSynthFail(PChar);
    }
    else
    {
        handleSynthSuccess(PChar);
    }

    doSynthSkillUp(PChar);

    std::ignore = synthTransaction->commit();
    PChar->removeTransaction(synthTransaction);

    auditSynth(PChar, magic_enum::enum_name(PChar->craftState().result()));

    PChar->animation = xi::Animation::None;
    PChar->updatemask |= UPDATE_HP;
    PChar->pushPacket<CCharStatusPacket>(PChar);
}

void doSynthCriticalFail(CCharEntity* PChar)
{
    auto* synthTransaction = PChar->activeTransaction<SynthTransaction>();
    if (!synthTransaction)
    {
        return;
    }

    auto& craftState = PChar->craftState();
    for (uint8 idx = 0; idx < SynthMaxIngredients; ++idx)
    {
        if (craftState.ingredientItemId(idx) != 0)
        {
            craftState.markBroken(idx);
        }
    }

    // Push "Synthesis failed" messages.
    const auto currentZone = PChar->loc.zone->GetID();

    if (currentZone != xi::ZoneId::Unknown &&
        currentZone != xi::ZoneId::None &&
        static_cast<uint16>(currentZone) < MAX_ZONEID)
    {
        PChar->loc.zone->PushPacket(PChar, CHAR_INRANGE, std::make_unique<GP_SERV_COMMAND_COMBINE_INF>(PChar, SynthesisResult::InterruptedCritical));
    }

    PChar->pushPacket<GP_SERV_COMMAND_COMBINE_ANS>(PChar, SynthesisResult::InterruptedCritical, CCraftState::Result{ MANGLED_MESS, 0 });

    std::ignore = synthTransaction->commit();
    PChar->removeTransaction(synthTransaction);

    auditSynth(PChar, "Interrupted");

    PChar->animation = xi::Animation::None;
    PChar->updatemask |= UPDATE_HP;
    PChar->pushPacket<CCharStatusPacket>(PChar);
}

} // namespace synthutils
