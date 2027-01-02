// c++ -std=c++17 -Wall -Wextra -Icomponents/egg_timer tests/test_watch.cpp -o /tmp/test_watch && /tmp/test_watch
#include "watch.h"
#include <cstdio>
using namespace esphome::egg_timer;

static int failed = 0;
#define CHECK(what) ((what) ? void() : void((++failed, printf("line %d: %s\n", __LINE__, #what))))

constexpr uint32_t END = 1798877100;  // 2027-01-02T08:05:00Z
static const Heard REST{"idle", "", "0:05:00", ""};
static const Heard OLD{"idle", "finished", "0:05:00", ""};
static const Heard RUN{"active", "started", "0:06:00", "2027-01-02T08:05:00+00:00"};
static const Heard FINISHED{"idle", "finished", "0:05:00", ""};
static const Heard CANCELLED{"idle", "cancelled", "0:05:00", ""};

struct Screen {
  Watch watch;
  int ours = 360;
  uint32_t ms = 1000, epoch = END;
  int ready = 0, runs = 0, stopped = 0;
  void hear(const Heard &h, int for_ms = 3000) {
    for (int i = 0; i < for_ms; i += 250, ms += 250) {
      const News n = watch.feed(h, ours, ms, epoch);
      ready += n == News::READY, runs += n == News::RUNS, stopped += n == News::STOPPED;
    }
  }
};

int main() {
  CHECK(seconds_in("0:06:00") == 360);
  CHECK(seconds_in("") == 0);
  CHECK(moment_of("2027-01-02T08:05:00+00:00") == END);
  CHECK(moment_of("2027-01-02T09:05:00+01:00") == END);
  CHECK(moment_of("2027-01-02T08:05:00.123456+00:00") == END);
  CHECK(moment_of("unknown") == 0);
  { Screen s; s.hear(REST); s.hear(RUN); CHECK(s.runs == 1); s.hear(FINISHED, 60000); CHECK(s.ready == 1 && s.stopped == 0); }
  // Cancelled; also with the finish of the last boil still there when the state arrives.
  { Screen s; s.hear(RUN); s.hear(CANCELLED); CHECK(s.ready == 0 && s.stopped == 1); }
  { Screen s; s.hear(OLD); s.hear({"active", "finished", "0:05:00", ""}, 500); s.hear(RUN);
    s.hear({"idle", "started", "0:06:00", ""}, 500); s.hear(CANCELLED); CHECK(s.ready == 0 && s.stopped == 1); }
  // The finish comes late: waited for.
  { Screen s; s.hear(RUN); s.hear({"idle", "started", "0:05:00", ""}, 5000); s.hear(FINISHED); CHECK(s.ready == 1); }
  // The length goes back before the state does.
  { Screen s; s.hear(RUN); s.hear({"active", "started", "0:05:00", ""}, 500); s.hear(FINISHED); CHECK(s.ready == 1); }
  // Something else started it; or Done was tapped already.
  { Screen s; s.hear({"active", "started", "0:10:00", ""}); s.hear(FINISHED); CHECK(s.ready == 0 && s.stopped == 1); }
  { Screen s; s.ours = 0; s.hear(RUN); s.hear(FINISHED); CHECK(s.ready == 0); }
  { Screen s; s.hear(RUN); s.hear(FINISHED, 500); s.ours = 0; s.hear(FINISHED); CHECK(s.ready == 0); }
  // Old news after a start of the screen.
  { Screen s; s.hear({"", "", "", ""}); s.hear(OLD); CHECK(s.ready == 0 && s.stopped == 0); }
  // Paused and on again; two boils in a row.
  { Screen s; s.hear(RUN); s.hear({"paused", "paused", "0:06:00", ""}); s.hear(RUN); s.hear(FINISHED); s.hear(RUN); s.hear(FINISHED);
    CHECK(s.ready == 2); }
  // Home Assistant restarts, during the boil and after it.
  { Screen s; s.hear(RUN); s.hear({"unavailable", "started", "0:06:00", ""}); s.hear(RUN); s.hear(FINISHED);
    s.hear({"unavailable", "finished", "0:05:00", ""}); s.hear(FINISHED); CHECK(s.ready == 1); }
  // Heard too late to matter.
  { Screen s; s.hear(RUN); s.epoch = END + READY_S; s.hear(FINISHED); CHECK(s.ready == 0 && s.stopped == 1); }
  printf(failed ? "%d failed\n" : "ok\n", failed);
  return failed != 0;
}
