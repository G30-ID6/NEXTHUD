// v1.7 (GitHub issue #11: the blind spot warning on the HUD; a driver: "the gear shows M and stays M back in D"): two things of the car
// the HMI's own data does not have, read through the head unit's MOST diagnosis tunnel.
//
//   * The lamps in the door mirrors: the body domain controller (BDC, 0x40), identifier D347 (AUSSENSPIEGEL_HC2, in the G30's BDC_G11
//     description): 62 D3 47 <left> <right>: 0 off, 1 lit (a car beside), 2 .. 4 flashing (the turn signal on towards it), 0D a fault,
//     FF invalid. Every 300 ms. (Used so by iDrive 7 apps: mlurker's HUD signals, akakingj's Redline; the facts only, no code.)
//   * The gear lever: the gearbox (EGS, 0x18) DA27: 0 rest, 1 P, 2 R, 3 N, 4 D, 5 M-, 6 M+, 7 the M/S gate, each half second, in the
//     M/S gate every 0.12 s (a tap on + or - is short); DA2E: the gear, then P, R, N, D, M (0 .. 4), twice a second in the gate: D
//     there is S, M after it is manual. If DA27 does not come: the lever's own unit (GWS, 0x5E) D5AD: 1 the automatic gate, 2 the M/S
//     gate, 7 +, 8 -. All seen in the driver's G30 on 2026-12-25 (2600 reads in 8 minutes, none failed).
//   * The way there without anything in the OBD port: FBlock 06, instance F0, function 050, op 0: [63][F0] 31 01 0F 0B <unit>
//     <length u16 BE> <UDS>; its report [2 bytes] 71 01 0F 0B <unit> <length> <the unit's answer>, or [2 bytes] 7F 31 <code>: refused
//     (78 still working, 21 busy: 4 s at a time were seen). It answers the clients registered for the key 06F0 (request 1).
//   * READ ONLY: mirSend sends service 22 alone. (D347 can be written too, which drives the lamps: never done here.)
//   * Only while the engine runs (the units must be able to sleep), over the MOST client hud.h has open in the HMI already, from a
//     thread of its own (a DSI send has no timeout: the car values' thread must not wait for it). File nexthud_no_mirror: off.
#pragma once
namespace mir {
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned u32;
const u16 kKey = 0x06F0, kFkt = 0x050, kLamps = 0xD347;
const u8 kBdc = 0x40;

// what the DSI thread hands over: the tunnel's reports
struct Msg {
  u32 ms, n;
  u8 op;
  u8 d[176];  // v1.8-test1: 48
};
const u32 kMsgs = 32;
alignas(8) Msg g_msg[kMsgs];
alignas(8) volatile u32 g_msgHead = 0;
alignas(8) volatile u16 g_node = 0;  // the tunnel's node
// the car (from the values' thread)
alignas(8) volatile int g_rpm = -1;
alignas(8) volatile u32 g_rpmMs = 0;

// the gear lever's identifiers
struct Gear {
  u8 unit;
  u16 did;
};
const Gear kGears[3] = { { 0x18, 0xDA27 }, { 0x5E, 0xD5AD }, { 0x18, 0xDA2E } };
// for the HUD (cpm.cpp writes them into nexthud.car): the lamps (left, right, when read), the lever (0 the automatic gate, 1 the M/S gate),
// how often + or - was caught pressed, when read
alignas(8) volatile int g_lampL = -1, g_lampR = -1, g_lever = -1, g_taps = 0;
alignas(8) volatile u32 g_lampMs = 0, g_leverMs = 0;
int leverNow(u32 now) { return g_leverMs && now - g_leverMs < 10000 ? g_lever : -1; }  // 4 s of refusals were seen (a tester's session)
// old lamps are never shown: 1.2 s without an answer (four reads): not known
int lampNow(bool right, u32 now) { return g_lampMs && now - g_lampMs < 1200 ? (right ? g_lampR : g_lampL) : -1; }
// ---- on the DSI thread (hud.h onData) ---------------------------------------------------------------------------------------------
void onMsg(const u8 *p, u32 len) {
  u8 fb = p[16], inst = p[17];
  u16 fkt = hud::rd16(p + 18), src = hud::rd16(p + 14);
  bool tun = fb == (kKey >> 8) && inst == (kKey & 0xff) && fkt == kFkt;
  if (!tun)
    return;
  u32 tag = hud::rd32(p + 4), val = hud::rd32(p + 8), n = hud::rd32(p + 28);
  if ((tag == 2 && val >= 4 && val <= 9) || n > len - 32)
    return;  // the send status of a message; not whole
  if (src == hud::g_self)
    return;  // our own request
  Msg &m = g_msg[g_msgHead & (kMsgs - 1)];
  m.ms = hud::nowMs();
  m.op = p[20];
  m.n = n;
  for (u32 i = 0; i < sizeof m.d; i++)
    m.d[i] = i < n ? p[32 + i] : 0;
  __sync_synchronize();
  g_msgHead = g_msgHead + 1;
}
void onRegistry(const u8 *p, u32 cnt) {  // hud.h checked the length
  u16 node = 0;
  for (u32 i = 0; i < cnt; i++)
    if (hud::rd16(p + 4 + i * 4 + 2) == kKey && !node)
      node = hud::rd16(p + 4 + i * 4);
  g_node = node;
}

// ---- our thread -------------------------------------------------------------------------------------------------------------------
bool mirKey() {  // request 1: this client takes the reports of 06F0
  hud::Buf p;
  p.u32_(hud::g_client);
  p.u32_(1);
  p.u16_(kKey);
  p.align(4);
  hud::lock();
  bool ok = hud::request(1, p);
  hud::unlock();
  return ok;
}
bool mirSend(u8 unit, u16 did) {  // service 22 (read), nothing else
  alignas(8) const u8 f[12] = { 0x63, (u8)(kKey & 0xff), 0x31, 0x01, 0x0F, 0x0B, unit, 0, 3, 0x22, (u8)(did >> 8), (u8)did };
  return hud::send(g_node, (u8)(kKey >> 8), (u8)(kKey & 0xff), kFkt, 0, f, 12);
}
enum { kNone, kPending, kAnswer, kNegative, kRefused };
// a report against the request in flight; a: the unit's answer
int judge(const Msg &m, u8 unit, u16 did, const u8 *&a, u32 &an, u8 &code) {
  if (m.n < 5 || m.op == 0xF)
    return kNone;
  const u8 *p = m.d + 2;
  if (p[0] == 0x7F && p[1] == 0x31) {
    code = p[2];
    return code == 0x78 ? kPending : kRefused;
  }
  if (m.n < 10 || p[0] != 0x71 || p[1] != 1 || p[2] != 0x0F || p[3] != 0x0B || p[4] != unit)
    return kNone;
  a = p + 7;
  an = (u32)p[5] << 8 | p[6];
  if (an > m.n - 9)
    return kNone;
  if (an >= 3 && a[0] == 0x7F && a[1] == 0x22) {
    code = a[2];
    return code == 0x78 ? kPending : kNegative;
  }
  return an >= 3 && a[0] == 0x62 && a[1] == (u8)(did >> 8) && a[2] == (u8)did ? kAnswer : kNone;
}
struct Step {
  bool busy, saidD;
  u8 unit;
  u16 did;
  u32 at, until, next, client, tail, bad;
  u32 gAt, gTurn, gBad[3], gHold[3], lampNext, gNext, wNext, tGate;
  int gi, told;  // gi: which of kGears is asked, -1 none
};
alignas(8) Step g_s;  // gHold: 1 it answered, 0 try, else when again
void tell(int bit, const char *what) {  // one line each in the menu's log, once a start
  if (g_s.told & bit)
    return;
  g_s.told |= bit;
  logLine(what);
}
// the request is over: how it went, and when the next one goes
void done(u32 now, int end, u8 code, const u8 *a, u32 an) {
  Step &s = g_s;
  bool lamps = s.did == kLamps && s.gi < 0;
  s.busy = false;
  if (s.gi >= 0) {  // the gear lever
    int i = s.gi;
    s.next = now + 15;
    if (i == 2)
      s.wNext = s.at + (g_lever == 1 ? 500 : 5000);
    else
      s.gNext = s.at + (g_lever == 1 ? 110 : 450);
    if (end == kAnswer) {
      s.gBad[i] = 0;
      if (an >= 4 && i == 0) {  // DA27: 0 rest .. 4 D, 5 M-, 6 M+, 7 M/S
        if (a[3] <= 7) {
          if (a[3] >= 5 && g_lever != 1)
            s.tGate = now, s.saidD = false, s.wNext = now + 1500;
          g_lever = a[3] >= 5, g_leverMs = now;
          if (a[3] == 5 || a[3] == 6)
            g_taps = g_taps + 1;
        }
      } else if (an >= 5 && i == 1) {  // D5AD: 1 the automatic gate, 2 the M/S gate, 7 +, 8 -
        if (!a[3] && (a[4] == 1 || a[4] == 2 || a[4] == 7 || a[4] == 8)) {
          if (a[4] != 1 && g_lever != 1)
            s.tGate = now, s.saidD = false, s.wNext = now + 1500;
          g_lever = a[4] != 1, g_leverMs = now;
          if (a[4] >= 7)
            g_taps = g_taps + 1;
        }
      } else if (an >= 5 && i == 2 && g_lever == 1) {  // DA2E
        if (a[4] == 3 && now - s.tGate >= 1500)
          s.saidD = true;
        else if (a[4] == 4 && s.saidD) {
          s.saidD = false;
          g_taps = g_taps + 1;
        }
      }
      s.gHold[i] = 1;
      if (i < 2)
        tell(1, "CarPlayMenu: the gear lever: read");
    } else {
      s.gBad[i]++;
      if (end == kRefused && code == 0x21) {  // busy with another's request (4 s at a time were seen): no reason to give the lever up
        s.gBad[i]--;
        s.next = now + 200;
        return;
      }
      if (i < 2 && s.gBad[i] == 5)
        tell(i ? 4 : 2, i ? "CarPlayMenu: the gear lever: its own unit does not tell either: D or M as before" : "CarPlayMenu: the gear lever: the gearbox does not tell");
      s.gHold[i] = s.gBad[i] < 5 ? 0 : (now + 60000) & ~1u;  // five times no: once a minute
    }
    return;
  }
  if (!lamps) {
    s.next = now + 300;
    return;
  }
  if (end == kAnswer && an >= 5) {
    g_lampL = a[3], g_lampR = a[4], g_lampMs = now;
    tell(8, "CarPlayMenu: the door mirrors' lamps: read");
    s.bad = 0;
    s.lampNext = s.at + 300;
    s.next = now + 15;
  } else {
    s.bad++;
    if (s.bad == 5 && !(end == kRefused && code == 0x21))
      tell(16, "CarPlayMenu: the door mirrors' lamps: no answer (a car without them?): asked again each 30 s");
    s.lampNext = now + (end == kRefused && code == 0x21 ? (s.bad < 20 ? 200u : 1000u) : s.bad < 5 ? 2000u : 30000u);
    s.next = now + 100;
  }
}
void step(u32 now) {
  Step &s = g_s;
  if (hud::g_registered && g_node && s.client != hud::g_client) {  // a new MOST client: the key again
    s.client = hud::g_client;
    s.busy = false;
    mirKey();
    s.next = now + 1000;
  }
  while (s.tail != g_msgHead) {
    if (g_msgHead - s.tail > kMsgs)
      s.tail = g_msgHead - kMsgs;
    const Msg &m = g_msg[s.tail & (kMsgs - 1)];
    s.tail++;
    const u8 *a = 0;
    u32 an = 0;
    u8 code = 0;
    int r = s.busy ? judge(m, s.unit, s.did, a, an, code) : (int)kNone;
    if (r == kNone)
      continue;
    if (r == kPending) {
      if (m.ms - s.at < (s.gi == 9 ? 600u : 5000u))
        s.until = m.ms + (s.gi == 9 ? 600u : 2000u);
    } else
      done(m.ms, r, code, a, an);
  }
  if (s.busy) {
    if ((int)(now - s.until) >= 0)
      done(now, kNone, 0, 0, 0);
    return;
  }
  bool run = g_rpm >= 300 && now - g_rpmMs < 30000;
  if (!run && g_leverMs)  // not read while the engine is off (its automatic stop too): the lever stays as it was
    g_leverMs = now;
  if (!run || !hud::g_registered || !g_node || s.client != hud::g_client || (int)(now - s.next) < 0)
    return;
  s.gi = -1;
  // the lamps first when they are due, the lever between
  bool lampDue = (int)(now - s.lampNext) >= 0, gearDue = (int)(now - s.gNext) >= 0, wordDue = (int)(now - s.wNext) >= 0;
  if (!lampDue || (gearDue && now - s.gAt >= 300)) {
    if (!gearDue && !wordDue)
      return;
    int i = gearDue ? 0 : 2;
    if (i == 0 && !(s.gHold[0] & 1) && s.gHold[0] && (int)(now - s.gHold[0]) < 0)
      i = 1;  // the lever's unit only while the gearbox does not tell
    if (!(s.gHold[i] & 1) && s.gHold[i] && (int)(now - s.gHold[i]) < 0) {  // given up for a while
      (i == 2 ? s.wNext : s.gNext) = now + 1000;
      if (!lampDue)
        return;
    } else {
      s.gi = i;
      if (i != 2)
        s.gAt = now;
    }
  }
  s.unit = kBdc;
  s.did = kLamps;
  if (s.gi >= 0)
    s.unit = kGears[s.gi].unit, s.did = kGears[s.gi].did;
  s.at = now;
  s.until = now + 2000;
  s.busy = true;
  if (!mirSend(s.unit, s.did)) {
    s.busy = false;
    s.next = now + 5000;
  }
}
void *thread(void *) {
  for (;;) {
    usleep(20000);
    step(hud::nowMs());
  }
  return 0;
}
void start(bool off) {
  if (off)
    return;
  hud::g_msgHook = onMsg;
  hud::g_regHook = onRegistry;
  int t;
  if (pthread_create(&t, 0, thread, 0) != 0)
    logLine("CarPlayMenu: the door mirrors, the gear lever: the thread could not be started");
}
}  // namespace mir
