# Conflict (Ballista)

Conflict is the engine's name for Ballista, the nation-against-nation PvP game. The engine holds
each match (entries, teams, scores, petras, rooks, the timeline) and calls into
`xi.conflict` for everything a player sees. `bindings.lua` lists the entry points it calls.

Scheduled matches run in Jugner Forest, Pashhow Marshlands and Meriphataud Mountains on the
calendar in `data/ballista.yaml`. Diorama Abdhaljs-Ghelsba runs private matches.

## Notes and Gotchas

- Turn the feature on or off with `ENABLE_BALLISTA` in `settings/default/main.lua`. With it off the
  engine refuses to create a match.
- `!ballista <subcommand> [arg]` (GM level 4) drives an ad-hoc match in the current zone for
  testing. `!ballista` with no argument lists the subcommands. A match it starts pays no rewards,
  and it never replaces or ends the scheduled match.
- A zone can change the rules through `xi.conflict.hooks[zoneId]`, which `xi.conflict.getHooks`
  reads. The hooks are `onScore`, `getQuarryMissChance` and `getRookMask`. The Diorama uses all
  three.
- Every local var key is in `xi.conflict.localVar`. The engine clears `[Conflict]PetraOffer`
  itself, so don't rename it.
- Run tests: `./xi_test --file conflict`.

## Diorama sessions

- `xi.conflict.diorama.openSession(zone, data)` opens a session for a Master of Ceremonies (MC).
  Nothing calls it yet: the reservation at Tillecoe in Ru'Lude Gardens isn't built.
- A session ends once its two-hour reservation block has passed. `xi.conflict.diorama.getSession`
  concludes any match still running and clears the session.
- The MC sets the rules at the Herald and opens entries, which creates the match. The match pays
  nothing (`paysRewards = false`).

## Open questions

Every guess in the code is marked `TODO: Capture needed` (`# Capture needed` in YAML). The main
ones:

- Line-up spacing, Herald walking speed and turns, and the closing line-up's params.
- Rook models, animations, the 8 s rise and sink, the spots each rook moves to, and the throw
  event's params 2, 3, 6 and 7.
- Camp and field Pursuivant positions, Instaport arrival points, and the camp rezone outside the
  Diorama.
- Quarry curves: miss and petra chance by rook distance, score and gate breach, the high list's
  weights, and items no dig has found.
- Starting temporary items at caps 40 to 60, and the Poison Potion swap for jobs without MP.
- Team limits: 36 a side, the sign-up lead of 1 (the JP wiki says 4), and more rooks at 41 players.
- The open match's ten temporary item slots, and the city Pursuivant's teleport fare.
- The Pursuivant's level and twenty-four-hour refusals, which aren't implemented.
- Herald sign-up for a named side (options 14 and 15), which is refused for now.
- Trust being refused in a match, and the Garrison being refused for the whole sign-up window.
- The job-category auto-balance, which comes from Eden.
