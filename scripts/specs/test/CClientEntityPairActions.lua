---@meta

-- luacheck: ignore 241
---@class CClientEntityPairActions
local CClientEntityPairActions = {}

---Move character
---@param x number
---@param y number
---@param z number
---@param rot number?
---@return nil
function CClientEntityPairActions:move(x, y, z, rot)
end

---Cast a spell on a target
---@param target CBaseEntity Target entity
---@param spellId xi.magic.spell Spell ID constant (e.g., xi.magic.spell.CURE)
---@return nil
function CClientEntityPairActions:useSpell(target, spellId)
end

---Populate the player's BLU spell page from a list of spell IDs
---@param spellIds xi.magic.spell[] List of BLU spell IDs to set
---@return nil
function CClientEntityPairActions:setBlueSpells(spellIds)
end

---Use a weaponskill on a target
---@param target CBaseEntity Target entity
---@param wsId xi.weaponskill Weaponskill ID
---@return nil
function CClientEntityPairActions:useWeaponskill(target, wsId)
end

---Use a job ability on a target
---@param target CBaseEntity Target entity
---@param abilityId xi.jobAbility Ability ID constant (e.g., xi.jobAbility.PROVOKE)
---@return nil
function CClientEntityPairActions:useAbility(target, abilityId)
end

---Use a Monstrosity TP move on a target
---@param target CBaseEntity Target entity
---@param datSkillId integer Client-facing DAT skill id (e.g. 343 for Fireball)
---@return nil
function CClientEntityPairActions:useMonsterSkill(target, datSkillId)
end

---Change the current target
---@param target CBaseEntity New target entity
---@return nil
function CClientEntityPairActions:changeTarget(target)
end

---Ask the server for an entity by its id
---@param target CBaseEntity
---@return nil
function CClientEntityPairActions:requestEntity(target)
end

---Perform a ranged attack on a target
---@param target CBaseEntity Target entity
---@return nil
function CClientEntityPairActions:rangedAttack(target)
end

---Use an item on a target
---@param target CBaseEntity Target entity
---@param slotId integer Inventory slot ID
---@param storageId? xi.inv Storage location (defaults to inventory)
---@return nil
function CClientEntityPairActions:useItem(target, slotId, storageId)
end

---Trigger/interact with a target entity
---@param target CBaseEntity Target entity (usually NPC)
---@param expectedEvent? ExpectedEvent Expected event configuration
---@return nil
function CClientEntityPairActions:trigger(target, expectedEvent)
end

---Invite a player to party
---@param player CBaseEntity Player to invite
---@return nil
function CClientEntityPairActions:inviteToParty(player)
end

---Form an alliance with another party
---@param player CBaseEntity Player from the other party
---@return nil
function CClientEntityPairActions:formAlliance(player)
end

---Accept a pending party invite
---@return nil
function CClientEntityPairActions:acceptPartyInvite()
end

---Leave the current party
---@return nil
function CClientEntityPairActions:leaveParty()
end

---Request to join a player's party
---@param player CBaseEntity Player to send the request to
---@return nil
function CClientEntityPairActions:requestParty(player)
end

---Withdraw a request to join a player's party
---@param player CBaseEntity Player the request was sent to
---@return nil
function CClientEntityPairActions:cancelPartyRequest(player)
end

---Toggle the accepting party requests flag
---@param enabled boolean
---@return nil
function CClientEntityPairActions:setAcceptingRequests(enabled)
end

---Toggle the seeking party flag
---@param enabled boolean
---@return nil
function CClientEntityPairActions:setSeekingParty(enabled)
end

---Add a player to the blacklist
---@param player CBaseEntity Player to blacklist
---@return nil
function CClientEntityPairActions:blacklistAdd(player)
end

---Level sync the party to a member (caller must be party leader)
---@param player CBaseEntity Party member to sync to
---@return nil
function CClientEntityPairActions:setLevelSync(player)
end

---@class TradeItem
---@field itemId xi.item Item ID
---@field quantity? integer Quantity (default: 1)

---Trade items to an NPC
---@param npcQuery string|integer|CBaseEntity NPC name, ID, or entity object
---@param items (xi.item|TradeItem)[] Array of item IDs or TradeItem tables
---@param expectedEvent? ExpectedEvent Expected event configuration
---@return nil
function CClientEntityPairActions:tradeNpc(npcQuery, items, expectedEvent)
end

---Request a trade with another player.
---@param target CBaseEntity Trade target
---@return nil
function CClientEntityPairActions:tradeRequest(target)
end

---Accept the incoming trade request.
---@return nil
function CClientEntityPairActions:tradeAccept()
end

---Place an item in a trade slot.
---@param tradeIndex integer Trade slot, 0..8
---@param invSlot integer Inventory slot of the source item
---@param itemId xi.item Item ID
---@param quantity integer Amount
---@return nil
function CClientEntityPairActions:tradeOffer(tradeIndex, invSlot, itemId, quantity)
end

---Clear a trade slot. The client repeats the item it is clearing, so pass what was staged.
---@param tradeIndex integer Trade slot, 0..8
---@param invSlot integer Inventory slot of the staged item
---@param itemId xi.item Item ID
---@return nil
function CClientEntityPairActions:tradeClearSlot(tradeIndex, invSlot, itemId)
end

---Lock in this side's offer. Trade goes through once both sides lock.
---@return nil
function CClientEntityPairActions:tradeMake()
end

---Cancel the trade.
---@return nil
function CClientEntityPairActions:tradeCancel()
end

---@param invSlot integer
---@param price integer
---@return nil
function CClientEntityPairActions:bazaarPrice(invSlot, price)
end

---@param seller CClientEntityPair
---@return nil
function CClientEntityPairActions:bazaarOpen(seller)
end

---Set the player's search comment
---@param message string
---@param msgType? integer
---@return nil
function CClientEntityPairActions:setSearchMessage(message, msgType)
end

---Send 0x0C4 to equip, unequip or create a linkshell
---@param invSlot integer
---@param lsNum integer 1 or 2
---@param active boolean
---@param name? string Only used when creating
---@return nil
function CClientEntityPairActions:linkshellActive(invSlot, lsNum, active, name)
end

---@param sellerInvSlot integer
---@param quantity integer
---@return nil
function CClientEntityPairActions:bazaarBuy(sellerInvSlot, quantity)
end

---Accept raise prompt
---@return nil
function CClientEntityPairActions:acceptRaise()
end

---Move to, face and engage entity.
---@param mob CBaseEntity Monster to engage
---@return nil
function CClientEntityPairActions:engage(mob)
end

---Perform a skillchain sequence on a target
---@param target CBaseEntity Target entity
---@param ... xi.weaponskill Weaponskill IDs to chain (requires at least 2)
---@return nil
function CClientEntityPairActions:skillchain(target, ...)
end

---Buy an item from a guild shop
---@param itemId xi.item Item ID
---@param quantity integer Amount to buy
---@return nil
function CClientEntityPairActions:guildBuy(itemId, quantity)
end

---Sell an item to a guild shop
---@param itemId xi.item Item ID
---@param quantity integer Amount to sell
---@return nil
function CClientEntityPairActions:guildSell(itemId, quantity)
end

---@class GuildListEntry
---@field count integer Current stock
---@field max integer Max stock
---@field price integer Buy or sell price

---Request a guild shop's buy list and return it decoded
---@nodiscard
---@return table<integer, GuildListEntry> list Entries keyed by item ID
function CClientEntityPairActions:guildBuyList()
end

---Request a guild shop's sell list and return it decoded
---@nodiscard
---@return table<integer, GuildListEntry> list Entries keyed by item ID
function CClientEntityPairActions:guildSellList()
end

---@class RecipeDetails
---@field itemId integer? Item it makes, 0 if there is no such recipe, nil if the server did not answer
---@field crystal integer? Crystal it uses
---@field keyItem integer? Key item it needs, or 0
---@field ingredients table<integer, integer> Quantities keyed by item ID

---@class RecipeList
---@field items integer[] Item each recipe on the page makes
---@field nextItem integer First item of the next page, or 0

---Ask a guild for a random recipe near a level and return it decoded
---@nodiscard
---@param craftId integer 1 (Woodworking) to 8 (Cooking)
---@param level integer Skill level
---@return RecipeDetails recipe
function CClientEntityPairActions:recipeRandom(craftId, level)
end

---Request a page of 16 Amateur rank recipes and return it decoded
---@nodiscard
---@param craftId integer 1 (Woodworking) to 8 (Cooking)
---@param level integer Skill level
---@param offset integer Recipes to skip, a multiple of 16
---@return RecipeList page
function CClientEntityPairActions:recipeList(craftId, level, offset)
end

---Request one Amateur rank recipe by its place in the list and return it decoded
---@nodiscard
---@param craftId integer 1 (Woodworking) to 8 (Cooking)
---@param level integer Skill level
---@param index integer Place in the list, from 0
---@return RecipeDetails recipe
function CClientEntityPairActions:recipeDetails(craftId, level, index)
end

---List an inventory item on the auction house
---@param invSlot integer Inventory slot of the item
---@param price integer Asking price
---@param stack boolean Whether to sell a whole stack
---@return nil
function CClientEntityPairActions:auctionSell(invSlot, price, stack)
end

---Bid on an auction house item
---@param itemId xi.item Item ID
---@param price integer Bid
---@param stack boolean Whether to buy a whole stack
---@return nil
function CClientEntityPairActions:auctionBuy(itemId, price, stack)
end

---Open the incoming delivery box
---@return nil
function CClientEntityPairActions:deliveryBoxOpen()
end

---Pull the next delivery into a slot of the open incoming box. The server answers on the next tick, read it with packets:deliveries().
---@param boxSlot integer Box slot, from 0 to 7
---@return nil
function CClientEntityPairActions:deliveryBoxReceive(boxSlot)
end

---Buy from the currently open shop
---@param shopSlot integer Index into the shop's item list
---@param quantity integer Amount to buy
---@return nil
function CClientEntityPairActions:shopBuy(shopSlot, quantity)
end

---Move an item between containers or split a stack
---@param srcContainer xi.inv Source container
---@param srcSlot integer Source slot index
---@param dstContainer xi.inv Destination container
---@param quantity integer Quantity to move
---@param dstSlot? integer Destination slot (omit for first free)
---@return nil
function CClientEntityPairActions:moveItem(srcContainer, srcSlot, dstContainer, quantity, dstSlot)
end

---Sort a container, merging partial stacks
---@param container xi.inv Container to sort
---@return nil
function CClientEntityPairActions:sortContainer(container)
end

---Drop an item (sends to recycle bin if enabled)
---@param container xi.inv Source container
---@param slot integer Slot index
---@param quantity integer Quantity to drop
---@return nil
function CClientEntityPairActions:dropItem(container, slot, quantity)
end

---@class LockstyleItem
---@field itemId integer Item ID
---@field slot xi.slot Equipment slot

---Set lockstyle mode, optionally with item overrides
---@param mode integer Lockstyle mode (0=disable, 3=set, 4=enable)
---@param items? LockstyleItem[] Items to apply
---@return nil
function CClientEntityPairActions:setLockstyle(mode, items)
end

---@class EquipSetItem
---@field index integer Inventory slot within the container
---@field kind xi.slot Equipment slot to equip into
---@field container? xi.inv Source container (defaults to inventory)

---Send an equipset packet to equip a list of items, targeting a specific copy by slot
---@param entries EquipSetItem[] Items to equip
---@return nil
function CClientEntityPairActions:equipSet(entries)
end

---Send a job change packet (requires a mog house or a zone with the mog menu)
---@param mainJob xi.job Main job, 0 to leave unchanged
---@param subJob? xi.job Support job, 0 or nil to leave unchanged
---@return nil
function CClientEntityPairActions:changeJob(mainJob, subJob)
end

---Start a synthesis. Inventory slots are resolved automatically.
---@param crystal xi.item Crystal item ID
---@param ingredients xi.item[] Ingredient item IDs (1..8)
---@return nil
function CClientEntityPairActions:craft(crystal, ingredients)
end

---Sow a seed or feed a crystal to a gardening pot. Pot and add item must be in a mog safe.
---@param potContainer xi.inv Container holding the flowerpot
---@param potSlot integer Flowerpot slot index
---@param addContainer xi.inv Container holding the seed or crystal
---@param addSlot integer Seed or crystal slot index
---@return nil
---@param addItemNo integer? what the packet claims is being planted, defaults to the slot's item
function CClientEntityPairActions:plantAdd(potContainer, potSlot, addContainer, addSlot, addItemNo)
end

---Examine a plant; resets its wilt timer.
---@param potContainer xi.inv Container holding the flowerpot
---@param potSlot integer Flowerpot slot index
---@return nil
function CClientEntityPairActions:plantCheck(potContainer, potSlot)
end

---Harvest a mature plant; uproot clears the pot instead.
---@param potContainer xi.inv Container holding the flowerpot
---@param potSlot integer Flowerpot slot index
---@param uproot? boolean Uproot instead of harvesting (default false)
---@return nil
function CClientEntityPairActions:plantHarvest(potContainer, potSlot, uproot)
end

---Dry a plant so it stops growing and won't wilt.
---@param potContainer xi.inv Container holding the flowerpot
---@param potSlot integer Flowerpot slot index
---@return nil
function CClientEntityPairActions:plantDry(potContainer, potSlot)
end

---Install a furnishing on the 1st floor at grid cell (x, z), optionally stacked at elevation y.
---@param container xi.inv Container holding the furnishing
---@param slot integer Furnishing slot index
---@param x integer Grid x cell
---@param z integer Grid z cell
---@param y integer? Stacking elevation (parent height / 10)
---@return nil
function CClientEntityPairActions:placeFurniture(container, slot, x, z, y)
end

---Finish placing furniture; recomputes the active moghancement.
---@return nil
function CClientEntityPairActions:finishFurnishing()
end
