// v1.7: the menu's "CarPlay voice without a route": CarPlay's voice (speed cameras while driving without a destination) on or off.
// The head unit's own program is NEVER written: a copy of it with one instruction changed is kept in our folder, and boot.sh puts it in
// Connectivity's place at each start by a path-manager link, as mm-ipod's (gone with every restart that does not make it again).
//
//   * The patch (PirouetteFlip, bmw-evo-id6-carplay-no-destination-voice): without a destination the head unit does not connect
//     CarPlay's voice; handleAltAudioUpdate asks for it only while CarPlay guides: `blx r3; cmp r0, #0; beq` past the request. The beq
//     as a NOP: the voice always. Its place differs from build to build (0x4FC44C in an F33, 0x4FBBC8 in our G30, where the same 20 bytes
//     stand in a second function too), so it is looked for by the function's own log text:
//       1. the text holding "handleAltAudioUpdate" and "bDuckAudio" -> its address;
//       2. the word in the code with that address (the function's literal pool);
//       3. back to the function's start (push {.., lr});
//       4. in between: blx rN; cmp r0, #0; then beq (the factory's) or a NOP (patched already).
//   * Read in 32 KB pieces with a rest after each, once, 90 s after the HMI started, on a thread of its own. The kept original beside it
//     (Connectivity.orig, from the earlier patch app) is looked at too.
//   * Choosing it only makes the next start's file ready: nothing changes while driving. The original already patched by another program:
//     on needs nothing; off takes the factory's instruction from that program's kept copy.
//   * boot.sh: no link in safe mode, after a software update (another original), or after 3 starts in a row that Connectivity did not
//     live through two minutes.
//   The method: PirouetteFlip, github.com/PirouetteFlip/bmw-evo-id6-carplay-no-destination-voice.
// The log: the menu's (carplaymenu.log).
#pragma once
namespace voi {
typedef unsigned char u8;
typedef unsigned u32;
#ifndef VOI_ROOT
#define VOI_ROOT ""
#endif
const char kReal[] = VOI_ROOT "/fs/sda0/opt/conn/bin/Connectivity";  // the real file, never through a link
const char kOrig[] = VOI_ROOT "/fs/sda0/opt/conn/bin/Connectivity.orig";  // kept by the other patch programs
#define VOI_D VOI_ROOT "/var/opt/hmi/data/rw/carplaymenu"
const char kWant[] = VOI_D "/voice_want";    // the driver's choice, "1" / "0"; none: never touched, everything stays as it is
const char kAt[] = VOI_D "/voice_at";        // "<size> <place>" found before: no search again while it still fits
const char kLinkF[] = VOI_D "/voice_link";   // "<size of the original>": boot.sh links the copy while this is there
const char kTry[] = VOI_D "/voice_try";      // boot.sh: starts with the copy that Connectivity did not live through
const char kDir[] = VOI_D "/bin/voice", kCopy[] = VOI_D "/bin/voice/Connectivity", kTmp[] = VOI_D "/bin/voice/Connectivity.tmp";
const u32 kNop = 0xe1a00000;
const u32 kChunk = 32768, kOver = 512;
alignas(8) u8 g_buf[kChunk + 2 * kOver + 8];
struct Seg {
  u32 off, addr, size, exec;
};
alignas(8) Seg g_seg[8];
u32 g_segN;

void say(const char *s) {
  alignas(8) char b[240];
  snprintf(b, sizeof b, "CarPlayMenu: voice without a route: %s", s);
  logLine(b);
}
inline u32 le(const u8 *p) {
  return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24;
}
u32 readAt(int fd, u32 off, u8 *b, u32 n) {
  if (lseek(fd, (long)off, 0) != (long)off)
    return 0;
  u32 k = 0;
  while (k < n) {
    long r = read(fd, b + k, n - k);
    if (r <= 0)
      break;
    k += (u32)r;
  }
  return k;
}
bool has(const u8 *p, u32 n, const char *t) {  // t anywhere in p[0..n)
  u32 l = 0;
  while (t[l])
    l++;
  for (u32 i = 0; i + l <= n; i++) {
    u32 k = 0;
    while (k < l && p[i + k] == (u8)t[k])
      k++;
    if (k == l)
      return true;
  }
  return false;
}
u32 addrOf(u32 off) {
  for (u32 i = 0; i < g_segN; i++)
    if (off >= g_seg[i].off && off - g_seg[i].off < g_seg[i].size)
      return g_seg[i].addr + (off - g_seg[i].off);
  return 0;
}
// the function round the word at lit (a file offset): its test of "is CarPlay guiding"; the place of the beq / NOP, 0 none or not clear
u32 look(int fd, u32 lit, bool &patched) {
  const u32 kBack = 2048;
  u32 from = lit > kBack ? lit - kBack : 0, n = readAt(fd, from, g_buf, lit - from) & ~3u, start = n;
  for (u32 i = n; i >= 4; i -= 4) {
    u32 w = le(g_buf + i - 4);
    if ((w & 0xffff4000) == 0xe92d4000) {  // push {.., lr}
      start = i - 4;
      break;
    }
  }
  if (start == n)
    return 0;
  u32 hits = 0, best = 0, clear = 0, clearAt = 0;
  for (u32 i = start; i + 16 <= n; i += 4) {
    u32 w0 = le(g_buf + i), w1 = le(g_buf + i + 4), w2 = le(g_buf + i + 8), w3 = le(g_buf + i + 12);
    bool beq = w2 >> 24 == 0x0a && !(w2 & 0x800000), nop = w2 == 0xe1a00000;
    if ((w0 & 0xfffffff0) != 0xe12fff30 || w1 != 0xe3500000 || !(beq || nop))
      continue;
    hits++;
    best = from + i + 8;
    bool next = (w3 & 0xfffff000) == 0xe5943000;  // ldr r3, [r4, #..]: both known builds go on so
    if (next) {
      clear++;
      clearAt = best;
    }
  }
  u32 at = clear == 1 ? clearAt : hits == 1 ? best : 0;
  if (at)
    patched = le(g_buf + (at - from)) == 0xe1a00000;
  return at;
}
u32 g_size = 0, g_word = 0;  // of the last find()
u32 find(const char *path, bool &patched) {  // the place (a file offset), 0: not found or not clear
  alignas(8) static char b[420];
  int fd = open(path, 0);
  if (fd < 0) {
    snprintf(b, sizeof b, "%s: not there", path);
    say(b);
    return 0;
  }
  u32 size = (u32)lseek(fd, 0, 2);
  g_size = size;
  u32 n = readAt(fd, 0, g_buf, 4096);
  if (n < 4096 || le(g_buf) != 0x464c457f || g_buf[4] != 1 || g_buf[18] != 40) {
    snprintf(b, sizeof b, "%s: %u bytes, not a 32-bit ARM program", path, size);
    say(b);
    close(fd);
    return 0;
  }
  g_segN = 0;
  u32 ph = le(g_buf + 28), pn = g_buf[44] | (u32)g_buf[45] << 8;
  for (u32 i = 0; i < pn && ph + (i + 1) * 32 <= n && g_segN < 8; i++) {
    const u8 *p = g_buf + ph + i * 32;
    if (le(p) == 1) {  // PT_LOAD
      Seg &s = g_seg[g_segN++];
      s.off = le(p + 4), s.addr = le(p + 8), s.size = le(p + 16), s.exec = le(p + 24) & 1;
    }
  }
  // 1. the text
  u32 text = 0, texts = 0;
  for (u32 off = 0; off < size; off += kChunk) {
    const u32 lead = off ? kOver : 0;  // a piece of the one before, for a text across the border
    u32 k = readAt(fd, off - lead, g_buf, lead + kChunk + kOver);
    for (u32 i = lead; i < k && i < lead + kChunk; i++) {
      if (g_buf[i] != 'h' || !has(g_buf + i, k - i < 20 ? k - i : 20, "handleAltAudioUpdate"))
        continue;
      u32 e = i, s = i;
      while (e < k && g_buf[e])
        e++;
      while (s && g_buf[s - 1] && i - s < 400)
        s--;
      if (!has(g_buf + s, e - s, "bDuckAudio"))
        continue;
      if (!texts++)
        text = off - lead + s;
    }
    usleep(8000);
  }
  u32 addr = texts ? addrOf(text) : 0;
  u32 at = 0, words = 0;
  patched = false;
  if (addr)
    for (u32 g = 0; g < g_segN; g++)  // 2. who has its address
      for (u32 off = g_seg[g].off; g_seg[g].exec && off < g_seg[g].off + g_seg[g].size; off += kChunk) {
        u32 left = g_seg[g].off + g_seg[g].size - off, k = readAt(fd, off, g_buf, left < kChunk ? left : kChunk);
        alignas(8) u32 lit[4];
        u32 ln = 0;
        for (u32 i = 0; i + 4 <= k; i += 4)
          if (le(g_buf + i) == addr && ln < 4)
            lit[ln++] = off + i;
        for (u32 i = 0; i < ln; i++) {  // look() reads into the same buffer
          words++;
          bool p = false;
          u32 a = look(fd, lit[i], p);
          if (a) {
            patched = p;
            at = at && at != a ? 1 : a;  // 1: two different places
          }
        }
        usleep(8000);
      }
  if (at > 1)
    snprintf(b, sizeof b, "%s, %u bytes: found at 0x%X: %s%s", path, size, at, patched ? "patched already" : "the factory's",
             at == 0x4FBBC8 ? "; the place known from this G30" : at == 0x4FC44C ? "; the place known from the F33" : "");
  else
    snprintf(b, sizeof b, "%s, %u bytes: NOT found (%s)", path, size,
             !texts ? "no such text" : !addr ? "no address" : !words ? "nobody uses the text's address" : at ? "two places" : "the test is not clear");
  say(b);
  alignas(8) u8 w[4] = { 0, 0, 0, 0 };
  if (at > 1)
    readAt(fd, at, w, 4);
  g_word = le(w);
  close(fd);
  return at > 1 ? at : 0;
}
// ---- small files -------------------------------------------------------------------------------------------------------------------
u32 num(const char *&p) {
  while (*p == ' ')
    p++;
  u32 v = 0;
  while (*p >= '0' && *p <= '9')
    v = v * 10 + (u32)(*p++ - '0');
  return v;
}
bool put(const char *path, const char *t) {
  int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  if (fd < 0)
    return false;
  u32 n = 0;
  while (t[n])
    n++;
  bool ok = write(fd, t, n) == (long)n;
  close(fd);
  return ok;
}
bool get(const char *path, char *b, u32 cap) {
  int fd = open(path, 0);
  if (fd < 0)
    return false;
  long n = read(fd, b, cap - 1);
  close(fd);
  b[n > 0 ? n : 0] = 0;
  return n > 0;
}
int want() {  // -1 never chosen
  alignas(8) char b[8];
  return get(kWant, b, sizeof b) ? b[0] == '1' : -1;
}
// is the test still at this place of the real file (its neighbours too)? -1 no, 0 the factory's, 1 patched
int stateAt(const char *path, u32 at, u32 size) {
  alignas(8) u8 w[16];
  int fd = open(path, 0), st = -1;
  if (fd < 0)
    return -1;
  if (at >= 8 && (!size || (u32)lseek(fd, 0, 2) == size) && readAt(fd, at - 8, w, 16) == 16 && (le(w) & 0xfffffff0) == 0xe12fff30 &&
      le(w + 4) == 0xe3500000) {
    u32 v = le(w + 8);
    st = v == kNop ? 1 : v >> 24 == 0x0a && !(v & 0x800000) ? 0 : -1;
  }
  close(fd);
  return st;
}
int known() {  // quick, for the menu's tick: the place found before, or one of the two builds known
  alignas(8) char b[48];
  if (get(kAt, b, sizeof b)) {
    const char *p = b;
    u32 size = num(p), at = num(p);
    int st = stateAt(kReal, at, size);
    if (st >= 0)
      return st;
  }
  alignas(8) static const u32 kPlaces[2] = { 0x4FBBC8, 0x4FC44C };
  int st = stateAt(kReal, kPlaces[0], 7521676);
  return st >= 0 ? st : stateAt(kReal, kPlaces[1], 7529956);
}
bool ticked() {
  int w = want();
  return w >= 0 ? w == 1 : known() == 1;
}
void unlinkNext() {  // from the next start: the head unit's own program
  unlink(kLinkF), unlink(kTry), unlink(kTmp), unlink(kCopy);
}
// ---- the copy ----------------------------------------------------------------------------------------------------------------------
// a copy of the real file with the word at `at` changed; read back whole and compared before it gets its name
bool copy(u32 at, u32 word, u32 size) {
  mkdir(VOI_D "/bin", 0777);
  mkdir(kDir, 0777);
  int in = open(kReal, 0), out = in < 0 ? -1 : open(kTmp, O_WRONLY | O_CREAT | O_TRUNC, 0755);
  if (out < 0) {
    if (in >= 0)
      close(in);
    return false;
  }
  u32 sum = 2166136261u, total = 0;
  bool ok = true;
  for (u32 off = 0; ok && off < size; off += kChunk) {
    u32 k = readAt(in, off, g_buf, size - off < kChunk ? size - off : kChunk);
    ok = k == (size - off < kChunk ? size - off : kChunk);
    if (at >= off && at + 4 <= off + k)
      for (u32 i = 0; i < 4; i++)
        g_buf[at - off + i] = (u8)(word >> (8 * i));
    for (u32 i = 0; i < k; i++)
      sum = (sum ^ g_buf[i]) * 16777619u;
    ok = ok && write(out, g_buf, k) == (long)k;
    total += k;
    usleep(3000);
  }
  close(in);
  close(out);
  u32 back = 2166136261u, n = 0;
  int fd = ok && total == size ? open(kTmp, 0) : -1;
  if (fd >= 0) {
    for (u32 off = 0; off < size; off += kChunk) {
      u32 k = readAt(fd, off, g_buf, kChunk);
      for (u32 i = 0; i < k; i++)
        back = (back ^ g_buf[i]) * 16777619u;
      n += k;
      usleep(3000);
    }
    close(fd);
  }
  alignas(8) char b[160];
  ok = fd >= 0 && n == size && back == sum && chmod(kTmp, 0755) == 0 && rename(kTmp, kCopy) == 0;
  snprintf(b, sizeof b, "the copy: %u of %u bytes, sum %08X, read back %08X: %s", n, size, sum, back, ok ? "good" : "NOT USED");
  say(b);
  if (!ok)
    unlink(kTmp);
  return ok;
}
bool same(u32 at, u32 size) {  // the copy is the head unit's program of today but for the word at `at`
  int a = open(kReal, 0), b = open(kCopy, 0);
  bool ok = a >= 0 && b >= 0;
  const u32 half = kChunk / 2;
  for (u32 off = 0; ok && off < size; off += half) {
    u32 want = size - off < half ? size - off : half;
    ok = readAt(a, off, g_buf, half) == want && readAt(b, off, g_buf + half, half) == want;
    for (u32 i = 0; ok && i < want; i++)
      ok = g_buf[i] == g_buf[half + i] || (off + i >= at && off + i < at + 4);
    usleep(3000);
  }
  if (a >= 0)
    close(a);
  if (b >= 0)
    close(b);
  if (!ok)
    say("the copy is not the head unit's program of today: made anew");
  return ok;
}
void note(const char *t) {  // on the HUD for 6 s (NEXTHUD's note)
  put("/dev/shmem/nexthud.note", t);
  for (int i = 0; i < 8; i++)
    usleep(750000);
  alignas(8) char b[160];
  if (get("/dev/shmem/nexthud.note", b, sizeof b) && has((const u8 *)b, sizeof b, "안내음"))
    unlink("/dev/shmem/nexthud.note");
}
// make the next start as wanted; tell: the driver pressed just now
void apply(int w, bool tell) {
  bool patched = false;
  alignas(8) char b[200];
  u32 at = 0, size = 0;
  if (get(kAt, b, sizeof b)) {
    const char *p = b;
    size = num(p), at = num(p);
    int st = stateAt(kReal, at, size);
    patched = st == 1;
    if (st < 0)
      at = 0;
  }
  if (!at) {
    unlink(kAt);
    at = find(kReal, patched);
    size = g_size;
    if (at) {
      snprintf(b, sizeof b, "%u %u\n", size, at);
      put(kAt, b);
    }
  }
  snprintf(b, sizeof b, "wanted: %s; the head unit's own program: %s", w < 0 ? "never chosen" : w ? "on" : "off",
           !at ? "the place was NOT found" : patched ? "patched by another program" : "the factory's");
  say(b);
  if (w < 0)
    return;
  if (!at) {
    unlinkNext();
    unlink(kWant);
    if (tell)
      note("안심주행 안내음|이 차에서는 지원하지 않습니다");
    return;
  }
  u32 word = kNop;
  if ((w == 1) == patched) {
    unlinkNext();
    say("the head unit's own program already is as wanted: no copy needed");
  } else {
    if (w == 0) {  // off, but another program patched the original: the factory's word from its kept copy
      bool p2 = false;
      u32 at2 = stateAt(kOrig, at, size) == 0 ? at : 0;
      if (at2) {
        int fd = open(kOrig, 0);
        alignas(8) u8 q[4] = { 0, 0, 0, 0 };
        at2 = fd >= 0 && readAt(fd, at, q, 4) == 4 ? at : 0;
        word = le(q);
        if (fd >= 0)
          close(fd);
      }
      (void)p2;
      if (!at2) {
        say("off: no factory copy beside the patched program: cannot be turned off here");
        unlinkNext();
        put(kWant, "1");
        if (tell)
          note("안심주행 안내음|다른 앱으로 적용됨: 그 앱에서 끄세요");
        return;
      }
    }
    // made already and still right? (at a start)
    alignas(8) char l[24];
    const char *p = l;
    int st = stateAt(kCopy, at, size);
    if (st == w && get(kLinkF, l, sizeof l) && num(p) == size && same(at, size))
      say("the copy is there already, as the original but for its one instruction");
    else {
      unlink(kLinkF), unlink(kTry);
      if (!copy(at, word, size) || stateAt(kCopy, at, size) != w) {
        unlinkNext();
        unlink(kWant);
        if (tell)
          note("안심주행 안내음|준비하지 못했습니다 (그대로 유지)");
        return;
      }
      snprintf(b, sizeof b, "%u\n", size);
      put(kLinkF, b);
      say("ready: from the next start");
    }
  }
  if (tell)
    note(w ? "안심주행 안내음 켜짐|재시작하면 적용됩니다" : "안심주행 안내음 꺼짐|재시작하면 적용됩니다");
}
// ---- one thread at a time ----------------------------------------------------------------------------------------------------------
alignas(8) volatile int g_busy = 0, g_ask = -1, g_wait = 0;
void *thread(void *) {
  for (int i = 0; i < 120 && g_wait && g_ask < 0; i++)
    usleep(750000);  // 90 s: the HMI's own start first
  g_wait = 0;
  int a = g_ask;
  if (a < 0)
    apply(want(), false);
  while (a >= 0) {
    g_ask = -1;
    apply(a, true);
    a = g_ask;
  }
  g_busy = 0;
  return 0;
}
void run() {
  if (__sync_lock_test_and_set(&g_busy, 1))
    return;  // it takes the new wish itself
  int t;
  if (pthread_create(&t, 0, thread, 0) != 0) {
    say("the thread could not be started");
    g_busy = 0;
  }
}
void start() {
  g_wait = 1;
  run();
}
bool press() {  // the menu's row (the HMI's thread): the new tick
  bool on = !ticked();
  mkdir(VOI_D, 0777);
  put(kWant, on ? "1" : "0");
  g_ask = on;
  run();
  return on;
}
}  // namespace voi
