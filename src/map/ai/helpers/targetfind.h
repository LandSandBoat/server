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

#include "common/cbasetypes.h"
#include "common/mmo.h"
#include "entities/base_entity.h"

#include "data/enums/target_type.h"
#include <vector>

class CBattleEntity;

// max targets a mobs buff move will accept
// 10+ will cause a crash
#define MAX_AOE_BUFF_TARGETS 9

// max targets for offensive AoEs
#define MAX_AOE_TARGETS 12

// allow pets to recieve buffs from protectra, curaga etc
#define PETS_CAN_AOE_BUFF false

enum class AOE_RADIUS : uint8
{
    ATTACKER = 1,
    TARGET   = 2
};

enum class AURA_TARGET : uint8
{
    ALLIES  = 0,
    ENEMIES = 1
};

enum FINDFLAGS
{
    FINDFLAGS_NONE     = 0,
    FINDFLAGS_DEAD     = 1, // target dead
    FINDFLAGS_ALLIANCE = 2, // force target alliance
    FINDFLAGS_PET      = 4, // force target pet
    // 8 and 16 are available
    FINDFLAGS_IGNORE_BATTLEID = 32, // ignore battle id check
};

/*

Every targetfinder has a context in which to find targets. See below.

Cases:

If player -> monster
I can hit all monsters around and their pets. If the monsters are not controlled by a player.

If monster -> player
I can hit all players in the party, alliance and their pets.

If player -> player
I can hit all players in my party.

If monster -> monster
I can hit all monsters in my party.

*/
enum class FIND_TYPE : uint8
{
    NONE            = 0,
    PLAYER_PLAYER   = 1,
    MONSTER_MONSTER = 2,
    PLAYER_MONSTER  = 3,
    MONSTER_PLAYER  = 4
};

class CTargetFind
{
public:
    CTargetFind(CBattleEntity* PBattleEntity);

    void reset(); // remove all found targets

    // Main methods for finding targets
    void findSingleTarget(CBattleEntity* PTarget, uint8 findFlags, xi::TargetType targetFlags);
    void findWithinArea(CBattleEntity* PTarget, AOE_RADIUS radiusType, float radius, uint8 findFlags, xi::TargetType targetFlags);
    void findWithinCone(CBattleEntity* PTarget, float distance, float angle, uint8 findFlags, xi::TargetType targetFlags, uint8 aoeType = 4);

    // add all targets in contexts
    void addAllInZone(CBattleEntity* PTarget, bool withPet);
    void addAllInAlliance(CBattleEntity* PTarget, bool withPet);
    void addAllInParty(CBattleEntity* PTarget, bool withPet);
    void addAllInMobList(CBattleEntity* PTarget, bool withPet);
    void addAllInEnmityList();
    void addAllInRange(CBattleEntity* PTarget, float radius, xi::Allegiance allegiance);
    void addEntity(CBattleEntity* PTarget, bool withPet);

    // drop targets that differ from PTarget in being player controlled
    void keepMatchingControl(CBattleEntity* PTarget);

    // helpers
    auto isMobOwner(CBattleEntity* PTarget) -> bool;
    auto findMaster(CBattleEntity* PTarget) -> CBattleEntity*;
    auto validEntity(CBattleEntity* PTarget) -> bool;
    auto checkIsPlayer(CBattleEntity* PTarget) -> bool;

    auto isWithinArea(position_t* pos) -> bool;
    auto isWithinCone(position_t* pos) -> bool;
    auto isWithinRange(position_t* pos, float range) -> bool;

    auto getValidTarget(uint16 actionTargetID, xi::TargetType validTargetFlags) const -> CBattleEntity*;
    auto getValidTarget(CBattleEntity* PTarget, xi::TargetType validTargetFlags) const -> CBattleEntity*;

    std::vector<CBattleEntity*> m_targets; // contains all found entities

protected:
    bool        isPlayer; // is this from a player?
    float       m_radius;
    position_t* m_PRadiusAround;

    CBattleEntity* m_PBattleEntity; // user

    CBattleEntity* m_PMasterTarget; // mater of target
    CBattleEntity* m_PTarget;       // first target

    xi::ZoneId     m_zone;
    FIND_TYPE      m_findType;
    uint8          m_findFlags;   // what to search for
    xi::TargetType m_targetFlags; // targetflags to reject potentially bad targets

    // conal vars
    bool        m_conal;
    float       m_scalar;
    position_t* m_APoint;
    position_t  m_BPoint;
    position_t  m_CPoint;

    // For self-centered AoEs (radiusType == AOE_RADIUS::ATTACKER)
    bool m_selfCenteredAoE;
};
