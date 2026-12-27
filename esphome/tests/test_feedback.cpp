#include "../components/shbtn2_button/shbtn2_feedback.h"

#include <cassert>

using namespace shbtn2_feedback;

static bool is(const Pattern &p, const Pattern &q) {
  return p.red == q.red && p.green == q.green && p.blue == q.blue;
}

int main() {
  Pattern p{};
  Feedback f;
  assert(!f.update(0, false, 10000, &p) && !f.busy());

  // Pending waits for the clear, then ACK: green, then off.
  f.pending(100);
  assert(!f.update(100, true, 10000, &p) && !f.busy());
  assert(f.update(200, false, 10000, &p) && is(p, kPending) && !f.busy());
  f.delivered(3000);
  assert(f.busy());
  assert(f.update(3000, false, 10000, &p) && is(p, kAck));
  assert(!f.update(3999, false, 10000, &p) && f.busy());
  assert(f.update(4000, false, 10000, &p) && is(p, kOff) && !f.busy());

  // NACK after the timeout, once; a late delivery still shows green.
  f.pending(10000);
  assert(f.update(10000, false, 10000, &p) && is(p, kPending));
  f.pending(15000);  // Further events do not restart the timeout.
  assert(!f.update(19999, false, 10000, &p));
  assert(f.update(20000, false, 10000, &p) && is(p, kNack));
  assert(f.update(21500, false, 10000, &p) && is(p, kOff));
  assert(!f.update(40000, false, 10000, &p));
  f.delivered(40000);
  assert(f.update(40000, false, 10000, &p) && is(p, kAck));

  // An unconfirmed clear delays the result only briefly.
  Feedback g;
  g.delivered(0);
  assert(!g.update(0, true, 10000, &p) && g.busy());
  assert(!g.update(999, true, 10000, &p));
  assert(g.update(1000, true, 10000, &p) && is(p, kAck));

  // Home Assistant has status_wait to set the LEDs, else they go off.
  Feedback s;
  s.set_status_wait(3000);
  s.pending(0);
  assert(s.update(0, false, 10000, &p) && is(p, kPending));
  s.delivered(100);
  assert(!s.update(3099, false, 10000, &p) && s.busy());
  assert(s.update(3100, false, 10000, &p) && is(p, kOff) && !s.busy());

  s.pending(4000);
  s.delivered(4100);
  assert(s.update(4100, false, 10000, &p) && is(p, kPending));
  s.manual(4200, Pattern{2, 1, 2});
  assert(s.busy());
  assert(s.update(4200, false, 10000, &p) && is(p, kAck) && !s.busy());
  assert(!s.update(60000, false, 10000, &p));  // Stays as set.

  // Setting LEDs before delivery also ends the pending blink without red.
  s.pending(70000);
  s.manual(70000, Pattern{1, 2, 2});
  assert(s.update(70000, false, 10000, &p) && is(p, kNack));
  assert(!s.update(90000, false, 10000, &p));
}
