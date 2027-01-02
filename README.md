# Egg timer

![Egg timer, a Tessera plugin for Home Assistant screens](images/social-preview.png)

Boiled eggs on a Tessera screen. Choose the water, where the eggs were kept, the egg size and the yolk, then tap Start.
It starts a timer helper in Home Assistant, so automations that listen to that helper work as they are.

## The tile

The egg on the tile matches your choices: its yolk goes from soft to hard, and its size from S to XL.

<img src="images/tile.png" alt="The Eggs tile showing 6:00 for a jammy large egg, and the egg drawn soft, jammy, firm and hard" width="484">

## Set up

1. In Home Assistant, go to Settings, Devices & services, Helpers and create a **Timer**, such as "Egg timer". The
   plugin sets its length each time.
2. In Tessera, open Plugins and choose **Add with a link**. Paste
   `https://github.com/redmanc35/Tessera_EggTimer_Plugin` and add it to your screen. Choose your timer as the
   **Timer to follow**. The screen builds once.
3. In Layout, place the **Eggs** tile and choose your timer as its entity, such as `timer.egg_timer`.

To change the plugin yourself, copy this folder to `/config/tessera-plugins/egg_timer/` instead. A local copy does not
get updates.

## Tell me when they are ready

The screen you started the eggs on lights up and shows a popup, whatever page is showing. Tap it away and the tile goes back
to rest. If the screen goes dark first, the tile still says **Ready**, for ten minutes at most. To turn the popup off, use
**Popup when the eggs are ready** in the plugin's settings.

Take the eggs out straight away, as they go on cooking in hot water. To eat them warm, serve them then. To keep or peel
them, cool them in cold water first.

### A chime

On a screen with a speaker the plugin can chime as well: every 3 seconds for a minute, or until you tap the popup or the card.
It is off at first, as some screens have the socket for a speaker and no speaker in it. Turn on **Chime when the eggs are
ready** in the plugin's settings. It plays at the screen's own volume, on the screen you started the eggs on.

**Not yet tried on a real speaker.** If you have a screen with one, please
[tell us how it went](https://github.com/redmanc35/Tessera_EggTimer_Plugin/issues/10), with the name of your screen.

If that setting is not available, tick the part **Chime** under "When building" and build the screen again. A screen without
a speaker does not offer the part. The sound is our own, made by `tools/make_chime.py`, under the plugin's licence.

### Your other screens and your phone

The plugin sends no notification. For that, or for an alert on your other screens, add an automation in
Home Assistant. This one shows a flashing alert on every Tessera screen. Use either this or the popup, or the screen you
started on shows both:

```yaml
alias: Eggs are ready
triggers:
  - trigger: event
    event_type: timer.finished
    event_data:
      entity_id: timer.egg_timer
actions:
  - event: esp_screens_show_alert
    event_data:
      title: "Eggs are ready"
      subtitle: "Take them out"
      icon: egg
      color: orange
      timeout: 0
      flash: true
```

Use your own timer's name. You can add other actions, such as a phone notification or a message on a speaker. It does
not run when you cancel the timer. If you use the timer for other things too, it runs for those as well.

## Screens

Tried on the Guition 4 inch (ESP32-S3) and the Guition 10 inch (ESP32-P4), at every tile size, in light and dark. Other
screens should work too, but it has not been tried on one without PSRAM, such as the CYD.

## Times

For a large egg, in minutes:

| | Soft | Jammy | Firm | Hard |
|---|---|---|---|---|
| Boiling water, room temperature | 5:00 | 6:00 | 7:30 | 9:00 |
| Boiling water, fridge | 6:00 | 7:00 | 8:30 | 10:00 |
| Cold water, room temperature | 3:00 | 4:00 | 5:00 | 7:00 |
| Cold water, fridge | 3:30 | 4:30 | 5:30 | 7:30 |

Sizes are UK/EU sizes. Elsewhere, weigh an egg in its shell and choose by weight:

| Size | Weight | Compared with large |
|---|---|---|
| S | under 53 g | 1 minute less |
| M | 53 to 63 g | 30 seconds less |
| L | 63 to 73 g | the times above |
| XL | 73 g and over | 30 seconds more |

US sizes are lighter: a US Large is roughly an M here.

With boiling water, start when the eggs go in.
With cold water, start when the water boils.

**Egg time adjustment** in the plugin's settings moves every time by up to 2 minutes. To change one time, edit
`components/egg_timer/times.h` and build again.

## Good to know

- The screen knows when the eggs are ready whatever page is showing, for the **Timer to follow** and for eggs started on
  that screen. You choose one such timer for each screen. An Eggs tile with another timer works too, but only notices when
  it is on the page you see.
- One timer at a time. If the helper is already running for something else, the card says so.
- The choices are remembered, also after a restart.
