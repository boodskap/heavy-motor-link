// Runs the real sketch against a pretend plant.
#include "heavy_motor_link.ino"

#include <cstdio>
#include <functional>
#include <vector>

uint32_t fakeTicks = 5000;
uint8_t fakeLevel[8] = {};
FakePower fakePower = {1};
FakeAdc fakeAdc;
FakeExpander expanderChip;
FakeSpi SPI;
std::map<uint8_t, int32_t> fakeSettings;

static int bad = 0, done = 0;
#define CHECK(x) (++done, (x) ? 0 : (++bad, printf("FAILED line %d: %s\n", __LINE__, #x)))

// ---------- The plant: closes its contactor on a request, opens it when the request is gone ----------
struct Plant {
  bool remote = true, healthy = true, ready = true, welded = false, stopButton = false, on = false;
  bool readyOnlyAtRest = true, radioBusy = false, wireOff = false, bridgedV = false, clampOff = false, wireLoose = false, receiver = true;
  uint32_t slowMs = 0;  // how long it takes to open the contactor after the request is gone
  double volts = 0.8;   // of the clamp while the motor runs: 160 A with 200 A for 1 V
  double charge = 0;    // of the capacitor behind the permit pin, 0 to 1
  uint8_t lastPermit = 0;
  int starts = 0;
  bool wasStart = false;
  uint32_t goneAt = 0;
} p;

int16_t fakeClamp() {
  if (p.clampOff) return 0;
  if (p.wireLoose) {  // picks up mains, until the chip's own resistor pulls it down
    if (fakeAdc.CH[0].CONFIG & 1) return 5;
    return int16_t((1.65 + 0.6 * sin(2 * M_PI * 50 * fakeTicks / 1024.0)) * 4096 / 3.6);
  }
  if (p.on && p.volts > 2) {  // far too much: the protection diodes cut it off below, and the middle rises
    const double v = 2.4 + p.volts * 1.41421356 * sin(2 * M_PI * 50 * fakeTicks / 1024.0);
    return int16_t((v < -0.5 ? 0 : v > 3.6 ? 3.6 : v < 0 ? 0 : v) * 4095 / 3.6);
  }
  const double t = fakeTicks / 1024.0, volts = p.on ? p.volts * 1.41421356 * sin(2 * M_PI * 50 * t) : 0;
  return int16_t((1.65 + volts) * 4096 / 3.6);
}
void digitalWrite(uint8_t pin, uint8_t level) {
  if (pin == D6 && level == LOW) expanderChip.select();
  if (pin == D7 && level != p.lastPermit) {  // only a change brings charge
    p.lastPermit = level;
    if (level) p.charge += (1 - p.charge) * 0.2;
  }
  fakeLevel[pin] = level;
}
// What happens when, in milliseconds from the start
struct Finished {};
struct Step { uint32_t ms; std::function<void()> what; };
std::vector<Step> plan;
size_t nextStep = 0;
uint32_t begunAt = 0;
bool radioPartStuck = false;
void vTaskDelay(uint32_t ticks) {
  if (!radioPartStuck) radioPartRuns();
  for (uint32_t i = 0; i < ticks; i++) {
    fakeTicks++;
    p.charge *= 1 - 1 / 480.0;
    const bool permit = p.charge > 0.4;
    const bool start = expanderChip.reg[0x14 + 1] & 16;
    if (start && !p.wasStart) p.starts++;
    p.wasStart = start;
    if (permit) p.goneAt = fakeTicks;
    if (p.remote && start && permit && p.healthy && !p.stopButton) p.on = true;
    if (!p.welded && (!p.healthy || p.stopButton || (p.remote && !permit && fakeTicks - p.goneAt >= p.slowMs))) p.on = false;
    fakeLevel[D4] = p.radioBusy && fakeTicks % 7 ? LOW : HIGH;
    expanderChip.reg[0x13] = uint8_t(~((p.remote ? 1 : 0) | (p.on ? 2 : 0) | (p.healthy ? 4 : 0) | (p.ready && !(p.readyOnlyAtRest && p.on) ? 8 : 0)));
    // The 24 V wire to the contacts is loose. A bridge at the unit's own terminals, from 24 to V, still reads closed
    if (p.wireOff) expanderChip.reg[0x13] = p.bridgedV ? uint8_t(~8) : 0xFF;
  }
  const uint32_t ms = uint64_t(fakeTicks - begunAt) * 1000 / 1024;
  if (p.receiver && ms % 60000 == 0) reported(true);
  while (nextStep < plan.size() && ms >= plan[nextStep].ms) plan[nextStep++].what();
  if (nextStep == plan.size()) throw Finished();
}

sensorlink::UnitReply ask(uint8_t action) {
  sensorlink::UnitOrder o;
  o.action = action;
  sensorlink::UnitReply r;
  r.result = sensorlink::kOrderRefused;
  r.why = sensorlink::kCannotDoThat;
  obeyOrder(o, r);
  return r;
}
int32_t value(uint8_t code, int32_t none = -999) {
  sensorlink::Report r;
  measure(r, 25);
  return r.values.get(code, none);
}

void play(std::vector<Step> steps) {
  plan = steps;
  nextStep = 0;
  begunAt = fakeTicks;
  control = motor::Control();
  inputs = motor::Inputs();
  contactsLost = true;
  motorNow = 0;
  lastWhy = 0;
  expanderChip = FakeExpander();
  setup();
  try { motorTask(nullptr); } catch (Finished&) {}
}

int main() {
  using namespace sensorlink;
  fakeSettings[kMotorMa] = 180000;
  fakeSettings[kClampAmps] = 200;
  fakeSettings[kRestS] = 60;
  fakeSettings[kMostStarts] = 50;

  // A normal run of several days, and what the receiver hears
  play({{0, [] { CHECK(ask(kStart).why == kUnitFault); }},
        {500, [] { CHECK(ask(kStart).why == kResting); CHECK(ask(kStart).waitS >= 59); CHECK(value(kRunning) == 0); CHECK(value(kRemoteAllowed) == 1);
                   CHECK(value(kTripped) == 0); CHECK(value(kSensorFault) == 0); CHECK(p.starts == 0); }},
        {61000, [] { CHECK(ask(kStart).result == kOrderTaken); CHECK(ask(kStart).why == kAlreadyRunning); }},
        {63000, [] { CHECK(p.on); CHECK(p.starts == 1); CHECK(reportNow()); CHECK(value(kRunning) == 1); CHECK(!reportNow()); CHECK(value(kRefusedWhy) == 0);
                     CHECK(abs(value(kCurrent) - 160000) < 3200); CHECK(unitState() == (kStateRunning | kStateRemote)); }},
        {100000000, [] { CHECK(p.on); CHECK(value(kRunTime) == 1665); CHECK(ask(kStop).result == kOrderTaken); }},
        {100001000, [] { CHECK(!p.on); CHECK(value(kRunning) == 0); CHECK(value(kNotObeyed) == 0); }}});

  // The radio keeps the bus busy most of the time: nothing changes for the motor
  p.radioBusy = true;
  play({{61000, [] { ask(kStart); }}, {63000, [] { CHECK(p.on); }}, {120000, [] { CHECK(p.on); ask(kStop); }}, {121000, [] { CHECK(!p.on); }}});
  p = Plant();

  // The plant is not ready: refused, with the plant's name on it, and not remembered
  p.ready = false;
  play({{61000, [] { CHECK(ask(kStart).why == kPlantSaysNo); CHECK(value(kRefusedWhy) == kPlantSaysNo); p.ready = true; }},
        {90000, [] { CHECK(!p.on); CHECK(p.starts == 0); CHECK(ask(kStart).result == kOrderTaken); }}, {92000, [] { CHECK(p.on); CHECK(value(kRefusedWhy) == 0); p = Plant(); }}, {92100, [] {}}});

  // Things that take the request back. It stays off when they are gone
  for (int k = 0; k < 5; k++)
    play({{61000, [] { ask(kStart); }},
          {63000, [k] { CHECK(p.on);
      if (k == 0) p.healthy = false;
      if (k == 1) p.remote = false;
      if (k == 2) p.stopButton = true;
      if (k == 3) expanderChip.broken = true;
      if (k == 4) p.receiver = false; }},
          {k < 4 ? 64500u : 990000u, [k] { CHECK(!control.permit()); CHECK(p.charge < 0.4); CHECK(value(kSensorFault) == (k == 3));
                         CHECK(value(kTripped) == (k == 3 ? -999 : k == 0)); p = Plant(); expanderChip.broken = false; }},
          {1100000, [] { CHECK(!p.on); CHECK(!control.permit()); }}});

  // After a stop at the plant the page has to wait until somebody there takes R away
  play({{61000, [] { ask(kStart); }}, {63000, [] { p.stopButton = true; }}, {64000, [] { p.stopButton = false; }},
        {130000, [] { CHECK(!p.on); CHECK(ask(kStart).why == kStoppedHere); CHECK(value(kRefusedWhy) == kStoppedHere); p.remote = false; }},
        {132000, [] { p.remote = true; }}, {133000, [] { CHECK(ask(kStart).result == kOrderTaken); }}, {134000, [] { CHECK(p.on); p = Plant(); }}, {134100, [] {}}});

  // A plant that takes 30 seconds to stop the motor is no fault, one that takes longer than proof_s is
  p.slowMs = 30000;
  play({{61000, [] { ask(kStart); }}, {63000, [] { ask(kStop); }}, {80000, [] { CHECK(p.on); CHECK(value(kRunning) == 1); CHECK(value(kNotObeyed) == 0); }},
        {160000, [] { CHECK(!p.on); CHECK(value(kNotObeyed) == 0); CHECK(ask(kStart).result == kOrderTaken); ask(kStop); p = Plant(); }}, {161000, [] {}}});
  p = Plant(); p.welded = true;
  play({{61000, [] { ask(kStart); }}, {63000, [] { ask(kStop); }}, {110000, [] { CHECK(value(kNotObeyed) == 1); CHECK(ask(kStart).why == kStillStopping); p = Plant(); }}, {110100, [] {}}});

  // The plant runs the motor itself
  play({{100, [] { p.remote = false; p.on = true; }}, {90000, [] { CHECK(value(kRunning) == 1); CHECK(value(kNotObeyed) == 0); CHECK(ask(kStart).why == kNotOnRemote); p = Plant(); }}, {90100, [] {}}});

  // Without its 24 V the unit can't see the contacts, so it doesn't say that the motor is off
  play({{100, [] { p.remote = false; }}, {5000, [] { CHECK(value(kRunning) == 0); fakePower.USBREGSTATUS = 0; }},
        {9000, [] { CHECK(value(kRunning) == -999); CHECK(value(kRemoteAllowed) == -999); CHECK(value(kMainsOn) == 0); fakePower.USBREGSTATUS = 1; p = Plant(); }}, {9100, [] {}}});

  // The 24 V wire to the contacts is loose. That is nobody who released it, and says nothing about the motor
  for (int bridge = 0; bridge < 2; bridge++)
    play({{61000, [] { ask(kStart); }}, {63000, [] { CHECK(p.on); p.stopButton = true; }}, {64000, [] { p.stopButton = false; }}, {130000, [bridge] { CHECK(ask(kStart).why == kStoppedHere); p.bridgedV = bridge; p.wireOff = true; }},
        {140000, [] { CHECK(value(kRunning) == -999); CHECK(value(kNotObeyed) == 0); p.wireOff = false; }}, {142000, [] { CHECK(!p.on); CHECK(ask(kStart).why == kStoppedHere); p.remote = false; }}, {144000, [] { p.remote = true; }},
        {145000, [] { CHECK(ask(kStart).result == kOrderTaken); }}, {147000, [] { CHECK(p.on); p = Plant(); }}, {147100, [] {}}});
  // The unit restarts while the motor runs. The plant stops it with the request: no false alarm
  p.on = true;
  p.charge = 1;
  play({{20000, [] { CHECK(!p.on); CHECK(value(kNotObeyed) == 0); CHECK(!control.waitsForReset()); p = Plant(); }}, {20100, [] {}}});

  // A clamp that is not plugged in, or whose wire is off, is a fault, and doesn't stop the motor
  p.clampOff = true;
  play({{61000, [] { ask(kStart); }}, {90000, [] { CHECK(p.on); CHECK(value(kSensorFault) == 1); CHECK(value(kCurrent) == -999); ask(kStop); p = Plant(); }}, {90600, [] {}}});
  p.wireLoose = true;
  play({{5000, [] { CHECK(!control.running()); CHECK(value(kSensorFault) == 1); CHECK(value(kCurrent) == -999); }}, {61000, [] { ask(kStart); }},
        {90000, [] { CHECK(p.on); CHECK(value(kSensorFault) == 1); ask(kStop); p = Plant(); }}, {90600, [] {}}});

  // The starting current is far above the clamp's range
  play({{61000, [] { ask(kStart); p.volts = 3.3; }}, {70000, [] { CHECK(p.on); CHECK(value(kSensorFault) == 0); CHECK(value(kCurrent) > 133000); ask(kStop); p = Plant(); }}, {70600, [] {}}});

  // No clamp: no current is reported, and nothing is missed for it
  fakeSettings[kMotorMa] = 0;
  p.clampOff = true;
  play({{61000, [] { ask(kStart); }}, {90000, [] { CHECK(p.on); CHECK(value(kSensorFault) == 0); CHECK(value(kCurrent) == -999); CHECK(value(kRunning) == 1); ask(kStop); p = Plant(); }}, {90600, [] {}}});

  // How long the request is still held after the program stops changing the pin
  p.charge = 1;
  int held = 0;
  while (p.charge > 0.4) { p.charge *= 1 - 1 / 480.0; held++; }
  CHECK(held < 1000);

  // The radio part stands still while the motor runs: no stop order would be heard, so the request ends
  play({{62000, [] { CHECK(ask(kStart).result == kOrderTaken); }}, {67000, [] { CHECK(p.on); CHECK(control.permit()); radioPartStuck = true; }}, {112000, [] { CHECK(control.permit()); }},
        {129000, [] { CHECK(!control.permit()); CHECK(!p.on); radioPartStuck = false; p = Plant(); }}, {130000, [] {}}});

  // A weak battery matters only without the 24 V
  fakePower.USBREGSTATUS = 0;
  CHECK(!supplied());
  fakePower.USBREGSTATUS = 1;
  CHECK(supplied());

  printf("%d checks of the sketch, %d failed\n", done, bad);
  return bad != 0;
}
