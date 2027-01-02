# v0.3.0: tell me when the eggs are ready

Status: approved by the owner on 2027-01-02. Issues: #8, #9, #10, #6.

## Why
The screen should call you when the eggs are ready, also when another page is showing, without an automation to write.

## Goals
- **Follow the timer (#8).** The screen listens to one chosen timer itself, whatever page is showing, and decides once
  that these eggs are ready. The popup, the chime and later the event of v0.5.0 all use that one decision.
- **Popup (#9).** The egg as chosen, "Ready", "Take them out" and a Done key. It lights a dark screen. Done, a tap and the
  close key all clear Ready on that screen. It closes when Ready is cleared elsewhere on the screen or a new timer starts.
- **Chime (#10).** A short, soft bell we generate ourselves, every 3 seconds for at most 1 minute, until Ready is cleared.
  At the screen's own volume. An optional part, offered only on a screen with a speaker.
- A switch for each of the popup and the chime. The popup is on by default. The chime is off (the owner, 2027-01-02): a board
  can have a speaker's socket and no speaker in it.
- "Take them out" replaces "Cool them in cold water" on the tile, the card and in the README's example alert: some people
  eat the eggs warm. The README says to cool eggs you keep or peel, and to serve warm ones straight away.

## Rules
- Announce only a boil this screen started (`ours()`) and saw running since it started up.
- `finished` counts only after a `started` or `restarted` of the same boil was seen: an old `finished` can linger from the
  last boil. State and attributes arrive separately, in any order.
- Never announce after a cancel, for another timer, or for something old after a restart or a reconnect.
- One followed timer per screen. Tiles with another timer work as before, without alerts.
- The timer input defaults to `timer.egg_timer`, the README's name, so a build without it works.

## Not in this version
Cooling countdown and adding time (v0.4.0), event and action (v0.5.0), a louder chime than the screen's volume.

## Approaches
1. **Listen to the chosen timer directly (picked).** Works on every page and tells finished from cancelled. Costs one
   input, a permission and one timer per screen.
2. Rely on the tile's data. No new input, but misses other pages and screens that delete tiles.
3. Rely on the expected end time. Simple, but announces eggs that were cancelled elsewhere.

## To check
- What the Tessera app shows an existing user when an update adds an input. The docs only cover new permissions.
- On a real screen: another page, a dimmed screen, cancels, restarts; and the chime on one with a speaker.

## Delivery
One pull request each for #8, #9 and #10. The first raises the version to 0.3.0 and has the line of #6. The owner merges and
releases.
