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

#include "common/settings.h"
#include "common/utils.h"

#include "enmity_container.h"
#include "entities/battle_entity.h"
#include "entities/char_entity.h"
#include "entities/mob_entity.h"
#include "map_constants.h"
#include "notoriety_container.h"
#include "status_effect_container.h"
#include "utils/battleutils.h"
#include "utils/zoneutils.h"

/************************************************************************
 *                                                                       *
 *                                                                       *
 *                                                                       *
 ************************************************************************/

CEnmityContainer::CEnmityContainer(CMobEntity* holder)
: EnmityCap{ settings::get<int32>("map.ENMITY_CAP") }
, m_EnmityHolder(holder)
{
}

CEnmityContainer::~CEnmityContainer()
{
    Clear();
}

/************************************************************************
 *                                                                       *
 *  Clear Enmity List                                                    *
 *                                                                       *
 ************************************************************************/

void CEnmityContainer::Clear(uint32 EntityID)
{
    TracyZoneScoped;

    if (EntityID == 0)
    {
        // Iterate over all all entries and remove the relevant entry from their notoriety list
        for (const auto& listEntry : m_EnmityList)
        {
            if (const auto& maybeEntityObj = m_EnmityList.find(listEntry.first); maybeEntityObj != m_EnmityList.end())
            {
                auto entry = maybeEntityObj->second;
                if (entry.PEnmityOwner && m_EnmityHolder)
                {
                    entry.PEnmityOwner->PNotorietyContainer->remove(m_EnmityHolder);
                }
            }
        }
        m_EnmityList.clear();
        return;
    }
    else
    {
        if (const auto& maybeEntityObj = m_EnmityList.find(EntityID); maybeEntityObj != m_EnmityList.end())
        {
            auto entry = maybeEntityObj->second;
            if (entry.PEnmityOwner && m_EnmityHolder)
            {
                entry.PEnmityOwner->PNotorietyContainer->remove(m_EnmityHolder);
            }
        }
        m_EnmityList.erase(EntityID);
    }
    m_tameable = true;
}

void CEnmityContainer::LogoutReset(uint32 EntityID)
{
    if (const auto& enmity_obj = m_EnmityList.find(EntityID); enmity_obj != m_EnmityList.end())
    {
        enmity_obj->second.PEnmityOwner = nullptr;
    }
}

void CEnmityContainer::ZoneInRebind(CBattleEntity* PEntity)
{
    if (const auto& enmity_obj = m_EnmityList.find(PEntity->id); enmity_obj != m_EnmityList.end())
    {
        enmity_obj->second.PEnmityOwner = PEntity;
        PEntity->PNotorietyContainer->add(m_EnmityHolder);
    }
}

void CEnmityContainer::SetActive(uint32 EntityID, bool active)
{
    if (const auto& enmity_obj = m_EnmityList.find(EntityID); enmity_obj != m_EnmityList.end())
    {
        enmity_obj->second.active = active;
    }
}

/************************************************************************
 *                                                                       *
 *  Minimum (base) hate value                                            *
 *                                                                       *
 ************************************************************************/

void CEnmityContainer::AddBaseEnmity(CBattleEntity* PChar)
{
    TracyZoneScoped;

    if (PChar->getZone() != m_EnmityHolder->getZone() || IgnorePets(PChar))
    {
        return;
    }
    // A char that zoned back in is a new object with the same id.
    const auto enmityObj           = m_EnmityList.try_emplace(PChar->id, EnmityObject_t{ PChar, 0, 0, true }).first;
    enmityObj->second.PEnmityOwner = PChar;
    PChar->PNotorietyContainer->add(m_EnmityHolder);
}

/************************************************************************
 *                                                                       *
 *  Calculate Enmity Bonus
 *                                                                       *
 ************************************************************************/

auto CEnmityContainer::CalculateEnmityBonus(CBattleEntity* PEntity) -> float
{
    TracyZoneScoped;

    int enmityBonus = PEntity->getMod(xi::Mod::ENMITY);

    if (auto* PChar = dynamic_cast<CCharEntity*>(PEntity))
    {
        enmityBonus += PChar->PMeritPoints->GetMeritValue(xi::Merit::EnmityIncrease, PChar) - PChar->PMeritPoints->GetMeritValue(xi::Merit::EnmityDecrease, PChar);

        if (PChar->StatusEffectContainer->HasStatusEffect(xi::StatusEffect::Souleater))
        {
            enmityBonus -= PChar->PMeritPoints->GetMeritValue(xi::Merit::MutedSoul, PChar);
        }
    }

    float bonus = (100.0f + std::clamp(enmityBonus, -50, 100)) / 100.0f;

    return bonus;
}

/************************************************************************
 *                                                                       *
 *  Add entity to hate list                                              *
 *                                                                       *
 ************************************************************************/

void CEnmityContainer::UpdateEnmity(CBattleEntity* PEntity, int32 CE, int32 VE, bool withMaster, bool tameable, bool directAction)
{
    TracyZoneScoped;

    if (m_EnmityHolder->objtype != ENTITYTYPE::TYPE_MOB) // pets and trusts dont have enmity.
    {
        return;
    }

    // If the entity ignores pets, fetch the master and add base enmity to them.
    if (IgnorePets(PEntity))
    {
        if (withMaster && PEntity->PMaster != nullptr && CE >= 0 && VE >= 0)
        {
            AddBaseEnmity(PEntity->PMaster);
        }
        return;
    }

    // you're too far away so i'm ignoring you
    if (!IsWithinEnmityRange(PEntity))
    {
        CE = 0;
        VE = 0;
    }

    // Apply TH only if this was a direct action
    if (directAction)
    {
        int16 THlevel = std::min<int16>(8, PEntity->getMod(xi::Mod::TREASURE_HUNTER));
        int16 GFlevel = PEntity->getMod(xi::Mod::GILFINDER); // Is there a cap? Theoretical GF level cap could be GF 8 for 128/256 + 8*16 = 256/256

        // Enforce TH8 as max for THF main and TH4 as non-THF main
        if (PEntity->GetMJob() != xi::Job::THF)
        {
            THlevel = std::min<int16>(4, PEntity->getMod(xi::Mod::TREASURE_HUNTER));
        }

        m_EnmityHolder->m_THLvl = std::max(m_EnmityHolder->m_THLvl, THlevel);

        m_EnmityHolder->m_GilfinderLevel = std::max(m_EnmityHolder->m_GilfinderLevel, GFlevel);
    }

    auto enmity_obj = m_EnmityList.find(PEntity->id);

    if (enmity_obj != m_EnmityList.end())
    {
        enmity_obj->second.PEnmityOwner = PEntity;
        PEntity->PNotorietyContainer->add(m_EnmityHolder);

        float bonus = CalculateEnmityBonus(PEntity);

        int32 newCE = (int32)(enmity_obj->second.CE + (CE > 0 ? CE * bonus : CE));
        int32 newVE = (int32)(enmity_obj->second.VE + (VE > 0 ? VE * bonus : VE));

        // Check for cap limit
        enmity_obj->second.CE = std::clamp(newCE, 0, EnmityCap);
        enmity_obj->second.VE = std::clamp(newVE, 0, EnmityCap);

        if (CE >= 0 && VE >= 0)
        {
            enmity_obj->second.active = true;
        }
    }
    else if (CE >= 0 && VE >= 0)
    {
        bool initial = true;
        for (auto&& enmityObject : m_EnmityList)
        {
            if (enmityObject.second.active)
            {
                initial = false;
                break;
            }
        }

        if (initial)
        {
            CE += 200;
            VE += 900;
        }

        float bonus = CalculateEnmityBonus(PEntity);

        CE = std::clamp((int32)(CE * bonus), 0, EnmityCap);
        VE = std::clamp((int32)(VE * bonus), 0, EnmityCap);

        m_EnmityList.emplace(PEntity->id, EnmityObject_t{ PEntity, CE, VE, true });
        PEntity->PNotorietyContainer->add(m_EnmityHolder);

        if (withMaster && PEntity->PMaster != nullptr)
        {
            // add master to the enmity list (pet and charmed mob)
            if (PEntity->objtype == TYPE_PET || (PEntity->objtype == TYPE_MOB && PEntity->PMaster != nullptr && dynamic_cast<const CCharEntity*>(PEntity->PMaster) != nullptr))
            {
                AddBaseEnmity(PEntity->PMaster);
            }
        }
    }

    if (!tameable)
    {
        m_tameable = false;
    }
}

auto CEnmityContainer::HasID(uint32 TargetID) -> bool
{
    auto maybeID = std::ranges::find_if(
        m_EnmityList,
        [TargetID](auto elem)
        {
            return elem.first == TargetID;
        });

    return maybeID != m_EnmityList.end();
}

/************************************************************************
 *                                                                       *
 *                                                                       *
 *                                                                       *
 ************************************************************************/

void CEnmityContainer::UpdateEnmityFromCure(CBattleEntity* PEntity, uint8 level, int32 CureAmount, int32 fixedCE, int32 fixedVE)
{
    TracyZoneScoped;

    if (!IsWithinEnmityRange(PEntity) || IgnorePets(PEntity))
    {
        return;
    }

    int32 CE                     = 0;
    int32 VE                     = 0;
    float bonus                  = CalculateEnmityBonus(PEntity);
    float tranquilHeartReduction = 1.0f - battleutils::HandleTranquilHeart(PEntity);

    if (fixedCE > 0 || fixedVE > 0)
    {
        CE = (int32)(fixedCE * bonus * tranquilHeartReduction);
        VE = (int32)(fixedVE * bonus * tranquilHeartReduction);
    }
    else
    {
        CureAmount = std::max(CureAmount, 1);

        CE = (int32)(40.0f / battleutils::GetEnmityModCure(level) * CureAmount * bonus * tranquilHeartReduction);
        VE = (int32)(240.0f / battleutils::GetEnmityModCure(level) * CureAmount * bonus * tranquilHeartReduction);
    }

    auto enmity_obj = m_EnmityList.find(PEntity->id);

    if (enmity_obj != m_EnmityList.end())
    {
        enmity_obj->second.PEnmityOwner = PEntity;
        PEntity->PNotorietyContainer->add(m_EnmityHolder);

        enmity_obj->second.CE     = std::clamp(enmity_obj->second.CE + CE, 0, EnmityCap);
        enmity_obj->second.VE     = std::clamp(enmity_obj->second.VE + VE, 0, EnmityCap);
        enmity_obj->second.active = true;
    }
    else
    {
        m_EnmityList.emplace(PEntity->id, EnmityObject_t{ PEntity, std::clamp(CE, 0, EnmityCap), std::clamp(VE, 0, EnmityCap), true });
        PEntity->PNotorietyContainer->add(m_EnmityHolder);
    }
}

/************************************************************************
 *                                                                       *
 *    Lower enmity by percent %                                          *
 *                                                                       *
 ************************************************************************/

void CEnmityContainer::LowerEnmityByPercent(CBattleEntity* PEntity, uint8 percent, CBattleEntity* HateReceiver)
{
    TracyZoneScoped;

    auto enmity_obj = m_EnmityList.find(PEntity->id);

    if (enmity_obj != m_EnmityList.end())
    {
        float mod = ((float)(percent) / 100.0f);

        auto CEValue = (int32)(enmity_obj->second.CE * mod);
        enmity_obj->second.CE -= std::max(CEValue, 0);

        auto VEValue = (int32)(enmity_obj->second.VE * mod);
        enmity_obj->second.VE -= std::max(VEValue, 0);

        // transfer hate if HateReceiver not nullptr
        if (HateReceiver != nullptr)
        {
            UpdateEnmity(HateReceiver, CEValue, VEValue);
        }
    }
}

/************************************************************************
 *                                                                       *
 *    Returns the CE or VE for the current entity                        *
 *                                                                       *
 ************************************************************************/

auto CEnmityContainer::GetCE(CBattleEntity* PEntity) const -> int32
{
    auto PEnmity = m_EnmityList.find(PEntity->id);
    return PEnmity != m_EnmityList.end() ? PEnmity->second.CE : 0;
}

auto CEnmityContainer::GetVE(CBattleEntity* PEntity) const -> int32
{
    auto PEnmity = m_EnmityList.find(PEntity->id);
    return PEnmity != m_EnmityList.end() ? PEnmity->second.VE : 0;
}

/************************************************************************
 *                                                                       *
 *    Sets the CE or VE for the current entity                           *
 *                                                                       *
 ************************************************************************/

void CEnmityContainer::SetCE(CBattleEntity* PEntity, const int32 amount)
{
    auto PEnmity = m_EnmityList.find(PEntity->id);
    if (PEnmity != m_EnmityList.end())
    {
        PEnmity->second.CE = std::min(amount, EnmityCap);
    }
    else
    {
        AddBaseEnmity(PEntity);
        SetCE(PEntity, amount);
    }
}

void CEnmityContainer::SetVE(CBattleEntity* PEntity, const int32 amount)
{
    auto PEnmity = m_EnmityList.find(PEntity->id);
    if (PEnmity != m_EnmityList.end())
    {
        PEnmity->second.VE = std::min(amount, EnmityCap);
    }
    else
    {
        AddBaseEnmity(PEntity);
        SetVE(PEntity, amount);
    }
}

/************************************************************************
 *                                                                       *
 *                                                                       *
 *                                                                       *
 ************************************************************************/

void CEnmityContainer::UpdateEnmityFromDamage(CBattleEntity* PEntity, int32 Damage)
{
    TracyZoneScoped;

    if (PEntity && m_EnmityHolder)
    {
        // Don't add enmity to yourself
        if (m_EnmityHolder->id == PEntity->id)
        {
            return;
        }

        Damage          = std::max(Damage, 1);
        int16 damageMod = battleutils::GetEnmityModDamage(m_EnmityHolder->GetMLevel());

        int32 CE = (int32)(80.0f / damageMod * Damage);
        int32 VE = (int32)(240.0f / damageMod * Damage);

        UpdateEnmity(PEntity, CE, VE);

        m_EnmityHolder->m_HiPCLvl = std::max(m_EnmityHolder->m_HiPCLvl, PEntity->GetMLevel());
    }
}

/************************************************************************
 *                                                                       *
 *                                                                       *
 *                                                                       *
 ************************************************************************/

void CEnmityContainer::UpdateEnmityFromAttack(CBattleEntity* PEntity, int32 Damage)
{
    TracyZoneScoped;

    if (auto enmity_obj = m_EnmityList.find(PEntity->id); enmity_obj != m_EnmityList.end())
    {
        float reduction = (100.0f - std::min<int16>(PEntity->getMod(xi::Mod::ENMITY_LOSS_REDUCTION), 100)) / 100.0f;
        int32 CE        = (int32)(-1800.0f * Damage / PEntity->GetMaxHP() * reduction);

        enmity_obj->second.CE = std::clamp(enmity_obj->second.CE + CE, 0, EnmityCap);
    }
}

/************************************************************************
 *                                                                       *
 *  Decay Enmity, Get Entity with the highest enmity                     *
 *                                                                       *
 ************************************************************************/

auto CEnmityContainer::GetHighestEnmity() -> CBattleEntity*
{
    if (m_EnmityList.empty())
    {
        return nullptr;
    }
    uint32 HighestEnmity = 0;
    auto   highest       = m_EnmityList.end();

    for (auto it = m_EnmityList.begin(); it != m_EnmityList.end(); ++it)
    {
        const EnmityObject_t& PEnmityObject = it->second;
        uint32                Enmity        = PEnmityObject.CE + PEnmityObject.VE;

        if (Enmity >= HighestEnmity && PEnmityObject.active)
        {
            auto* POwner = PEnmityObject.PEnmityOwner;
            if (!POwner || (POwner->allegiance != m_EnmityHolder->allegiance))
            {
                // Deal with ties by preferring current battle target
                // Check if there is a tie, the current highest entity is valid, the mob has a battle target,
                if (Enmity == HighestEnmity && highest != m_EnmityList.end() && m_EnmityHolder->battleTarget().isSet() &&
                    // the current highest entity is the current battle target
                    highest->second.PEnmityOwner && m_EnmityHolder->battleTarget() == highest->second.PEnmityOwner)
                {
                    continue;
                }

                HighestEnmity = Enmity;
                highest       = it;
            }
        }
    }

    CBattleEntity* PEntity = nullptr;
    if (highest != m_EnmityList.end())
    {
        PEntity = highest->second.PEnmityOwner;
        if (!PEntity)
        {
            PEntity = zoneutils::GetChar(highest->first);
        }

        // TODO: Kaeko's blog indicates talking to NPCs/being in a CS also will reset hate here?
        // Is this still true?
        if (!PEntity || PEntity->getZone() != m_EnmityHolder->getZone() || PEntity->instance() != m_EnmityHolder->instance() || PEntity->isDead())
        {
            if (PEntity)
            {
                PEntity->PNotorietyContainer->remove(m_EnmityHolder);
            }

            m_EnmityList.erase(highest);
            PEntity = GetHighestEnmity();
        }
    }
    return PEntity;
}

void CEnmityContainer::DecayEnmity()
{
    for (auto& it : m_EnmityList)
    {
        EnmityObject_t& PEnmityObject = it.second;
        constexpr int   decay_amount  = (int)(60 / kLogicUpdateRate); // TODO: This should decay relative to the delta tick time?

        PEnmityObject.VE -= std::min(PEnmityObject.VE, decay_amount);
    }
}

auto CEnmityContainer::IsWithinEnmityRange(CBattleEntity* PEntity) const -> bool
{
    if (PEntity->getZone() != m_EnmityHolder->getZone())
    {
        return false;
    }
    float maxRange = m_EnmityHolder->m_Type == xi::MobType::Notorious ? 28.0f : 25.0f;
    return isWithinDistance(m_EnmityHolder->loc.p, PEntity->loc.p, maxRange);
}

auto CEnmityContainer::GetEnmityList() -> EnmityList_t*
{
    return &m_EnmityList;
}

auto CEnmityContainer::IgnorePets(CBattleEntity* PEntity) const -> bool
{
    if (m_EnmityHolder->getMobMod(xi::MobMod::IgnorePets) == 0)
    {
        return false;
    }

    if (PEntity->objtype == TYPE_PET)
    {
        return true;
    }

    return PEntity->objtype == TYPE_MOB && PEntity->PMaster != nullptr && dynamic_cast<const CCharEntity*>(PEntity->PMaster) != nullptr;
}

auto CEnmityContainer::IsTameable() const -> bool
{
    return m_tameable;
}

void CEnmityContainer::UpdateEnmityFromCover(CBattleEntity* PCoverAbilityTarget, CBattleEntity* PCoverAbilityUser)
{
    TracyZoneScoped;

    // Update Enmity if cover ability target and cover ability user are not nullptr
    if (PCoverAbilityTarget != nullptr && PCoverAbilityUser != nullptr)
    {
        int32 currentCE = GetCE(PCoverAbilityUser);
        SetCE(PCoverAbilityUser, currentCE + 200);
        LowerEnmityByPercent(PCoverAbilityTarget, 10, nullptr);
    }
}
