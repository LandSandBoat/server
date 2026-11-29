# Instructions for AI coding agents

Read [`docs/ai_agents/README.md`](docs/ai_agents/README.md) before you change anything. It states
what this project expects from AI-assisted work.

The full style guide is [`docs/wiki/Development-Guide.md`](docs/wiki/Development-Guide.md). These
are the rules reviewers flag most often.

## Writing

These rules cover comments, commit messages, PR descriptions and docs.

- Write plain ASCII. No em dashes (`—`), en dashes (`–`), arrows (`→`), curly quotes or ellipsis
  characters (`…`). Set a clause off with a comma, or start a new sentence.

## Commits

- Never add a `Co-Authored-By` trailer for an AI tool or agent.
- Do add a `Co-Authored-By` trailer for each human contributor whose work is in the commit.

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
python tools/ci/sanity_checks/lua_stylecheck.py <file>
```
