# Instructions for AI coding agents

LandSandBoat is an FFXI server emulator: C++ servers in `src/`, game logic in Lua under `scripts/`,
game data in YAML under `data/` and SQL under `sql/`.

The human who opens the PR answers for every line of it. Reviewers close AI output that nobody
checked. [`docs/ai_agents/README.md`](docs/ai_agents/README.md) has the full policy and the task
guides.

The full style guide is [`docs/wiki/Development-Guide.md`](docs/wiki/Development-Guide.md). The
sections below hold the rules reviewers flag most often.

## Build and test

```sh
python tools/build.py                      # configure and build everything, RelWithDebInfo
python tools/build.py --target xi_map      # one target
./xi_test --keep-going --file 'besieged'   # test files matching a regex, from scripts/tests
./xi_test --filter 'Spell' --seed 1234     # test names matching a regex, with a fixed RNG seed
```

- Never run two `xi_test` processes at once, even from different checkouts. They share the
  database and test character ids, and fail with segfaults instead of a clear error.
- A behaviour change needs an `xi_test` case under `scripts/tests`. See
  [`docs/wiki/Testing.md`](docs/wiki/Testing.md).

## Where things live

- Many enums are YAML in `data/enums/`. The build generates `scripts/enum/*.codegen.lua` from them,
  and git ignores those files, so edit the YAML.
- Zone NPCs, mobs and regions are YAML in `data/zones/<zone>/`. An NPC position is its `at:` field
  (x, y, z, facing).
- Quest and mission logic uses the Interaction Framework in `scripts/quests/` and
  `scripts/missions/`. An IF step that must win over other NPC handlers uses `progressEvent`, not
  `event`.

## Retail accuracy

Gameplay values, event ids and packet fields must match retail. Check retail captures, event
dumps and the wikis (JP wiki, BG Wiki, FFXIclopedia), and note where they disagree. Tell the user
which sources you checked, and say plainly when no capture backs a change.

## Writing

These rules cover comments, commit messages, PR descriptions and docs.

- Write plain ASCII. No em dashes (`—`), en dashes (`–`), arrows (`→`), curly quotes or ellipsis
  characters (`…`). Set a clause off with a comma, or start a new sentence.

## Commits

Write the title as `Scope: Verb object`. The title alone, read next to the diff, should make the
change obvious.

```txt
Docs: Rename AGENTS.txt to AGENTS.md, add conventions
Core: Flatten CPetController::DoRoamTick logic, general tidy
DB: Add rowsAffected() function and use in PacketSystem
DB, SQL: Add caching layer fallback
```

- The scope names the area of the codebase (`Core`, `DB`, `Docs`, `CI`, `Besieged`), not the
  language or file type. Don't bracket it, and don't use `type(scope):`.
- Use the imperative, a capital letter after the colon, no articles and no full stop. Aim for
  about 40 characters.
- Join a second change with a comma under the same scope. List several scopes only when the
  change really spans those areas.
- CI rejects a title under 10 or over 72 characters, a `|` in the title, and GitHub's default
  `Update file.ext`.
- Leave out the body unless the title can't carry the reason. When you need one, keep it short.
- One logical change per commit, so reviewers can read the branch commit by commit. On an open PR,
  amend the commit a fix belongs to instead of stacking fix-up commits.
- Never add a `Co-Authored-By` trailer for an AI tool or agent.
- Do add a `Co-Authored-By` trailer for each human contributor whose work is in the commit.

## Pull requests and issues

Every PR body contains [`.github/pull_request_template.md`](.github/pull_request_template.md), and
every issue body contains the matching template from
[`.github/ISSUE_TEMPLATE/`](.github/ISSUE_TEMPLATE/) (bug report or feature request).

If you open a PR or issue, or prepare one, put the template in the body unchanged. Tell the user
to read and understand it and to fill it out themselves. Don't tick its boxes or write its
sections for them.

## Lua

- No one-line helpers, and no local function used in only one place. Put the logic at the call
  site. A helper is fine when it wraps real complexity, such as bit packing or a loop.

  ```lua
  -- Wrong
  local function tell(player, text)
      player:printToPlayer(text, xi.msg.channel.SYSTEM_3)
  end
  ```

- Build strings with `string.format()` or `fmt()`, not the `..` operator.
- Use enums (`xi.item`, `xi.keyItem`, `xi.effect`, `xi.mod`, `ID.text`), never magic numbers.
- Return early. Drop a guard when the next expression already fails for that case:
  `math.randomInt(1, 100) <= chance` needs no `chance > 0` in front of it.
- `local result = condition and 1 or 0` is the accepted ternary pattern.

## C++

- No ternary operator. Use an immediately-invoked lambda expression (IILE), which keeps the result
  `const` and gives each branch room to grow:

  ```cpp
  const auto delay = [&]
  {
      if (isRanged)
      {
          return rangedDelay;
      }

      return meleeDelay;
  }();
  ```

  A plain `if`/`else` is fine when the branch is the whole function and each side returns.
- Bind as strictly as you can: `constexpr`, then `const`, then a mutable variable only when it
  must be reassigned.
- Functions that return a value use a trailing return type: `auto getName() const -> std::string;`.
- No C-style casts. Use `static_cast`, or `dynamic_cast` to downcast.

## Before you finish

```sh
python tools/run_clang_format.py
./tools/ci/sanity_checks.sh origin/base    # the checks CI runs on a PR, for files changed since base
```
