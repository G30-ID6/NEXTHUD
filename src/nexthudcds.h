#pragma once
// (included inside namespace nexthud by nexthud.h, so no namespace here)
// v3.0: the car's own values from the head unit's CDS. CarPlayMenu (the HMI plugin) subscribes to controls.turnSignal,
// controls.headlights, controls.lights and driving.gear and writes them to /dev/shmem/nexthud.car (cpm.cpp cdsWrite):
//   nexthud-car 1 / turn <v> <count> / head <v> <count> / brights <v> / parking <v> / gear <v> <count> / end
// Read here every 100 ms: g_gear (P R N D and the gear number) and g_lights (the lit front car) are set from it, and the turn
// signal comes back. Values -1 = not received yet. The meanings of turnSignal / headlights are not documented: the raw values are
// logged when they change, so the first drive tells them; until then 1 = left, 2 = right, 3 = both, any other non-zero = both.
alignas(8) static int g_carTurn = -1, g_carHead = -1, g_carBright = -1, g_carPark = -1, g_carGear = -1, g_carBrake = -1;
alignas(8) static u32 g_carTurnOnMs = 0;
alignas(8) int g_carWay = -1;  // v1.8-test27: the way the car points, degrees from north, also standing (navigation.GPSExtendedInfo)
alignas(8) int g_posLa = 0, g_posLo = 0;  // v1.8-test29: the car's own place (navigation.GPSPosition)
alignas(8) u32 g_posN = 0, g_posT = 0;
alignas(8) int g_rpmN = -1;  // v1.8-test18: how many engine speeds came: the HMI's values are alive while it counts
alignas(8) int g_cruise = -1;  // v2.0.3: controls.cruiseControl: 0 off, 1 waiting, 2 on, 7 not known, -1 none came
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
      while (*v >= '0' && *v <= '9' && x < 100000000)  // v1.8-test29: eight digits and more (a place)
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
alignas(8) int g_lamp[2] = { 0, 0 };  // v1.7: the mirrors' lamps, left and right: 0 off, 1 lit, 2 .. 4 flashing
alignas(8) int g_lampBeat = -9;  // the writer's count, twice a second while a lamp is lit
alignas(8) u32 g_lampBeatMs = 0;
alignas(8) int g_lever = -1, g_leverTaps = 0;  // the lever: 0 the automatic gate, 1 the M/S gate, -1 not known; + / - caught
alignas(8) int g_rpm = -1, g_torque = -1;  // v3.21: engine.RPMSpeed, engine.torque (-1 not received)
alignas(8) bool g_torqueOk = false;
alignas(8) int g_carLang = -1;  // v2.0: the car's language (12 Korean), -1 not known
alignas(8) int g_tOil = -99, g_tWater = -99, g_range = -1;  // v1.7.8: the oil, the coolant (-99 none), the range in km (-1 none)
alignas(8) u32 g_gtStart = 0;  // v3.50: the gear lever test's start (CLOCK_MONOTONIC ms, the car file's "gtest"), 0 none  // v3.36: the torque came (a value of -1 is a value)

// v1.7.7 (issue #26): what NEXTHUD sees of the car data, on the disk beside CarPlayMenu's own notes (<settings>/nexthud_car.log)
alignas(8) bool g_carFileOk = false;
void carStateNote(const char *what) {
  logLine(what);
  alignas(8) static u32 n = 0;
  if (++n > 20)
    return;
  alignas(8) char p[128], b[320];
  snprintf(p, sizeof p, "%s/nexthud_car.log", kCfgDirs[0]);
  const char *pl = "/var/opt/hmi/data/rw/Plugins/CarPlayMenu/";
  alignas(8) static char f1[128], f2[128], t[8];
  snprintf(f1, sizeof f1, "%sCarPlayMenu.manifest", pl);
  snprintf(f2, sizeof f2, "%slibCarPlayMenu.so", pl);
  alignas(8) Ts wall = { 0, 0 };
  const u32 w = g_clock && g_clock(0, &wall) == 0 ? (u32)wall.sec + 9 * 3600 : 0, d = w % 86400u;
  int l = snprintf(b, sizeof b, "day %u %02u:%02u:%02u up %u s: %s (manifest %s, library %s, safe mode %s, failed starts %s, car data switch %s)\n", w / 86400u, d / 3600,
                   d / 60 % 60, d % 60, nowMs() / 1000, what, readFile(f1, t, sizeof t) > 0 ? "there" : "MISSING", readFile(f2, t, sizeof t) > 0 ? "there" : "MISSING",
                   cfgHas("safe_mode") ? "ON" : "off", cfgHas("boot_pending") ? "this one not yet counted good" : "none", cfgHas("nexthud_no_cds") ? "OFF" : "on");
  if (l <= 0)
    return;
  if (l >= (int)sizeof b)
    l = (int)sizeof b - 1;
  int fd = open(p, 0x109, 0666);  // O_WRONLY | O_CREAT | O_APPEND
  if (fd >= 0) {
    write(fd, b, (u32)l);
    close(fd);
  }
}
void carMissing(u32 now) {  // every pass: no car file 40 s after our start: the menu's plugin did not start (its values, the lamps: none)
  alignas(8) static u32 t0 = 0, look = 0;
  alignas(8) static bool told = false;
  if (!t0)
    t0 = now ? now : 1;
  if (now - look < 2000)
    return;
  look = now;
  if (g_carFileOk) {
    if (told)
      carStateNote("NEXTHUD: the car data came after all");
    told = false;
  } else if (!told && now - t0 > 40000) {
    alignas(8) static char b[32];
    const int n = readFile("/dev/shmem/nexthud.car", b, sizeof b);
    if (n > 0 && startsWith(b, "nexthud-car 1"))
      return;
    told = true;
    carStateNote(n <= 0 ? "NEXTHUD: no car data file: the menu's plugin does not run or did not get that far" : "NEXTHUD: the car data file cannot be read");
  }
}
void utf8Cut(char *d, u32 cap, const char *s) {  // a copy cut between two characters
  u32 n = 0;
  while (s[n] && n + 1 < cap)
    d[n] = s[n], n++;
  if (s[n])
    while (n && ((u8)s[n] & 0xC0) == 0x80)
      n--;
  d[n] = 0;
}
// v1.7.7 (issue #26): the car's own music, when CarPlay plays none: the song (USB, Bluetooth) or the radio's station in the song's place.
void carMedia(State &st, u32 now) {
  alignas(8) static u32 look = 0, t = 0;
  alignas(8) static int kind = 0, cp = -1;
  alignas(8) static char song[96], artist[96];
  if (now - look >= 700 || !look) {
    look = now ? now : 1;
    alignas(8) static char b[700];
    const int n = readFile("/dev/shmem/nexthud.media", b, sizeof b);
    if (n > 0 && startsWith(b, "nexthud-media 1")) {
      const int k = carNum(b, "kind"), f = carNum(b, "freq");
      u32 tt = 0;
      bool whole = false;
      alignas(8) static char v[3][160];
      v[0][0] = v[1][0] = v[2][0] = 0;
      for (const char *l = b; *l;) {
        const int w = startsWith(l, "title ") ? 0 : startsWith(l, "artist ") ? 1 : startsWith(l, "station ") ? 2 : -1;
        if (startsWith(l, "end"))
          whole = true;
        if (startsWith(l, "t "))
          tt = (u32)toInt(l + 2);
        if (w >= 0) {
          const char *q = l + (w == 0 ? 6 : w == 1 ? 7 : 8);
          u32 i = 0;
          while (q[i] && q[i] != '\n' && i + 1 < sizeof v[0])
            v[w][i] = q[i], i++;
          v[w][i] = 0;
        }
        while (*l && *l != '\n')
          l++;
        if (*l)
          l++;
      }
      if (whole)
        cp = carNum(b, "cp");
      if (whole && (tt != t || k != kind)) {
        kind = k, t = tt;
        alignas(8) char hz[24];
        hz[0] = 0;
        if (f >= 60000 && f < 200000)  // kHz: FM 87.5 .. 108 MHz, else AM
          snprintf(hz, sizeof hz, "%d.%d MHz", f / 1000, f / 100 % 10);
        else if (f >= 100 && f < 30000)
          snprintf(hz, sizeof hz, "%d kHz", f);
        utf8Cut(song, sizeof song, kind == 1 ? v[0] : v[2][0] ? v[2] : hz);
        // v2.0.2 (a user's photo: "FM 99.3 . 99.3 MHz"): without a station's name the car says "FM 99.3": the figure not once more
        bool twice = false;
        if (kind != 1 && hz[0]) {
          int w = 0;
          while (hz[w] && hz[w] != ' ')
            w++;
          for (int i = 0; v[2][i] && !twice; i++) {
            int j = 0;
            while (j < w && v[2][i + j] == hz[j])
              j++;
            const char e = j == w ? v[2][i + w] : '0', p = i ? v[2][i - 1] : ' ';
            twice = j == w && (e < '0' || e > '9') && (p < '0' || p > '9');
          }
        }
        utf8Cut(artist, sizeof artist, kind == 1 ? v[1] : v[2][0] && !twice ? hz : "");
        alignas(8) char m[260];
        snprintf(m, sizeof m, "nexthud: the car's own music: %s: %s / %s", kind == 1 ? "a song" : kind == 2 ? "the radio" : "none", song, artist);
        logLine(m);
      }
    }
  }
  // as CarPlayMenu tells it now, however old (until test73 only what came after CarPlay last played: the iPhone's pause comes up to some seconds after
  // the USB's first title, which was hidden for good then): the head unit takes its title back itself when another source plays. cp, who has the
  // speakers: 0 the car's own music (whatever the iPhone still says), 1 CarPlay, -1 not told: CarPlay as long as the iPhone says it plays
  if (!kind || !song[0] || cp == 1 || (cp < 0 && (st.play == 1 || st.play == 3 || st.play == 4 || st.play == 255) && st.song[0]))
    return;
  memcpy(st.song, song, sizeof st.song);
  memcpy(st.artist, artist, sizeof st.artist);
  st.play = 1;
}

// read the car file (every 100 ms), set g_gear / g_lights, log what changed (the first 60 changes)
void carRead(u32 now) {
  static u32 nextRead = 0, logged = 0;
  static bool seen = false;
  if (now && now < nextRead)
    return;
  nextRead = now + 100;
  alignas(8) static char b[1552];  // v1.8-test37: CarPlayMenu writes 1424; test5: CarPlayMenu writes 1344; v3.50: CarPlayMenu writes 1152; v3.58: 1280  // v3.18: 320 -> 448 (CarPlayMenu writes 400); v3.20: 1100 (it writes 1024)
  int n = readFile("/dev/shmem/nexthud.car", b, sizeof b);
  if (n <= 0 || !startsWith(b, "nexthud-car 1"))
    return;
  bool whole = false;
  for (int i = 0; i + 3 < n; i++)
    if (b[i] == 'e' && b[i + 1] == 'n' && b[i + 2] == 'd' && (i == 0 || b[i - 1] == '\n'))
      whole = true;
  if (!whole)
    return;
  {  // v1.7.7 (issue #26): the beat: CarPlayMenu writes the file every 2 s; standing still for 10 s (that thread gone): nothing known
    alignas(8) static int beatWas = -1;
    alignas(8) static u32 tBeat = 0;
    alignas(8) static bool stale = false;
    const int bt = carNum(b, "beat");
    if (bt != beatWas || !tBeat)
      beatWas = bt, tBeat = now ? now : 1;
    const bool old = bt >= 0 && now - tBeat > 10000;
    if (old != stale) {
      stale = old;
      carStateNote(old ? "NEXTHUD: the car data stands still (CarPlayMenu no longer writes it)" : "NEXTHUD: the car data goes on");
    }
    g_carFileOk = !old;
    if (old) {
      g_gear = '-', g_carTurn = 0, g_carTurnOnMs = 0, g_brake = false, g_rpm = -1, g_carSpeed = -1, g_carGear = -1, g_cruise = -1;
      g_lamp[0] = g_lamp[1] = 0;
      for (int i = 0; i < 6; i++)
        g_pdcF[i] = g_pdcR[i] = -1;
      return;
    }
  }
  int t = carNum(b, "turn"), h = carNum(b, "head"), br = carNum(b, "brights"), pk = carNum(b, "parking"), g = carNum(b, "gear");
  {  // v3.50: the gear lever test's start (CarPlayMenu's menu button; 0 none)
    int gs = carNum(b, "gtest");
    g_gtStart = gs > 0 ? (u32)gs : 0;
  }
  {  // v1.7: the door mirrors' lane change lamps and the gear lever's gate (CarPlayMenu, mirror.h); no such lines: not known
    alignas(8) int v[4] = { -1, 0, 0, 0 };
    bool ok = carNums(b, "lever", v, 2);
    g_lever = ok ? v[0] : -1;
    g_leverTaps = ok ? v[1] : 0;
    v[0] = v[1] = v[2] = -1;
    carNums(b, "lamps", v, 3);
    if (v[2] != g_lampBeat)
      g_lampBeat = v[2], g_lampBeatMs = now;
    g_lamp[0] = v[0] >= 1 && v[0] <= 4 ? v[0] : 0;  // 0D a fault, FF invalid: nothing
    g_lamp[1] = v[1] >= 1 && v[1] <= 4 ? v[1] : 0;
  }
  {
    alignas(8) int cr[3] = { -1, -1, 0 };
    alignas(8) static int crLogged = 0;
    const int c = carNums(b, "cruise", cr, 3) && cr[2] > 0 ? cr[0] : -1;
    if (c != g_cruise && crLogged < 200) {
      alignas(8) char m[80];
      snprintf(m, sizeof m, "CRUISE status %d, set %d km/h, at %d km/h", c, cr[1], g_carSpeed);
      logLine(m), crLogged++;
    }
    g_cruise = c;
  }
  int bk = carNum(b, "brake");  // v3.5: the brake (-1: not known yet)
  int md = carNum(b, "mode");   // v3.11: the drive mode (the drive theme's colours)
  g_rpm = carNum(b, "rpm");      // v3.21: the engine
  {
    alignas(8) int rn[2] = { -1, -1 };
    g_rpmN = carNums(b, "rpm", rn, 2) ? rn[1] : -1;
  }
  g_carWay = carNum(b, "ghead");  // v1.8-test27: counted to the left (348 values of 2026-12-27 against the GPS's course: the mirror image, 0.2 degrees off)
  g_carWay = g_carWay > 0 && g_carWay <= 360 ? 360 - g_carWay : g_carWay == 0 ? 0 : -1;
  {  // v1.8-test29: the car's own place, 1e-5 degree, once a second while it moves, whether the iPhone asks for one or not
    alignas(8) int g[3] = { 0, 0, 0 };
    if (carNums(b, "gpos", g, 3) && g[0] > 3000000 && g[0] < 4500000 && g[1] > 12000000 && g[1] < 13500000 && (u32)g[2] != g_posN)
      g_posLa = g[0], g_posLo = g[1], g_posN = (u32)g[2], g_posT = now ? now : 1;
  }
  {  // v2.0.2-test39: its clock
    alignas(8) int c[8] = { 0, 0, 0, 0, 0, 0, 999, 0 };
    alignas(8) static int cn = 0;
    if (carNums(b, "clock", c, 8) && c[7] != cn)
      cn = c[7], clockTake(c);
  }
  g_carNight = carNum(b, "night");  // (-1 also without the line: an older CarPlayMenu)
  g_carSpeed = carNum(b, "cspeed");  // v3.82: the car's own speed, km/h (-1 not known: an older CarPlayMenu)
  {  // v1.8-test14: the HMI held up (2026-12-27: 58 km/h for 50 s at 20 .. 30): a value that stands still far from the GPS's: the GPS's
    alignas(8) static int raw = -1;
    alignas(8) static u32 tRaw = 0;
    if (g_carSpeed != raw)
      raw = g_carSpeed, tRaw = now;
    const int far = raw * 10 - g_st.speed;
    if (raw >= 0 && now - tRaw > 2500 && g_st.lat && g_st.speed >= 0 && (far > 80 || far < -80))
      g_carSpeed = g_st.speed / 10;
  }
  {  // v3.36: -1 Nm is a value (idling: -3 .. 0, the 2026-12-18 log); "none" only when its line is missing
    alignas(8) int tq[2] = { 0, 0 };
    g_torque = carNums(b, "torque", tq, 1) ? tq[0] : -1;
    g_torqueOk = carNums(b, "torque", tq, 1);
    alignas(8) int te[3] = { -99, -99, -1 };
    if (!carNums(b, "temps", te, 3))
      te[0] = te[1] = -99, te[2] = -1;
    g_carLang = carNum(b, "lang");
    g_tOil = te[0], g_tWater = te[1], g_range = te[2];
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
void drawBlink(bool right, bool low = false, int xoff = 0, int yAt = 0, bool m3 = false) {
  alignas(8) const Rgb green = { 255, 150, 24 }, pale = { 255, 214, 150 };  // v3.62 (the driver): amber, as the car's own
  // v3.7: low: during a route, clear of the text lines; v3.43: small at the top corners, off the road
  // v3.60 (the driver: "the left one is not seen during a route", "sequential"): three chevrons lit one after the other from the inside
  // out (90 ms apart, each on in 50 ms), then fading together; the tip 17 px in (was 11: the left one outside the HUD's sight), the
  // low row 4 px lower (clear of the distance's numbers)
  // the basic guidance in the M colours: the three chevrons too, from left to right as on the M mark, on both sides
  // (m3: the M light theme's screen the same)
  const bool mc = m3 || (g_routeM && low && !yAt);
  alignas(8) static const Rgb kM[3] = { { 58, 176, 255 }, { 84, 104, 255 }, { 255, 42, 50 } };
  alignas(8) static const Rgb kMPale[3] = { { 190, 230, 255 }, { 190, 198, 255 }, { 255, 170, 170 } };
  const int yc = yAt ? yAt : low ? 54 : 46, h = low ? 10 : 14;
  int dir = right ? 1 : -1;
  // v2.0-test24 (a driver's film, 2026-12-28: the outer one's tip cut at both sides): 22 px in (was 17), never nearer than 20; the three closer together,
  // so that their inner ends come in by 3 only. v3.22: xoff in from the edge (the gear column)
  const int in = 22 + (xoff < -2 ? -2 : xoff);
  int tip = right ? W - in : in;
  u32 e = g_blinkE, t = g_blinkT;
  if (!e)
    return;
  int gap = low ? 7 : 9;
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
    const int ci = right ? k : 2 - k;
    const Rgb col = mc ? kM[ci] : green, core = mc ? kMPale[ci] : pale;
    int t8 = (tip - dir * (2 - k) * gap) * 8;
    // v3.61 (the driver: "the turn signal's picture in cleaner lines"): a crisp line chevron (two strokes meeting at the tip, round
    // joints) with a faint glow under it, instead of a filled wedge with a second line in it
    P8 T = { t8, yc * 8 }, A = { t8 - dir * h * 8, yc * 8 - h * 8 }, D = { t8 - dir * h * 8, yc * 8 + h * 8 };
    edge8(A, T, 30, col, on * 5 >> 8), edge8(D, T, 30, col, on * 5 >> 8);   // the glow (w8: half widths, 1/8 px)
    edge8(A, T, 13, col, on * 16 >> 8), edge8(D, T, 13, col, on * 16 >> 8);    // the line, ~3.3 px (v1.8-test15, the driver: stronger)
    edge8(A, T, 5, core, on * 16 >> 8), edge8(D, T, 5, core, on * 16 >> 8);     // its bright core
    disc8(T.x, T.y, 13, 13, col, on * 16 >> 8);
    disc8(T.x, T.y, 5, 5, core, on * 16 >> 8);
  }
}

