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

#pragma once

#include "ability.h"
#include "state.h"

class CAbilityState : public CState
{
public:
    CAbilityState(xi::Badge<CState>, CBattleEntity* PEntity, const EntityId& target, uint16 abilityid);

    auto init() -> StateErrorOr<void> override;

    auto CanChangeState() -> bool override;
    auto CanFollowPath() -> bool override;
    auto CanInterrupt() -> bool override;
    void Cleanup(timer::time_point tick) override;

    auto GetAbility() const -> CAbility*;
    void ApplyEnmity() const;

protected:
    auto Update(timer::time_point tick) -> bool override;
    auto CanUseAbility() const -> bool;

private:
    // Shadows CState::m_PEntity
    CBattleEntity* const m_PEntity;

    timer::duration           m_castTime{ 0s };
    timer::duration           m_animationLock{ 0s };
    const uint16              m_abilityId;
    std::unique_ptr<CAbility> m_PAbility;
};
