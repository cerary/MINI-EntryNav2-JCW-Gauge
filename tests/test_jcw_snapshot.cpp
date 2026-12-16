// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Capture precisely the contract passed by the production coordinator (not design screenshots).
#include "app.hpp"
#include "jcw_draw.hpp"
#include <assert.h>
#include <string.h>
namespace ga {
pthread_mutex_t g_dataMutex=PTHREAD_MUTEX_INITIALIZER;
AppState::AppState():pedalPeak(-1),rpmPeak(-1),hasBrakePeak(false),brakeFull(0),visible(kVisUnknown),totalSeen(0),subscribedAt(-1),subscribedAtMs(-1),noDataLogged(false) {
    for (int p = 0; p < eng::kPropCount; ++p) { seen[p] = 0; lastOk[p] = false; }
}
AppState g_state;
long now=1000;
long monoMs(){ return now; }
}
static int state, themeSeen, draws;
static unsigned model;
static bool accept;
static jcw::View captured;
void jcw::draw(int s,const View& v,unsigned char* rgb) { state=s;captured=v;++draws;memset(rgb,0,1280*480*4); }
void jcw::drawTheme(int t,int s,const View& v,unsigned char* rgb) { themeSeen=t; jcw::draw(s,v,rgb); }
void jcw::releaseCache() {}
static bool sink(void*,unsigned m,const unsigned char* png,unsigned n) {
    assert(n>57 && png[0]==137);model=m;return accept;
}
int main(){
    using namespace ga;
    FrameSink out={0,&sink};invalidateScreens();
    assert(!renderScreen(out,0,kOnlyChanged));accept=true;
    assert(renderScreen(out,0,kOnlyChanged)); assert(draws==2 && state==10 && model==99);
    for(int i=0;i<20;++i) assert(!captured.ok[i]);
    assert(!renderScreen(out,0,kOnlyChanged));
    eng::Metrics& m=g_state.metrics;m.hasRpm=m.hasTorque=true;m.rpm=3000;m.torque=200;g_state.rpmPeak=4500;
    renderScreen(out,0,kOnlyChanged);assert(captured.ok[7] && fabs(captured.v[7]-62.83)<0.1);
    assert(captured.ok[46] && fabs(captured.v[46]-3000.0)<1e-6 && captured.ok[47] && fabs(captured.v[47]-4500.0)<1e-6);
    // Idle RPM jitter within 10 rpm step does not trigger redundant redraws
    int dRpm = draws;
    m.rpm = 3003;
    assert(!renderScreen(out,0,kOnlyChanged) && draws == dRpm);
    m.rpm = 3015;
    assert(renderScreen(out,0,kOnlyChanged) && draws == dRpm + 1);
    m.rpm = 3000;
    renderScreen(out,0,kOnlyChanged);
    // Brake scaling: stationary 23/100=0.23; moving with deceleration modulates smoothly by lonG
    m.hasBrake=true;m.brake=23;g_state.hasBrakePeak=true;g_state.brakeFull=23;
    renderScreen(out,0,kOnlyChanged);assert(captured.ok[3] && fabs(captured.v[3]-0.23)<1e-6);
    assert(captured.ok[17] && fabs(captured.v[17]-0.23)<1e-6);
    m.hasSpeed=true;m.speed=60;m.hasLon=true;m.lon=-0.425*eng::kAccelPerG;
    renderScreen(out,0,kOnlyChanged);assert(captured.ok[3] && fabs(captured.v[3]-0.54)<1e-6);
    assert(captured.ok[17] && fabs(captured.v[17]-0.54)<1e-6);
    m.brake=0;
    renderScreen(out,0,kOnlyChanged);assert(captured.ok[3] && captured.v[3]==0.0);
    assert(captured.ok[17] && fabs(captured.v[17]-0.54)<1e-6);
    // UTF-16 -> UTF-8 narrow() preserves Chinese HMI screen titles for screenForTitle()
    const unsigned short tripTitle[]={0x6CB9,0x8017,0x4E0E,0x884C,0x7A0B,0}; // 油耗与行程
    const unsigned short perfTitle[]={0x6027,0x80FD,0x8BA1,0x65F6,0};        // 性能计时
    const unsigned short vehTitle[]={0x8F66,0x8F86,0x72B6,0x6001,0};        // 车辆状态
    char u8[64];
    eng::narrow(tripTitle,u8,sizeof(u8)); assert(screenForTitle(u8)==1);
    eng::narrow(perfTitle,u8,sizeof(u8)); assert(screenForTitle(u8)==2);
    eng::narrow(vehTitle,u8,sizeof(u8));  assert(screenForTitle(u8)==3);
    m.hasBrake=false;m.hasLon=false;m.speed=0;m.hasSpeed=false;
    g_state.trip.speed(0,50);m.hasSpeed=true;m.speed=50;
    m.hasConsumption=true;g_state.trip.counterValue(0,100);g_state.trip.counterValue(1000,1100);
    // Before 8 L tank calibration completes, default B48 factor (1e-6 L/step) displays live fuel immediately
    renderScreen(out,1,kEverything);assert(model==1099 && state==15);
    assert(!captured.ok[22] && captured.ok[23] && captured.ok[24] && fabs(captured.v[24]-7.2)<1e-8 && !captured.ok[25]);
    g_state.cal.factor=2e-6;g_state.cal.calibrations=1;
    renderScreen(out,1,kOnlyChanged);assert(captured.ok[24] && fabs(captured.v[24]-14.4)<1e-8);
    assert(captured.ok[23] && !captured.ok[25]);
    m.speed=0;renderScreen(out,1,kOnlyChanged);assert(!captured.ok[24] && captured.ok[25]);
    now=4000;renderScreen(out,1,kOnlyChanged);assert(!captured.ok[25]);
    g_state.perf.speed(2000,0);g_state.perf.speed(3000,50);g_state.perf.speed(4000,100);
    renderScreen(out,2,kEverything);assert(state==16 && model==2099);
    assert(!captured.ok[29] && captured.ok[30] && captured.v[30]==2 && captured.v[31]==2);
    assert(captured.ok[32] && !captured.ok[33] && !captured.ok[34] && !captured.ok[35]);
    // Page 4 (Vehicle Status): state 17, model 3099, slots 38..45
    m.hasSteer=true;m.steer=-143.6;m.hasTempExt=true;m.tempExt=24.5;m.hasTempInt=true;m.tempInt=25.5;
    m.hasEvaporator=true;m.evaporator=6.0;m.hasBattery=true;m.battery=72.0;m.hasEngineStatus=true;m.engineStatus=2;
    m.hasAvgConsumption=true;m.avgConsumption=9.0;m.hasAvgSpeed=true;m.avgSpeed=34.1;
    renderScreen(out,3,kEverything);assert(state==17 && model==3099);
    assert(captured.ok[38] && fabs(captured.v[38]+143.6)<1e-6 && captured.ok[39] && fabs(captured.v[39]-24.5)<1e-6);
    assert(captured.ok[40] && captured.ok[41] && captured.ok[42] && captured.ok[43] && captured.v[43]==2);
    assert(captured.ok[44] && fabs(captured.v[44]-9.0)<1e-6 && captured.ok[45] && fabs(captured.v[45]-34.1)<1e-6);
    // Quantization: sub-display jitter does not trigger redundant PNG re-encode
    int dBefore = draws;
    m.steer = -143.62;
    assert(!renderScreen(out, 3, kOnlyChanged) && draws == dBefore);
    m.steer = -144.2;
    assert(renderScreen(out, 3, kOnlyChanged) && draws == dBefore + 1);
    // Switching theme forces redraw & passes extended real CDS slots (speed/fuel/steer/battery) on P0
    g_state.settings.color = jcw::kThemeM4Gt4;
    m.hasSpeed=true; m.speed=118; m.hasFuel=true; m.fuel=28.4;
    assert(renderScreen(out, 0, kOnlyChanged) && themeSeen == jcw::kThemeM4Gt4);
    assert(captured.ok[28] && fabs(captured.v[28]-118.0)<1e-6 && captured.ok[20] && fabs(captured.v[20]-28.4)<1e-6);
    assert(captured.ok[42] && fabs(captured.v[42]-72.0)<1e-6 && captured.ok[38] && fabs(captured.v[38]+144.2)<1e-6);
    g_state.settings.color = jcw::kThemeJcwRing;
    assert(renderScreen(out, 0, kOnlyChanged) && themeSeen == jcw::kThemeJcwRing);
    assert(!captured.ok[28] && !captured.ok[20]);
    releaseRenderer();
}
