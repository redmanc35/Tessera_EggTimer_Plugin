// Run it twice, without and with -DUSE_SPEAKER: a screen without a speaker, and one with.
// Whole boils through the plugin itself, with another page showing. ArduinoJson comes from any ESPHome build:
// c++ -std=c++20 -Itests/stubs -Icomponents/egg_timer -I<ArduinoJson>/src tests/test_egg_timer.cpp components/egg_timer/egg_timer.cpp -o /tmp/t && /tmp/t
#include "egg_timer.h"
#include "esphome/core/log.h"
#include <cstdio>
#include <ctime>
using namespace esphome;
using namespace esphome::egg_timer;
namespace esphome::egg_timer {
tessera::Tile *make_tile(EggTimer *) { return nullptr; }
tessera::Card *make_card(EggTimer *) { return nullptr; }
tessera::Popup *make_popup(EggTimer *, const std::string &) { return nullptr; }
}

static int failed = 0;
#define CHECK(what) ((what) ? void() : void((++failed, printf("line %d: %s\n", __LINE__, #what))))
static const std::string ID = "timer.egg_timer";

struct Screen {
  EggTimer plugin;
  text_sensor::TextSensor state, transition, duration, finishes;
  switch_::Switch popup;
#ifdef USE_SPEAKER
  speaker::Speaker speaker;
  switch_::Switch chime;
#endif
  void done() { boil(), wait(360), idle("finished"), wait(2); }
  Screen() {
    fake_logged = tessera::fake_popups = 0;
    plugin.set_popup(&popup);
#ifdef USE_SPEAKER
    tessera::fake_plays = tessera::fake_stops = 0;
    plugin.set_speaker(&speaker), plugin.set_chime_on(&chime);
#endif
    plugin.set_followed(ID.c_str());
    plugin.set_state(&state), plugin.set_transition(&transition), plugin.set_duration(&duration), plugin.set_finishes(&finishes);
    plugin.setup();
  }
  void wait(int s) { for (int i = 0; i < s * 4; ++i) fake_ms += 250, tessera::fake_epoch += i % 4 == 3, plugin.on_interval(fake_ms); }
  void active(const char *length, int s, const char *why = "started") {
    char at[40];
    const time_t end = tessera::fake_epoch + s;
    strftime(at, sizeof at, "%Y-%m-%dT%H:%M:%S+00:00", gmtime(&end));
    state.state = "active", transition.state = why, duration.state = length, finishes.state = at;
  }
  void idle(const char *why) { state.state = "idle", transition.state = why, duration.state = "0:05:00", finishes.state = "None"; }
  void boil() { plugin.start(ID), wait(1), active("0:06:00", 360); }
  // The word the tile gets from the app when its page is drawn.
  void tile(const char *json) { JsonDocument d; deserializeJson(d, json); plugin.read(ID, d.as<JsonObjectConst>()); }
  Is is() const { return plugin.is(ID); }
  int told() const { return fake_logged; }
};

int main() {
  tessera::fake_epoch = 1798876800;
  { Screen s; s.idle("None"); s.wait(5); s.boil(); s.wait(30); CHECK(s.is() == Is::RUNS); CHECK(s.plugin.left(ID) > 300);
    s.wait(330); s.idle("finished"); s.wait(5); CHECK(s.told() == 1 && s.is() == Is::DONE); CHECK(s.plugin.chosen(ID, YOLK) == 1);
    s.tile(R"({"state":"idle","attributes":{"duration":"0:05:00"}})"); CHECK(s.is() == Is::DONE);  // its page comes back
    s.wait(300); CHECK(s.told() == 1); s.plugin.seen(ID); CHECK(s.is() == Is::REST); s.wait(5); CHECK(s.told() == 1);
    s.boil(); s.wait(360); s.idle("finished"); s.wait(5); CHECK(s.told() == 2); s.wait(601); CHECK(s.is() == Is::REST); }
  // The tile is on the glass too, and hears it first.
  { Screen s; s.idle("finished"); s.wait(5); s.tile(R"({"state":"idle","attributes":{"duration":"0:05:00"}})"); s.boil();
    char run[200]; snprintf(run, sizeof run, R"({"state":"active","attributes":{"duration":"0:06:00","finishes_at":%u}})", tessera::fake_epoch + 360);
    s.tile(run); s.wait(360); s.tile(R"({"state":"idle","attributes":{"duration":"0:05:00"}})"); CHECK(s.is() == Is::DONE);
    s.idle("finished"); s.wait(5); CHECK(s.told() == 1 && s.is() == Is::DONE); }
  { Screen s; s.boil(); s.wait(60); s.idle("cancelled"); s.wait(5); CHECK(s.told() == 0 && s.is() == Is::REST); }
  // Cancelled and started again at once.
  { Screen s; s.boil(); s.wait(60); s.tile(R"({"state":"idle","attributes":{"duration":"0:05:00"}})"); s.idle("cancelled"); s.plugin.start(ID); s.wait(2);
    s.active("0:06:00", 360); s.wait(360); s.idle("finished"); s.wait(5); CHECK(s.told() == 1); }
  // Something else's timer.
  { Screen s; s.idle("None"); s.wait(5); s.active("0:10:00", 600); s.wait(600); s.idle("finished"); s.wait(5); CHECK(s.told() == 0 && s.is() == Is::REST); }
  // The screen restarts during the boil, and after it.
  { { Screen s; s.boil(); s.wait(60); }
    { Screen s; s.active("0:06:00", 300); s.wait(300); s.idle("finished"); s.wait(5); CHECK(s.told() == 1); }
    Screen s; s.idle("finished"); s.wait(5); CHECK(s.told() == 0); }
  // The popup: once, not after a cancel, not with its switch off; Ready is there all the same.
  { Screen s; s.boil(); s.wait(360); CHECK(tessera::fake_popups == 0); s.idle("finished"); s.wait(60); CHECK(tessera::fake_popups == 1);
    s.plugin.dismissed(ID); CHECK(s.is() == Is::REST);
    s.boil(); s.wait(60); s.idle("cancelled"); s.wait(5); CHECK(tessera::fake_popups == 1); }
  { Screen s; s.popup.state = false; s.boil(); s.wait(360); s.idle("finished"); s.wait(5); CHECK(tessera::fake_popups == 0 && s.is() == Is::DONE); }
  // The screen going dark takes the popup away, and nobody saw it: still Ready. Awake again, a tap counts.
  { Screen s; s.boil(); s.wait(360); s.idle("finished"); s.wait(5); s.plugin.on_standby(true); s.plugin.dismissed(ID); CHECK(s.is() == Is::DONE);
    s.plugin.on_standby(false); s.plugin.dismissed(ID); CHECK(s.is() == Is::REST); }
#ifdef USE_SPEAKER
  using tessera::fake_plays;
  // Every 3 seconds for a minute, and then silent, while the tile still says Ready.
  { Screen s; s.boil(); s.wait(360); CHECK(fake_plays == 0); s.idle("finished"); s.wait(2); CHECK(fake_plays == 1); s.wait(3); CHECK(fake_plays == 2);
    s.wait(120); CHECK(fake_plays == 20); CHECK(s.is() == Is::DONE); }
  // Done stops it at once, also the sound that plays. The next boil rings again.
  { Screen s; s.done(); s.wait(4); const int plays = fake_plays; tessera::fake_stops = 0; s.plugin.seen(ID); s.wait(1); CHECK(tessera::fake_stops == 1);
    s.wait(30); CHECK(fake_plays == plays); s.done(); CHECK(fake_plays == plays + 1); }
  // Off: silent, and the popup is there. Turned off while it rings: silent from then on.
  { Screen s; s.chime.state = false; s.done(); s.wait(30); CHECK(fake_plays == 0 && tessera::fake_popups == 1); }
  { Screen s; s.done(); s.chime.state = false; s.wait(1); const int plays = fake_plays; s.wait(30); CHECK(fake_plays == plays); }
  // The chime without the popup; and not after a cancel.
  { Screen s; s.popup.state = false; s.done(); CHECK(fake_plays == 1 && tessera::fake_popups == 0); }
  { Screen s; s.boil(); s.wait(60); s.idle("cancelled"); s.wait(10); CHECK(fake_plays == 0); }
#endif
  // No such timer: nothing happens, and Start fails as before.
  { fake_flash.clear(); Screen s; s.wait(5); s.plugin.start(ID); s.wait(10); CHECK(s.told() == 0); CHECK(s.is() == Is::GONE); }
  printf(failed ? "%d failed\n" : "ok\n", failed);
  return failed != 0;
}
