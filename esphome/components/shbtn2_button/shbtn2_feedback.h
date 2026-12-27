#pragma once

// Pure LED delivery feedback, host-tested. Outputs are red, green, blue (CMD2
// bytes 1-3), 1 = on, 2 = off, 5 = fast blink. Colours are inferred from the
// stock firmware (static analysis), not confirmed on hardware.
#include "shbtn2_power.h"

#include <stdint.h>

namespace shbtn2_feedback {

struct Pattern {
  uint8_t red, green, blue;
};

constexpr Pattern kPending{5, 5, 5}, kAck{2, 1, 2}, kNack{1, 2, 2}, kOff{2, 2, 2};
constexpr uint32_t kAckMs = 1000, kNackMs = 1500;
// Send anyway if the STM32 never confirms the event clear.
constexpr uint32_t kConfirmWaitMs = 1000;

class Feedback {
 public:
  // A new event is waiting for delivery.
  void pending(uint32_t now) {
    if (waiting_) return;
    waiting_ = true;
    failed_ = false;
    awaiting_ = false;
    since_ms_ = now;
    request(Want::kPending, now);
  }

  void delivered(uint32_t now) {
    waiting_ = false;
    awaiting_ = true;
    delivered_ms_ = now;
  }

  // 0: green on delivery. Otherwise the LEDs are left to Home Assistant for
  // this long, then switched off.
  void set_status_wait(uint32_t ms) { status_wait_ = ms; }

  // Home Assistant sets the LEDs itself: ends any running feedback.
  void manual(uint32_t now, const Pattern &pattern) {
    waiting_ = awaiting_ = showing_ = false;
    manual_ = pattern;
    request(Want::kManual, now);
  }

  // True while a result still has to be sent or is being shown.
  bool busy() const {
    return awaiting_ || showing_ || (want_ != Want::kNone && want_ != Want::kPending);
  }

  // Returns true if `out` must be sent now. `clear_open`: a CMD2 clear is not
  // yet confirmed; a second CMD2 would overwrite it.
  bool update(uint32_t now, bool clear_open, uint32_t ack_timeout, Pattern *out) {
    if (waiting_ && !failed_ && shbtn2_power::elapsed(now, since_ms_) >= ack_timeout) {
      failed_ = true;
      request(Want::kNack, now);
    }
    if (awaiting_ && shbtn2_power::elapsed(now, delivered_ms_) >= status_wait_)
    {
      awaiting_ = false;
      request(status_wait_ == 0 ? Want::kAck : Want::kRelease, now);
    }
    if (want_ != Want::kNone) {
      if (clear_open && shbtn2_power::elapsed(now, wanted_ms_) < kConfirmWaitMs) return false;
      const Want want = want_;
      want_ = Want::kNone;
      showing_ = want == Want::kAck || want == Want::kNack;
      if (showing_) {
        shown_ms_ = now;
        show_for_ = want == Want::kAck ? kAckMs : kNackMs;
      }
      *out = want == Want::kPending  ? kPending
             : want == Want::kAck    ? kAck
             : want == Want::kNack   ? kNack
             : want == Want::kManual ? manual_
                                     : kOff;
      return true;
    }
    if (showing_ && shbtn2_power::elapsed(now, shown_ms_) >= show_for_) {
      showing_ = false;
      *out = kOff;
      return true;
    }
    return false;
  }

 private:
  enum class Want : uint8_t { kNone, kPending, kAck, kNack, kManual, kRelease };
  void request(Want want, uint32_t now) {
    want_ = want;
    wanted_ms_ = now;
  }

  Want want_{Want::kNone};
  Pattern manual_{kOff};
  bool waiting_{false}, failed_{false}, showing_{false};
  bool awaiting_{false};
  uint32_t delivered_ms_{0}, status_wait_{0};
  uint32_t since_ms_{0}, wanted_ms_{0}, shown_ms_{0}, show_for_{0};
};

}  // namespace shbtn2_feedback
