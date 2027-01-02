// The tile (the time and the yolk; a tap opens the card), the card (four rows of choices, the time and Start; then the countdown)
// and the popup when the eggs are ready.
#include "egg_picture.h"
#include "egg_timer.h"
#include "key.h"

namespace esphome::egg_timer {
namespace {

// The first of these that fits in this width; the last one when none does.
std::string first_that_fits(std::initializer_list<std::string> of, Font font, int width) {
  std::string last;
  for (const std::string &s : of) {
    last = s;
    if (ui::text_width(s, font) <= width) break;
  }
  return last;
}

constexpr int COUNT[ROWS] = {2, 2, 4, 4};
const char *const WORD[ROWS][4] = {{"boiling", "cold"}, {"room", "fridge"}, {"s", "m", "l", "xl"}, {"soft", "jammy", "firm", "hard"}};
const char *const BRIEF[ROWS][4] = {{"boiling_brief", "cold_brief"}, {"room_brief", "fridge"}, {"s", "m", "l", "xl"}, {"soft", "jammy", "firm", "hard"}};

// The time or a few words, by itself: digits in the largest digits there are, words in the words' own fonts, on two lines where
// that leaves them larger.
class Hero {
 public:
  void make(lv_obj_t *parent, int w, int h) {
    w_ = w, h_ = h;
    digits_ = ui::value(parent, Font::VALUE);
    word_ = ui::label(parent, Font::HEADLINE);
  }
  // For four digits, five or hours, so it does not change size with every second.
  static Font face(const std::string &t, int w, int h) { return ui::fit(t.size() > 5 ? t : t.size() > 4 ? "00:00" : "0:00", w, h); }
  int cap(const std::string &t) const { return ui::cap_height(face(t, w_, h_)); }
  void room(int w, int h) { w_ = w, h_ = h; }
  void time(const std::string &t, int x, int y) {
    ui::show(word_, false), ui::show(digits_, true);
    ui::set_value_font(digits_, face(t, w_, h_));
    ui::set_value(digits_, t);
    ui::put(digits_, x, y);
  }
  int height(const std::string &t) const { return broken(t).high; }
  void words(const std::string &t, int x, int y) {
    const Words is = broken(t);
    ui::show(digits_, false), ui::show(word_, true);
    ui::set_font(word_, is.font);
    lv_label_set_long_mode(word_, LV_LABEL_LONG_MODE_WRAP);
    lv_obj_set_size(word_, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    ui::set_text(word_, is.text);
    ui::put(word_, x, y);
  }
  void there(bool yes) { if (!yes) ui::show(digits_, false), ui::show(word_, false); }
  void hue(Hue h) { ui::set_color(digits_, h), ui::set_color(word_, h); }
  void quiet() { ui::set_color(digits_, theme::MUTED), ui::set_color(word_, theme::MUTED); }

 private:
  struct Words { std::string text; Font font; int high; };
  Words broken(const std::string &t) const {
    // Two lines, broken at the space that leaves the shortest longest line.
    size_t at = std::string::npos;
    int least = 0;
    for (size_t space = t.find(' '); space != std::string::npos; space = t.find(' ', space + 1)) {
      const int wide = std::max(ui::text_width(t.substr(0, space), Font::BODY), ui::text_width(t.substr(space + 1), Font::BODY));
      if (at == std::string::npos || wide < least) at = space, least = wide;
    }
    for (Font f : {Font::VALUE, Font::HEADLINE, Font::BODY_LARGE, Font::TITLE, Font::BODY}) {
      const int cap = ui::cap_height(f), two = cap + ui::line_height(f);
      if (cap <= h_ && ui::text_width(t, f) <= w_) return {t, f, cap};
      if (at == std::string::npos || two > h_) continue;
      const std::string first = t.substr(0, at), second = t.substr(at + 1);
      if (std::max(ui::text_width(first, f), ui::text_width(second, f)) <= w_) return {first + "\n" + second, f, two};
    }
    return {t, Font::BODY, ui::cap_height(Font::BODY)};
  }
  lv_obj_t *digits_{}, *word_{};
  int w_ = 0, h_ = 0;
};

class EggTile : public tessera::Tile {
 public:
  explicit EggTile(EggTimer *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    w_ = c.width, h_ = c.height, index_ = c.tile, entity_ = c.entity;
    called_ = *c.name ? c.name : plugin_->text("name");
    // Flat: a cell, or two beside each other. Low: too low for three lines, so the quiet words stand beside the time.
    const bool standing = h_ * 100 > w_ * 85, flat = !standing && h_ < ui::mm(26);
    low_ = h_ < ui::mm(10);
    const Font title = flat ? Font::BODY : Font::TITLE;
    name_ = ui::label(c.parent, title, flat ? theme::MUTED : theme::INK);
    lv_label_set_long_mode(name_, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_size(name_, w_, ui::line_height(title));
    ui::set_text(name_, called_.c_str());
    const int under = ui::put(name_, 0, 0), foot = ui::cap_height(Font::BODY), gap = low_ ? ui::mm(1) + ui::px(3) : ui::mm(2);
    line_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    foot_ = low_ ? h_ : h_ - foot - gap;  // what the time stands on
    room_ = foot_ - under - gap;
    int egg = std::min(h_, ui::mm(60));
    if (standing) {
      // The time first, as wide as it goes; the egg takes what that leaves, between the name and the time.
      const int high = ui::cap_height(Hero::face("0:00", w_, room_ * 45 / 100));
      egg = std::min({room_ - high - gap, w_ * 100 / 78, ui::mm(60)});
      room_ = high;
    } else {
      // The egg gives way, down to two thirds, where that makes the time a size larger.
      const auto beside = [&](int e) { return w_ - EggPicture::width_for(e) - ui::mm(flat ? 2 : 3); };
      const Font now = Hero::face("0:00", beside(egg), room_);
      for (int e = egg; e >= egg * 66 / 100; --e)
        if (ui::cap_height(Hero::face("0:00", beside(e), room_)) > ui::cap_height(now)) { egg = e; break; }
      beside_ = w_ - beside(egg);
    }
    egg_.make(c.parent);
    egg_.lay(w_ - EggPicture::width_for(egg), standing ? under + gap : h_ - egg, egg);
    hero_.make(c.parent, w_ - beside_, room_);
    paint();
  }
  void on_state(JsonObjectConst data) override {
    if (!entity_.empty()) plugin_->read(entity_.c_str(), data);
    paint();
  }
  void on_tick(uint32_t) override { paint(); }
  void on_theme() override { paint(); }
  void on_tap() override {
    if (!entity_.empty()) tessera::open_card(plugin_->plugin_id(), "eggs", std::string(entity_.c_str()), index_);
  }

 private:
  void paint() {
    const auto t = [&](const char *key) { return std::string(plugin_->text(key)); };
    const std::string id = entity_.c_str();
    const Is is = plugin_->is(id);
    const bool busy = is == Is::RUNS || is == Is::PAUSED, wrong = is == Is::NO_TIMER || is == Is::GONE || is == Is::FAILED;
    // The egg is what this timer is for, so it is not there for another one; a low tile needs its room for a sentence.
    const bool egg = busy ? plugin_->ours(id) : !(wrong && low_);
    if (egg) egg_.set(plugin_->chosen(id, SIZE), plugin_->chosen(id, YOLK));
    egg_.show(egg);
    const int wide = egg ? w_ - beside_ : w_;
    lv_obj_set_width(name_, wide);  // a long name ends in dots before the egg
    hero_.room(wide, room_);
    const std::string yolk = t(WORD[YOLK][plugin_->chosen(id, YOLK)]);
    if (is == Is::STARTING) hero_.quiet();  // asked, not yet answered
    else hero_.hue(is == Is::RUNS ? Hue::ORANGE : is == Is::DONE ? Hue::GREEN : Hue::INK);
    int right = 0;  // where the hero ends
    std::string line;
    if (wrong) {
      // What to do, in the place of the time and down to the foot.
      const std::string words = t(is == Is::NO_TIMER ? "choose" : is == Is::GONE ? "gone" : "failed");
      hero_.room(wide, room_ + h_ - foot_);
      hero_.words(words, 0, h_ - hero_.height(words));
    } else if (is == Is::DONE) {
      hero_.words(t("done"), 0, foot_ - hero_.height(t("done")));
      line = first_that_fits({t("take_out"), yolk}, Font::BODY, wide);
    } else {
      const std::string time = clock_of(busy ? plugin_->left(id) : plugin_->seconds());
      hero_.time(time, 0, foot_ - hero_.cap(time));
      right = ui::value_width(time, "", Hero::face(time, wide, room_)) + ui::mm(2);
      line = is == Is::PAUSED ? t("paused") : is == Is::STARTING ? t("starting") : is == Is::RUNS && !egg ? t("other")
             : is == Is::RUNS ? first_that_fits({tessera::fill(plugin_->text("ready_at"), "time", tessera::clock_text(plugin_->ends(id))), yolk}, Font::BODY, wide)
             : yolk + ", " + t(WORD[SIZE][plugin_->chosen(id, SIZE)]);
    }
    // On a low tile the quiet words stand beside the time, or are not there. Paused and another timer are always said: then
    // in the place of the name.
    const bool fits = !low_ || (right && right + ui::text_width(line, Font::BODY) <= wide);
    ui::set_text(name_, !fits && (is == Is::PAUSED || (busy && !egg)) ? line.c_str() : called_.c_str());
    ui::show(line_, fits && !line.empty());
    if (!fits || line.empty()) return;
    const int x = low_ ? right : 0;
    lv_obj_set_size(line_, wide - x, ui::line_height(Font::BODY));
    lv_label_set_long_mode(line_, LV_LABEL_LONG_MODE_DOTS);
    ui::set_text(line_, line);
    ui::put(line_, x, h_ - ui::cap_height(Font::BODY));
  }

  EggTimer *plugin_;
  tessera::Text entity_, called_;
  bool low_ = false;
  int w_ = 0, h_ = 0, index_ = -1, foot_ = 0, room_ = 0, beside_ = 0;
  EggPicture egg_;
  Hero hero_;
  lv_obj_t *name_{}, *line_{};
};

// One choice: a track with the chosen one a block on it.
class Track {
 public:
  void make(lv_obj_t *parent, EggTimer *plugin, int row, int x, int y, int w, int h) {
    plugin_ = plugin, row_ = row, x_ = x, y_ = y, w_ = w, h_ = h;
    track_ = ui::block(parent, theme::TRACK);
    lv_obj_set_style_radius(track_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_pos(track_, x, y);
    lv_obj_set_size(track_, w, h);
    ui::takes_taps(track_);
    on_ = ui::block(track_, theme::CARD);  // Start alone has the accent
    lv_obj_set_style_radius(on_, LV_RADIUS_CIRCLE, 0);
    const int cell = w / COUNT[row];
    // All the words of a row in one size, short ones when the long ones do not fit.
    for (const bool brief : {false, true})
      for (const Font f : {Font::BODY_LARGE, Font::BODY}) {
        bool fits = true;
        for (int i = 0; i < COUNT[row]; ++i)
          fits = fits && ui::text_width(plugin->text((brief ? BRIEF : WORD)[row][i]), f) <= cell - 2 * ui::mm(2);
        if (!fits && !(brief && f == Font::BODY)) continue;
        for (int i = 0; i < COUNT[row]; ++i) {
          const std::string text = plugin->text((brief ? BRIEF : WORD)[row][i]);
          word_[i] = ui::label(track_, f);
          ui::set_text(word_[i], text);
          ui::put(word_[i], cell * i + (cell - ui::text_width(text, f)) / 2, (h - ui::cap_height(f)) / 2);
        }
        return;
      }
  }
  void show(bool there) { ui::show(track_, there); }
  void paint() {
    const int inset = ui::px(3), cell = w_ / COUNT[row_], at = plugin_->chosen(row_);
    lv_obj_set_pos(on_, cell * at + inset, inset);
    lv_obj_set_size(on_, cell - 2 * inset, h_ - 2 * inset);
    for (int i = 0; i < COUNT[row_]; ++i) ui::set_color(word_[i], i == at ? theme::INK : theme::MUTED);
  }
  bool tap(const std::string &entity, tessera::Point p) const {
    if (p.x < x_ || p.x >= x_ + w_ || p.y < y_ || p.y >= y_ + h_) return false;
    plugin_->choose(entity, row_, std::min((p.x - x_) * COUNT[row_] / w_, COUNT[row_] - 1));
    return true;
  }

 private:
  EggTimer *plugin_{};
  int row_ = 0, x_ = 0, y_ = 0, w_ = 0, h_ = 0;
  lv_obj_t *track_{}, *on_{}, *word_[4]{};
};

class EggCard : public tessera::Card {
 public:
  explicit EggCard(EggTimer *plugin) : plugin_(plugin) {}

  void open(const tessera::CardContext &c) override {
    w_ = c.width, h_ = c.height, entity_ = c.entity;
    // Low glass takes the water and where the eggs were side by side.
    const bool low = w_ * 10 > h_ * 14;
    const int lines = low ? 3 : 4, gap = low ? ui::mm(1) + ui::px(3) : ui::mm(2);
    foot_ = std::min(ui::mm(17), h_ * 27 / 100);
    const int most = (h_ - foot_ - gap * (lines - 1) - (low ? gap : ui::mm(4))) / lines, high = std::min(most, ui::mm(12));
    int y = 0;
    if (low) {
      const int half = (w_ - ui::mm(2)) / 2;
      track_[WATER].make(c.parent, plugin_, WATER, 0, y, half, high);
      track_[KEPT].make(c.parent, plugin_, KEPT, w_ - half, y, half, high);
      y += high + gap;
    } else {
      for (int r : {WATER, KEPT}) track_[r].make(c.parent, plugin_, r, 0, y, w_, high), y += high + gap;
    }
    for (int r : {SIZE, YOLK}) track_[r].make(c.parent, plugin_, r, 0, y, w_, high), y += high + gap;

    under_ = y - gap + ui::px(3);
    key_w_ = std::max(w_ * 36 / 100, ui::mm(16));
    key_h_ = std::min(ui::mm(12), foot_);
    small_.make(c.parent, w_ - key_w_ - ui::mm(3), foot_ - ui::cap_height(Font::BODY) - ui::mm(2));
    // The time to go takes what the words, the bar and the key leave it, so 'Ready at' never lies under the key.
    const int others = ui::cap_height(Font::BODY_LARGE) + ui::cap_height(Font::BODY) + 4 * ui::mm(3) + ui::mm(2);
    big_.make(c.parent, w_, std::max(ui::cap_height(Font::BODY_LARGE), std::min((h_ - key_h_) * 45 / 100, h_ - key_h_ - others)));
    line_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    what_ = ui::label(c.parent, Font::BODY_LARGE);
    level_ = ui::level(c.parent, Hue::ORANGE);
    key_.make(c.parent);
    egg_.make(c.parent);
    const int egg = std::min({h_ - key_h_ - ui::mm(4), ui::mm(48), w_ * 45 / 78});
    egg_.lay(w_ - EggPicture::width_for(egg), 0, egg);
    beside_ = EggPicture::width_for(egg) + ui::mm(3);
    paint();
  }
  void on_state(JsonObjectConst data) override {
    if (!entity_.empty()) plugin_->read(entity_.c_str(), data);
    paint();
  }
  void on_tick(uint32_t) override { paint(); }
  void on_theme() override { paint(); }
  void on_tap() override {
    const tessera::Point p = tessera::tap_point();
    const std::string entity = entity_.c_str();
    const Is is = plugin_->is(entity);
    if (p.x >= key_x_ && p.y >= key_y_) {
      if (is == Is::REST || is == Is::FAILED) plugin_->start(entity);
      else if (is == Is::RUNS || is == Is::PAUSED) plugin_->cancel(entity);
      else if (is == Is::DONE) plugin_->seen(entity);
    } else if (is == Is::REST || is == Is::FAILED) {
      for (const Track &t : track_) if (t.tap(entity, p)) break;
    }
    paint();
  }

 private:
  std::string t(const char *key) const { return plugin_->text(key); }
  void paint() {
    const Is is = plugin_->is(std::string(entity_.c_str()));
    const bool busy = is == Is::RUNS || is == Is::PAUSED || is == Is::DONE;
    for (Track &tr : track_) tr.show(!busy), tr.paint();
    small_.there(!busy), big_.there(busy);
    ui::show(what_, busy), ui::show(level_, is == Is::RUNS || is == Is::PAUSED);
    egg_.show(is == Is::DONE);
    busy ? running(is) : resting(is);
  }
  void line(const std::string &text, int x, int y) {
    ui::set_text(line_, text);
    ui::put(line_, x, y);
  }
  void place(const char *word, bool main, int high) {
    key_.fill(main ? theme::ACCENT : theme::TRACK);
    key_.place(key_x_, key_y_, w_ - key_x_, high, t(word));
  }
  // The choices, and on the foot what they come to beside Start.
  void resting(Is is) {
    const int body = ui::cap_height(Font::BODY);
    const bool able = is == Is::REST || is == Is::FAILED;
    const std::string time = clock_of(plugin_->seconds());
    small_.time(time, 0, h_ - body - ui::mm(2) - small_.cap(time));
    line(is == Is::GONE ? t("gone") : is == Is::NO_TIMER ? t("choose") : is == Is::FAILED ? t("failed")
             : t(plugin_->chosen(WATER) ? "when_boils" : "when_in"), 0, h_ - body);
    key_x_ = w_ - key_w_, key_y_ = h_ - foot_ + (foot_ - key_h_) / 2;
    int high = key_h_;
    // A sentence longer than the room beside Start runs on under it. Start is then lower rather than over the yolks.
    if (ui::text_width(lv_label_get_text(line_), Font::BODY) > w_ - key_w_ - ui::mm(2)) {
      const int foot = h_ - body - ui::mm(2);
      key_y_ = std::max(foot - key_h_, under_), high = foot - key_y_;
    }
    place(is == Is::STARTING ? "starting" : "start", able, high);
  }
  // The time still to go, as large as the glass takes, what it is for, and when it is ready.
  void running(Is is) {
    const std::string id = entity_.c_str();
    key_x_ = 0, key_y_ = h_ - key_h_;
    const int gap = ui::mm(3), y = ui::cap_height(Font::BODY_LARGE) + gap;
    std::string what = t(WORD[YOLK][plugin_->chosen(id, YOLK)]);
    const std::string size = t(WORD[SIZE][plugin_->chosen(id, SIZE)]);
    what = first_that_fits({what + ", " + size + ", " + t(WORD[KEPT][plugin_->chosen(id, KEPT)]), what + ", " + size}, Font::BODY_LARGE, is == Is::DONE ? w_ - beside_ : w_);
    ui::set_text(what_, plugin_->ours(id) ? what : t("other"));
    ui::put(what_, 0, 0);
    big_.hue(is == Is::DONE ? Hue::GREEN : Hue::INK);
    int under;
    if (is == Is::DONE) {
      egg_.set(plugin_->chosen(id, SIZE), plugin_->chosen(id, YOLK));
      big_.words(t("done"), 0, y);
      under = y + big_.height(t("done")) + gap;
      line(t("take_out"), 0, under);
    } else {
      const std::string time = clock_of(plugin_->left(id));
      big_.time(time, 0, y);
      under = y + big_.cap(time) + gap;
      lv_obj_set_pos(level_, 0, under);
      lv_obj_set_size(level_, w_, ui::mm(3));
      ui::set_level(level_, plugin_->share(id));
      line(is == Is::PAUSED ? t("paused") : tessera::fill(plugin_->text("ready_at"), "time", tessera::clock_text(plugin_->ends(id))), 0,
           under + ui::mm(3) + gap);
    }
    place(is == Is::DONE ? "ok" : "cancel", is == Is::DONE, key_h_);
  }

  EggTimer *plugin_;
  tessera::Text entity_;
  int w_ = 0, h_ = 0, foot_ = 0, key_x_ = 0, key_y_ = 0, key_w_ = 0, key_h_ = 0;
  int beside_ = 0;  // what the egg takes when they are ready
  int under_ = 0;  // where the choices end, and Start may begin
  Track track_[ROWS];
  Hero small_, big_;
  EggPicture egg_;
  lv_obj_t *line_{}, *what_{}, *level_{};
  Key key_;
};

// The eggs are ready: what to do, the egg, and one key. Any tap on it is that key. It goes by itself when Ready is over: tapped away
// on the card, a new boil, or ten minutes.
class EggPopup : public tessera::Popup {
 public:
  EggPopup(EggTimer *plugin, const std::string &entity) : plugin_(plugin), entity_(entity.c_str()) {}

  void open(const tessera::PopupContext &c) override {
    const std::string done = plugin_->text("done"), what = plugin_->text("take_out"), id = entity_.c_str();
    const int gap = ui::mm(3), key = std::max(ui::mm(9), ui::line_height(Font::BODY_LARGE) + ui::mm(2));
    // The egg under the close key, the words beside it.
    const int egg = std::min({c.height - c.key - key - 2 * gap, ui::mm(30), c.width * 40 / 78}), wide = EggPicture::width_for(egg);
    const int top = c.key + gap / 2, room = c.width - wide - gap;
    title_ = ui::label(c.parent, Font::HEADLINE);
    what_ = ui::label(c.parent, ui::text_width(what, Font::BODY_LARGE) <= room ? Font::BODY_LARGE : Font::BODY, theme::MUTED);
    ui::set_text(title_, done);
    ui::set_text(what_, what);
    ui::put(title_, 0, (c.key - ui::cap_height(Font::HEADLINE)) / 2, c.width - c.corner);
    ui::put(what_, 0, top + gap / 2, room);
    egg_.make(c.parent);
    egg_.lay(c.width - wide, top, egg);
    egg_.set(plugin_->chosen(id, SIZE), plugin_->chosen(id, YOLK));
    key_.make(c.parent);
    key_.place(0, top + egg + gap, c.width, key, plugin_->text("ok"));
    on_theme();
  }
  void on_interval(uint32_t) override {
    if (plugin_->is(std::string(entity_.c_str())) != Is::DONE) tessera::close_popup(plugin_);
  }
  void on_theme() override {
    ui::set_color(title_, Hue::GREEN);
    key_.fill(theme::ACCENT);
    egg_.again();
  }
  void on_tap() override {
    plugin_->seen(std::string(entity_.c_str()));
    tessera::refresh();
    tessera::close_popup(plugin_);
  }
  void on_dismiss() override {
    plugin_->dismissed(std::string(entity_.c_str()));
    tessera::refresh();
  }

 private:
  EggTimer *plugin_;
  tessera::Text entity_;
  EggPicture egg_;
  Key key_;
  lv_obj_t *title_{}, *what_{};
};

}  // namespace

tessera::Popup *make_popup(EggTimer *plugin, const std::string &entity) { return new EggPopup(plugin, entity); }
tessera::Tile *make_tile(EggTimer *plugin) { return new EggTile(plugin); }
tessera::Card *make_card(EggTimer *plugin) { return new EggCard(plugin); }

}  // namespace esphome::egg_timer
