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

#include "aman.h"
#include "data/enums/mog_house.h"
#include "data/enums/mount.h"
#include "data/enums/nation.h"
#include "data/enums/title.h"
#include "enums/char_persist.h"
#include "event_info.h"
#include "gmcall_container.h"
#include "inventory_sync_state.h"
#include "item_container.h"
#include "items/craft_state.h"
#include "items/transaction.h"
#include "moghouse_container.h"
#include "monstrosity.h"
#include <common/macros.h>

#include <common/cbasetypes.h>
#include <common/mmo.h>
#include <common/types/flat_hash_map.h>
#include <common/xi.h>

#include <common/types/hash_map.h>
#include <common/types/maybe.h>

#include <array>
#include <deque>
#include <list>
#include <memory>
#include <span>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "persist_batch.h"

#include "ai/states/death_state.h"
#include "battle_entity.h"
#include "data/enums/pet_id.h"
#include "data/enums/pet_type.h"
#include "linkshell.h"
#include "maze.h"
#include "packets/c2s/rate_limiter.h"

#include <map/entities/types/automaton_info.h>

#define MAX_QUESTAREA    11
#define MAX_QUESTID      256
#define MAX_MISSIONAREA  15
#define MAX_MISSIONID    851
#define MAX_ABYSSEAZONES 9

class CItemWeapon;
class CTrustEntity;
class PlayerTradeTransaction;
struct fishresponse_t;
class CTreasurePool;

struct jobs_t
{
    uint32 unlocked;         // a bit field of the jobs unlocked. The bit indices are stored inside of of the JOBTYPE enumeration
    uint8  job[MAX_JOBTYPE]; // the current levels of each of the jobs from above
    uint16 exp[MAX_JOBTYPE]; // the experience points for each of the jobs above
    uint8  genkai;           // the maximum genkai level achieved
};

// Jeuno and Selbina/Rabao fame are derived
struct Fame
{
    uint16 Sandoria;
    uint16 Bastok;
    uint16 Windurst;
    uint16 Norg;
    uint16 AbysseaKonschtat;
    uint16 AbysseaTahrongi;
    uint16 AbysseaLaTheine;
    uint16 AbysseaMisareaux;
    uint16 AbysseaVunkerl;
    uint16 AbysseaAttohwa;
    uint16 AbysseaAltepa;
    uint16 AbysseaGrauberg;
    uint16 AbysseaUleguerand;
    uint16 Adoulin;
};

inline constexpr std::size_t kTitleListSize = std::to_underlying(xi::data::EnumTraits<xi::Title>::kEntries.back().second) / 8 + 1;

struct profile_t
{
    xi::Nation nation{}; // Your Nation Allegiance.

    // Moghouse data (bit-packed)
    // 0x0001: SANDORIA exit quest flag
    // 0x0002: BASTOK exit quest flag
    // 0x0004: WINDURST exit quest flag
    // 0x0008: JEUNO exit quest flag
    // 0x0010: WEST_AHT_URHGAN exit quest flag
    // 0x0020: Unlocked Moghouse2F flag
    // 0x0040: Moghouse 2F tracker flag (0: default, 1: using 2F)
    // 0x0080: This bit and the next track which 2F decoration style is being used (0: SANDORIA, 1: BASTOK, 2: WINDURST, 3: PATIO)
    // 0x0100: ^ As above
    uint16 mhflag{};

    xi::Title  title{};
    Fame       fame{};
    uint8      rank[3]{}; // RANK in three kingdoms
    uint16     rankpoints{};
    location_t home_point;
    uint8      campaign_allegiance{};
    uint8      unity_leader{};
};

struct capacityChain_t
{
    uint16            chainNumber{};
    timer::time_point chainTime;
};

struct expChain_t
{
    uint16            chainNumber{};
    timer::time_point chainTime;
};

struct telepoint_t
{
    uint32 access[4];
    int32  menu[10];
};

struct waypoint_t
{
    uint32 access[2];
    bool   confirmation;
};

struct teleport_t
{
    uint32      outpostSandy;
    uint32      outpostBastok;
    uint32      outpostWindy;
    uint32      runicPortal;
    uint32      pastMaw;
    uint32      campaignSandy;
    uint32      campaignBastok;
    uint32      campaignWindy;
    telepoint_t homepoint;
    telepoint_t survival;
    uint8       abysseaConflux[MAX_ABYSSEAZONES];
    waypoint_t  waypoints;
    uint32      eschanPortal;
};

struct PetInfo_t
{
    bool              respawnPet{};  // Used for spawning pet on zone
    timer::time_point jugSpawnTime;  // Keeps track of original spawn time
    timer::duration   jugDuration{}; // Duration a jug pet should last after its original spawn time
    xi::PetId         petID{};
    xi::PetType       petType{};  // Type of pet being transferred
    uint8             petLevel{}; // Level the pet was spawned with
    int16             petHP{};
    int16             petMP{};
    float             petTP{};
};

struct AuctionHistory_t
{
    uint16 itemid;
    uint8  stack;
    uint32 price;
    uint8  status; // e.g. if sold/not sold/on market
};

struct UnlockedAttachments_t
{
    uint8  heads;
    uint8  frames;
    uint32 attachments[8];
};

// Chocobo raising state that outlives any one chocobo. Stored as a blob in char_pet.chocobo_user_data.
struct ChocoboUserData_t
{
    uint32 fieldChocobo; // ChocoboCustomProperties of the registered chocobo, 0 when none
    uint32 flags;
    uint16 chocobosRaised;
    uint8  registeredAbility1;
    uint8  registeredAbility2;
    uint8  registeredStrength;
    uint8  registeredEndurance;
    uint8  registeredDiscernment;
    uint8  registeredReceptivity;
    uint8  registeredWeather;
    uint8  silksSpeedBonus; // Speed added while Purple Race Silks are worn
    uint8  reserved[14];
};

// Saved as raw bytes; a new field must go in reserved or every stored blob loads shifted.
static_assert(sizeof(ChocoboUserData_t) == 32);

struct GearSetMod_t
{
    uint8   setId;
    xi::Mod modId;
    uint16  modValue;
};

enum CHAR_HISTORY
{
    ENEMIES_DEFEATED = 0,
    TIMES_KNOCKED_OUT,
    MH_ENTRANCES,
    JOINED_PARTIES,
    JOINED_ALLIANCES,
    SPELLS_CAST,
    ABILITIES_USED,
    WS_USED,
    ITEMS_USED,
    CHATS_SENT,
    NPC_INTERACTIONS,
    BATTLES_FOUGHT,
    GM_CALLS,
    DISTANCE_TRAVELLED,
};

struct CharHistory_t
{
    uint32 enemiesDefeated   = 0;
    uint32 timesKnockedOut   = 0;
    uint32 mhEntrances       = 0;
    uint32 joinedParties     = 0;
    uint32 joinedAlliances   = 0;
    uint32 spellsCast        = 0;
    uint32 abilitiesUsed     = 0;
    uint32 wsUsed            = 0;
    uint32 itemsUsed         = 0;
    uint32 chatsSent         = 0;
    uint32 npcInteractions   = 0;
    uint32 battlesFought     = 0;
    uint32 gmCalls           = 0;
    uint32 distanceTravelled = 0;
};

enum CHAR_SUBSTATE
{
    SUBSTATE_NONE = 0,
    SUBSTATE_IN_CS,
    SUBSTATE_LAST,
};

enum class PartyKind : uint8_t;

struct PendingInvite
{
    EntityId  entity{};
    PartyKind kind{};

    void clean()
    {
        *this = {};
    }
};

struct PendingTrade
{
    EntityId          entity{};
    timer::time_point invitedAt{};
    bool              initiator{};

    void clean()
    {
        *this = {};
    }
};

enum class WarpRequest : uint8
{
    None      = 0,
    Warp      = 1, // Warp carrying existing state
    HomePoint = 2, // Warp but revive
};

enum class CharRace : uint8
{
    HumeMale       = 1,
    HumeFemale     = 2,
    ElvaanMale     = 3,
    ElvaanFemale   = 4,
    TarutaruMale   = 5,
    TarutaruFemale = 6,
    Mithra         = 7,
    Galka          = 8,
};

enum class CharSize : uint8
{
    Small  = 0,
    Medium = 1,
    Large  = 2,
};

enum class CharFace : uint8
{
    Face1A = 0,
    Face1B = 1,
    Face2A = 2,
    Face2B = 3,
    Face3A = 4,
    Face3B = 5,
    Face4A = 6,
    Face4B = 7,
    Face5A = 8,
    Face5B = 9,
    Face6A = 10,
    Face6B = 11,
    Face7A = 12,
    Face7B = 13,
    Face8A = 14,
    Face8B = 15,
};

class CBasicPacket;
class CLinkshell;
class CUnityChat;
class CJobPoints;
class CMeritPoints;
class CCharRecastContainer;
class CLatentEffectContainer;
class CTradeContainer;
class ConflictEntry;
class CItemContainer;
class CUContainer;
class CItemEquipment;
class CAbilityState;
class CRangeState;
class CItemState;
class CItemUsable;

using SpawnIDList_t = FlatHashMap<uint32, CBaseEntity*>;
using BazaarList_t  = std::vector<EntityId>;

struct ItemLocation
{
    xi::Container Container{};
    uint8         Slot{};
};

constexpr uint8 EquipSlotCount = 18;

class CCharEntity final : public CBattleEntity
{
public:
    uint32 accid{}; // Account ID associated with the character.

    MapSession* PSession = nullptr;

    jobs_t     jobs{}; // Available Character jobs
    keyitems_t keys{}; // Table key objects

    EventPrep*            eventPreparation = nullptr; // Information about a potential upcoming event
    EventInfo*            currentEvent     = nullptr; // The currently ongoing event playing for the player
    std::list<EventInfo*> eventQueue;                 // The queued events to play for the player
    bool                  inSequence{};               // True if the player is locked in a NPC sequence
    bool                  gotMessage{};               // Used to let the interaction framework know that a message outside of it was triggered.

    skills_t RealSkills{}; // The structure of all the real skills of the character, with an accuracy of 0.1 and not limited by the level

    uint8 visibleGmLevel;        // See GmLevel of flags0_t
    bool  wallhackEnabled;       // GM walk through walls
    bool  isFrozenFlagged;       // Player Freeze flag.
    bool  isSettingBazaarPrices; // Is setting bazaar prices (temporarily hide bazaar)
    bool  isLinkDead;            // Player is d/cing

    SAVE_CONF playerConfig{}; // Various settings such as chat filter, display head flag, new adventurer, autotarget, etc.

    earth_time::time_point lastOnline{}; // UTC time of the last time char zoned or logged out

    auto isNewPlayer() const -> bool;          // Checks if new player bit is unset.
    auto isSeekingParty() const -> bool;       // is seeking party or not
    auto isAnon() const -> bool;               // is /anon
    auto isAway() const -> bool;               // is /away (tells will not go through)
    auto hasAutoTargetEnabled() const -> bool; // has autotarget enabled
    auto isCrafting() const -> bool;           // is currently synthesizing
    auto isFishing() const -> bool;            // is currently fishing
    auto isJailed() const -> bool;             // non-GM in Mordion Gaol

    profile_t       profile{};
    capacityChain_t capacityChain{};
    expChain_t      expChain{};
    search_t        search{};              // Data and comment displayed in the search box
    bazaar_t        bazaar{};              // All the data you need to run bazaar
    uint16          m_EquipFlag{};         // Current events handled by the equipment
    uint16          m_EquipBlock{};        // Locked equipment slots
    uint16          m_StatsDebilitation{}; // Debilitation arrows
    uint16          styleItems[16]{};      // Item IDs for items that are style locked.

    auto bindEquip(uint8 equipSlot, CItem* item) -> bool;
    void clearEquip(uint8 equipSlot);
    auto equipLocation(uint8 equipSlot) const -> Maybe<ItemLocation>;

    uint8            m_ZonesVisitedList[38]{};      // List of zones visited by the character
    xi::bitset<1024> m_SpellList{};                 // List of learned spells
    uint8            m_TitleList[kTitleListSize]{}; // List of obtained titles
    uint8            m_Abilities[64]{};             // List of current abilities
    uint8            m_LearnedAbilities[49]{};      // Learnable abilities (corsair rolls)
    xi::bitset<128>  m_LearnedWeaponskills{};       // Learnable Weaponskills
    uint8            m_TraitList[18]{};             // List of active job traits in the form of a bit mask
    uint8            m_PetCommands[64]{};
    uint8            m_WeaponSkills[32]{};
    questlog_t       m_questLog[MAX_QUESTAREA]{};     // Quest List
    missionlog_t     m_missionLog[MAX_MISSIONAREA]{}; // Mission list
    eminencelog_t    m_eminenceLog{};                 // Record of Eminence log
    eminencecache_t  m_eminenceCache{};               // Caching data for Eminence lookups
    assaultlog_t     m_assaultLog{};                  // Assault mission list
    campaignlog_t    m_campaignLog{};                 // Campaign mission list
    PetInfo_t        petZoningInfo{};                 // Used to repawn dragoons pets ect on zone

    void setPetZoningInfo();                            // Set pet zoning info (when zoning and logging out)
    void resetPetZoningInfo();                          // Reset pet zoning info (when changing job ect)
    auto shouldPetPersistThroughZoning() const -> bool; // If true, zoning should not cause a currently active pet to despawn

    std::array<uint8, 20> m_SetBlueSpells{}; // The 0x200 offsetted blue magic spell IDs which the user has set. (1 byte per spell)

    ChocoboUserData_t m_chocoboUserData{};
    xi::Mount         m_mountId{}; // Do not reset to 0. Only update when the mount changes.
    uint32            m_claimedDeeds[5]{};
    uint32            m_uniqueEvents[5]{};

    // Store a copy of calculated stats to use when automaton is deactivated for the job info packet (automaton menu)
    AutomatonInfo automatonInfo_{};

    auto getAutomatonAttachment(uint8 slotid) const -> uint8;
    auto hasAutomatonAttachment(uint8 attachment) const -> bool;

    auto getAutomatonElementMax(uint8 element) const -> uint8;
    auto getAutomatonElementCapacity(uint8 element) const -> uint8;

    auto getAutomatonFrame() const -> xi::AutomatonFrame;
    auto getAutomatonHead() const -> xi::AutomatonHead;

    void setAutomatonFrame(xi::AutomatonFrame frame);
    void setAutomatonHead(xi::AutomatonHead head);

    void setAutomatonAttachment(uint8 slotid, uint8 id);

    void setAutomatonElementMax(uint8 element, uint8 max);
    void addAutomatonElementCapacity(uint8 element, int8 value);
    void setAutomatonElementalCapacityBonus(uint8 bonus);

    UnlockedAttachments_t m_unlockedAttachments{}; // Unlocked Automaton Attachments (1 bit per attachment)

    std::vector<CTrustEntity*> PTrusts; // Active trusts

    template <typename F, typename... Args>
    void ForPartyWithTrusts(const F& func, Args&&... args)
    {
        if (PParty)
        {
            for (auto* PMember : PParty->members)
            {
                func(PMember, std::forward<Args>(args)...);
            }
            for (auto* PMember : PParty->members)
            {
                if (auto* PCharMember = dynamic_cast<CCharEntity*>(PMember))
                {
                    for (auto* PTrust : PCharMember->PTrusts)
                    {
                        func(PTrust, std::forward<Args>(args)...);
                    }
                }
            }
        }
        else
        {
            func(this, std::forward<Args>(args)...);
            for (auto PTrust : this->PTrusts)
            {
                func(PTrust, std::forward<Args>(args)...);
            }
        }
    }

    template <typename F, typename... Args>
    void ForLinkshell(const uint8 slot, F func, Args&&... args)
    {
        const auto* PLinkshell = (slot == 1) ? this->PLinkshell1 : this->PLinkshell2;
        if (PLinkshell != nullptr)
        {
            for (auto* PMember : PLinkshell->members)
            {
                func(PMember, std::forward<Args>(args)...);
            }
        }
    }

    CBattleEntity* PClaimedMob = nullptr;

    // currency_t        m_currency;                 // conquest points, imperial standing points etc
    teleport_t teleport{}; // Outposts, Runic Portals, Homepoints, Survival Guides, Maws, etc.

    WarpRequest requestedWarp       = WarpRequest::None; // see WarpRequest. This will be processed after the player's tick to warp.
    bool        requestedZoneChange = false;             // used in CLueBaseEntity::setPos(). This will be processed after the player's tick to change zones.
    bool        arrivedByZoning     = false;             // set from char_stats.zoning by LoadChar, read by the 0x00A handler once the char is in its zone.

    auto GetGender() -> uint8;

    auto getPacketList() const -> const std::deque<std::unique_ptr<CBasicPacket>>&;
    void clearPacketList();

    template <typename T, typename... Args>
    void pushPacket(Args&&... args)
    {
        // TODO: This could hook into pooling of packet objects, etc.
        auto packet = std::make_unique<T>(std::forward<Args>(args)...);
        pushPacket(std::move(packet));
    }

    void pushPacket(std::unique_ptr<CBasicPacket>&&);                                   // Push packet to packet list
    void updateEntityPacket(CBaseEntity* PEntity, ENTITYUPDATE type, uint8 updatemask); // Push or update an entity update packet
    auto isPacketListEmpty() -> bool;
    auto popPacket() -> std::unique_ptr<CBasicPacket>; // Get first packet from PacketList
    auto getPacketCount() -> size_t;
    void erasePackets(uint8 num);               // Erase num elements from front of packet list
    void movePacketsToFront(std::size_t count); // Send the last count packets before the rest
    void erasePacketsOfType(std::span<const uint16> types);
    auto isPacketFiltered(std::unique_ptr<CBasicPacket>& packet) const -> bool;

    bool         pendingPositionUpdate;
    bool         sendServerStatus_ = false;
    Maybe<int32> servmesLastOffset_; // Last /servmes fragment offset we responded to

    void HandleErrorMessage(std::unique_ptr<CBasicPacket>&) override;

    CLinkshell*                   PLinkshell1;
    CLinkshell*                   PLinkshell2;
    CUnityChat*                   PUnityChat;
    CTreasurePool*                PTreasurePool;
    std::unique_ptr<CMeritPoints> PMeritPoints;
    std::unique_ptr<CJobPoints>   PJobPoints;
    bool                          MeritMode;

    CLatentEffectContainer* PLatentEffectContainer;
    bool                    retriggerLatents; // used to retrigger all latent effects if some event requires them to be retriggered

    EntityId guildShopNpc_{}; // Lua-driven guild shop NPC the PC last opened
    auto     getStorage(xi::Container locationId) const -> CItemContainer*;

    CTradeContainer* TradeContainer; // Container used specifically for trading.
    CTradeContainer* Container;      // Universal container for exchange, synthesis, store, etc.
    CUContainer*     UContainer;     // Container used for universal actions -- used for trading at least despite the dedicated trading container above

    ConflictEntry* conflictEntry = nullptr; // This player's entry in a Conflict (Ballista) match, owned by the match

    auto craftState() -> CCraftState&
    {
        return craftState_;
    }

    auto craftState() const -> const CCraftState&
    {
        return craftState_;
    }

    template <typename T>
    auto activeTransaction() const -> T*
    {
        for (const auto& transaction : transactions_)
        {
            if (auto* typed = dynamic_cast<T*>(transaction.get()); typed != nullptr && typed->isOpen())
            {
                return typed;
            }
        }
        return nullptr;
    }

    // Only one transaction of each type may be active at a time. Null on a refused start or a duplicate.
    template <typename T>
    auto addTransaction(std::unique_ptr<T> transaction) -> T*
    {
        if (!transaction)
        {
            ShowErrorFmt("CCharEntity::addTransaction: null transaction of type {}", typeid(T).name());
            return nullptr;
        }

        if (this->activeTransaction<T>())
        {
            ShowErrorFmt("CCharEntity::addTransaction: a transaction of type {} is already active", typeid(T).name());
            return nullptr;
        }

        this->transactions_.push_back(std::move(transaction));
        return static_cast<T*>(this->transactions_.back().get());
    }

    void removeTransaction(Transaction* transaction)
    {
        if (!transaction)
        {
            return;
        }

        std::erase_if(transactions_,
                      [transaction](const auto& slot)
                      {
                          return slot.get() == transaction;
                      });
    }

    // free slots of the location that open transactions keep counted as used
    auto heldSlots(xi::Container location) const -> uint8;

    void clearTransactions()
    {
        // emptied before the transactions are destroyed, since their rollback can read this list
        auto closing = std::exchange(transactions_, {});
        closing.clear();
    }

    // The transaction is owned by the initiator
    auto activePlayerTradeTransaction() const -> PlayerTradeTransaction*;

    // Only valid when both sides' TradePending agree
    auto tradePartner() const -> CCharEntity*;

    // TODO: All member instances of EntityID_t should be Maybe<EntityID_t> to allow for them not to be set,
    //     : instead of checking for entityId.id != 0, etc.
    // TODO: We don't want to replace this with just an ID, because in the future EntityID_t will be able to
    //     : disambiguate between entities who have been rebuilt (players, dynamic entities) and have the same ID.
    Maybe<EntityId> WideScanTarget;

    // NOTE: These are all keyed by id
    SpawnIDList_t SpawnPCList;    // list of visible characters
    SpawnIDList_t SpawnMOBList;   // list of visible monsters
    SpawnIDList_t SpawnPETList;   // list of visible pets
    SpawnIDList_t SpawnTRUSTList; // list of visible trust
    SpawnIDList_t SpawnNPCList;   // list of visible npcs

    void SetName(const std::string& name); // set the name of character, limited to 15 characters

    PendingTrade  TradePending{};    // Set on both sides by a trade request
    PendingInvite InvitePending{};   // Set on the invitee by a party invite
    EntityId      BazaarID{};        // Pointer to the bazaar we are browsing.
    BazaarList_t  BazaarCustomers{}; // Array holding the IDs of the current customers

    std::unique_ptr<monstrosity::MonstrosityData_t> m_PMonstrosity;

    uint8             m_LevelRestriction; // Character level limit
    uint16            m_Costume;
    uint16            m_Costume2;
    timer::time_point m_AHHistoryTimestamp;
    timer::time_point m_DeathTimestamp;
    timer::time_point m_deathSyncTime{}; // Timer used for sending an update packet at a regular interval while the character is dead

    uint8      m_hasTractor;        // checks if player has tractor already
    uint8      m_hasRaise;          // checks if player has raise already
    uint8      m_weaknessLvl;       // tracks if the player was previously weakend
    bool       m_hasArise;          // checks if the white magic spell arise was cast on the player and a re-raise effect should be applied
    position_t m_StartActionPos{};  // action start position (item use, shooting start, tractor position)
    position_t m_ActionOffsetPos{}; // action offset position from the action packet(currently only used for repositioning of luopans)

    location_t m_previousLocation{};
    float      m_lastMoveDistance{};

    uint32 m_PrevZonelineID; // The ID of the previous zoneline the player went through.

    timer::duration   m_PlayTime;
    timer::time_point m_SaveTime;

    timer::time_point m_LeaderCreatedPartyTime{}; // Time that a party member joined and this player was leader.

    auto aman() -> CAMANContainer&;

    uint8 m_GMlevel{};    // Level of the GM flag assigned to this character
    bool  m_isGMHidden{}; // GM Hidden flag to prevent player updates from being processed.

    bool   m_jobMasterDisplay; // Job Master Stars display
    uint32 m_moghouseID;
    uint16 m_moghancementID;

    auto inMogHouse(xi::MogHouse kind = xi::MogHouse::Any) const -> bool;
    auto moghouse() -> MogHouseContainer&;
    auto moghouse() const -> const MogHouseContainer&;

    auto gmCallContainer() -> GMCallContainer&;
    auto lastProposalCloseTime() const -> timer::time_point;
    void setLastProposalCloseTime(timer::time_point t);

    auto maze() -> maze_t&;

    CharHistory_t m_charHistory{};

    auto getShieldSize() const -> int8;
    auto getShieldDefense() const -> int16;
    auto hasBazaar() const -> bool;

    auto getStyleLocked() const -> bool;
    void setStyleLocked(bool isStyleLocked);
    auto getBlockingAid() const -> bool;
    void setBlockingAid(bool isBlockingAid);

    bool              m_EffectsChanged;
    timer::time_point m_LastSynthTime{};
    timer::time_point m_LastRangedAttackTime{};

    void flushEquipChanges();
    void resyncEquipment();
    auto inventorySyncState() -> InventorySyncState&;

    CHAR_SUBSTATE m_Substate;

    auto addTP(int16 tp) -> int16 override;
    auto addHP(int32 hp) -> int32 override;
    auto addMP(int32 mp) -> int32 override;

    std::vector<GearSetMod_t>     m_GearSetMods; // The list of gear set mods currently applied to the character.
    std::vector<AuctionHistory_t> m_ah_history;  // AH history list (in the future consider using UContainer)

    HashMap<uint16, PacketRateLimitState> m_PacketRateLimits;
    uint16                                m_LastPacketType{};

    void SetPlayTime(timer::duration playTime);                  // Set playtime
    auto GetPlayTime(bool needUpdate = true) -> timer::duration; // Get playtime

    auto getEquip(SLOTTYPE slot) const -> CItemEquipment*;
    auto getLinkshell(SLOTTYPE slot) const -> CItemLinkshell*;

    bool requestedInfoSync = false;

    fishresponse_t* hookedFish;   // Currently hooked fish/item/monster
    uint32          nextFishTime; // When char is allowed to fish again
    uint32          lastCastTime; // When char last cast their rod
    uint32          fishingToken; // To track fishing process
    uint8           hookDelay;    // How long it takes to hook a fish

    void ReloadPartyInc();
    void ReloadPartyDec();
    auto ReloadParty() const -> bool;
    void ClearTrusts();
    void RemoveTrust(CTrustEntity*);

    auto persist() const -> CharPersist;
    void setPersist(CharPersist toPersist);
    void clearPersist(CharPersist toPersist);
    void takeCharVarChanges(std::vector<CharVarChange>& out);

    auto Tick(timer::time_point) -> Task<void> override;
    void PostTick() override;

    void addTrait(CTrait*) override;
    void delTrait(CTrait*) override;

    auto ValidTarget(CBattleEntity* PInitiator, xi::TargetType targetFlags) -> bool override;
    auto CanUseSpell(CSpell*) -> bool override;
    auto IsMobOwner(CBattleEntity* PTarget) -> bool;

    void Die() override;
    void Die(timer::duration _duration, DeathParams params = {});
    void Raise();

    auto nextDeath() const -> const Maybe<DeathParams>&;
    void setNextDeath(Maybe<DeathParams> params);

    static constexpr timer::duration death_duration         = 60min;
    static constexpr timer::duration death_update_frequency = 16s;

    void SetDeathTime(timer::time_point timestamp);
    auto GetTimeSinceDeath() const -> timer::duration;
    auto GetTimeUntilDeathHomepoint() const -> timer::duration;

    auto GetTimeCreated() -> earth_time::time_point;

    auto getHighestJobLevel() -> uint8;

    auto isInTriggerArea(uint32 triggerAreaId) -> bool;
    void onTriggerAreaEnter(uint32 tiggerAreaId);
    void onTriggerAreaLeave(uint32 triggerAreaId);
    void clearTriggerAreas();

    auto isInEvent() const -> bool;
    auto isNpcLocked() const -> bool;
    void queueEvent(EventInfo* eventToQueue);
    void endCurrentEvent();
    void tryStartNextEvent();
    void skipEvent();
    void setLocked(bool locked);

    void UpdateMoghancement();
    auto hasMoghancement(uint16 moghancementID) const -> bool;
    void SetMoghancement(uint16 moghancementID);

    /* State callbacks */
    auto CanAttack(CBattleEntity* PTarget, std::unique_ptr<CBasicPacket>& errMsg) -> bool override;
    auto OnAttack(CBattleEntity* PTarget, action_t& action) -> bool override;
    auto OnAttackError(CAttackState&) -> bool override;
    auto IsValidTarget(uint16 targid, xi::TargetType validTargetFlags, std::unique_ptr<CBasicPacket>& errMsg) -> CBattleEntity* override;
    auto IsValidTarget(EntityId target, xi::TargetType validTargetFlags, std::unique_ptr<CBasicPacket>& errMsg) -> CBattleEntity* override;
    void OnChangeTarget(CBattleEntity* PNewTarget) override;
    void OnEngage(CAttackState&) override;
    void OnDisengage(CAttackState&) override;
    void OnCastFinished(CMagicState&, action_t&) override;
    void OnCastInterrupted(CMagicState&, action_t&, xi::MsgBasic msg, bool blockedCast) override;
    void OnWeaponSkillFinished(CWeaponSkillState&, action_t&) override;
    void OnAbility(CAbilityState&, action_t&) override;
    void OnDeathTimer() override;
    void OnRaise() override;

    auto OnItemFinish(CItemState&, action_t&) -> bool;

    auto getCharVar(const std::string& varName) const -> int32;
    auto getCharVarsWithPrefix(const std::string& prefix) -> std::vector<std::pair<std::string, int32>>;
    auto getCharVarsWithSuffix(const std::string& prefix) -> std::vector<std::pair<std::string, int32>>;
    void setCharVar(const std::string& varName, int32 value, uint32 expiry = 0);
    void setVolatileCharVar(const std::string& varName, int32 value, uint32 expiry = 0);
    void updateCharVarCache(const std::string& varName, int32 value, uint32 expiry = 0);
    void removeFromCharVarCache(const std::string& varName);

    void clearCharVarsWithPrefix(const std::string& prefix);

    bool m_Locked{};     // Is the player locked in a cutscene
    bool m_isPCHidden{}; // Is the player currently hidden from other players

    // Starts a synth with skillType X
    auto startSynth(xi::SkillType synthSkill) -> bool;

    CCharEntity();
    ~CCharEntity() override;

    DISALLOW_COPY_AND_MOVE(CCharEntity);

protected:
    void changeMoghancement(uint16 moghancementID, bool isAdding);

private:
    auto applyTargetRestrictions(CBaseEntity* PResolved, xi::TargetType validTargetFlags, std::unique_ptr<CBasicPacket>& errMsg) -> CBattleEntity*;

    Maybe<DeathParams> nextDeath_;

    CCraftState                               craftState_{};
    std::vector<std::unique_ptr<Transaction>> transactions_;

    maze_t maze_{};

    std::array<CItem*, EquipSlotCount> equipped_{};

    // Lazily initialized AMAN data
    Maybe<CAMANContainer> m_AMAN;
    GMCallContainer       gmCallContainer_;
    timer::time_point     lastProposalCloseTime_{}; // Time last /nominate closed
    MogHouseContainer     moghouse_{ *this };

    std::unique_ptr<CItemContainer> m_Inventory;
    std::unique_ptr<CItemContainer> m_Mogsafe;
    std::unique_ptr<CItemContainer> m_Storage;
    std::unique_ptr<CItemContainer> m_Tempitems;
    std::unique_ptr<CItemContainer> m_Moglocker;
    std::unique_ptr<CItemContainer> m_Mogsatchel;
    std::unique_ptr<CItemContainer> m_Mogsack;
    std::unique_ptr<CItemContainer> m_Mogcase;
    std::unique_ptr<CItemContainer> m_Wardrobe;
    std::unique_ptr<CItemContainer> m_Mogsafe2;
    std::unique_ptr<CItemContainer> m_Wardrobe2;
    std::unique_ptr<CItemContainer> m_Wardrobe3;
    std::unique_ptr<CItemContainer> m_Wardrobe4;
    std::unique_ptr<CItemContainer> m_Wardrobe5;
    std::unique_ptr<CItemContainer> m_Wardrobe6;
    std::unique_ptr<CItemContainer> m_Wardrobe7;
    std::unique_ptr<CItemContainer> m_Wardrobe8;
    std::unique_ptr<CItemContainer> m_RecycleBin;

    bool m_isStyleLocked;
    bool m_isBlockingAid;
    bool m_reloadParty;

    InventorySyncState inventorySyncState_;

    mutable HashMap<std::string, std::pair<int32, uint32>> charVarCache;
    std::unordered_set<std::string>                        charVarChanges;
    std::unordered_set<uint32>                             charTriggerAreaIDs; // Holds any TriggerArea IDs that the player is currently within the bounds of

    CharPersist persist_{};

    // TODO: Don't use raw ptrs for this, but don't duplicate whole packets with unique_ptr either.
    std::deque<std::unique_ptr<CBasicPacket>> PacketList;          // The list of packets to be sent to the character during the next network cycle
    HashMap<uint32, CBasicPacket*>            EntityUpdatePackets; // Keep track of entity update packets by ID, such that they can be updated
};
