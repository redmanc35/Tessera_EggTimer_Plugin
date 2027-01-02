# Follow the timer (#8) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** the plugin knows, once, that its eggs are ready, whatever page is showing.

**Architecture:** four `homeassistant` text sensors (state, `duration`, `finishes_at`, `last_transition`) of one chosen
timer are read in `EggTimer::on_interval()`. A model without ESPHome, `watch.h`, waits until they have been still for a
second, so their order does not matter, and says what happened. `EggTimer` puts that into the same `Timer` the tile reads.

**Tech Stack:** C++17, ESPHome, Tessera plugin API. **Spec:** `docs/superpowers/specs/2027-01-02-ready-alerts-design.md`

## Global Constraints
- Never change `id: egg_timer` or move the manifest. Version becomes `0.3.0`.
- Input `timer`, domain `timer`, default `timer.egg_timer`.
- Only a boil with the length this screen started it with, seen running since the screen started, is announced.

## Review Focus
- State arrives before `last_transition`, with an old `finished` still there: no announcement after a cancel.
- `duration` goes back to the default before the state is idle: still our eggs.
- Done is tapped before the second has passed: no announcement.
- Home Assistant restarts mid-boil (`unavailable`, then active, then finished): announced once.
- The end is heard more than 10 minutes late, after a lost connection: no announcement.

### Task 1: the model
**Files:** create `components/egg_timer/watch.h`, `tests/test_watch.cpp`.
**Produces:** `int seconds_in(const char *)`, `uint32_t moment_of(const char *)`, `struct Heard {std::string state,
transition, duration, finishes;}`, `enum class News {NONE, RUNS, READY, STOPPED}`,
`News Watch::feed(const Heard &, int ours, uint32_t now_ms, uint32_t epoch)`, `constexpr uint32_t READY_S = 600`.
- [ ] Write the tests: each rule above, a cancel, another timer, a pause, and an old `finished` at start-up.
- [ ] See them fail, write `watch.h`, see them pass:
      `c++ -std=c++17 -Wall -Wextra -Icomponents/egg_timer tests/test_watch.cpp -o <tmp>/t && <tmp>/t`
- [ ] Commit.

### Task 2: the plugin follows
**Files:** modify `egg_timer.h`, `egg_timer.cpp`, `__init__.py`, `plugin.yaml`, `tessera-plugin.yaml`, `translations/en.json`.
**Consumes:** Task 1. **Produces:** `EggTimer::on_ready(Timer &)`, the one place #9, #10 and v0.5.0 build on.
- [ ] RUNS sets the timer running and ends the wait of Start; READY makes it Ready from now; STOPPED puts it at rest.
      READY and STOPPED do nothing while a new start waits for its answer.
- [ ] `check.py` says ok. Commit.

### Task 3: words, and proof
**Files:** modify `README.md`, `CHANGELOG.md`.
- [ ] README: choose the timer when adding, one per screen. Changelog 0.3.0, with the line of #6.
- [ ] `check.py` and `preview.py . --strict` pass. Commit, push, open the pull request.
- [ ] Leave the tests on a real screen to the owner, listed in the pull request.
