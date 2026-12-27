#include "../components/shbtn2_button/shbtn2_battery.h"

#include <cassert>

using shbtn2_battery::percent;
using shbtn2_battery::volts;

int main() {
  assert(volts(1038) > 4.01f && volts(1038) < 4.02f);
  assert(percent(737) == 0 && percent(769) == 0 && percent(854) == 0);
  assert(percent(1038) == 79);
  assert(percent(1065) == 90 && percent(1066) == 100);
  assert(percent(1077) == 100 && percent(2000) == 100);
}
