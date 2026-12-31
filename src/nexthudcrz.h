// v2.0.3: is the cruise control holding the speed? The head unit's own CDS never answers for it; the gateway tells it (found in the drives of
// 2026-12-31, 52 of 52): its service 0x3538 (UDP), event 0x8004: byte 2 is F0 without the cruise control, F2 while it holds the speed, braking behind
// another one too, with the steering's help or without. A subscription of 3 s renewed every 2 s, only with the drive view; nothing is set. By this signal
// alone (the driver: "the aurora only by the cruise signal"): a car that does not tell it has no aurora; none in the first minute: not asked again
alignas(8) int g_fasOn = 0;  // 1: the car holds the speed
alignas(8) int g_crzV = -1;   // its last value, 0 .. 15; -1 none
alignas(8) u32 g_crzT = 0, g_crzMsgs = 0;
void crzTake(const u8 *p, u32 n, u32 now) {
  if (n < 3)
    return;
  const int v = p[2] & 15;
  if (v != g_crzV) {
    alignas(8) static int crTold2 = 0;
    if (crTold2++ < 200) {
      alignas(8) char m[96];
      snprintf(m, sizeof m, "CRZ told %d (%x) at %d km/h", v, p[2], g_carSpeed);
      logLine(m);
    }
  }
  g_crzV = v, g_crzT = now ? now : 1;
}
void crzData(const u8 *b, u32 n, u32 now) {  // a datagram: one message or more
  while (n >= 16) {
    const u32 l = get32(b + 4), all = l + 8;
    if (l < 8 || l > 1500 || all > n)
      return;
    if (b[14] == 2 && get32(b) >> 16 == 0x3538) {
      g_crzMsgs++;
      if (get32(b) == 0x35388004)
        crzTake(b + 16, all - 16, now);
    }
    b += all, n -= all;
  }
}
#ifndef NEXTHUD_SIM
alignas(8) int g_crzFd = -1;
alignas(8) u16 g_crzPort = 0, g_crzSess = 1;
alignas(8) u32 g_crzSent = 0, g_crzMay = 0, g_crzBeg = 0, g_crzTry = 0;
alignas(8) bool g_crzDone = false;
void crzSend(u32 eg, u32 ttl, u32 svc = 0x3538, u8 at = 16, u8 major = 1) {
  alignas(8) static u8 kTo[4] = { 160, 48, 199, 16 };
  kTo[3] = at;
  alignas(8) static u8 p[16 + 8 + 16 + 4 + 12];
  memset(p, 0, sizeof p);
  put16(p, 0xffff), put16(p + 2, 0x8100), put32(p + 4, sizeof p - 8), put16(p + 10, g_crzSess++);
  p[12] = p[13] = 1, p[14] = 2, p[16] = 0xc0;
  put32(p + 20, 16);
  u8 *e = p + 24;
  e[0] = 6, e[3] = 0x10;
  put16(e + 4, svc), put16(e + 6, 1), put16(e + 14, eg);
  e[8] = major, e[11] = (u8)ttl;
  u8 *o = p + 40;
  put32(o, 12), put16(o + 4, 9), o[6] = 4;
  memcpy(o + 8, g_ss.endpointIp, 4);
  o[13] = 17, put16(o + 14, g_crzPort);
  Addr d;
  d.set(kTo, 30490);
  g_ss.s.sendto_(g_crzFd, p, sizeof p, 0, &d, sizeof d);
}
void crzEnd(const char *why, u32 now) {
  for (u32 eg = 1; eg <= 3; eg++)
    crzSend(eg, 0);
  close(g_crzFd);
  g_crzFd = -1;
  alignas(8) char m[140];
  snprintf(m, sizeof m, "CRZ ended (%s) after %u s: %u messages", why, hud::udiv(now - g_crzBeg, 1000u), g_crzMsgs);
  logLine(m);
}
#endif
void crzAsk(u32 now) {  // every turn of the loop while the HUD is ours
#ifndef NEXTHUD_SIM
  const bool may = !g_crzDone && g_dvOn && g_carSpeed >= 0 && g_gear != '-' && (now - g_cqAlive < 1500 || g_rpm == 0);
  if (may)
    g_crzMay = now;
  if (g_crzFd < 0) {
    if (!may || !g_ss.s.ok || !g_ss.endpointIp[0] || (g_crzTry && now - g_crzTry < 5000))
      return;
    g_crzTry = now ? now : 1;
    Addr a;
    a.set(g_ss.endpointIp, 0);
    g_crzFd = g_ss.s.socket_(kAfInet, kSockDgram, 0);
    if (g_crzFd < 0) {
      g_crzDone = true;
      return;
    }
    const int bd = g_ss.s.bind_(g_crzFd, &a, sizeof a);
    alignas(8) unsigned l = sizeof a;
    if (bd < 0 || g_ss.s.getsockname_(g_crzFd, &a, &l) < 0 || !(g_crzPort = (u16)(a.port[0] << 8 | a.port[1]))) {
      close(g_crzFd), g_crzFd = -1, g_crzDone = true;
      return;
    }
    g_crzSent = 0, g_crzMsgs = 0, g_crzBeg = now;
    logLine("CRZ begun: the cruise control's state asked for");
  }
  alignas(8) static u8 crzBuf[1600];
  alignas(8) static u32 crzSec = 0, crzWas = 0;
  for (int i = 0; i < 40; i++) {
    const long n = g_ss.s.recv_(g_crzFd, crzBuf, sizeof crzBuf, kMsgDontwait);
    if (n < 16)
      break;
    crzData(crzBuf, (u32)n, now);
  }
  if (now - crzSec >= 5000) {
    if (crzSec && now - crzSec < 7000 && g_crzMsgs - crzWas > 1500) {  // 300 a second: too much for us (80 on the driver's car)
      g_crzDone = true;
      crzEnd("too many", now);
      return;
    }
    crzSec = now, crzWas = g_crzMsgs;
  }
  if (now - g_crzMay > 10000) {
    crzEnd("no drive view, or the car is off", now);
    return;
  }
  if (!g_crzMsgs && now - g_crzBeg > 60000) {
    g_crzDone = true;
    crzEnd("nothing came: this car does not tell it", now);
    return;
  }
  if (may && (!g_crzSent || now - g_crzSent >= 2000)) {
    g_crzSent = now ? now : 1;
    for (u32 eg = 1; eg <= 3; eg++)
      crzSend(eg, 3);
  }
#else
  alignas(8) static char crzF[4096];
  alignas(8) static int crzSeq = -1;
  const int n = readFile("/dev/shmem/nexthud.fasraw", crzF, sizeof crzF);
  if (n >= 20 && (int)get32((const u8 *)crzF) != crzSeq)  // the simulator's: a number, then a datagram
    crzSeq = (int)get32((const u8 *)crzF), crzData((const u8 *)crzF + 4, (u32)n - 4, now);
#endif
}
void crzStep(u32 now) {
  crzAsk(now);
  alignas(8) static u32 crzLook = 0, crzSame = 0;
  if (now - crzLook < 100)
    return;
  crzLook = now;
  const int was = g_fasOn;
  const bool told = g_crzV >= 0 && g_crzT && now - g_crzT < 5000, on = told && g_crzV == 2 && g_gear != 'P' && g_gear != 'R';
  if (on == (g_fasOn == 1))
    crzSame = now;
  else if (now - crzSame >= 200)
    g_fasOn = on, crzSame = now;
  if (g_fasOn != was) {
    alignas(8) static int crzLogs = 0;
    if (crzLogs++ < 200) {
      alignas(8) char m[96];
      snprintf(m, sizeof m, "CRZ %s%s at %d km/h", g_fasOn ? "on" : "off", told ? "" : " (it no longer comes)", g_carSpeed);
      logLine(m);
    }
  }
}
