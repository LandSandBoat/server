# How to write an Instance

An instance is a private copy of a zone for one party. This page covers how to write one.

Nyzul Isle, Behind the Sluices, Salvage, Ambuscade, the Doomvoid and The Ashu Talif still have scripts of the old kind in `scripts/zones/<zone>/instances/`. Do not copy those.

- [How it fits together](#how-it-fits-together)
- [A complete example](#a-complete-example)
- [Entrances](#entrances)
- [Common tasks](#common-tasks)
- [Classes](#classes)
- [Testing](#testing)

## How it fits together

| File | Holds |
|---|---|
| `data/zones/<zone>/instances.yaml` | What the server needs to build it: mobs, NPCs, doors, time limit, and where players arrive and leave to |
| `data/zones/<zone>/mobs.yaml` | The mobs. Each needs a `template` and a place: `at`, `region`, `path` or `circuit` |
| `scripts/instances/<zone>/<name>.lua` | How it plays: the entrance, who may enter, and what happens inside |
| `scripts/globals/instance/classes/<class>/init.lua` | What the instances of a system share |

The framework handles the entrance, the time limit, wipes, their messages, and sending players out. A script only has what is special about its instance. One visit of a party is called a run.

A mistake in the YAML, such as a mob that does not exist, stops the server. After a mistake in a script, such as a step with a group that is not in the YAML, the server goes on. It logs a critical error, and nobody can enter that instance.

## A complete example

Light in the Darkness is a battle of a quest. The run is won when seven of the ten quadav are dead.

**1. The place.** `data/zones/ruhotz_silvermines/instances.yaml`

```yaml
instances:

  light_in_the_darkness:
    entrance:   pashhow_marshlands_s
    exit:       [-385.602, 21.970, 456.359, 0]
    time_limit: 30
    start:      [-22.500, 1.600, 40.000, 192]
    music:      250
    groups:
      quadav: [Sapphirine_Quadav, Sapphire_Quadav]
    npcs:
      - Volker
```

**2. The rest.** `scripts/instances/Ruhotz_Silvermines/light_in_the_darkness.lua`

```lua
local content = InstanceCrystalWar:new(
{
    entrance =
    {
        zone        = xi.zone.PASHHOW_MARSHLANDS_S,
        npc         = 'Corroded_Door',
        events      = { leader = 3, others = 4 },
        destination = 1,
        closed      = zones[xi.zone.PASHHOW_MARSHLANDS_S].text.NOTHING_OUT_OF_ORDINARY,
    },

    keyItem      = xi.keyItem.MINE_SHAFT_KEY,
    quest        = xi.quest.id.crystalWar.LIGHT_IN_THE_DARKNESS,
    requiredVars = { Prog = { 4, 7 } },
    exitEvents   = { win = 10000 },
})

content.steps =
{
    {
        name  = 'quadav',
        count = 7,
    },
}

return content
```

`InstanceCrystalWar` is the class of the Wings of the Goddess battles. It decides who may enter, and takes the key item. `requiredVars` has the values of the quest's variables at which a player still has to win this battle.

The step spawns the group with its name. It is done when seven are dead. As there is no next step, the run is won.

`!instance 93 light_in_the_darkness` starts it without going to the entrance.

## Entrances

An instance names the NPC that leads to it. A script of that NPC does not run, so delete it.

| Field of `entrance` | What it is |
|---|---|
| `zone`, `npc` | Where the NPC is, and its script name in that zone's `npcs.yaml` |
| `events` | The event of the `leader`, and the one of the `others` |
| `destination` | The position of the zone in the client's messages, from 0. Without it, 0 |
| `closed` | The message for a leader who can not enter any of its instances. Without it, `NOTHING_HAPPENS` of that zone |
| `type` | How the party gets in: `MENU` or `INSTANT` of `xi.instance.entranceType`. Without it, `MENU` |

Several instances can name the same NPC. One of them describes it, and the others need only `zone` and `npc`. The client then has a menu, and each instance says which option it is:

| Field of the instance | What it is |
|---|---|
| `menuOption` | Its option in the menu, 1 to 15. All assaults have option 1, as the orders say which one it is |
| `clientId` | For a client that answers with an id instead. It is in the low 12 bits of the option |

`eventParams(player)` returns more parameters of the entrance event, by position.

### Who may enter

Everyone in the party has to be allowed in. `needs` covers the plain cases:

| Field of `needs` | What it is |
|---|---|
| `keyItem` | Players lose it when they first enter |
| `leaderOnly` | `true` when only the leader needs the key item. They lose it once they can not back out any more |
| `level` | The level everyone needs |
| `players` | How many have to go in together |

`alliance = true` takes in the whole alliance.

For anything else, the script or the class has `canJoin(player)` for each player, and `canRegister(player)` for the leader. Without `needs` or `canJoin`, nobody gets in.

With `readTrade`, only a trade opens the instance. It returns the settings of the run when the items are right, and nil otherwise. The NPC keeps the items that `npcUtil.tradeHasExactly` confirms. For items the player keeps, look at them with `trade:getItem()` instead.

```lua
function content:readTrade(player, trade)
    if npcUtil.tradeHasExactly(trade, xi.item.LEGION_PASS) then
        return {}
    end
end
```

### Types of entrances

The type depends on the client's event, so look at what the entrance does on retail. Each type needs some messages in `IDs.lua` of the zone with the NPC. The log says which one is missing.

**MENU.** The leader picks an instance, and the event waits until the run is created. Assaults use this. Two fields are only for some clients:

| Field of `entrance` | What it is |
|---|---|
| `enterOption` | The option that the leader's event ends with when the party goes in. Without it, 4 |
| `readyParam` | For a client that asks for the result through event updates: the last parameter of the update that lets the party in. A client that waits for the registration packet (0x0BF) does not need it |

**INSTANT.** A trade opens it, and the party goes in at once. Every instance of this entrance needs `readTrade`. Legion uses this.

### Leaving

`exitEvents = { win = 10000, fail = 10000 }` has the events that play when the run is over. Players leave when their event ends, or at once when there is none. With `isCutscene = true`, the event locks them in place.

They arrive at the `exit` in the YAML, which every instance needs. `exit_zone` is for an exit in another zone than the entrance. `instance:setExitPos({ x, y, z, rotation })` changes the exit, such as after a win.

## Common tasks

### Spawn mobs

- `mobs` in the YAML spawn at the start. Those with the spawn type `scripted` in `mobs.yaml` wait for the script.
- `groups` spawn when a step begins, or when the script calls `self:spawnGroup(instance, name)`.

Both list script names. A name takes every mob with that name. To take only some, list their ids:

```yaml
    groups:
      rocks:
        - Brittle_Rock: [17035283, 17035285, 17035287, 17035289, 17035291]
```

Groups can share mobs. When a mob of the step before is needed again, it despawns first, which takes a few seconds. Mobs with a `respawn` in `mobs.yaml` come back until their group despawns.

### Go from wave to wave

Each step spawns mobs, and is done when all of them are dead. Then the next one begins. After the last one, the run is won.

```lua
content.steps =
{
    {
        name = 'yagudo',
    },

    {
        name   = 'boss',
        groups = { 'boss', 'guards' },
        delay  = 10,
    },
}
```

| Field | What it does |
|---|---|
| `name`, `groups` | The groups that spawn. `groups` can be empty when there is something else to wait for |
| `count` | This many have to be dead at the same time, not all of them |
| `keep` | `true` keeps the mobs of earlier steps, which have to die too. Without it, they despawn |
| `timeLimit` | The step is done after this many seconds, even with mobs alive |
| `delay` | It begins this many seconds after the one before |
| `warp` | Everyone is moved to this place in `content.warps` |
| `opens` | A list of doors that open |
| `waits` | `true` when the script begins the next step with `self:goToStep(instance, name)`, or ends the run |
| `exits` | For more than one way on. The script calls `self:takeExit(instance, key)` |

`onStep` and `onStepDone` run when a step begins and ends. In `onStep`, `self:setGoal(instance, goal)` changes what it takes to finish it. Mobs that do not have to die go in `mobs`.

When runs do not all have the same steps, `pickSteps(instance)` returns the steps of this run.

### Win or lose for another reason

Leave out `steps`, and call `instance:complete()` or `instance:fail()`. This counts the kills:

```lua
function content:onMobDefeated(instance, mob)
    instance:setProgress(instance:getProgress() + 1)
    if instance:getProgress() == 3 then
        instance:complete()
    end
end
```

`onTick(instance, elapsed)` runs once for every second since the first player arrived, for anything that takes time. `self:setTimeLeft(instance, seconds)` changes how long the run still has.

### Remember something

`instance:getData()` is a table for this run. Every hook gets it as its last argument:

```lua
function content:onMobDefeated(instance, mob, data)
    data.kills = (data.kills or 0) + 1
end
```

`self` is the same for every run, so do not change it in a hook.

### React when a player uses something

`onTrigger(instance, player, npc)` runs when someone uses an NPC or a door inside. The script of the NPC runs after it, unless the hook returns a number. What a player picks in an event goes to `onEventUpdate` and `onEventFinish`, and then to the script of the NPC, if it has these.

Mobs can only be used when they are on the side of the players.

### Move a mission on

The mission or quest does this in its own file, in the zone of the instance:

```lua
[xi.zone.NYZUL_ISLE] =
{
    onInstanceWin =
    {
        ['path_of_darkness'] = function(player, instance)
            player:setMissionStatus(mission.areaId, 2)
        end,
    },
},
```

It runs for everyone inside when the run is won, if the `check` of the section is true for them. `onInstanceEnter` runs when a player first goes in.

### Doors, positions and routes

A position is `{ x, y, z, rotation }`, and the rotation can be left out. `setPos`, `setSpawn`, `atPoint` and `checkDistance` take it as it is. `pathThrough` takes a list of them, with the flag `xi.path.flag.COORDS` or `PATROL`.

- The doors in the YAML stay as they are when someone uses them. `self:openDoor(instance, '_1xd')` opens one. Do not list them in `npcs` too.
- `content.warps` has the places that players are moved to, by name.
- A route or a list of random spots is a local in the script. `self:scatter(instance, 'Switch', switches)` moves every `Switch` to a different spot, and hides those without one.

```yaml
    doors:
      open: [_1xo]
      shut: [_1xd, _1xe]
```

When the client asks to move the player in an event, `onEventUpdate` decides where they go, with `player:setPos(self.warps.hall)`.

### Find a mob or an NPC, or make it follow a player

`self:find(instance, name)` returns the mob or NPC with that script name. `self:findAll(instance, name)` returns all of them, sorted by id. `self:walkAfter(npc, player, distance)` in `onTick` makes one follow a player. An NPC needs `npc:initNpcAi()` first.

### Let players keep their buffs

Players lose their buffs when they first enter. `keeps_buffs: true` in the YAML stops that.

### Add an instance that is not finished

Set `experimental = true`. Enemies get twice their level and a lot of HP and attack, and players are told so when they enter. The rewards stay the same, so do not use it for an instance that can be won without a fight.

## Classes

| Line | For |
|---|---|
| `InstanceAssault:new({ ... })` | Assaults: orders, armband, level cap, points, lockbox, Rune of Release |
| `InstanceCrystalWar:new({ ... })` | Battles of the Wings of the Goddess missions and quests: key item, and who may enter |
| `Instance:new({ ... })` | Anything else |

A class has the same hooks as a script. All of them run: first the one of `Instance`, then the one of the class, then the one of the script. A script does not call the hook of its class. `canJoin`, `canRegister` and `prepare` have to be true in the class and in the script.

The full list of hooks is at the top of `scripts/globals/instance/base.lua`.

Write a new class when a second instance needs the same code:

```lua
---@class TInstanceSalvage : TInstance
InstanceSalvage = Instance:extend({ exitEvents = { win = 1, fail = 1 } })

function InstanceSalvage:canJoin(player)
    return player:hasKeyItem(xi.keyItem.REMNANTS_PERMIT)
end
```

It goes in `scripts/globals/instance/classes/<class>/init.lua`, and its name in the globals of `tools/ci/sanity_checks/lua.sh`.

## Testing

Each instance needs a test that wins it, in `scripts/tests/systems/instances/`. `scripts/tests/helpers/assault.lua` takes a player through the entrance of any assault, and `helpers/instances.lua` has functions for the other instances. See [Testing](Testing).

A script error in a hook fails the test it happens in.
