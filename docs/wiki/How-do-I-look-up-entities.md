# How do I look up entities?

## Why can't I just hard-code my IDs with the IDs from the client or database?

We pin the current retail client version - which updates every month. Every time there is a retail client update, various things in the client shift around - including entity IDs. If you hard-code something and then it shifts in a version update, your hard-coded code will break. If you do a lookup by name at load-time or run-time there is a better chance things won't break between updates since we have tooling that can (mostly) handle those ID shifts, but only in the data files.

## Load-time

When the server is first starting up a lot of information you might expect to be available hasn't yet been loaded, so you need to be careful about how you do entity lookup.

Currently, the best way to do entity lookup at load-time is through the various zone IDs.lua files. These are pre-loaded before a lot of other parts of the system. While these are being pre-loaded they have special TEMPORARY functions injected into them that access a TEMPORARY cache mapping entity names to IDs.

Since a lot of things aren't loaded, these are only capable of getting the IDs of any entities you're trying to look up, rather than the entity itself. You'll have to do a follow-up lookup of the actual entity at runtime.

These are also available while hot-reloading these files.

While doing lookup by name, you want to use the `script` name of the entity in the zone's `mobs.yaml` or `npcs.yaml`. Most spawns have no `script`; for those, use the name of their template.

**WARNING:** If you cache the results of these lookups somewhere and then you hot-reload the IDs file, you might get results you don't expect. Be careful!

### GetFirstID

This will go through the zone's `mobs.yaml` and `npcs.yaml` and return the ID of the first entity that matches the name you provide.

```lua
    mob =
    {
        SOME_MOB = GetFirstID('Some_Mob'),
    }
```

This is the numeric ID, so you can look up one entity and then look up its neighbors.

```lua
    mob =
    {
        SOME_MOBS_FRIEND = GetFirstID('Some_Mob') + 1,
    }
```

### GetTableOfIDs

This will go through the zone's `mobs.yaml` and `npcs.yaml` and return a table of ALL THE ENTITIES that match the name you provide. Be careful if you're looking up groups of entities that might have non-functional versions used in events.

```lua
...
    npc =
    {
        LOGGING = GetTableOfIDs("Logging_Point"),
    }
...
```

### Overlay zones

Some instances swap the zone's entities for an overlay (`data/zones/<zone>/overlays/<overlay>/`). The normal lookup leaves them out. Pass the overlay name as the second argument to search that overlay instead.

```lua
    npc =
    {
        LOCKBOX = GetFirstID('Lockbox', 'sanitization_alpha'),
    }
```

## Run-time

Once everything is loaded and the server is ticking, you're in run-time.

Since everything is loaded we no longer have to look up things from the data files and hold onto their IDs for later use. We can either use IDs we've looked up from the zone IDs.lua files, or we can query current zone objects:

```lua
    local results = zone:queryEntitiesByName(name)
    for _, entity in pairs(results) do
        -- Do something with entity
        doSomething(entity)
    end
```

Here we're querying the zone for all entities that match the name we provide, and we're returning a table of the full entities - rather than the IDs.
