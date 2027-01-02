// Issue #45 (the volume going on by itself after a gesture, only with the drive view): a unit in the car is known by its address alone, and our requests
// to the gateway went out from the head unit's own. Our number (1, 2, ..) after the head unit's (108) goes back: "the head unit began anew", all its
// subscriptions are dropped, and with its next request (a second at most) the last message of each is sent to it again, the last gesture too
// (2026-12-27's record: 11 of 11, and never otherwise in 1584). So what we ask of the gateway and the camera goes out from an address of our own, one
// of 160.48.199.122 .. 126: boot.sh puts it on vlan73 while the drive view is chosen, after we have asked for it on the wire and nobody answered
// (/dev/shmem/nexthud.addr: "try 122", then "122"; "none .." if it cannot be), and takes it away again. Nothing of it outlives a restart.
// The gateway answers to port 30490 whatever port we ask from: that port of our address has to be ours before anything is sent, or BMW's own
// discovery would read the answers. Without the address nothing is asked at all: never again from the head unit's own
#ifndef NEXTHUD_SIM
alignas(8) int g_ownFd = -1, g_ownNo = 0;  // its discovery socket; 122 .. 126 once it is ours
alignas(8) u8 g_ownIp[8] = { 160, 48, 199, 0, 0, 0, 0, 0 };
alignas(8) u16 g_ownSess[256];  // our number for each unit: one row each, whoever of us asks
alignas(8) u8 g_ownWrap[256];
alignas(8) u32 g_ownAck[2] = {}, g_ownNak[2] = {};  // the gateway's answers, the camera's
alignas(8) bool g_ownNone = false;
void ownClose(const char *why) {
  if (g_ownFd >= 0)
    close(g_ownFd);
  g_ownFd = -1, g_ownNo = 0;
  logLine(why);
}
void ownProbe(int no) {  // a byte to that address: whoever has it answers the question for it (boot.sh looks at the table)
  alignas(8) u8 ip[8] = { 160, 48, 199, (u8)no, 0, 0, 0, 0 };
  alignas(8) static u8 z[8] = {};
  const int f = g_ss.s.socket_(kAfInet, kSockDgram, 0);
  if (f < 0)
    return;
  Addr a, d;
  a.set(g_ss.endpointIp, 0), d.set(ip, 9);
  if (g_ss.s.bind_(f, &a, sizeof a) >= 0)
    g_ss.s.sendto_(f, z, 1, 0, &d, sizeof d);
  close(f);
  alignas(8) char t[16];
  snprintf(t, sizeof t, "%d\n", no);
  writeFile("/dev/shmem/nexthud.addrdid", t);
}
void ownRead() {  // the answers: read and counted only
  alignas(8) static u8 b[1600];
  for (int i = 0; i < 20; i++) {
    const long n = g_ss.s.recv_(g_ownFd, b, sizeof b, kMsgDontwait);
    if (n < 40)
      break;
    if (get32(b) != 0xffff8100)
      continue;
    const u32 es = get32(b + 20);
    for (u32 o = 24; o + 16 <= (u32)n && o + 16 <= 24 + es; o += 16) {
      const u32 svc = get32(b + o + 4) >> 16;
      if (b[o] != 7 || (svc != 0x3538 && svc != 0xd007))
        continue;
      const int k = svc == 0xd007;
      const bool ok = b[o + 9] || b[o + 10] || b[o + 11];
      u32 &c = ok ? g_ownAck[k] : g_ownNak[k];
      if (!c++) {
        alignas(8) char m[96];
        snprintf(m, sizeof m, "OWN %s: %s (%x, group %u)", k ? "the camera" : "the gateway", ok ? "accepted" : "refused", svc, get32(b + o + 12) & 0xffff);
        logLine(m);
      }
    }
  }
}
bool ownReady(u32 now) {  // asked every turn by whoever wants something of the units
  if (g_ownFd >= 0)
    ownRead();
  alignas(8) static u32 look = 0;
  alignas(8) static int fails = 0;
  if (look && now - look < 1000)
    return g_ownFd >= 0;
  look = now ? now : 1;
  if (!g_ss.s.ok || !g_ss.endpointIp[0])
    return false;
  alignas(8) char t[96];
  int no = 0;
  const char *e = 0;
  if (readFile("/dev/shmem/nexthud.addr", t, sizeof t) > 0) {
    if (startsWith(t, "try ")) {
      no = toInt(t + 4, &e);
      if (e && no >= 122 && no <= 126)
        ownProbe(no);
      no = 0;
    } else if (startsWith(t, "none")) {
      if (!g_ownNone) {
        g_ownNone = true;
        alignas(8) char m[140];
        snprintf(m, sizeof m, "OWN no address of our own: %s", t);
        logLine(m);
      }
    } else {
      no = toInt(t, &e);
      if (!e || no < 122 || no > 126)
        no = 0;
    }
  }
  if (g_ownFd >= 0 && no != g_ownNo)
    ownClose("OWN the address is gone: nothing asked any more");
  if (g_ownFd >= 0 || !no || fails >= 5)
    return g_ownFd >= 0;
  g_ownIp[3] = (u8)no;
  Addr a;
  a.set(g_ownIp, 30490);
  const int f = g_ss.s.socket_(kAfInet, kSockDgram, 0);
  if (f < 0)
    return false;
  alignas(8) static int on = 1;
  const int so = g_ss.s.setsockopt_(f, kSolSocket, 0x0004, &on, sizeof on);  // SO_REUSEADDR: BMW's socket may have the port for every address
  const int bd = g_ss.s.bind_(f, &a, sizeof a);
  alignas(8) char m[96];
  if (bd < 0) {
    close(f);
    fails++;
    snprintf(m, sizeof m, "OWN 160.48.199.%d: the discovery port not to be had (%d)", no, so);
    logLine(m);
    return false;
  }
  g_ownFd = f, g_ownNo = no, g_ownNone = false;
  snprintf(m, sizeof m, "OWN 160.48.199.%d is ours: asking from there", no);
  logLine(m);
  return true;
}
int ownPort(u16 *port) {  // a socket of our address for what comes
  const int f = g_ownFd >= 0 ? g_ss.s.socket_(kAfInet, kSockDgram, 0) : -1;
  if (f < 0)
    return -1;
  Addr a;
  a.set(g_ownIp, 0);
  const int bd = g_ss.s.bind_(f, &a, sizeof a);
  alignas(8) unsigned l = sizeof a;
  if (bd < 0 || g_ss.s.getsockname_(f, &a, &l) < 0 || !(*port = (u16)(a.port[0] << 8 | a.port[1]))) {
    close(f);
    return -1;
  }
  return f;
}
void ownAsk(u8 at, u32 svc, u32 eg, u8 major, u32 ttl, u16 port) {  // one subscription (ttl 0: its end)
  if (g_ownFd < 0)
    return;
  alignas(8) static u8 to[8] = { 160, 48, 199, 0, 0, 0, 0, 0 };
  to[3] = at;
  alignas(8) static u8 p[16 + 8 + 16 + 4 + 12];
  memset(p, 0, sizeof p);
  if (!++g_ownSess[at])
    g_ownSess[at] = 1, g_ownWrap[at] = 1;  // after 65535 of them: 1 again, no longer "begun anew"
  put16(p, 0xffff), put16(p + 2, 0x8100), put32(p + 4, sizeof p - 8), put16(p + 10, g_ownSess[at]);
  p[12] = p[13] = 1, p[14] = 2, p[16] = g_ownWrap[at] ? 0x40 : 0xc0;
  put32(p + 20, 16);
  u8 *e = p + 24;
  e[0] = 6, e[3] = 0x10;
  put16(e + 4, svc), put16(e + 6, 1), put16(e + 14, eg);
  e[8] = major, e[11] = (u8)ttl;
  u8 *o = p + 40;
  put32(o, 12), put16(o + 4, 9), o[6] = 4;
  memcpy(o + 8, g_ownIp, 4);
  o[13] = 17, put16(o + 14, port);
  Addr d;
  d.set(to, 30490);
  g_ss.s.sendto_(g_ownFd, p, sizeof p, 0, &d, sizeof d);
}
#endif
