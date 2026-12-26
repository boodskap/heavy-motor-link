// The plant's example program and the unit's rules together, with the relays between them, stepped every
// 10 ms. The PLC program is turned into C by MATIEC and is the same text that a plant would load.
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "motor_logic.h"
#include "iec_std_lib.h"
IEC_TIME __CURRENT_TIME;
BOOL __DEBUG;
extern unsigned long long common_ticktime__;
#include "Res0.c"
unsigned long long common_ticktime__ = 10000000ULL;

static int bad = 0, done = 0;
#define CHECK(x) (++done, (x) ? 0 : (++bad, printf("FAILED line %d: %s\n", __LINE__, #x)))
#define PLC(name) (INST0.LINK.name.value)

struct Plant {
  motor::Control unit;
  motor::Inputs in;
  uint64_t t = 1000;
  // What can go wrong between the two
  bool k1Stuck = false, k1Dead = false, k2Stuck = false, k1WireOff = false, unitDead = false, plcStopped = false;
  bool breakerStuck = false, breakerDead = false, chosen = true, ready = true, protection = true, chain = true, release = false;
  bool readyDropsWhenStarted = true, byOthers = false, receiver = true, inputsDead = false, auxOpen = false, bounce = false;
  uint64_t breakerDelay = 200, plcScan = 10;
  bool k1 = false, k2 = false, breaker = false, wasRun = false, horn = false;
  uint64_t runSince = 0, k1Since = 0;
  int starts = 0, warnings = 0, others = 0;

  Plant() {
    unit.settings.restS = 60;
    unit.settings.mostStarts = 100;
    unit.settings.proofS = 45;
    unit.settings.releaseMs = 45000;
    unit.settings.longestRunMin = UINT32_MAX;
    unit.begin(t);
    memset(&INST0, 0, sizeof(INST0));
    RES0_init__();
    in.power = true;
    run(1300);
    CHECK(PLC(LOCKED));
    press();  // the first release after the PLC has started
    run(65000);
  }
  void step() {
    t += 10;
    if (receiver) unit.heard(t);
    k1 = k1Stuck || (!k1Dead && !unitDead && unit.permit());
    k2 = k2Stuck || (!unitDead && unit.startPulse(t));
    __CURRENT_TIME.tv_sec = t / 1000;
    __CURRENT_TIME.tv_nsec = (t % 1000) * 1000000;
    if (!plcStopped && t % plcScan == 0) {
      PLC(RUNPERMIT) = k1 && !k1WireOff;
      PLC(NOPERMIT) = !k1;
      PLC(STARTREQUEST) = k2;
      PLC(LINKCHOSEN) = chosen;
      PLC(READYTOSTART) = ready && !(readyDropsWhenStarted && PLC(RUN));
      PLC(PROTECTIONOK) = protection;
      PLC(STOPCHAINOK) = chain;
      PLC(RUNNING) = breaker && !auxOpen && !bounce;
      PLC(RELEASE) = release;
      if (inputsDead) PLC(RUNPERMIT) = PLC(NOPERMIT) = PLC(STARTREQUEST) = PLC(LINKCHOSEN) = PLC(READYTOSTART) = PLC(PROTECTIONOK) = PLC(STOPCHAINOK) = PLC(RUNNING) = PLC(RELEASE) = false;
      RES0_run__(0);
    }
    const bool run = !plcStopped && PLC(RUN) && protection && chain;  // both also act without the program
    if (run != wasRun) runSince = t;
    wasRun = run;
    if (!plcStopped && PLC(HORN) && !horn) warnings++;
    horn = !plcStopped && PLC(HORN);
    const bool wanted = run ? t - runSince >= breakerDelay && !breakerDead : false;
    const bool next = breakerStuck ? breaker || wanted : wanted || (byOthers && protection && chain);
    if (next && !breaker && !byOthers) CHECK(horn);  // it sounds until the motor is on
    if (next && !breaker) byOthers ? others++ : starts++;
    breaker = next;
    in.remote = !plcStopped && PLC(TOREMOTE);
    in.tripped = plcStopped || !PLC(TOHEALTHY);
    in.contact = breaker && !auxOpen;
    in.supplyOk = (!plcStopped && PLC(TOREADY)) || breaker || unit.permit();
    if (!unitDead) unit.step(in, t);
    // Never without its warning, and never without the request
    CHECK(starts <= warnings);
  }
  void run(uint64_t ms) { for (uint64_t end = t + ms; t < end;) step(); }
  bool ask() { return unit.order(true, in, t); }
  void stop() { unit.order(false, in, t); }
  // The PLC restarts. With its memory, or without
  void restart(uint64_t outage, bool keep) {
    const bool released = PLC(RELEASED), ours = PLC(OURS);
    const int seen = PLC(SEEN);
    plcStopped = true;
    run(outage);
    memset(&INST0, 0, sizeof(INST0));
    RES0_init__();
    if (keep) { PLC(RELEASED) = released; PLC(OURS) = ours; PLC(SEEN) = seen; }
    plcStopped = false;
  }
  void press() { release = true; run(200); release = false; run(3500); }
  void started() { CHECK(ask()); run(15000); CHECK(breaker); CHECK(starts == 1); CHECK(!unit.notObeyed()); }
};

int main() {
  // A normal start with its warning, a long run, a stop, and the next start
  for (uint64_t scan : {10, 50, 100}) { Plant p; p.plcScan = scan; CHECK(!p.breaker); CHECK(p.ask()); p.run(9500); CHECK(p.horn); CHECK(!p.breaker); p.run(2000); CHECK(!p.horn); CHECK(p.breaker);
    CHECK(p.starts == 1); CHECK(p.warnings == 1); CHECK(p.unit.running()); p.run(48ull * 3600000 / 40); CHECK(p.breaker);
    p.stop(); p.run(500); CHECK(!p.breaker); CHECK(!p.unit.notObeyed()); CHECK(PLC(FAULT) == 0); CHECK(!PLC(LOCKED));
    p.run(61000); CHECK(p.starts == 1); CHECK(p.ask()); p.run(12000); CHECK(p.breaker); CHECK(p.starts == 2); CHECK(p.warnings == 2); }
  // Stop during the warning
  { Plant p; CHECK(p.ask()); p.run(5000); p.stop(); p.run(60000); CHECK(p.starts == 0); CHECK(!p.unit.notObeyed()); CHECK(!PLC(LOCKED)); CHECK(p.ask()); p.run(12000); CHECK(p.breaker); }
  // The plant is not ready: refused at once, and not remembered
  { Plant p; p.ready = false; p.run(100); CHECK(!p.ask()); CHECK(p.unit.refused() == motor::Reason::kSupply); p.ready = true; p.run(60000); CHECK(p.starts == 0); }
  // It stops being ready during the warning
  { Plant p; CHECK(p.ask()); p.run(5000); p.ready = false; p.run(1000); p.ready = true; p.run(60000); CHECK(p.starts == 0); CHECK(p.unit.notObeyed()); CHECK(!p.ask()); p.press(); p.run(60000); CHECK(p.ask()); p.run(12000); CHECK(p.breaker); }
  // Trip, stop button, unit dead, plant takes over: each stops it, and it stays off
  for (int k = 0; k < 4; k++) { Plant p; p.started();
    if (k == 0) p.protection = false;
    if (k == 1) p.chain = false;
    if (k == 2) p.unitDead = true;
    if (k == 3) p.chosen = false;
    p.run(200); CHECK(!p.breaker); p.protection = p.chain = p.chosen = true; p.unitDead = false; p.run(120000); CHECK(p.starts == 1);
    if (k < 2) { CHECK(PLC(LOCKED)); CHECK(!p.ask()); p.press(); CHECK(!PLC(LOCKED)); }
    else CHECK(!PLC(LOCKED));
    if (k != 2) { p.run(61000); CHECK(p.ask()); p.run(12000); CHECK(p.starts == 2); } }
  // An emergency stop is latched while the motor stands still: no start until released by a person
  { Plant p; p.chain = false; p.run(5000); p.chain = true; p.run(5000); CHECK(!p.ask()); p.press(); CHECK(p.ask()); }
  // Release does nothing while something is wrong, or while it runs
  { Plant p; p.protection = false; p.run(1000); p.press(); CHECK(PLC(LOCKED)); p.protection = true; p.run(100); CHECK(PLC(LOCKED)); p.press(); CHECK(!PLC(LOCKED)); }
  { Plant p; p.started(); p.press(); CHECK(p.breaker); CHECK(p.starts == 1); }
  // K1 sticks closed. The plant can't see that by itself: the motor runs on, the unit says so, the stop button works for good
  { Plant p; p.started(); p.k1Stuck = true; p.stop(); p.run(60000); CHECK(p.breaker); CHECK(p.unit.notObeyed()); p.chain = false; p.run(200); CHECK(!p.breaker); p.chain = true; p.run(100000);
    CHECK(p.starts == 1); p.press(); CHECK(PLC(LOCKED)); p.run(70000); CHECK(!p.ask()); p.k1Stuck = false; p.run(1000); p.press(); CHECK(!PLC(LOCKED)); }
  // K1 stuck from the beginning, or its wire off: no start
  { Plant p; p.k1Stuck = true; p.run(60000); CHECK(p.starts == 0); }
  { Plant p; p.k1WireOff = true; p.ask(); p.run(60000); CHECK(p.starts == 0); CHECK(PLC(FAULT) == 1); CHECK(PLC(LOCKED)); }
  { Plant p; p.started(); p.k1WireOff = true; p.run(3000); CHECK(!p.breaker); CHECK(p.unit.waitsForReset()); }
  { Plant p; p.k1Dead = true; p.ask(); p.run(60000); CHECK(p.starts == 0); CHECK(p.unit.notObeyed()); }
  // K2 sticks: found at rest, and no second start after a run
  { Plant p; p.k2Stuck = true; p.run(1000); CHECK(PLC(FAULT) == 2); CHECK(!p.ask()); p.run(60000); CHECK(p.starts == 0); }
  { Plant p; p.started(); p.k2Stuck = true; p.run(5000); CHECK(p.breaker); p.chain = false; p.run(200); p.chain = true; p.run(100000); CHECK(p.starts == 1); CHECK(PLC(LOCKED)); }
  // Both stick while it runs, then somebody presses and lets go of the stop button
  { Plant p; p.started(); p.k1Stuck = p.k2Stuck = true; p.chain = false; p.run(200); p.chain = true; p.run(100000); p.press(); p.run(60000); CHECK(p.starts == 1); }
  // The breaker does not close, does not open, or closes by itself
  { Plant p; p.breakerDead = true; p.ask(); p.run(40000); CHECK(PLC(FAULT) == 3); CHECK(!PLC(RUN)); p.run(10000); CHECK(p.unit.notObeyed()); p.breakerDead = false; p.run(100000); CHECK(p.starts == 0); }
  { Plant p; p.started(); p.breakerStuck = true; p.stop(); p.run(50000); CHECK(PLC(FAULT) == 5); CHECK(p.unit.notObeyed()); CHECK(p.unit.running()); p.press(); CHECK(PLC(LOCKED)); CHECK(p.unit.notObeyed()); }
  { Plant p; p.byOthers = true; p.run(2000); CHECK(PLC(FAULT) == 4); p.run(50000); CHECK(p.unit.notObeyed()); }
  // Something else stops it: it stays off
  { Plant p; p.started(); p.breakerDead = true; p.run(100); p.breakerDead = false; p.run(100000); CHECK(p.starts == 1); CHECK(PLC(FAULT) == 6); }
  // The plant runs it itself and then chooses the link: no alarm, no stop, and no start by the link before it has stopped
  { Plant p; p.chosen = false; p.byOthers = true; p.run(60000); p.chosen = true; p.run(60000); CHECK(p.breaker); CHECK(!p.unit.notObeyed()); CHECK(PLC(FAULT) == 0); CHECK(!p.ask());
    p.byOthers = false; p.run(61000); CHECK(p.ask()); p.run(12000); CHECK(p.breaker); }
  // The PLC stops while the motor runs. It stays off, and asks for a person only if the memory is gone
  for (int keep = 0; keep < 2; keep++) { Plant p; p.started(); p.restart(1000, keep); CHECK(!p.breaker); CHECK(!p.unit.permit()); p.run(100000); CHECK(p.starts == 1); CHECK(PLC(LOCKED) == !keep); }
  // It was locked, and restarts: still locked, with or without its memory
  for (int keep = 0; keep < 2; keep++) { Plant p; p.started(); p.chain = false; p.run(500); p.chain = true; p.run(1000); p.restart(5000, keep); p.run(70000); CHECK(PLC(LOCKED)); CHECK(!p.ask()); p.press(); CHECK(p.ask()); }
  // The PLC restarts while both requests are there
  { Plant p; p.k1Stuck = p.k2Stuck = true; p.restart(1000, true); p.run(60000); CHECK(p.starts == 0); }
  // It restarts and the breaker has stayed closed: the program remembers that it was its own motor
  { Plant p; p.started(); p.breakerStuck = true; p.restart(5000, true); p.run(31000); CHECK(PLC(FAULT) == 5); p.run(50000); CHECK(p.breaker); CHECK(p.unit.notObeyed()); CHECK(p.unit.running());
    p.breakerStuck = false; p.run(1000); CHECK(!p.breaker); CHECK(PLC(LOCKED)); p.press(); CHECK(!p.unit.notObeyed()); CHECK(!PLC(LOCKED)); }
  // The plant is chosen while the motor runs, and the breaker is stuck
  { Plant p; p.started(); p.breakerStuck = true; p.chosen = false; p.run(90000); CHECK(PLC(FAULT) == 5); CHECK(p.unit.notObeyed()); }
  // A release button that is stuck or taped releases nothing, also not after a restart
  { Plant p; p.started(); p.release = true; p.chain = false; p.run(500); p.chain = true; p.restart(5000, true); p.run(70000); CHECK(PLC(LOCKED)); CHECK(!p.ask()); p.release = false; p.run(1500); p.press(); CHECK(!PLC(LOCKED)); }
  // Somebody at the plant starts the motor during the horn
  { Plant p; CHECK(p.ask()); p.run(5000); p.byOthers = true; p.run(2000); CHECK(PLC(FAULT) == 4); CHECK(!p.unit.permit()); p.run(50000); CHECK(p.unit.notObeyed()); CHECK(p.starts == 0);
    p.byOthers = false; p.run(1000); p.press(); CHECK(!PLC(LOCKED)); CHECK(!p.unit.waitsForReset()); }
  // K1 stays in after a stop by the selector
  { Plant p; p.started(); p.k1Stuck = true; p.chosen = false; p.run(200); CHECK(!p.breaker); p.run(131000); CHECK(PLC(FAULT) == 7); CHECK(PLC(LOCKED)); }
  // The receiver is not heard any more
  { Plant p; p.started(); p.receiver = false; p.run(14 * 60000); CHECK(p.breaker); p.run(2 * 60000); CHECK(!p.breaker); p.receiver = true; p.run(100000); CHECK(p.starts == 1); CHECK(!PLC(LOCKED)); }
  // The plant releases while something needed for a start is missing: the unit's own lock goes all the same
  { Plant p; p.started(); p.chain = false; p.run(500); p.chain = true; p.run(3000); CHECK(p.unit.waitsForReset()); p.ready = false; p.press(); CHECK(!p.unit.waitsForReset()); CHECK(!p.ask()); CHECK(p.unit.refused() == motor::Reason::kSupply); }
  // The breaker is stuck, and the inputs say nothing for a while: in the first round after a restart, for half a
  // second, for five, or at the auxiliary contact alone. The alarm stays
  for (int k = 0; k < 4; k++) { Plant p; p.started(); p.breakerStuck = true;
    if (k == 0) { p.inputsDead = true; p.restart(5000, true); p.run(10); p.inputsDead = false; }
    if (k == 1 || k == 2) { p.inputsDead = true; p.run(k == 1 ? 500 : 5000); p.inputsDead = false; }
    if (k == 3) { p.chosen = false; p.run(1000); p.auxOpen = true; p.run(10); p.auxOpen = false; }
    p.run(300000); CHECK(p.breaker); CHECK(PLC(FAULT) == 5); CHECK(PLC(LOCKED)); CHECK(p.unit.notObeyed()); }
  // The breaker closed by itself, and the PLC restarts: still an alarm at both places
  { Plant p; p.byOthers = true; p.run(60000); CHECK(PLC(FAULT) == 4); CHECK(p.unit.notObeyed()); p.restart(3000, true); p.run(100000); CHECK(PLC(FAULT) == 5); CHECK(p.unit.notObeyed()); }
  // A taped release button, and the inputs lose their voltage for a moment
  for (int ms : {10, 200, 5000}) { Plant p; p.release = true; p.run(1000); p.chain = false; p.run(1000); p.chain = true; p.run(1000); CHECK(PLC(LOCKED)); p.inputsDead = true; p.run(ms); p.inputsDead = false; p.run(70000);
    CHECK(PLC(LOCKED)); CHECK(!p.ask()); p.release = false; p.run(2000); p.press(); CHECK(!PLC(LOCKED)); }
  // The auxiliary contact bounces at the PLC's input when it closes: no fault
  { Plant p; CHECK(p.ask()); while (!p.breaker) p.step(); p.run(20); p.bounce = true; p.run(10); p.bounce = false; p.run(5000); CHECK(PLC(FAULT) == 0); CHECK(PLC(RUN)); }
  // A slow breaker: the horn sounds until it closes
  { Plant p; p.breakerDelay = 18000; CHECK(p.ask()); p.run(27000); CHECK(p.horn); CHECK(!p.breaker); p.run(2000); CHECK(p.breaker); CHECK(!p.horn); }
  // The first fault stays until the release, a worse one replaces it, and a restart forgets neither
  { Plant p; p.started(); p.breakerStuck = true; p.stop(); p.run(40000); p.breakerStuck = false; p.run(2000); p.k2Stuck = true; p.run(2000); CHECK(PLC(FAULT) == 5); p.restart(1000, true); p.run(1000); CHECK(PLC(FAULT) == 5);
    p.k2Stuck = false; p.run(1000); p.press(); CHECK(PLC(FAULT) == 0); }
  // Whose motor it is
  { Plant p; CHECK(PLC(TAKEN)); p.chosen = false; p.run(100); CHECK(!PLC(TAKEN)); p.byOthers = true; p.run(1000); p.chosen = true; p.run(1000); CHECK(!PLC(TAKEN)); CHECK(PLC(FAULT) == 0);
    p.byOthers = false; p.run(1000); CHECK(PLC(TAKEN)); }
  // The plant's own starts don't use up the unit's
  { Plant p; p.unit.settings.mostStarts = 2; p.unit.settings.countOthers = false; p.chosen = false; for (int i = 0; i < 5; i++) { p.byOthers = true; p.run(1000); p.byOthers = false; p.run(1000); } p.chosen = true; p.run(61000); CHECK(p.ask()); }
  printf("%d checks of the plant's program, %d failed\n", done, bad);
  return bad != 0;
}
