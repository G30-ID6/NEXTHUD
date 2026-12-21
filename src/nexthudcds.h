#pragma once
// v2.5: a read-only look at the head unit's car data service. The 2026-12-17 probe found a service LISTENing on 127.0.0.1:4004 (and
// 4099): the Etch RPC service BMW Apps use for the car's own data (gear, turn signals, doors ...). This connects to it and only
// reads: it sends nothing, offers no certificate and signs in to nothing. The point is to see whether a local connection is taken
// and whether the service says anything on its own, so we know what reaching it would take. It also reads a few /pps nodes where
// the connected phone's vehicle data would sit. All of it goes to /dev/shmem/nexthud.log (the USB log copies it). Once a boot, only
// with the debug log on (the carplaymenu switch "hud_debug"); nothing of the car's is changed.
// (included inside namespace nexthud by nexthud.h, so no namespace here)

struct CdsSock {
  bool ok;
  int (*socket_)(int, int, int);
  int (*connect_)(int, const void *, unsigned);
  long (*recv_)(int, void *, unsigned long, int);
  int (*setsockopt_)(int, int, int, const void *, unsigned);
  bool load() {
    ok = false;
    alignas(8) static const char *const kLibs[3] = { "libsocket.so.3", "libsocket.so.2", "libsocket.so" };
    void *h = 0;
    for (u32 i = 0; i < 3 && !h; i++)
      h = dlopen(kLibs[i], 2 /* RTLD_NOW */);
    if (!h)
      h = dlopen(0, 2);  // the main program (the HMI links libsocket; the tests' host has socket in libc)
    if (!h)
      return false;
    socket_ = (int (*)(int, int, int))dlsym(h, "socket");
    connect_ = (int (*)(int, const void *, unsigned))dlsym(h, "connect");
    recv_ = (long (*)(int, void *, unsigned long, int))dlsym(h, "recv");
    setsockopt_ = (int (*)(int, int, int, const void *, unsigned))dlsym(h, "setsockopt");
    ok = socket_ && connect_ && recv_ && setsockopt_;
    return ok;
  }
};

// a few bytes as hex, into a buffer (2 chars each, up to n)
void cdsHex(char *d, u32 cap, const u8 *b, long n) {
  alignas(8) static const char *const kHex = "0123456789abcdef";
  u32 k = 0;
  for (long i = 0; i < n && k + 3 < cap; i++) {
    d[k++] = kHex[(b[i] >> 4) & 15];
    d[k++] = kHex[b[i] & 15];
    d[k++] = ' ';
  }
  d[k] = 0;
}

// connect to 127.0.0.1:port, read what comes in ~700 ms (send nothing), log the outcome and any bytes
void cdsProbePort(CdsSock &s, u16 port) {
  alignas(8) struct {
    u8 len, fam, p[2], ip[4], z[8];
  } a;
  for (u32 i = 0; i < sizeof a; i++)
    ((u8 *)&a)[i] = 0;
  a.len = sizeof a;
  a.fam = 2;  // AF_INET
  a.p[0] = (u8)(port >> 8);
  a.p[1] = (u8)port;
  a.ip[0] = 127;
  a.ip[1] = 0;
  a.ip[2] = 0;
  a.ip[3] = 1;
  int f = s.socket_(2, 1, 0);  // AF_INET, SOCK_STREAM
  if (f < 0) {
    alignas(8) char b[64];
    snprintf(b, sizeof b, "nexthud: cds: port %u: no socket", port);
    logLine(b);
    return;
  }
  alignas(8) struct {
    long sec, usec;
  } tv;
  tv.sec = 0;
  tv.usec = 700000;
  s.setsockopt_(f, 0xffff, 0x1006, &tv, sizeof tv);  // SOL_SOCKET, SO_RCVTIMEO
  if (s.connect_(f, &a, sizeof a) < 0) {
    close(f);
    alignas(8) char b[64];
    snprintf(b, sizeof b, "nexthud: cds: port %u: connect refused", port);
    logLine(b);
    return;
  }
  alignas(8) u8 buf[128];
  long r = s.recv_(f, buf, sizeof buf, 0);  // send nothing: only what the service offers on its own
  close(f);
  alignas(8) char hex[400], b[480];
  if (r > 0) {
    cdsHex(hex, sizeof hex, buf, r > 100 ? 100 : r);
    snprintf(b, sizeof b, "nexthud: cds: port %u: connected, service sent %ld bytes: %s", port, r, hex);
  } else {
    snprintf(b, sizeof b, "nexthud: cds: port %u: connected, service silent (waits for the client: a sign-in needed)", port);
  }
  logLine(b);
}

// a /pps node's first bytes, where the connected phone's vehicle data would be (read only)
void cdsCat(const char *path) {
  alignas(8) static char b[512];
  int n = readFile(path, b, sizeof b);
  alignas(8) char line[640];
  if (n <= 0) {
    snprintf(line, sizeof line, "nexthud: cds: %s: (none)", path);
    logLine(line);
    return;
  }
  for (int i = 0; i < n; i++)
    if (b[i] == '\n')
      b[i] = ' ';
  snprintf(line, sizeof line, "nexthud: cds: %s: %.560s", path, b);
  logLine(line);
}

// v2.8: a read-only CDS request. We connect as a LOCAL client and send one standard Apache Etch packet (the Packetizer's 0xDEADBEEF
// frame with a short tagged-data probe body), then log whatever the service returns. We present and forge NO certificate and run no
// sign-in: the BMW CDS normally needs a signed SAS/APP_AUTH certificate, so if the service requires it, it rejects us or stays
// silent and we stop there. This only asks a question of the local service; it sends no car data and changes nothing.
void cdsRequest(CdsSock &s, u16 port) {
  alignas(8) struct {
    u8 len, fam, p[2], ip[4], z[8];
  } a;
  for (u32 i = 0; i < sizeof a; i++)
    ((u8 *)&a)[i] = 0;
  a.len = sizeof a;
  a.fam = 2;
  a.p[0] = (u8)(port >> 8);
  a.p[1] = (u8)port;
  a.ip[0] = 127;
  a.ip[3] = 1;
  int f = s.socket_(2, 1, 0);
  if (f < 0) {
    alignas(8) char b[64];
    snprintf(b, sizeof b, "nexthud: cds: req: port %u: no socket", port);
    logLine(b);
    return;
  }
  alignas(8) struct {
    long sec, usec;
  } tv;
  tv.sec = 1;
  tv.usec = 500000;  // 1.5 s: give the service time to answer or reject
  s.setsockopt_(f, 0xffff, 0x1006, &tv, sizeof tv);
  if (s.connect_(f, &a, sizeof a) < 0) {
    close(f);
    alignas(8) char b[80];
    snprintf(b, sizeof b, "nexthud: cds: req: port %u: connect refused", port);
    logLine(b);
    return;
  }
  // one Apache Etch packet: SIG 0xDEADBEEF + 4-byte big-endian body length + a minimal tagged-data probe body (version marker only)
  alignas(8) u8 pkt[16];
  u32 n = 0;
  pkt[n++] = 0xDE;
  pkt[n++] = 0xAD;
  pkt[n++] = 0xBE;
  pkt[n++] = 0xEF;
  pkt[n++] = 0;
  pkt[n++] = 0;
  pkt[n++] = 0;
  pkt[n++] = 4;  // body length
  pkt[n++] = 0x03;  // Etch binary tagged-data version
  pkt[n++] = 0x00;
  pkt[n++] = 0x00;
  pkt[n++] = 0x00;
  write(f, pkt, n);  // ask; no certificate, no login
  alignas(8) u8 buf[128];
  long r = s.recv_(f, buf, sizeof buf, 0);
  close(f);
  alignas(8) char hex[400], b[480];
  if (r > 0) {
    cdsHex(hex, sizeof hex, buf, r > 100 ? 100 : r);
    snprintf(b, sizeof b, "nexthud: cds: req: port %u: service replied %ld bytes: %s", port, r, hex);
  } else if (r == 0) {
    snprintf(b, sizeof b, "nexthud: cds: req: port %u: service closed on our request (the signed sign-in is likely required)", port);
  } else {
    snprintf(b, sizeof b, "nexthud: cds: req: port %u: no reply (silent; the signed sign-in is likely required)", port);
  }
  logLine(b);
}

void cdsProbe() {
  logLine("nexthud: cds: read-only look at the car data service (sends nothing to the car, signs in to nothing)");
  CdsSock s;
  if (s.load()) {
    cdsProbePort(s, 4004);
    cdsProbePort(s, 4099);
    cdsRequest(s, 4004);  // v2.8: now actually ask (read only, no certificate) and log the reply
    cdsRequest(s, 4099);
  } else
    logLine("nexthud: cds: no socket library");
  alignas(8) static const char *const kNodes[6] = {
    "/pps/services/multimedia/iap2_wifi/vehicle", "/pps/services/multimedia/iap2_wifi/location", "/pps/services/multimedia/iap2_wifi/communications",
    "/pps/services/cds/vehicle", "/pps/car/vehicle", "/pps/qnxcar/drivecontrol"
  };
  for (u32 i = 0; i < 6; i++)
    cdsCat(kNodes[i]);
  logLine("nexthud: cds: done");
}

// ---- v2.6: the turn signal, from a /pps node (read only) --------------------------------------------------------------------------
// The car's turn signal is not on any network link (the signal test), and the service on 4004 stays silent without a sign-in we do
// not do. The one open door is a /pps node the head unit publishes, which we may simply read. We do not know which node/field holds
// it on this firmware, so we read a set of likely vehicle nodes whole, log each one once (so the field is seen in one test), and
// lock on to the first whose field name begins with "turn" or holds "indicator"/"blinker". Nothing is written; nothing is sent.

// does s contain k, ascii and case-insensitive (s is null-terminated)
bool cdsHas(const char *s, const char *k) {
  for (u32 i = 0; s[i]; i++) {
    u32 j = 0;
    while (k[j]) {
      char a = s[i + j];
      if (a >= 'A' && a <= 'Z')
        a = (char)(a + 32);
      if (a != k[j])
        break;
      j++;
    }
    if (!k[j])
      return true;
  }
  return false;
}

// a turn field's value text -> -1 unknown, 0 off, 1 left, 2 right, 3 both
int cdsTurnVal(const char *v) {
  bool l = cdsHas(v, "left"), r = cdsHas(v, "right");
  if ((l && r) || cdsHas(v, "hazard") || cdsHas(v, "both"))
    return 3;
  if (l)
    return 1;
  if (r)
    return 2;
  u32 i = 0;
  while (v[i] && (v[i] < '0' || v[i] > '9'))
    i++;
  if (!v[i])
    return -1;
  u32 n = 0;
  bool any = false;
  while (v[i] >= '0' && v[i] <= '9') {
    n = n * 10 + (u32)(v[i] - '0');
    i++;
    any = true;
  }
  if (!any)
    return -1;
  if (n <= 3)
    return (int)n;
  return -1;
}

// scan a node's whole text (lines "name:enc:value") for a turn field; copy the matched raw line to rawOut. -1 if no match/unknown
int cdsTurnScan(const char *b, char *rawOut, u32 rawCap) {
  if (rawOut)
    rawOut[0] = 0;
  u32 i = 0;
  while (b[i]) {
    u32 ls = i;
    while (b[i] && b[i] != '\n')
      i++;
    u32 le = i;
    if (b[i] == '\n')
      i++;
    u32 c1 = ls;
    while (c1 < le && b[c1] != ':')
      c1++;
    alignas(8) char nm[64];
    u32 k = 0;
    for (u32 j = ls; j < c1 && k + 1 < sizeof nm; j++) {
      char ch = b[j];
      if (ch >= 'A' && ch <= 'Z')
        ch = (char)(ch + 32);
      nm[k++] = ch;
    }
    nm[k] = 0;
    bool match = (k >= 4 && nm[0] == 't' && nm[1] == 'u' && nm[2] == 'r' && nm[3] == 'n') || cdsHas(nm, "indicator") || cdsHas(nm, "blinker");
    if (match && c1 < le) {
      u32 lastc = c1;
      for (u32 j = c1; j < le; j++)
        if (b[j] == ':')
          lastc = j;
      alignas(8) char vb[96];
      u32 m = 0;
      for (u32 j = lastc + 1; j < le && m + 1 < sizeof vb; j++)
        vb[m++] = b[j];
      vb[m] = 0;
      if (rawOut) {
        u32 r = 0;
        for (u32 j = ls; j < le && r + 1 < rawCap; j++)
          rawOut[r++] = b[j];
        rawOut[r] = 0;
      }
      int st = cdsTurnVal(vb);
      if (st >= 0)
        return st;
    }
  }
  return -1;
}

// v3.0: the car's own values from the head unit's CDS. CarPlayMenu (the HMI plugin) subscribes to controls.turnSignal,
// controls.headlights, controls.lights and driving.gear and writes them to /dev/shmem/nexthud.car (cpm.cpp cdsWrite):
//   nexthud-car 1 / turn <v> <count> / head <v> <count> / brights <v> / parking <v> / gear <v> <count> / end
// Read here every 100 ms: g_gear (P R N D and the gear number) and g_lights (the lit front car) are set from it, and the turn
// signal comes back. Values -1 = not received yet. The meanings of turnSignal / headlights are not documented: the raw values are
// logged when they change, so the first drive tells them; until then 1 = left, 2 = right, 3 = both, any other non-zero = both.
alignas(8) static int g_carTurn = -1, g_carHead = -1, g_carBright = -1, g_carPark = -1, g_carGear = -1, g_carBrake = -1;
alignas(8) static u32 g_carTurnOnMs = 0;
alignas(8) int g_carSpeed = -1;  // v3.82
alignas(8) static int g_carTurnDir = 0;

// the number after "<key> " at a line start in the car file; -1 none
static int carNum(const char *b, const char *key) {
  u32 kn = 0;
  while (key[kn])
    kn++;
  for (const char *q = b; *q; q++) {
    if (q != b && q[-1] != '\n')
      continue;
    u32 k = 0;
    while (k < kn && q[k] == key[k])
      k++;
    if (k < kn || q[kn] != ' ')
      continue;
    const char *v = q + kn + 1;
    bool neg = *v == '-';
    if (neg)
      v++;
    if (*v < '0' || *v > '9')
      return -1;
    int n = 0;
    while (*v >= '0' && *v <= '9' && n < 100000)
      n = n * 10 + (*v++ - '0');
    return neg ? -n : n;
  }
  return -1;
}

// v3.18: the n numbers after "<key> " at a line start (the parking sensors' six zones); false: no such line
static bool carNums(const char *b, const char *key, int *out, int n) {
  u32 kn = 0;
  while (key[kn])
    kn++;
  for (const char *q = b; *q; q++) {
    if (q != b && q[-1] != '\n')
      continue;
    u32 k = 0;
    while (k < kn && q[k] == key[k])
      k++;
    if (k < kn || q[kn] != ' ')
      continue;
    const char *v = q + kn + 1;
    for (int i = 0; i < n; i++) {
      while (*v == ' ')
        v++;
      bool neg = *v == '-';
      if (neg)
        v++;
      if (*v < '0' || *v > '9')
        return false;
      int x = 0;
      while (*v >= '0' && *v <= '9' && x < 100000)
        x = x * 10 + (*v++ - '0');
      out[i] = neg ? -x : x;
    }
    return true;
  }
  return false;
}
// v3.18: the parking sensors from the CDS (sensors.PDCRangeFront / Rear: outLeft, left, middleLeft, middleRight, right, outRight;
// -1 not received), their status (sensors.PDCStatus) and how many values came; the first drive's log tells their units
alignas(8) int g_pdcF[6] = { -1, -1, -1, -1, -1, -1 }, g_pdcR[6] = { -1, -1, -1, -1, -1, -1 };
alignas(8) int g_pdcStatus = -1, g_pdcN = 0;
alignas(8) int g_rpm = -1, g_torque = -1;  // v3.21: engine.RPMSpeed, engine.torque (-1 not received)
alignas(8) bool g_torqueOk = false;
alignas(8) u32 g_gtStart = 0;  // v3.50: the gear lever test's start (CLOCK_MONOTONIC ms, the car file's "gtest"), 0 none  // v3.36: the torque came (a value of -1 is a value)

// read the car file (every 100 ms), set g_gear / g_lights, log what changed (the first 60 changes)
void carRead(u32 now) {
  static u32 nextRead = 0, logged = 0;
  static bool seen = false;
  if (now && now < nextRead)
    return;
  nextRead = now + 100;
  alignas(8) static char b[1332];  // lang line; v3.50: CarPlayMenu writes 1152; v3.58: 1280  // v3.18: 320 -> 448 (CarPlayMenu writes 400); v3.20: 1100 (it writes 1024)
  int n = readFile("/dev/shmem/nexthud.car", b, sizeof b);
  if (n <= 0 || !startsWith(b, "nexthud-car 1"))
    return;
  bool whole = false;
  for (int i = 0; i + 3 < n; i++)
    if (b[i] == 'e' && b[i + 1] == 'n' && b[i + 2] == 'd' && (i == 0 || b[i - 1] == '\n'))
      whole = true;
  if (!whole)
    return;
  int t = carNum(b, "turn"), h = carNum(b, "head"), br = carNum(b, "brights"), pk = carNum(b, "parking"), g = carNum(b, "gear");
  {  // v3.50: the gear lever test's start (CarPlayMenu's menu button; 0 none)
    int gs = carNum(b, "gtest");
    g_gtStart = gs > 0 ? (u32)gs : 0;
  }
  int bk = carNum(b, "brake");  // v3.5: the brake (-1: not known yet)
  int md = carNum(b, "mode");   // v3.11: the drive mode (the drive theme's colours)
  g_rpm = carNum(b, "rpm");      // v3.21: the engine
  g_carSpeed = carNum(b, "cspeed");  // v3.82: the car's own speed, km/h (-1 not known: an older CarPlayMenu)
  {
    int lg = carNum(b, "lang");  // vehicle.language; -1 none / older plugin
    if (lg >= 0)
      langRead(lg);
  }
  {  // v3.36: -1 Nm is a value (idling: -3 .. 0, the 2026-12-18 log); "none" only when its line is missing
    alignas(8) int tq[2] = { 0, 0 };
    g_torque = carNums(b, "torque", tq, 1) ? tq[0] : -1;
    g_torqueOk = carNums(b, "torque", tq, 1);
  }
  {  // v3.18: the parking sensors, every change logged (the first 400: units, no-object values, update rate)
    alignas(8) int pf[7] = { -1, -1, -1, -1, -1, -1, 0 }, pr[7] = { -1, -1, -1, -1, -1, -1, 0 }, ps[2] = { -1, 0 };
    static u32 pdcLogged = 0;
    bool gf = carNums(b, "pdcf", pf, 7), gr = carNums(b, "pdcr", pr, 7), gs = carNums(b, "pdcs", ps, 2);
    bool ch = false;
    for (int i = 0; i < 6; i++)
      if ((gf && pf[i] != g_pdcF[i]) || (gr && pr[i] != g_pdcR[i]))
        ch = true;
    if (gs && ps[0] != g_pdcStatus)
      ch = true;
    if (ch && pdcLogged < 400) {
      pdcLogged++;
      alignas(8) char m[200];
      snprintf(m, sizeof m, "nexthud: pdc: front %d %d %d %d %d %d (#%d), rear %d %d %d %d %d %d (#%d), status %d (#%d), gear %d", pf[0], pf[1], pf[2],
               pf[3], pf[4], pf[5], pf[6], pr[0], pr[1], pr[2], pr[3], pr[4], pr[5], pr[6], ps[0], ps[1], g);
      logLine(m);
    }
    for (int i = 0; i < 6; i++) {
      if (gf)
        g_pdcF[i] = pf[i];
      if (gr)
        g_pdcR[i] = pr[i];
    }
    if (gs)
      g_pdcStatus = ps[0];
    g_pdcN = pf[6] + pr[6];
  }
  {  // v3.20: the raw CDS values (the parking sensors, the drive mode), logged when they change (the first 200)
    alignas(8) static char last[10][160];
    alignas(8) static const char *const kKey[10] = { "rawf ", "rawr ", "raws ", "rawm ", "rawe ", "rawm35 ", "rawf2 ", "rawr2 ", "rawsh ", "rawds " };  // v3.38: the shift indicator; v3.43: the driving style  // v3.21: + the engine, mode35up; v3.37: the second parking pair
    alignas(8) static u32 rawLogged[10];  // v3.37: each its own 200 (the engine's used them all up in a minute)
    for (int k = 0; k < 10; k++) {
      const char *q = b;
      bool found = false;
      int kl = 0;
      while (kKey[k][kl])
        kl++;
      for (; *q; q++) {
        if (q != b && q[-1] != '\n')
          continue;
        int i = 0;
        while (i < kl && q[i] == kKey[k][i])
          i++;
        if (i == kl) {
          found = true;
          q += kl;
          break;
        }
      }
      if (!found)
        continue;
      alignas(8) char v[160];
      int n = 0;
      while (q[n] && q[n] != '\n' && n < 159)
        v[n] = q[n], n++;
      v[n] = 0;
      bool same = true;
      for (int i = 0; i <= n; i++)
        if (last[k][i] != v[i]) {
          same = false;
          break;
        }
      if (same)
        continue;
      for (int i = 0; i <= n; i++)
        last[k][i] = v[i];
      if (rawLogged[k] < 200) {
        rawLogged[k]++;
        alignas(8) char m[200];
        snprintf(m, sizeof m, "nexthud: cds raw %s= %s", kKey[k], v);
        logLine(m);
      }
    }
  }
  if (!seen) {
    seen = true;
    logLine("nexthud: car: values from the CDS (CarPlayMenu) arriving");
  }
  // v3.43: a change of the gear or the drive mode always logged (the S / M search: the brake's changes had used the 120 up by then)
  alignas(8) static u32 gearLogged = 0;
  bool gm = (g != g_carGear || md != g_driveMode) && gearLogged < 2000;
  if (((t != g_carTurn || h != g_carHead || br != g_carBright || pk != g_carPark || bk != g_carBrake) && logged < 120) || gm) {
    logged++;
    gearLogged += gm ? 1u : 0u;
    alignas(8) char m[120];
    snprintf(m, sizeof m, "nexthud: car: turnSignal %d, headlights %d, brights %d, parking %d, gear %d, brake %d, mode %d", t, h, br, pk, g, bk, md);
    logLine(m);
  }
  g_carTurn = t;
  g_carHead = h;
  g_carBright = br;
  g_carPark = pk;
  g_carGear = g;
  g_carBrake = bk;
  g_driveMode = md;
  g_brake = bk > 0;  // v3.5: the rear car's brake lights (v3.64: as before, Auto Hold included: the driver keeps it)
  // the gear: 1 N, 2 R, 3 P, 4 D without a gear, 5..12 D1..D8 (the Gauge App's car: 5 = D1; this car: 5 in D at a standstill, in 1st);
  // v3.2: the number at once (v3.1 waited for a value over 5 and showed only D at a standstill)
  g_gear = g == 1 ? 'N' : g == 2 ? 'R' : g == 3 ? 'P' : g == 4 ? 'D' : (g >= 5 && g <= 12) ? (char)('0' + (g - 4)) : '-';
  g_lights = h > 0 || br > 0;
  if (t > 0) {
    g_carTurnOnMs = now ? now : 1;
    g_carTurnDir = t == 1 ? 1 : t == 2 ? 2 : 3;
  }
}

// the turn signal: 0 off, 1 left, 2 right, 3 both. Held 900 ms after the last non-zero value (the value may follow the lamp)
int cdsTurnState(u32 now) {
  carRead(now);
  // v3.61 (the driver: "I turned the left signal off and it stayed"): held 250 ms (was 900): the CDS value is the stalk's, steady
  // while on (the log: no zeros between), so no blink gaps to bridge
  if (!g_carTurnOnMs || now - g_carTurnOnMs > 250)
    return 0;
  return g_carTurnDir;
}

// v2.6: a turn signal arrow at the edge (green, like the dash indicator); right == true points right
// v3.56 (the driver: "the turn signals, classier"): two slim chevrons pointing out, with a soft glow, lit one after the other from the
// inside out as the lamp comes on (g_blinkSweep) and fading with it (g_blinkE) instead of a solid triangle switched on and off
extern u32 g_blinkE, g_blinkSweep, g_blinkT;
void chevronOut(int tip8, int yc8, int h8, int th8, int dir, Rgb c, u32 a16) {  // dir 1 right, -1 left; 1/8 px
  P8 up[4] = { { tip8 - dir * h8, yc8 - h8 }, { tip8 - dir * (h8 - th8), yc8 - h8 }, { tip8, yc8 }, { tip8 - dir * th8, yc8 } };
  P8 dn[4] = { { tip8 - dir * th8, yc8 }, { tip8, yc8 }, { tip8 - dir * (h8 - th8), yc8 + h8 }, { tip8 - dir * h8, yc8 + h8 } };
  for (int k = 0; k < 2; k++) {
    P8 *q = k ? dn : up;
    long long ar = 0;
    for (int j = 0; j < 4; j++)
      ar += (long long)q[j].x * q[(j + 1) & 3].y - (long long)q[(j + 1) & 3].x * q[j].y;
    if (ar < 0) {
      P8 t = q[1];
      q[1] = q[3], q[3] = t;
    }
    fillConvexA(q, 4, c, a16);
  }
}
// v3.57 (the driver: "the turn signal and the way overlap"): the cards' route screen: a slim green light bar down the screen's edge on
// the signal's side (rows 22 .. 98, beside the cards' text, clear of the way's picture), growing from its middle as the lamp comes on
void drawBlinkBar(bool right, int y0 = 24) {
  // v3.60 (the driver: "the left one is not seen", "sequential"): at x 12 (was 7: outside the HUD's sight), three segments lit one
  // after the other from the top down (90 ms apart), then fading together
  alignas(8) const Rgb green = { 255, 150, 24 }, pale = { 255, 214, 150 };  // v3.62 (the driver): amber, as the car's own
  u32 e = g_blinkE, t = g_blinkT;
  if (!e)
    return;
  for (int sgm = 0; sgm < 3; sgm++) {
    u32 on;
    if (t >= 350)
      on = e;
    else {
      u32 t0 = (u32)sgm * 90;
      on = t < t0 ? 0u : t - t0 >= 50 ? 256u : (t - t0) * 256 / 50;
    }
    if (!on)
      continue;
    int ya = y0 + sgm * 26, yb = ya + 22;
    for (int y = ya; y <= yb; y++) {
      int dd = y - ya < yb - y ? y - ya : yb - y;  // softer at its ends
      u32 f = dd >= 4 ? 256u : (u32)(dd + 1) * 51;
      u32 a = on * f >> 8;
      for (int k = -2; k <= 2; k++) {
        int x = right ? W - 13 + k : 12 + k;
        u32 w = k == 0 ? 256u : (k == -1 || k == 1) ? 150u : 40u;
        blend256(x, y, green, a * w >> 8);
      }
      blend256(right ? W - 13 : 12, y, pale, a * 90 >> 8);
    }
  }
}
void drawBlink(bool right, bool low = false, int xoff = 0, int yAt = 0) {
  alignas(8) const Rgb green = { 255, 150, 24 }, pale = { 255, 214, 150 };  // v3.62 (the driver): amber, as the car's own
  // v3.7: low: during a route, clear of the text lines; v3.43: small at the top corners, off the road
  // v3.60 (the driver: "the left one is not seen during a route", "sequential"): three chevrons lit one after the other from the inside
  // out (90 ms apart, each on in 50 ms), then fading together; the tip 17 px in (was 11: the left one outside the HUD's sight), the
  // low row 4 px lower (clear of the distance's numbers)
  const int yc = yAt ? yAt : low ? 54 : 46, h = low ? 10 : 14;
  int dir = right ? 1 : -1;
  int tip = right ? W - 17 - xoff : 17 + xoff;  // v3.22: xoff in from the edge (the gear column)
  u32 e = g_blinkE, t = g_blinkT;
  if (!e)
    return;
  int gap = low ? 8 : 10, th = low ? 3 : 4;
  for (int k = 0; k < 3; k++) {  // k 0 the inner .. 2 the outer (the tip)
    u32 on;
    if (t >= 350)
      on = e;  // fading together
    else {
      u32 t0 = (u32)k * 90;
      on = t < t0 ? 0u : t - t0 >= 50 ? 256u : (t - t0) * 256 / 50;
    }
    if (!on)
      continue;
    // v3.68 (the driver: "the left signal's sequence the other way"): the inner ones inward of the tip on both sides (the left's were
    // outward: one off the screen, the other two lit towards the middle)
    int t8 = (tip - dir * (2 - k) * gap) * 8;
    // v3.61 (the driver: "the turn signal's picture in cleaner lines"): a crisp line chevron (two strokes meeting at the tip, round
    // joints) with a faint glow under it, instead of a filled wedge with a second line in it
    P8 T = { t8, yc * 8 }, A = { t8 - dir * h * 8, yc * 8 - h * 8 }, D = { t8 - dir * h * 8, yc * 8 + h * 8 };
    edge8(A, T, 18, green, on * 3 >> 8), edge8(D, T, 18, green, on * 3 >> 8);   // the glow (w8: half widths, 1/8 px)
    edge8(A, T, 7, green, on * 16 >> 8), edge8(D, T, 7, green, on * 16 >> 8);    // the line, ~1.8 px
    edge8(A, T, 2, pale, on * 11 >> 8), edge8(D, T, 2, pale, on * 11 >> 8);     // its bright core
    disc8(T.x, T.y, 7, 7, green, on * 16 >> 8);
  }
}

