# NPC Script Header Guide

Every NPC script starts with a header that names the zone and the NPC, and gives the NPC's
position as a `!pos` command.

```lua
-----------------------------------
-- Area: Windurst Walls
--  NPC: Ambrosius
-- !pos 65.175 -2.499 -63.231 239
-----------------------------------
```

1. **Area**: the zone's display name, without the zone id.
2. **NPC**: the NPC's display name, as players see it in game.
3. **!pos**: x, y and z, then the zone id. This is the format of the in-game `!pos` command.

## Finding the Information

- **Zone id**: the zone's entry in `data/enums/zone.yaml`, for example `windurst_walls: 239`.
- **Display name and position**: the NPC's entry in `data/zones/<zone>/npcs.yaml`. `display_name`
  is the name, and `at:` holds x, y, z and facing. Use the first three values for `!pos`.

  ```yaml
  17756197:
    script:       Ambrosius
    display_name: Ambrosius
    at:           [65.175, -2.499, -63.231, 76]
  ```

Prefer a position from a retail capture when you have one, and fix `npcs.yaml` to match.

## Notes

A header can hold a `Notes` line above the `!pos` line, for context the code does not show. Keep
existing notes, and update them when your change alters what the NPC does.

```lua
-----------------------------------
-- Area: Windurst Walls
--  NPC: Ambrosius
-- Notes: Starts "The Postman Always KO's Twice".
-- !pos 65.175 -2.499 -63.231 239
-----------------------------------
```
