// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include <assert.h>
#include "drive_stats.hpp"
int main(){
    eng::Trip t; double rate;
    t.counterValue(0, 50); t.counterValue(1000, 60);
    assert(!t.litresPerHour(3000, 1e-6, &rate)); // silence is not measured zero
    t.tick(10000, 0); assert(t.bars[0] < 0); // idle/unmeasured != coasting
    t.tick(50000, 0); assert(t.barCount == 5);
    eng::FuelCal c; eng::parseCal(c, "calibrations=2\nfactor=garbage\n");
    assert(c.calibrations == 0);
    eng::Trip cruise; cruise.speed(1000,72);
    for (long ms=1200;ms<=11000;ms+=200) cruise.tick(ms,0);
    assert(fabs(cruise.km-0.2)<1e-9); // change-only CDS, no extra speed event
    cruise.speed(11000,72); assert(fabs(cruise.km-0.2)<1e-9);
    eng::Perf p; p.speed(0,100);p.speed(1000,50);p.speed(2000,0);
    assert(p.rBrake > 27 && p.rBrake < 28);
    return 0;
}
