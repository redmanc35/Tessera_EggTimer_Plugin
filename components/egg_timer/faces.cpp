// The tile (the time and the yolk; a tap opens the card) and the card (four rows of choices, the time and Start; then the countdown).
#include "egg_picture.h"
#include "egg_timer.h"
#include "key.h"

namespace esphome::egg_timer {
namespace {

// Words in the largest of the screen's fonts that they fit in.
Font fitting(const std::string &words, int width, int height) {
  for (Font f : {Font::VALUE, Font::HEADLINE, Font::BODY_LARGE, Font::TITLE})
    if (ui::cap_height(f) <= height && ui::text_width(words, f) <= width) return f;
  return Font::BODY;
}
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

// The time or a word, by itself: digits in the largest digits there are, words in the words' own font.
class Hero {
 public:
  void make(lv_obj_t *parent, int w, int h) {
    w_ = w, h_ = h;
    digits_ = ui::value(parent, Font::VALUE);
    face_ = ui::fit("00:00", w, h);
    ui::set_value_font(digits_, face_);
    word_ = ui::label(parent, Font::HEADLINE);
  }
  int cap() const { return ui::cap_height(face_); }
  int word_cap(const std::string &t) const { return ui::cap_height(fitting(t, w_, h_)); }
  void time(const std::string &t, int x, int y) {
    ui::show(word_, false), ui::show(digits_, true);
    const bool hours = t.size() > 5;
    ui::set_value_font(digits_, hours ? ui::fit(t, w_, h_) : face_);
    ui::set_value(digits_, t);
    ui::put(digits_, x, y);
  }
  void word(const std::string &t, int x, int y) {
    ui::show(digits_, false), ui::show(word_, true);
    ui::set_font(word_, fitting(t, w_, h_));
    ui::set_text(word_, t);
    ui::put(word_, x, y);
  }
  void there(bool yes) { if (!yes) ui::show(digits_, false), ui::show(word_, false); }
  void hue(Hue h) { ui::set_color(digits_, h), ui::set_color(word_, h); }

 private:
  lv_obj_t *digits_{}, *word_{};
  Font face_ = Font::VALUE;
  int w_ = 0, h_ = 0;
};

class EggTile : public tessera::Tile {
 public:
  explicit EggTile(EggTimer *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    w_ = c.width, h_ = c.height, index_ = c.tile, entity_ = c.entity;
    name_ = ui::label(c.parent, Font::TITLE);
    lv_obj_set_width(name_, w_);
    lv_label_set_long_mode(name_, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_height(name_, ui::line_height(Font::TITLE));
    ui::set_text(name_, *c.name ? c.name : plugin_->text("name"));
    const int under = ui::put(name_, 0, 0), foot = ui::cap_height(Font::BODY), gap = ui::mm(2);
    line_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    top_ = under + gap, room_ = h_ - foot - gap - top_;
    // The egg: at the right over the whole height, or on a standing tile between the name and the time.
    const bool standing = h_ * 100 > w_ * 85;
    int egg = std::min(standing ? room_ * 58 / 100 : h_, ui::mm(60));
    if (standing) egg = std::min(egg, w_ * 100 / 78);
    beside_ = standing ? 0 : EggPicture::width_for(egg) + ui::mm(2);
    egg_.make(c.parent);
    egg_.lay(w_ - EggPicture::width_for(egg), standing ? top_ : (h_ - egg) / 2, egg);
    hero_.make(c.parent, w_ - beside_, standing ? room_ - egg - gap : room_);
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
    // The figure and its line are one group, standing on the foot.
    const int y = h_ - ui::cap_height(Font::BODY) - ui::mm(2);
    // The egg is what this timer is for, so it is not there for another one, nor while there is something to put right.
    const bool egg = is == Is::REST || is == Is::STARTING || is == Is::DONE || ((is == Is::RUNS || is == Is::PAUSED) && plugin_->ours(id));
    if (egg) egg_.set(plugin_->chosen(id, SIZE), plugin_->chosen(id, YOLK));
    egg_.show(egg);
    const int wide = egg ? w_ - beside_ : w_;
    lv_obj_set_width(name_, wide);  // a long name ends in dots before the egg
    std::string line = t(WORD[YOLK][plugin_->chosen(id, YOLK)]);
    hero_.hue(is == Is::RUNS ? Hue::ORANGE : is == Is::DONE ? Hue::GREEN : Hue::INK);
    switch (is) {
      case Is::NO_TIMER: line = t("choose"); break;
      case Is::GONE: line = t("gone"); break;
      case Is::FAILED: line = t("failed"); break;
      case Is::STARTING: line = t("starting"); break;
      case Is::PAUSED: line = t("paused"); break;
      case Is::DONE: line = first_that_fits({t("cool"), line}, Font::BODY, wide); break;
      case Is::RUNS: line = plugin_->ours(id) ? line : t("other"); break;
      default: line = line + ", " + t(WORD[SIZE][plugin_->chosen(id, SIZE)]);
    }
    if (is == Is::DONE) hero_.word(t("done"), 0, y - hero_.word_cap(t("done")));
    else hero_.time(clock_of(is == Is::RUNS || is == Is::PAUSED ? plugin_->left(id) : plugin_->seconds()), 0, y - hero_.cap());
    lv_obj_set_size(line_, wide, ui::line_height(Font::BODY));
    lv_label_set_long_mode(line_, LV_LABEL_LONG_MODE_DOTS);
    ui::set_text(line_, line);
    ui::put(line_, 0, h_ - ui::cap_height(Font::BODY));
  }

  EggTimer *plugin_;
  tessera::Text entity_;
  int w_ = 0, h_ = 0, index_ = -1, top_ = 0, room_ = 0, beside_ = 0;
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
    on_ = ui::block(track_, theme::ACCENT);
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
    const auto ground = ui::color(theme::ACCENT);
    for (int i = 0; i < COUNT[row_]; ++i) ui::set_color(word_[i], i == at ? ink_on(ground) : theme::INK);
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
    small_.time(clock_of(plugin_->seconds()), 0, h_ - body - ui::mm(2) - small_.cap());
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
    what = first_that_fits({what + ", " + size + ", " + t(WORD[KEPT][plugin_->chosen(id, KEPT)]), what + ", " + size}, Font::BODY_LARGE, w_);
    ui::set_text(what_, plugin_->ours(id) ? what : t("other"));
    ui::put(what_, 0, 0);
    big_.hue(is == Is::DONE ? Hue::GREEN : Hue::INK);
    int under;
    if (is == Is::DONE) {
      big_.word(t("done"), 0, y);
      under = y + big_.word_cap(t("done")) + gap;
      line(t("cool"), 0, under);
    } else {
      big_.time(clock_of(plugin_->left(id)), 0, y);
      under = y + big_.cap() + gap;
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
  int under_ = 0;  // where the choices end, and Start may begin
  Track track_[ROWS];
  Hero small_, big_;
  lv_obj_t *line_{}, *what_{}, *level_{};
  Key key_;
};

}  // namespace

tessera::Tile *make_tile(EggTimer *plugin) { return new EggTile(plugin); }
tessera::Card *make_card(EggTimer *plugin) { return new EggCard(plugin); }

}  // namespace esphome::egg_timer
