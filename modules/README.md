# Modules

Please see `init.txt` for how to load modules.

Please see [the module guide on the wiki](https://github.com/LandSandBoat/server/wiki/Module-Guide) for a comprehensive guide on how to write and use Lua, C++, and SQL modules.

## The module contract

A module is a bag of overrides. A Lua module constructs a `Module` and declares at least one override; a `Module` with no declared overrides is a startup error. Module files return nothing: constructing a `Module` registers it with the loader. A file that constructs no `Module` at all is treated as a data or helper file for other modules to `require`, and is left alone.

```lua
require('modules/module_utils')

local m = Module:new('my_module_name')

m:addOverride('xi.some.target.func', function(...)
    -- super(...) calls the function this one replaced
end)
```

Overrides are always declared. Whether they are applied is a separate question, controlled in one of two ways:

- A module-level condition: `Module:new('my_module', someBooleanCondition)`. When the condition is false the module's overrides are declared, logged, and skipped.
- Per-era cases with `addOverrideByEra` (see below).

The loader logs every declared override at debug level (`logging.DEBUG_MODULES`), including why a skipped override was skipped.

Command modules register with `xi.module.registerCommand('name', commandTable)` instead of returning the command table.

Mutating game data at require time is forbidden. Data changes are declared as an override of `xi.server.onServerStart` that calls `super()` first and then applies the changes.

## Zone data

A module can patch a zone data file by mirroring its path under the module's `data` directory.
For example, `modules/example/data/zones/west_ronfaure/mobs.yaml` patches `data/zones/west_ronfaure/mobs.yaml`.

Nested data components are opt-in and must be listed directly.
For example, an `init.txt` entry for `era/data/abyssea/advanced_job_quest` loads patches relative to that directory.
Listing `era` alone only loads the patches directly under `era/data`.

List the `era/data/<expansion>` folders newest first. An older folder can remove records that a newer one patches.

Patches use RFC 7396 semantics and are applied in `init.txt` order. Objects merge by key, lists are replaced whole, and `null` removes a key.

## Era Accuracy Modules

Lua era-accuracy modules live under `era/lua/` and mirror the main `scripts/` tree where practical.

An override that reverts a retail change declares one implementation per era with `addOverrideByEra`, keyed by `xi.expansion` (defined in `module_utils.lua`). A case applies when its expansion's content is disabled:

```lua
m:addOverrideByEra('xi.job_utils.dragoon.addWyvernExp', {
    [xi.expansion.ROV]  = function(player, exp) ... end, -- applies when ENABLE_ROV is off
    [xi.expansion.SOA]  = function(player, exp) ... end, -- applies when ENABLE_SOA is off
    [xi.expansion.WOTG] = function(player, exp) ... end, -- applies when ENABLE_WOTG is off
})
```

Every applicable case is applied, newest era first, so the oldest era's implementation ends up outermost and its `super` chain reaches back through the newer reverts. Declaration order in the file does not matter.

Use `addOverrideByEra` only when more than one expansion makes changes in the file. A module whose changes all belong to one expansion takes the gate as a module condition and declares plain overrides:

```lua
local m = Module:new('original_pdif_caps', xi.pre(xi.expansion.WOTG))
```

`xi.pre(expansion)` is true when the server is configured to before that expansion's changes (content restriction on, expansion content disabled).

`xi.expansion` covers every `ENABLE_<tag>` content setting, in release order:

- ROTZ      : Rise of the Zilart (April 2003)
- COP       : Chains of Promathia (September 2004 - March 2006)
- TOAU      : Treasures of Aht Urhgan (April 2006 - October 2007)
- WOTG      : Wings of the Goddess (November 2007 - May 2010)
- ACP       : A Crystalline Prophecy (June 2009)
- AMK       : A Moogle Kupo d'Etat (November 2009)
- ASA       : A Shantotto Ascension (March 2010)
- ABYSSEA   : Abyssea Add-ons (June 2010 - February 2013)
- VOIDWATCH : Voidwatch (November 2011)
- SOA       : Seekers of Adoulin (March 2013 - April 2015)
- ROV       : Rhapsodies of Vana'diel (May 2015 - July 2020)
- TVR       : The Voracious Resurgence (August 2020 - Present)

The module header comment should carry the dates and patch notes for the reverted change.

## Era SQL

Era SQL lives under `era/sql/<expansion>/`, keyed by the same content tags. Unlike the Lua modules, SQL has no runtime gate: `dbtool` applies whatever `init.txt` lists. List the expansion folders you want:

```txt
era/lua
era/sql/abyssea
era/sql/rov
```

Listing plain `era` applies every era SQL folder regardless of your content settings, so list `era/lua` and the `era/sql/<expansion>` folders separately.

## Era game data

Era patches for recipes, gardening, items, spells and other game data live in `era/data/<expansion>/`. Like the SQL, they have no runtime gate. List the expansion folders you want:

```txt
era/data/abyssea
era/data/soa
era/data/rov
```

## Era zone data

Era zone patches live under `era/data/<expansion>/<name>/`, keyed by the same content tags. Like the SQL, they have no runtime gate, and each folder is a nested data component, so list every folder you want on its own line.

The drop removal folders replace whole drops lists, so list them newest first. An older folder carries the newer folders' removals on any list they share:

```txt
era/data/tvr/mob_droplist_removal
era/data/rov/mob_droplist_removal
era/data/soa/mob_droplist_removal
era/data/abyssea/mob_droplist_removal
era/data/wotg/mob_droplist_removal
```

## Upgrading an existing init.txt

`init.txt` is usually marked `assume-unchanged`, so an update will not fix your copy. Four changes need action:

**The expansion folders moved.** `modules/abyssea`, `modules/rov`, `modules/soa`, `modules/toau` and `modules/wotg` no longer exist; their SQL is now under `era/sql/<expansion>/`. Rename those entries:

```txt
abyssea          ->  era/sql/abyssea
wotg             ->  era/data/wotg
```

The map server now reports any `init.txt` entry that names nothing on disk, so a missed rename shows up at startup rather than silently applying nothing.

**`era` now covers all era SQL.** It used to resolve to two SQL files; it now resolves to every file under `era/sql/`. If your `init.txt` lists plain `era`, `dbtool` will apply every expansion's reverts to your database. Change it to `era/lua` plus the `era/sql/<expansion>` folders you actually want.

**The era SQL for zone data moved to era data.** The map reads open-world zone data from YAML, so those SQL files changed nothing, and the CoP level cap and Mazurka statements stopped `dbtool` partway through `era/sql/abyssea`. For each `era/sql/<expansion>` line you keep, add its data lines, with the drop removal lines newest first as in Era zone data:

```txt
era/sql/abyssea  ->  era/data/abyssea/advanced_job_quest
                     era/data/abyssea/cop_level_restrictions
                     era/data/abyssea/mazurka
                     era/data/abyssea/mob_droplist_removal
                     era/data/abyssea/pieujes_decision
era/sql/rov      ->  era/data/rov/home_points
era/sql/soa      ->  era/data/soa/mob_droplist_adjust
era/sql/toau     ->  era/data/cop/pre_rmt_drops
                     era/data/toau/pre_rmt_drops
era/sql/wotg     ->  era/data/wotg
                     era/data/wotg/mob_droplist_removal
```

`era/data/rov/hoofprint_widescan`, `era/data/rov/mob_droplist_removal`, `era/data/rov/mount_areas`, `era/data/soa/mob_droplist_removal` and `era/data/tvr/mob_droplist_removal` are new and had no SQL before.

**The era SQL for recipes and gardening moved to era data.** Add the data line for each expansion you keep. `era/sql/soa` no longer exists, so remove it:

```txt
era/sql/abyssea  ->  era/data/abyssea
era/sql/rov      ->  era/data/rov
era/sql/soa      ->  era/data/soa
```
