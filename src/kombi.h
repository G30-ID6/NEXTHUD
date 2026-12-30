// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
//
// CarPlay directions on an Ethernet KOMBI (G-series, J29): the KOMBI's own route-guidance service BMW.IC.Guidance, SOME/IP 0xB006 over
// TCP 160.48.199.96:30502, draws the arrow, distance, street and lane row in the cluster and the windscreen HUD. The MOST HUDTerminal
// path (hud.h, in the HMI) is for F-series clusters. The KOMBI is driven from librghook-kombi.so in mm-ipod (rgkombi.cpp), which the
// installer puts in place of librghook.so when its probe (libcpprobe.so, probe.cpp) finds the KOMBI; it works without the menu plugin.
//
// A port of NBT-AAD's car-verified KOMBI stack (milestone-7/src/cluster: j29_graph.hpp, j29_client.cpp, j29_display.cpp; the same
// stack ftojke/BMW-iDrive6-CarPlay-HUD reuses on a G30) to this freestanding plugin: no STL, no floating point, no division, fixed
// buffers, socket calls looked up at run time. The graph is NBT-AAD's captured factory route start (kombitemplate.h, their
// j29_graph_template.hpp unchanged), replayed byte for byte with only the car-proven fields patched:
//   ManeuverDescription 0x0F  direction enum at body[33]
//   ManeuverDistance    0x1D  distance text (UTF-16BE at the FEFF BOM), the unit byte after it, the red bar at body[22] (255 = hidden)
//   TextResource        0x03  road name
//   lanes                     one lane model 0x1B (method 0x0010) before maneuver 0's 0x0F nodes, which then list it; the template's
//                             own lane models dropped; a 0x11 destination info with the car's route position keeps the row on
// Safety as in NBT-AAD: only whitelisted methods (never 0x0001 create / dispose: the factory owns the instance), our own client id,
// one reconnect per frame, a reply that is not a matching E_OK stops the output (rejected), the clear is the factory's 6-frame cancel
// on a fresh connection with the state-0 frame alone as a fallback.
// Not here (NBT-AAD watches sloginfo for it): stepping aside while the BMW navigation guides. Do not start a BMW route while CarPlay
// guides on such a car.
//
// Host tests: tests/test_kombi.py builds this with KOMBI_HOST (the Mac's own socket calls) against a fake KOMBI.
#pragma once

#include <stdint.h>
#include <stddef.h>
#include "kombitemplate.h"
#include "rgview.h"

#ifdef KOMBI_HOST
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#else
extern "C" {
void *dlopen(const char *, int);
void *dlsym(void *, const char *);
int usleep(unsigned);
int close(int);
int fcntl(int, int, ...);
void *memcpy(void *, const void *, __SIZE_TYPE__);
void *memset(void *, int, __SIZE_TYPE__);
}
#endif

namespace kombi {

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned u32;
namespace T = nbt::kombinav::tmpl;

void (*g_log)(const char *) = 0;
int (*g_debug)(void) = 0;  // switch debug_log (rg_debug_log): the per-maneuver lines only with it; none = off

// ---- KOMBI vocabulary (BMW.IC.Guidance; values from NBT-AAD: LEFT 6 / RIGHT 7 / DESTINATION 10 car-verified, the rest by name) -------
enum {
  kStraight = 1,
  kHalfLeft = 2,
  kHalfRight = 3,
  kTightLeft = 4,
  kTightRight = 5,
  kLeft = 6,
  kRight = 7,
  kUturnLeft = 8,
  kUturnRight = 9,
  kDestination = 10,
  kRoundaboutCw = 14,
  kRoundaboutCcw = 15,
  kHwyInLeft = 25,
  kHwyInRight = 26,
  kHwyOutLeft = 28,
  kHwyOutRight = 29,
  kLaneChangeLeft = 32,
  kLaneChangeRight = 33
};
enum {
  kUnitKm = 0,
  kUnitMi = 1,
  kUnitM = 3,
  kUnitYd = 4,
  kUnitFt = 5
};
enum {
  kLaneTake = 1,
  kLaneOther = 2,
  kLaneMax = 8
};

// a turn by its exit angle alone (positive = right), with the MOST HUD's limits (hudshapes.h byAngle): straight, half, turn, tight,
// U-turn to the driving side's side
inline int byAngle(int a, bool lht) {
  int m = a < 0 ? -a : a;
  bool left = a < 0;
  if (m <= 20)
    return kStraight;
  if (m <= 65)
    return left ? kHalfLeft : kHalfRight;
  if (m <= 125)
    return left ? kLeft : kRight;
  if (m <= 165)
    return left ? kTightLeft : kTightRight;
  return lht ? kUturnRight : kUturnLeft;
}
// iAP2 maneuver type (RouteGuidanceManeuverUpdate 0x5202, as hudshapes.h draws them) -> KOMBI direction. side: 1 = left-hand traffic.
// angle: the exit angle, positive = right; ramps without a side in the type go by it, else by the traffic side.
// 1.6.4: no turn (0), straight ahead (3) and follow road (5) are straight on again whatever the exit angle, as until 1.6.2 and as
// the car makers' own CarPlay guidance draws them (Audi MHI3's mapping, docs/MIB3.md of mib2q-carplay-rgi: FOLLOW_STREET / TURN
// straight; the angle only for ramps, ends of roads and roundabout exits). 1.6.3 drew them by the angle: a turn the iPhone did
// not announce when an app's angle for them points elsewhere (J29 / A90 Supra: "a left turn when CarPlay says make a right").
// Types newer than this list still go by the angle.
inline int direction(u32 type, int angle, u32 side) {
  bool lht = side == 1;
  int uturn = lht ? kUturnRight : kUturnLeft, round = lht ? kRoundaboutCw : kRoundaboutCcw;
  bool rampLeft = angle != 0 ? angle < 0 : lht;
  int a = angle < -180 ? -180 : angle > 180 ? 180 : angle;
  switch (type) {
    case 1:
    case 20:
      return kLeft;
    case 2:
    case 21:
      return kRight;
    case 4:
    case 18:
    case 26:
      return uturn;
    case 6:
    case 7:
    case 19:
      return round;
    case 8:
      return rampLeft ? kHwyOutLeft : kHwyOutRight;
    case 9:
      return rampLeft ? kHwyInLeft : kHwyInRight;
    case 10:
    case 12:
    case 24:
    case 25:
    case 27:
      return kDestination;
    case 13:
    case 49:
      return kHalfLeft;
    case 14:
    case 50:
      return kHalfRight;
    case 22:
      return kHwyOutLeft;
    case 23:
      return kHwyOutRight;
    case 47:
      return kTightLeft;
    case 48:
      return kTightRight;
    case 52:  // G30-2.4 (a G30 with TMAP, photos: "change highway right" at an IC as the lane change icon, small and without the
      return kHalfLeft;  // street line; the slight turns 49 / 50 at junctions the same day as a full arrow): as a slight turn
    case 53:
      return kHalfRight;
    default:  // 28..46 roundabout exits; types after 53 by the angle; no turn, straight, follow road, ferry, start, change highway
      return type >= 28 && type <= 46 ? round : type > 53 ? byAngle(a, lht) : kStraight;
  }
}
// a lane's direction (degrees, positive = right) -> KOMBI lane arrow
inline int laneArrow(int a) {
  bool left = a < 0;
  int m = left ? -a : a;
  if (m <= 20)
    return kStraight;
  if (m <= 60)
    return left ? kHalfLeft : kHalfRight;
  if (m <= 120)
    return left ? kLeft : kRight;
  if (m <= 170)
    return left ? kTightLeft : kTightRight;
  return left ? kUturnLeft : kUturnRight;
}
// 1.6.4: the way a lane to take leads, when the iPhone names none (no highlight angle: Apple Maps names it for the lane it
// prefers, other apps may not) and the lane leads more than one way: the way nearest the turn's (turnWay), not the first listed.
// A lane that leads left, straight on and right drew a left arrow, filled as a lane to take, under a right turn. No turn's way
// for a roundabout or a destination: the first way, as before.
inline int turnWay(int dir) {
  switch (dir) {
    case kStraight:
      return 0;
    case kHalfLeft:
    case kHwyOutLeft:
    case kHwyInLeft:
    case kLaneChangeLeft:
      return -45;
    case kHalfRight:
    case kHwyOutRight:
    case kHwyInRight:
    case kLaneChangeRight:
      return 45;
    case kLeft:
      return -90;
    case kRight:
      return 90;
    case kTightLeft:
      return -145;
    case kTightRight:
      return 145;
    case kUturnLeft:
      return -180;
    case kUturnRight:
      return 180;
    default:
      return 1000;
  }
}
inline int nearestWay(const rg_lane &L, int want) {
  int best = L.ang[0], bd = 1000;
  for (u32 k = 0; k < L.na && k < 4; k++) {
    int d = L.ang[k] - want;
    if (d < 0)
      d = -d;
    if (d > 180)  // -180 and 180 are the same way back
      d = 360 - d;
    if (d < bd) {
      bd = d;
      best = L.ang[k];
    }
  }
  return best;
}
// iAP2 distance units 0 km, 1 mi, 2 m, 3 yd, 4 ft -> the KOMBI unit byte; or by the iPhone's unit text
inline int unitOf(u32 iap2) {
  static const u8 k[5] = { kUnitKm, kUnitMi, kUnitM, kUnitYd, kUnitFt };
  return iap2 < 5 ? k[iap2] : -1;
}
inline int unitOfText(const char *u) {
  if (!u || !u[0])
    return -1;
  if (u[0] == 'k' && u[1] == 'm' && !u[2])
    return kUnitKm;
  if (u[0] == 'm' && u[1] == 'i' && !u[2])
    return kUnitMi;
  if (u[0] == 'm' && !u[1])
    return kUnitM;
  if (u[0] == 'y' && u[1] == 'd' && !u[2])
    return kUnitYd;
  if (u[0] == 'f' && u[1] == 't' && !u[2])
    return kUnitFt;
  return -1;
}

// ---- bytes ------------------------------------------------------------------------------------------------------------------------
inline void putU32(u8 *b, u32 v) {
  b[0] = (u8)(v >> 24);
  b[1] = (u8)(v >> 16);
  b[2] = (u8)(v >> 8);
  b[3] = (u8)v;
}
inline u32 getU32(const u8 *b) {
  return (u32)b[0] << 24 | (u32)b[1] << 16 | (u32)b[2] << 8 | b[3];
}
// IEEE doubles of whole metres 0..2^31 without floating point (the head unit's libc has no soft-float helpers): big-endian bytes
inline u32 f64ToU(const u8 *p) {
  u32 hi = getU32(p), lo = getU32(p + 4);
  if (hi >> 31)
    return 0;
  int e = (int)((hi >> 20) & 0x7ff) - 1023;
  if (e < 0)
    return 0;
  if (e > 30)
    return 0x7fffffff;
  u32 m = (hi & 0xfffff) | 0x100000;  // the top 21 bits of the 53-bit mantissa
  int s = 52 - e;                     // 22..52
  return s >= 32 ? m >> (s - 32) : (m << (32 - s)) | (lo >> s);
}
inline void uToF64(u8 *p, u32 v) {
  u32 hi = 0, lo = 0;
  if (v) {
    int k = 31;
    while (!(v >> k))
      k--;
    u32 f = v ^ (1u << k);
    int s = 52 - k;  // fraction bits, shifted to bit 52 - k
    hi = (u32)(k + 1023) << 20;
    if (s >= 32)
      hi |= f << (s - 32);
    else {
      hi |= f >> (32 - s);
      lo = f << s;
    }
  }
  putU32(p, hi);
  putU32(p + 4, lo);
}
// G30-3.0: a signed whole number of metres (the route frame of posBmw puts the maneuvers below zero): the sign bit and the magnitude
inline void iToF64(u8 *p, int v) {
  if (v < 0) {
    uToF64(p, (u32)(-v));
    p[0] |= 0x80;
  } else
    uToF64(p, (u32)v);
}
inline u8 modelType(const u8 *b, u32 n) {
  return n > 8 ? b[8] : 0;
}
inline u32 modelIndex(const u8 *b, u32 n) {
  return n >= 8 ? getU32(b + 4) & 0xffffff : 0;
}

inline bool methodAllowed(u16 m) {  // never 0x0001 (create / dispose)
  switch (m) {
    case 0x0002:
    case 0x0003:
    case 0x0004:
    case 0x0009:
    case 0x000A:
    case 0x000B:
    case 0x000C:
    case 0x000E:
    case 0x0010:
      return true;
  }
  return false;
}

// FULL-slim3: the signs a KOMBI cannot show taken out of a UTF-8 text in place (as utf16be() leaves them out), before its width is
// measured and it is cut: anything above U+FFFF (4-byte UTF-8: emoji), U+FE00-FE0F, U+200D; a space after one that would be doubled
// (or start the text) goes with it.
inline void dropWide(char *s) {
  u32 r = 0, w = 0;
  bool dropped = false;
  while (s[r]) {
    u8 c = (u8)s[r];
    u32 k = c >= 0xf0 ? 4 : c >= 0xe0 ? 3 : c >= 0xc0 ? 2 : 1;
    u32 j = 1;
    while (j < k && ((u8)s[r + j] & 0xc0) == 0x80)
      j++;
    bool drop = k == 4 && j == 4;
    if (k == 3 && j == 3) {
      u32 cp = (c & 0x0f) << 12 | ((u8)s[r + 1] & 0x3f) << 6 | ((u8)s[r + 2] & 0x3f);
      drop = (cp >= 0xfe00 && cp <= 0xfe0f) || cp == 0x200d;
    }
    if (drop) {
      dropped = true;
      r += j;
      continue;
    }
    if (c == ' ' && dropped && (!w || s[w - 1] == ' ')) {
      dropped = false;
      r++;
      continue;
    }
    dropped = false;
    for (u32 q = 0; q < j; q++)
      s[w++] = s[r + q];
    r += j;
  }
  s[w] = 0;
}

// UTF-8 -> UTF-16BE, at most maxChars characters (cap bytes); U+FFFD for bad bytes. FULL-slim3: nothing above U+FFFF (emoji such
// as U+1F3A4 before a YouTube title), nor the variation selectors U+FE00-FE0F and U+200D that join emoji, and no space doubled where
// one was left out: a G30 KOMBI accepted "\u266a \U0001f3a4..." (code 0) and showed nothing at all, the street line blank, while every
// text of the same drive without one showed (a G30 HU log, FULL-slim2).
inline u32 utf16be(const char *s, u32 maxChars, u8 *o, u32 cap) {
  bool dropped = false;
  u32 n = 0, ch = 0;
  for (u32 i = 0; s[i] && ch < maxChars;) {
    u8 c = (u8)s[i];
    u32 cp = 0xfffd, k = 1;
    if (c < 0x80)
      cp = c;
    else if ((c & 0xe0) == 0xc0) {
      k = 2;
      cp = c & 0x1f;
    } else if ((c & 0xf0) == 0xe0) {
      k = 3;
      cp = c & 0x0f;
    } else if ((c & 0xf8) == 0xf0) {
      k = 4;
      cp = c & 0x07;
    }
    for (u32 j = 1; j < k; j++) {
      u8 d = (u8)s[i + j];
      if ((d & 0xc0) != 0x80) {
        cp = 0xfffd;
        k = 1;
        break;
      }
      cp = cp << 6 | (d & 0x3f);
    }
    i += k;
    if (cp >= 0x10000 || (cp >= 0xfe00 && cp <= 0xfe0f) || cp == 0x200d || (cp >= 0xd800 && cp <= 0xdfff)) {
      dropped = true;
      continue;
    }
    if (cp == ' ' && dropped && (!n || (o[n - 2] == 0 && o[n - 1] == ' '))) {
      dropped = false;
      continue;  // a space after a left-out sign, at the start or after a space
    }
    dropped = false;
    {
      if (n + 2 > cap)
        break;
      o[n++] = (u8)(cp >> 8);
      o[n++] = (u8)cp;
    }
    ch++;
  }
  return n;
}

// ---- a batch of frames (method + body), in one arena ----------------------------------------------------------------------------
enum {
  kMaxFrames = 112,
  kArena = 12288,
  kBody = 1024
};
struct Batch {
  u32 n, used;
  bool bad;
  u16 method[kMaxFrames];
  u32 off[kMaxFrames], len[kMaxFrames];
  u8 data[kArena];
  void clear() {
    n = used = 0;
    bad = false;
  }
  bool add(u16 m, const u8 *b, u32 l) {
    if (n >= kMaxFrames || used + l > kArena) {
      bad = true;
      return false;
    }
    method[n] = m;
    off[n] = used;
    len[n] = l;
    memcpy(data + used, b, l);
    used += l;
    n++;
    return true;
  }
  const u8 *body(u32 i) const {
    return data + off[i];
  }
};

// Replaces the UTF-16BE string at the first FEFF BOM (from body[18]); its length byte sits just before the BOM (2 + 2 * chars + 2).
// *end = the offset right after the new string's NUL. False: no string, or the text does not fit.
inline bool patchText(u8 *b, u32 &n, const char *text, u32 maxChars, u32 *end) {
  for (u32 i = 18; i + 1 < n; i++) {
    if (b[i] != 0xfe || b[i + 1] != 0xff)
      continue;
    u32 slen = i - 1, tail = i + b[slen];
    if (tail > n)
      return false;
    u8 enc[200];
    u32 e = utf16be(text, maxChars, enc, sizeof enc);
    if (2 + e + 2 > 255)
      return false;
    u32 nn = slen + 1 + 2 + e + 2 + (n - tail);
    if (nn > kBody)
      return false;
    u8 t[kBody];
    u32 k = 0;
    memcpy(t, b, slen);
    k = slen;
    t[k++] = (u8)(2 + e + 2);
    t[k++] = 0xfe;
    t[k++] = 0xff;
    memcpy(t + k, enc, e);
    k += e;
    t[k++] = 0;
    t[k++] = 0;
    memcpy(t + k, b + tail, n - tail);
    k += n - tail;
    memcpy(b, t, k);
    n = k;
    putU32(b + 9, n - 17);
    if (end)
      *end = i + 2 + e + 2;
    return true;
  }
  return false;
}

// 1.6.5-lanes2: kombi_no_dist_sync (rgkombi.cpp): the 0x21's route distance left at the template's, as until 1.6.5
inline bool &distSync() {
  static bool v = true;
  return v;
}
// 1.6.5-lanes2: kombi_feed_ms (rgkombi.cpp): the lane row's position at most this often (1000 until 1.6.5; the plugin's tick is
// 500 ms, so less than 500 means every tick). A write-up of a working G-series lane row went from 1000 ms to 180 ms.
inline u32 &feedMs() {
  static u32 v = 500;
  return v;
}
// 1.6.5-lanes3: kombi_lane_wait_ms (rgkombi.cpp): after a turn, the next maneuver near enough for a lane row waits up to this long
// for its lanes, so arrow and row are drawn together once (0 = draw at once, as until 1.6.5). The iPhone moves on to the next
// maneuver and sends its lane set in separate updates (rghook.c 1.6.4); drawn at once, the row came in a second graph after it.
inline u32 &laneWaitMs() {
  static u32 v = 1500;
  return v;
}
const u32 kWaitReachedM = 100;
// 1.6.5-lanes3: kombi_no_back_hold (rgkombi.cpp): the distance to the turn growing back by up to kBackHoldM (GPS) moves the lane
// row's position back with it, as until 1.6.5. The car does not drive back: such a position is not sent, the last one stays.
inline bool &backHold() {
  static bool v = true;
  return v;
}
// 1.6.5-lanes5: at most backHoldM() back (kombi_back_hold_m, 10..200; 30 by default, was 100 in lanes3/4) and for at most
// kBackHoldMs: a distance that stays grown longer is a real correction (the turn placed again), not GPS, and goes. Held longer or
// further, the KOMBI would take the car for nearer the turn than it is and could end the row before it.
inline u32 &backHoldM() {
  static u32 v = 30;
  return v;
}
const u32 kBackHoldMs = 3000;
// 1.6.5-lanes4: kombi_no_restore_with_lanes (rgkombi.cpp): no G30 resend (restoreMs) while a lane row is shown. Each resend draws
// the maneuver block, lane row included, again every 10 s near a junction; but a camera warning there would leave the arrow blank
// until the turn is passed. The arrow comes first: on by default (as 1.6.5), the switch only for a row seen to move every 10 s.
// 1.6.5-lanes8: kombi_pos_template (rgkombi.cpp): the lane section and the car's position as the template's, as until lanes7. Since
// lanes8 they follow the iPhone's distance (posFollow): see Graph::laneSection / feedPosition.
// 1.6.5-lanes9: kombi_dest_text (rgkombi.cpp; the menu's "Destination distance", off by default): the destination info's distance
// text (0x11 type 17: "2.6" mi in the template, replayed as it is until lanes8) and its unit byte, the iPhone's distance to the
// destination. Only the text: the route positions stay the template's (the lane section, Graph::position).
inline bool &destText() {
  static bool v = false;
  return v;
}
const u32 kDestMs = 2000;
// G30-2.7 tried the lane row's position in the guidance status 0x21 alone (the BMW navigation's own 0x11 without a route, -1.0,
// made the arrow blink against our 0x11 every 100 ms): the KOMBI showed no lane row at all (2026-12-14 drive: four lane rows sent,
// none drawn). The KOMBI draws the row only while the car's route position from the LAST 0x11 lies inside the maneuver's lane section
// (NBT-AAD j29_graph.hpp, HmiAggrNaviLaneGuiding::SetRicData), and every KOMBI record from 2026-12-09 to 12-14 has the BMW navigation
// sending that -1.0 every 0.2 to 0.5 s while the car moves. So the row came and went with each of them (info13 to G30-2.6: the
// blink) or never came (G30-2.7).
// G30-3.0 (posBmw): our route frame is moved so that the car's position we claim IS -1.0, the BMW navigation's own value: its
// 0x11 then changes nothing on the KOMBI. Maneuver 0 sits the section's span below it (-1 - span), its lane section runs from there to
// kLaneMarginM above -1, and the other maneuvers of the template keep their order below maneuver 0 at a fixed offset (kOthersShift),
// so an in-place update of maneuver 0 never puts them out of order. Every 0x11 and 0x21 we send carries -1 (-10 tenths). A frame
// the KOMBI refuses with it: G30-2.6's frame (the template's positions, the 0x11 every 100 ms) for the rest of the session.
inline bool &posBmw() {
  static bool v = true;
  return v;
}
const int kClaimM = -1;
const u32 kInfoRetryMs = 10000, kInfoRetries = 3;  // G30-3.5: a refused HUD info (see Output::infoRejects)
const u32 kWarnTopM = 3000;  // G30-3.3: the lane section's upper end (the BMW navigation's warning positions lie below it)
const u32 kLeakMs = 1500;  // G30-3.1: the warning watch's delay (0.65 to 1.1 s measured) with a margin
inline bool &posFollow() {
  static bool v = true;
  return v;
}
const u32 kFollowMaxM = 10000;
inline bool &restoreWithLanes() {
  static bool v = true;
  return v;
}
// 1.6.5-lanes1: na / more: every way a lane leads (more[0..na), distinct KOMBI lane arrows, left to right; na 0 = arrow alone). A shared
// lane (straight and left, common in Korea: TMAP draws both) had one arrow on the KOMBI; the lane model's arrows are a counted list.
struct Lanes {
  u32 n;
  u8 kind[kLaneMax], arrow[kLaneMax];
  u8 na[kLaneMax], more[kLaneMax][4];
};
inline bool sameLanes(const Lanes &a, const Lanes &b) {
  if (a.n != b.n)
    return false;
  for (u32 i = 0; i < a.n; i++) {
    if (a.kind[i] != b.kind[i] || a.arrow[i] != b.arrow[i] || a.na[i] != b.na[i])
      return false;
    for (u32 k = 0; k < a.na[i] && k < 4; k++)
      if (a.more[i][k] != b.more[i][k])
        return false;
  }
  return true;
}
inline bool hasShared(const Lanes &l) {  // a lane with more than one arrow
  for (u32 i = 0; i < l.n; i++)
    if (l.na[i] > 1)
      return true;
  return false;
}
// 1.6.5-lanes1: kombi_lanes_single (rgkombi.cpp): one arrow per lane, as until 1.6.5
inline bool &lanesSingle() {
  static bool v = false;
  return v;
}

// ---- the lane model 0x1B (method 0x0010), NBT-AAD's decoding of 126 factory frames -------------------------------------------
//   body = handle | model id (0x1B000000) | 0x1B | len - 17 | 1 | model id | 0x1B | n | lanes | m | boundaries | d0 | d1 | d2 | 0
//   lane = 1 | kind | 1 | 1 + arrow | 0 (no hint bytes) | 0;  boundary left of each lane + a 0: 0 at the edge / between different
//   arrows, 2 between the same arrow. d0 = d1 = the route position (metres to the destination) where the section starts, d2 its length.
const u32 kLaneModel0 = 0x1B000000;
enum {
  kLaneSectionM = 120,
  kLaneMarginM = 100
};
// multi (1.6.5-lanes1): a shared lane's arrows all go (count, then the arrows), else its one arrow as before
inline bool sameWays(const Lanes &l, u32 i, u32 j, bool multi) {
  u32 ni = multi && l.na[i] > 1 ? l.na[i] : 1, nj = multi && l.na[j] > 1 ? l.na[j] : 1;
  const u8 *ai = ni > 1 ? l.more[i] : &l.arrow[i], *aj = nj > 1 ? l.more[j] : &l.arrow[j];
  if (ni != nj)
    return false;
  for (u32 k = 0; k < ni; k++)
    if (ai[k] != aj[k])
      return false;
  return true;
}
inline u32 encodeLaneModel(u8 *o, u32 handle, const Lanes &l, u32 d0, u32 d2, bool multi = false) {
  u8 body[400];
  u32 k = 0;
  putU32(body + k, kLaneModel0);
  k += 4;
  body[k++] = 0x1B;
  u32 at = k;
  k += 4;
  for (u32 i = 0; i < l.n; i++) {
    body[k++] = 1;
    body[k++] = l.kind[i];
    body[k++] = 1;
    if (multi && l.na[i] > 1) {
      putU32(body + k, l.na[i]);
      k += 4;
      for (u32 a = 0; a < l.na[i] && a < 4; a++)
        body[k++] = l.more[i][a];
    } else {
      putU32(body + k, 1);
      k += 4;
      body[k++] = l.arrow[i];
    }
    putU32(body + k, 0);
    k += 4;
    putU32(body + k, 0);
    k += 4;
  }
  putU32(body + at, k - at - 4);
  putU32(body + k, l.n + 1);
  k += 4;
  for (u32 i = 0; i < l.n; i++)
    body[k++] = i == 0 || !sameWays(l, i, i - 1, multi) ? 0 : 2;
  body[k++] = 0;
  uToF64(body + k, d0);
  k += 8;
  uToF64(body + k, d0);
  k += 8;
  uToF64(body + k, d2);
  k += 8;
  body[k++] = 0;
  u32 n = 0;
  putU32(o + n, handle);
  n += 4;
  putU32(o + n, kLaneModel0);
  n += 4;
  o[n++] = 0x1B;
  putU32(o + n, k);
  n += 4;
  putU32(o + n, 1);
  n += 4;
  memcpy(o + n, body, k);
  n += k;
  return n;
}
// a 0x0F node with its lane-model id list (body[54:58] = byte length, the ids after it) replaced
inline bool withLaneRefs(u8 *b, u32 &n, const u32 *refs, u32 nr) {
  if (modelType(b, n) != 15 || n < 62 || b[21] != 15)
    return false;
  u32 len = getU32(b + 54);
  if (len & 3 || n < 58 + len + 4)
    return false;
  u8 t[kBody];
  u32 k = 54;
  if (54 + 4 + 4 * nr + (n - 58 - len) > kBody)
    return false;
  memcpy(t, b, 54);
  putU32(t + k, 4 * nr);
  k += 4;
  for (u32 i = 0; i < nr; i++) {
    putU32(t + k, refs[i]);
    k += 4;
  }
  memcpy(t + k, b + 58 + len, n - 58 - len);
  k += n - 58 - len;
  memcpy(b, t, k);
  n = k;
  putU32(b + 9, n - 17);
  return true;
}

// ---- the route graph --------------------------------------------------------------------------------------------------------
struct Graph {
  u32 handle;
  int bar;  // bar: the red distance bar, 255 hidden (without a BMW route its percentage means nothing)
  int posFrame;
  u32 tmplPos;  // the template's 0x11 destination info with the car position (4132 m), -1 = none
  bool anchor;
  u32 m0, span;  // maneuver 0's route position and the section span of the last graph with lanes
  bool multi;     // 1.6.5-lanes1: shared lanes with all their arrows (Output sets it before each graph)
  u32 wantSpan;   // 1.6.5-lanes8: the metres to the maneuver when the graph is made (Output sets it), the lane section's span
  u32 p0Tmpl;     // 1.6.5-lanes8: maneuver 0's route position in the template (its ManeuverDistance, 3952 m)
  bool destOn;           // 1.6.5-lanes9: the destination info's text and unit (destTxt, destUnit) in every 0x11 sent
  const char *destTxt;
  int destUnit;
  // 1.6.5-lanes2: the guidance status 0x21 (type 33) with the route distance in tenths of a metre at body[47] (the factory route
  // start's last frame: 41320 = 10 x the 4132 m of the 0x11 position). Until now only the 0x11 moved with the car, the 0x21 kept
  // the template's 41320 in every block sent: two positions for the KOMBI (a write-up of a working G-series lane row: "Type 17 and
  // Type 33 positions synchronised; the lane row pulled up and down before"). curPos: the position last fed, 0 = none yet.
  int distFrame;
  u32 curPos;
  bool shiftOn;   // G30-3.0: posBmw for this session (false after the KOMBI refused it)
  bool shifted;   // the last graph made in the posBmw frame
  u32 lastSpan;   // its section span (maneuver 0 at -1 - lastSpan)
  u8 last22[96];  // G30-3.6: the model 0x22 (index 0) of the last graph, as sent
  u32 last22n;
  bool lastWithLanes;  // the last graph carried our lane model (kLaneModel0)
  int othersShift() const { return -(int)(p0Tmpl + kFollowMaxM) - 2; }

  void init(u32 h = 0xC8, int barPct = 255) {
    handle = h;
    bar = barPct;
    posFrame = -1;
    tmplPos = 0;
    anchor = false;
    m0 = span = 0;
    multi = false;
    wantSpan = p0Tmpl = 0;
    destOn = false;
    destTxt = "";
    destUnit = kUnitKm;
    distFrame = -1;
    shiftOn = posBmw();
    shifted = false;
    lastSpan = 0;
    last22n = 0;
    lastWithLanes = false;
    for (u32 i = 0; i < T::phase_b_count && !p0Tmpl; i++) {
      const T::Frame &t = T::phase_b[i];
      if (t.method == 0x000A && t.len >= 31 && modelType(t.body, (u32)t.len) == 29 && modelIndex(t.body, (u32)t.len) == 0)
        p0Tmpl = f64ToU(t.body + 23);
    }
    curPos = 0;
    for (u32 i = 0; i < T::phase_b_count; i++) {
      const T::Frame &t = T::phase_b[i];
      if (t.method == 0x0009 && t.len >= 55 && t.body[8] == 33 && f64ToU(t.body + 47))
        distFrame = (int)i;
    }
    for (u32 i = 0; i < T::phase_b_count; i++) {
      const T::Frame &t = T::phase_b[i];
      if (t.method != 0x0009 || t.len < 30 || t.body[8] != 17)
        continue;
      u32 p = f64ToU(t.body + 22);
      if (p) {
        posFrame = (int)i;
        tmplPos = p;
      }
    }
  }

  // maneuver 0's fields in one frame (b, n: a copy of a template body). dist 0 = keep the template's; unit < 0 = keep its unit byte.
  bool patch(u16 m, u8 *b, u32 &n, int dir, const char *road, const char *dist, int unit) const {
    putU32(b, handle);
    if ((m != 0x000A && m != 0x0003) || modelIndex(b, n) != 0)
      return true;
    u8 t = modelType(b, n);
    if (m == 0x000A && t == 15) {
      if (n <= 33 || b[21] != 15)
        return false;
      b[33] = (u8)dir;
    } else if (m == 0x000A && t == 29) {
      if (bar >= 0) {
        if (n <= 22 || b[21] != 29 || (b[22] != 0 && b[22] != 100 && b[22] != bar))
          return false;
        b[22] = (u8)bar;
      }
      if (dist && dist[0]) {
        u32 end = 0;
        if (!patchText(b, n, dist[0] == '\x01' ? "" : dist, 8, &end))  // info2: "\x01" = an empty distance text
          return false;
        if (unit >= 0) {
          if (end >= n || (b[end] != 0x01 && b[end] != 0x05))
            return false;
          b[end] = (u8)unit;
        }
      }
    } else if (m == 0x0003 && t == 3 && road && road[0]) {
      if (!patchText(b, n, road, 40, 0))
        return false;
    }
    return true;
  }

  // (d0, d2) of maneuver 0's junction section at route position p0: it ends at the maneuver and starts kLaneMarginM before the car
  // position claimed (p0 + span)
  // 1.6.5-lanes9: a 0x11's destination text (after its BOM, from body[32]) and the unit byte after it (1 = mi in the template),
  // as ManeuverDistance's: false = not the layout expected, the frame left as it was
  bool patchDest(u8 *b, u32 &n) const {
    if (!destOn || n < 46 || b[8] != 17 || b[36] != 0xfe || b[37] != 0xff)
      return false;
    u8 keep[kBody];
    u32 kn = n;
    memcpy(keep, b, n);
    u32 end = 0;
    if (!patchText(b, n, destTxt, 12, &end) || end >= n || b[end] > 5) {
      memcpy(b, keep, kn);
      n = kn;
      return false;
    }
    b[end] = (u8)destUnit;
    return true;
  }
  // 1.6.5-lanes8 (G30, TMAP: "fine while the car stands; driving, the lane row goes and comes and moves up and down"): the
  // template's section is its own 180 m before the turn, and the car's position was held at its start while the turn was further:
  // the KOMBI had a distance (ManeuverDistance, the iPhone's: 600 m) and a position 180 m before the turn at once, every update
  // while driving. With posFollow the section starts at the car (the metres to the turn when the graph goes, at least the
  // template's span) and the position is the turn's + the iPhone's metres: one place for both (a write-up of a working G-series
  // lane row with TMAP: "TMAP's distance converted to the KOMBI's position").
  void laneSection(u32 p0, u32 &d0, u32 &d2) {
    u32 sp = tmplPos > p0 ? tmplPos - p0 : kLaneSectionM;
    if (posFollow() && wantSpan > sp)
      sp = wantSpan;
    anchor = true;
    m0 = p0;
    span = sp;
    d0 = p0 + sp + kLaneMarginM;
    d2 = sp + kLaneMarginM;
  }

  // The whole route-start graph (97 frames in factory order; 93 + 1 with lanes) with maneuver 0 patched
  bool start(int dir, const char *road, const char *dist, int unit, const Lanes *lanes, Batch &out) {
    out.clear();
    bool withLanes = lanes && lanes->n, hasPos = false;
    u32 pos = 0;
    static u8 b[kBody], lm[kBody];
    // G30-3.0: the posBmw frame (every graph, lanes or not, so that maneuvers 1.. never move between graphs)
    shifted = shiftOn && p0Tmpl && posFrame >= 0;
    u32 spanNow = tmplPos > p0Tmpl ? tmplPos - p0Tmpl : kLaneSectionM;
    if (posFollow() && wantSpan > spanNow)
      spanNow = wantSpan;
    for (u32 i = 0; i < T::phase_b_count; i++) {
      const T::Frame &t = T::phase_b[i];
      if (t.len > kBody)
        return false;
      u32 n = (u32)t.len;
      memcpy(b, t.body, n);
      if (!patch(t.method, b, n, dir, road, dist, unit))
        return false;
      if (shifted && t.method == 0x0009 && n >= 55 && b[8] == 33 && f64ToU(b + 47))
        iToF64(b + 47, kClaimM * 10);  // G30-3.0: the car at -1 m, in tenths
      else if (curPos && distSync() && t.method == 0x0009 && n >= 55 && b[8] == 33 && f64ToU(b + 47))
        uToF64(b + 47, curPos * 10);  // 1.6.5-lanes2: the route distance of the position last fed, not the template's
      if (shifted && t.method == 0x0009 && n >= 30 && b[8] == 17 && f64ToU(b + 22))
        iToF64(b + 22, kClaimM);  // G30-3.0: the BMW navigation's own -1.0
      else if (curPos && distSync() && t.method == 0x0009 && n >= 30 && b[8] == 17 && f64ToU(b + 22))
        uToF64(b + 22, curPos);  // and the 0x11's position: one place for the KOMBI in the whole graph
      if (t.method == 0x0009 && b[8] == 17)
        patchDest(b, n);  // 1.6.5-lanes9
      if (withLanes) {
        if (t.method == 0x0010)
          continue;  // the template's own lane models
        if (t.method == 0x000A && modelType(b, n) == 29 && modelIndex(b, n) == 0 && n >= 31) {
          pos = f64ToU(b + 23);
          hasPos = true;
        }
        if (t.method == 0x000A && modelType(b, n) == 15) {
          if (modelIndex(b, n) == 0) {
            if (!hasPos)
              return false;
            u32 d0, d2;
            laneSection(pos, d0, d2);
            if (shifted) {
              // G30-3.0: the same section in the posBmw frame, from -1 - span upward. G30-3.3 (2026-12-15 drive: no lane row under
              // the car's warning): under its warning the BMW navigation's 0x11 carries the distance to the camera (0 to 1010 m in the
              // records) in place of -1, outside G30-3.2's section (up to 99); the section now reaches kWarnTopM, so that position
              // lies inside it too. Nothing more of ours goes under the warning.
              d0 = kWarnTopM;
              d2 = spanNow + (u32)(-kClaimM) + kWarnTopM;
            }
            out.add(0x0010, lm, encodeLaneModel(lm, handle, *lanes, d0, d2, multi));
            u32 ours = kLaneModel0;
            if (!withLaneRefs(b, n, &ours, 1))
              return false;
          } else if (n >= 58 && getU32(b + 54)) {
            if (!withLaneRefs(b, n, 0, 0))
              return false;
          }
        }
      }
      if (shifted)
        shiftPos(t.method, b, n, spanNow);
      if (t.method == 0x000A && modelType(b, n) == 34 && modelIndex(b, n) == 0 && n <= sizeof last22) {
        memcpy(last22, b, n);  // G30-3.6
        last22n = n;
      }
      out.add(t.method, b, n);
      lastSpan = spanNow;
    }
    lastWithLanes = withLanes && !out.bad;
    return !out.bad;
  }
  // G30-3.6: under the car's warning, its own maneuver-0 description (the same 66 bytes in every record but the warning model)
  // with our lane model in the lane list, after our model 0x22 again (see warnLanes())
  bool warnLanes(u32 warnId, Batch &out) const {
    out.clear();
    if (!lastWithLanes || !last22n || (warnId >> 24) != 0x25)
      return false;
    static const u8 kHead[] = { 0x00, 0x00, 0x00, 0xc8, 0x0f, 0x00, 0x00, 0x00, 0x0f, 0x00, 0x00, 0x00, 0x35, 0x00, 0x00, 0x00, 0x01,
                                0x0f, 0x00, 0x00, 0x00, 0x0f, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff, 0xff, 0x00,
                                0x28, 0x00, 0x00, 0x00, 0x22, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0x1d, 0x00, 0x00, 0x00 };
    u8 d[80];
    u32 k = sizeof kHead;
    memcpy(d, kHead, k);
    putU32(d + k, 4);
    putU32(d + k + 4, warnId);
    putU32(d + k + 8, 4);
    putU32(d + k + 12, kLaneModel0);
    putU32(d + k + 16, 0);
    k += 20;
    out.add(0x000A, last22, last22n);
    out.add(0x000A, d, k);
    return !out.bad;
  }
  // G30-3.0: a ManeuverDistance's route position in the posBmw frame: maneuver 0 the span below the car (-1), the others kOthersShift
  void shiftPos(u16 m, u8 *b, u32 n, u32 sp) const {
    if (m != 0x000A || n < 31 || modelType(b, n) != 29 || b[21] != 29)
      return;
    if (modelIndex(b, n) == 0)
      iToF64(b + 23, kClaimM - (int)sp);
    else
      iToF64(b + 23, (int)f64ToU(b + 23) + othersShift());
  }

  // In-place update of maneuver 0 on a route already shown: the factory's own maneuver-0 update block (text resource .. state 2)
  bool maneuver(int dir, const char *road, const char *dist, int unit, const Lanes *lanes, Batch &all, Batch &out) {
    out.clear();
    if (!start(dir, road, dist, unit, lanes, all))
      return false;
    u32 from = all.n;
    for (u32 i = 0; i < all.n; i++)
      if (all.method[i] == 0x0003 && modelType(all.body(i), all.len[i]) == 3 && modelIndex(all.body(i), all.len[i]) == 0)
        from = i;
    bool desc = false, dist0 = false;
    for (u32 i = from; i < all.n; i++) {
      const u8 *b = all.body(i);
      u32 n = all.len[i];
      out.add(all.method[i], b, n);
      if (all.method[i] == 0x000A && modelIndex(b, n) == 0) {
        desc = desc || modelType(b, n) == 15;
        dist0 = dist0 || modelType(b, n) == 29;
      }
      if (all.method[i] == 0x0009 && modelType(b, n) == 33)
        break;  // state 2 closes the block
    }
    if (!desc || !dist0 || !out.n || out.method[out.n - 1] != 0x0009 || out.bad) {
      out.clear();
      return false;
    }
    return true;
  }

  // one distance update: the template's last maneuver-0 ManeuverDistance frame, patched
  bool distance(const char *dist, int unit, Batch &out) const {
    out.clear();
    static u8 b[kBody];
    for (u32 i = T::phase_b_count; i-- > 0;) {
      const T::Frame &t = T::phase_b[i];
      if (t.method != 0x000A || t.len > kBody)
        continue;
      u32 n = (u32)t.len;
      memcpy(b, t.body, n);
      if (modelType(b, n) != 29 || modelIndex(b, n) != 0)
        continue;
      if (!patch(0x000A, b, n, 0, 0, dist, unit))
        return false;
      if (shifted)
        shiftPos(0x000A, b, n, lastSpan);  // G30-3.0: maneuver 0 where the last graph put it
      return out.add(0x000A, b, n);
    }
    return false;
  }

  // one 0x11 destination info carrying the car's route position (the KOMBI re-checks the lane section on each)
  bool position(u32 posM, Batch &out) const {
    out.clear();
    if (posFrame < 0)
      return false;
    const T::Frame &t = T::phase_b[posFrame];
    u8 b[kBody];
    u32 n = (u32)t.len;
    memcpy(b, t.body, n);
    putU32(b, handle);
    if (shifted)
      iToF64(b + 22, kClaimM);  // G30-3.0: always the BMW navigation's -1.0
    else
      uToF64(b + 22, posM);
    patchDest(b, n);  // 1.6.5-lanes9
    if (!out.add(t.method, b, n))  // G30-3.0: the 0x11 again (G30-2.7's 0x21 alone kept no lane row)
      return false;
    if (distSync() && distFrame >= 0) {  // 1.6.5-lanes2: the 0x21's route distance with it (tenths of a metre)
      const T::Frame &d = T::phase_b[distFrame];
      u32 dn = (u32)d.len;
      memcpy(b, d.body, dn);
      putU32(b, handle);
      if (shifted)
        iToF64(b + 47, kClaimM * 10);
      else
        uToF64(b + 47, posM * 10);
      return out.add(d.method, b, dn);
    }
    return true;
  }
  // the route position for the lane feed: maneuver 0 + the metres to it, kept inside the last lane section (posFollow: a section
  // as long as the distance when it went, so the car is in it)
  bool feedPosition(bool hasStep, u32 stepM, u32 &pos) const {
    if (!anchor)
      return false;
    pos = m0 + (!hasStep || stepM > span ? span : stepM);
    return true;
  }

  // the factory cancel (guidance state 7 -> 5 -> 0, empty maneuver list, init, destination clear); state0: only its state-0 frame
  void cancel(Batch &out, bool state0Only = false) const {
    out.clear();
    u8 b[kBody];
    for (u32 i = 0; i < T::cancel_count; i++) {
      const T::Frame &t = T::cancel[i];
      u32 n = (u32)t.len;
      memcpy(b, t.body, n);
      putU32(b, handle);
      if (state0Only && !(t.method == 0x0009 && n > 30 && b[30] == 0))
        continue;
      out.add(t.method, b, n);
    }
  }
};

// ---- SOME/IP over TCP --------------------------------------------------------------------------------------------------------
// The socket calls: in the HMI from libsocket (looked up, so the plugin has no new imports and an absent library only disables this).
// Constants as QNX 6.5's io-pkt (BSD), which the Mac shares except O_NONBLOCK.
#ifdef KOMBI_HOST
struct Sock {
  bool ok = true;
  int socket_(int a, int b, int c) {
    return ::socket(a, b, c);
  }
  int connect_(int f, const void *a, unsigned l) {
    return ::connect(f, (const sockaddr *)a, l);
  }
  long send_(int f, const void *b, unsigned long n, int fl) {
    return ::send(f, b, n, fl);
  }
  long recv_(int f, void *b, unsigned long n, int fl) {
    return ::recv(f, b, n, fl);
  }
  int setsockopt_(int f, int l, int o, const void *v, unsigned n) {
    return ::setsockopt(f, l, o, v, n);
  }
  int getsockopt_(int f, int l, int o, void *v, unsigned *n) {
    socklen_t k = *n;
    int r = ::getsockopt(f, l, o, v, &k);
    *n = k;
    return r;
  }
  int getpeername_(int f, void *a, unsigned *n) {
    socklen_t k = *n;
    int r = ::getpeername(f, (sockaddr *)a, &k);
    *n = k;
    return r;
  }
  bool load() {
    return true;
  }
};
enum {
  kNonblock = O_NONBLOCK
};
struct Tv {
  struct timeval t;
  void set(u32 ms) {
    t.tv_sec = ms / 1000;
    t.tv_usec = (ms % 1000) * 1000;
  }
};
inline void sleepMs(u32 ms) {
  usleep(ms * 1000);
}
#else
struct Sock {
  bool ok;
  int (*socket_)(int, int, int);
  int (*connect_)(int, const void *, unsigned);
  long (*send_)(int, const void *, unsigned long, int);
  long (*recv_)(int, void *, unsigned long, int);
  int (*setsockopt_)(int, int, int, const void *, unsigned);
  int (*getsockopt_)(int, int, int, void *, unsigned *);
  int (*getpeername_)(int, void *, unsigned *);
  bool load() {
    if (ok)
      return true;
    void *h = 0;  // libsocket.so.3 on NBT Evo (HmiMain3D links it), older QNX .2
    alignas(8) static const char *const kLibs[3] = { "libsocket.so.3", "libsocket.so.2", "libsocket.so" };
    for (u32 i = 0; i < 3 && !h; i++)
      h = dlopen(kLibs[i], 0x0002 /* RTLD_NOW */);
    if (!h)
      return false;
    socket_ = (int (*)(int, int, int))dlsym(h, "socket");
    connect_ = (int (*)(int, const void *, unsigned))dlsym(h, "connect");
    send_ = (long (*)(int, const void *, unsigned long, int))dlsym(h, "send");
    recv_ = (long (*)(int, void *, unsigned long, int))dlsym(h, "recv");
    setsockopt_ = (int (*)(int, int, int, const void *, unsigned))dlsym(h, "setsockopt");
    getsockopt_ = (int (*)(int, int, int, void *, unsigned *))dlsym(h, "getsockopt");
    getpeername_ = (int (*)(int, void *, unsigned *))dlsym(h, "getpeername");
    ok = socket_ && connect_ && send_ && recv_ && setsockopt_ && getsockopt_ && getpeername_;
    return ok;
  }
};
enum {
  kNonblock = 0x80
};  // QNX O_NONBLOCK
struct Tv {
  struct {
    long sec, usec;
  } t;
  void set(u32 ms) {
    t.sec = (long)(ms / 1000);
    t.usec = (long)(ms % 1000) * 1000;
  }
};
inline void sleepMs(u32 ms) {
  usleep(ms * 1000);
}
#endif
#ifdef KOMBI_HOST
// the tests' host: its own values (the Mac's are QNX's; Linux's differ)
enum {
  kAfInet = AF_INET,
  kSockStream = SOCK_STREAM,
  kSolSocket = SOL_SOCKET,
  kSoSndTimeo = SO_SNDTIMEO,
  kSoRcvTimeo = SO_RCVTIMEO,
  kSoError = SO_ERROR,
  kIpprotoTcp = IPPROTO_TCP,
  kTcpNodelay = TCP_NODELAY,
  kMsgPeek = MSG_PEEK,
  kMsgDontwait = MSG_DONTWAIT,
  kFGetfl = F_GETFL,
  kFSetfl = F_SETFL
};
#else
enum {
  kAfInet = 2,
  kSockStream = 1,
  kSolSocket = 0xffff,
  kSoSndTimeo = 0x1005,
  kSoRcvTimeo = 0x1006,
  kSoError = 0x1007,
  kIpprotoTcp = 6,
  kTcpNodelay = 1,
  kMsgPeek = 0x2,
  kMsgDontwait = 0x80,
  kFGetfl = 3,
  kFSetfl = 4
};
#endif
#if defined(KOMBI_HOST) && defined(__linux__)
struct SockAddr {
  u16 family;  // Linux sockaddr_in: no length byte, a 16-bit family
  u8 port[2];
  u8 addr[4];
  u8 zero[8];
  void setFamily() {
    family = kAfInet;
  }
};
#else
struct SockAddr {
  u8 len, family;
  u8 port[2];
  u8 addr[4];
  u8 zero[8];
  void setFamily() {
    len = sizeof *this;
    family = kAfInet;
  }
};  // BSD sockaddr_in (QNX and the Mac)
#endif

const u16 kClientId = 0x7E01;  // our own SOME/IP client id (NBT-AAD's); the factory head unit uses its own
enum {
  kMaxReply = 4096,
  kMaxCookies = 4
};

struct Client {
  Sock s;
  u8 ip[4];
  u16 port;
  u32 timeoutMs;
  int fd;
  u16 session;
  char detail[96];

  void init(const u8 *addr = 0, u16 p = 30502, u32 tmo = 3000) {
    static const u8 kDef[4] = { 160, 48, 199, 96 };
    memcpy(ip, addr ? addr : kDef, 4);
    port = p;
    timeoutMs = tmo;
    fd = -1;
    session = 0;
    detail[0] = 0;
  }
  void why(const char *t) {
    u32 i = 0;
    while (t[i] && i + 1 < sizeof detail) {
      detail[i] = t[i];
      i++;
    }
    detail[i] = 0;
  }
  void closeFd() {
    if (fd >= 0)
      close(fd);
    fd = -1;
  }
  u16 next() {
    session = (u16)(session == 0xfffe ? 1 : session + 1);
    return session;
  }

  // A TCP connection within ms: non-blocking connect, then getpeername until it is connected (no poll(): its flags differ per system)
  int connectFd(u32 ms) {
    if (!s.load()) {
      why("no socket library");
      return -1;
    }
    int f = s.socket_(kAfInet, kSockStream, 0);
    if (f < 0) {
      why("socket failed");
      return -1;
    }
    int fl = fcntl(f, kFGetfl, 0);
    fcntl(f, kFSetfl, fl | kNonblock);
    SockAddr a;
    memset(&a, 0, sizeof a);
    a.setFamily();
    a.port[0] = (u8)(port >> 8);
    a.port[1] = (u8)port;
    memcpy(a.addr, ip, 4);
    s.connect_(f, &a, sizeof a);
    bool up = false;
    for (u32 t = 0; t <= ms; t += 20) {
      SockAddr p;
      unsigned pl = sizeof p;
      if (s.getpeername_(f, &p, &pl) == 0) {
        up = true;
        break;
      }
      int err = 0;
      unsigned el = sizeof err;
      if (s.getsockopt_(f, kSolSocket, kSoError, &err, &el) == 0 && err)
        break;
      sleepMs(20);
    }
    if (!up) {
      close(f);
      why("connect failed or timed out");
      return -1;
    }
    fcntl(f, kFSetfl, fl & ~kNonblock);
    Tv tv;
    tv.set(timeoutMs);
    s.setsockopt_(f, kSolSocket, kSoRcvTimeo, &tv.t, sizeof tv.t);
    s.setsockopt_(f, kSolSocket, kSoSndTimeo, &tv.t, sizeof tv.t);
    int one = 1;
    s.setsockopt_(f, kIpprotoTcp, kTcpNodelay, &one, sizeof one);
    return f;
  }
  // Is the KOMBI's guidance port there? (detection; the connection is closed again)
  bool probe(u32 ms) {
    int f = connectFd(ms);
    if (f < 0)
      return false;
    close(f);
    return true;
  }

  bool sendAll(int f, const u8 *p, u32 n) {
    while (n) {
      long w = s.send_(f, p, n, 0);
      if (w <= 0)
        return false;
      p += w;
      n -= (u32)w;
    }
    return true;
  }
  bool recvExact(int f, u8 *p, u32 n) {
    while (n) {
      long r = s.recv_(f, p, n, 0);
      if (r <= 0)
        return false;
      p += r;
      n -= (u32)r;
    }
    return true;
  }
  // one message (16-byte header + payload); 0 ok, 1 connection problem, 2 bad length
  int readMessage(int f, u8 *m, u32 &n) {
    if (!recvExact(f, m, 16))
      return 1;
    u32 len = getU32(m + 4);
    if (len < 8 || len + 8 > kMaxReply)
      return 2;
    n = len + 8;
    return len > 8 && !recvExact(f, m + 16, len - 8) ? 1 : 0;
  }
  static bool isCookie(const u8 *m) {
    return m[0] == 0xff && m[1] == 0xff && m[2] == 0x80 && m[3] == 0x00;
  }
  // queued KOMBI messages (magic cookies while idle) dropped before a request; false = the connection is unusable
  bool drain() {
    for (;;) {
      u8 h[16];
      long r = s.recv_(fd, h, 16, kMsgPeek | kMsgDontwait);
      if (r == 0) {
        why("connection closed by the KOMBI");
        return false;
      }
      if (r < 0)
        return true;  // nothing waiting
      static u8 m[kMaxReply];
      u32 n;
      if (readMessage(fd, m, n)) {
        why("drain failed");
        return false;
      }
    }
  }
  // one request and its reply (cookies skipped). false + rejected: the KOMBI answered with something other than a matching E_OK
  bool sendFrame(int f, u16 method, const u8 *body, u32 len, u16 sess, bool &rejected) {
    rejected = false;
    if (!methodAllowed(method)) {
      rejected = true;
      why("method not whitelisted");
      return false;
    }
    static u8 req[16 + kBody + 16];
    if (len > kBody) {
      rejected = true;
      why("frame too long");
      return false;
    }
    req[0] = 0xB0;
    req[1] = 0x06;
    req[2] = (u8)(method >> 8);
    req[3] = (u8)method;
    putU32(req + 4, 8 + len);
    req[8] = (u8)(kClientId >> 8);
    req[9] = (u8)kClientId;
    req[10] = (u8)(sess >> 8);
    req[11] = (u8)sess;
    req[12] = 1;
    req[13] = 1;
    req[14] = 0;
    req[15] = 0;
    memcpy(req + 16, body, len);
    if (!sendAll(f, req, 16 + len)) {
      why("send failed");
      return false;
    }
    static u8 m[kMaxReply];
    u32 n = 0;
    for (u32 c = 0;; c++) {
      int e = readMessage(f, m, n);
      if (e == 1) {
        why("no reply / connection closed");
        return false;
      }
      if (e == 2) {
        why("invalid SOME/IP length");
        return false;
      }
      if (!isCookie(m))
        break;
      if (c >= kMaxCookies) {
        why("only magic cookies received");
        return false;
      }
    }
    u16 svc = (u16)(m[0] << 8 | m[1]), rm = (u16)(m[2] << 8 | m[3]), cid = (u16)(m[8] << 8 | m[9]), rs = (u16)(m[10] << 8 | m[11]);
    if (svc == 0xB006 && rm == method && cid == kClientId && rs == sess && method == 0x0e && m[14] == 0x81 && m[15] == 0x26)
      return true;  // v2.0-test23: no place for one more name (pip.h, the same): not for it all the others left out
    if (svc != 0xB006 || rm != method || cid != kClientId || rs != sess || m[14] != 0x80 || m[15] != 0x00) {
      rejected = true;
      why("reply is not a matching E_OK");
      return false;
    }
    return true;
  }
  enum Result {
    kOk = 0,
    kLink = 1,
    kRejected = 2
  };
  // the frames in order on the persistent connection; a connection error gets one reconnect and that frame again (idempotent updates)
  Result send(const Batch &b) {
    for (u32 i = 0; i < b.n; i++) {
      bool done = false;
      for (int attempt = 1; attempt <= 2 && !done; attempt++) {
        if (fd < 0 && (fd = connectFd(timeoutMs)) < 0) {
          if (attempt == 2)
            return kLink;
          continue;
        }
        bool rej = false;
        if (drain() && sendFrame(fd, b.method[i], b.body(i), b.len[i], next(), rej)) {
          done = true;
          break;
        }
        if (rej)
          return kRejected;
        closeFd();
        if (attempt == 2)
          return kLink;
      }
    }
    return kOk;
  }
  bool runPhase(const Batch &b, u16 s0) {
    int f = connectFd(timeoutMs);
    if (f < 0)
      return false;
    bool ok = true;
    for (u32 i = 0; i < b.n && ok; i++) {
      bool rej;
      ok = sendFrame(f, b.method[i], b.body(i), b.len[i], (u16)(s0 + i), rej);
    }
    close(f);
    return ok;
  }
  // the factory cancel on a fresh connection, else its state-0 frame alone
  bool cancel(const Graph &g) {
    static Batch full, s0;
    g.cancel(full);
    g.cancel(s0, true);
    closeFd();
    return runPhase(full, 400) || runPhase(s0, 500);
  }
};

// ---- what the cluster shows: NBT-AAD's display driver (j29_display.cpp) for the iPhone's guidance ---------------------------
struct Man {
  int dir;
  u32 index;  // the iPhone's maneuver index (1.6.3: another arrow or street on the same maneuver waits for kManTicks ticks)
  u32 type, step;  // 1.6.4: the iPhone's maneuver type and step length (m, 0 = none), for the distance bar (Output::barFor)
  int unit;
  char road[96];
  char dist[16];
  Lanes lanes;
  bool hasStep;
  bool roadFb;  // the street is the car's current road (the maneuver names none): a change of it alone redraws nothing
  u32 metres;
  char rem[12];  // 1.6.5-lanes9: the distance to the destination as the iPhone shows it ("12.3"), "" = none; remUnit its KOMBI unit
  int remUnit;
};

inline void copyText(char *d, u32 cap, const char *s) {
  u32 i = 0;
  while (s[i] && s[i] != '\n' && i + 1 < cap) {
    d[i] = s[i];
    i++;
  }
  d[i] = 0;
}
// ---- the street, made to fit the windscreen HUD (1.3.5) ----------------------------------------------------------------------
// The KOMBI draws the street in its own font, in the cluster and in the windscreen HUD. The guidance service takes the text alone
// (TextResource 0x03: a language tag and a UTF-16 string; no font, no size, no second text for the HUD), and the HUD's field is the
// narrower one: it cuts the end off at its right edge (ghackt, J29 / A90: 1.2.9 with up to 40 characters; 1.3.3 with "Exit 104  ..."
// lines of up to 22). How wide the field is has not been published (BMW: the HUD "can only show a certain number of text characters"),
// so the street is fitted by its width, not its length: in the advance widths of a grotesque sans like the KOMBI's (Helvetica's,
// 1/1000 em: a digit 556, "i" 222, "W" 944), into a field g_roadDigits digits wide less half a digit for the KOMBI font's own widths.
// g_roadDigits: the file kombi_road_max (8..60, rgkombi.cpp): the whole digits the HUD shows of kombi_road_ruler's row; 0 =
// kRoadDigits. 1.3.3 sent up to 16.7 digits ("Exit 104  Main Street"), and those were cut off.
const u32 kDigitW = 556;
const u32 kRoadDigits = 14;
const u32 kRoadMinW = 4 * kDigitW;  // the least room for a road after an exit number
u32 g_roadDigits = 0;
bool g_ruler = false;  // kombi_road_ruler: this row instead of every street, to count how many digits the HUD shows whole
const char kRuler[] = "1234567890123456789012345678901234567890";
inline u32 roadWidth() {
  return (g_roadDigits ? g_roadDigits : kRoadDigits) * kDigitW - kDigitW / 2;
}
// The advance width of the character that starts with byte c (UTF-8): ASCII from the table, other letters 600, CJK and symbols 1000,
// a continuation byte 0
inline u32 leadW(u8 c) {
  static const u16 kW[95] = {
    278,  278, 355, 556, 556, 889, 667, 222, 333, 333, 389, 584, 278, 333, 278, 278,  // space ! " # $ % & ' ( ) * + , - . /
    556,  556, 556, 556, 556, 556, 556, 556, 556, 556, 278, 278, 584, 584, 584, 556,  // 0-9 : ; < = > ?
    1015, 667, 667, 722, 722, 667, 611, 778, 722, 278, 500, 667, 556, 833, 722, 778,  // @ A-O
    667,  778, 722, 667, 611, 722, 667, 944, 667, 667, 611, 278, 278, 278, 469, 556,  // P-Z [ \ ] ^ _
    222,  556, 556, 500, 556, 556, 278, 556, 556, 222, 222, 500, 222, 833, 556, 556,  // ` a-o
    556,  556, 333, 500, 278, 556, 500, 722, 500, 500, 500, 334, 260, 334, 584,       // p-z { | } ~
  };
  if (c >= 0x20 && c < 0x7f)
    return kW[c - 0x20];
  return c < 0xc0 ? 0 : c < 0xe0 ? 600 : 1000;
}
// the width of n bytes of UTF-8 text, in 1/1000 em
inline u32 textW(const char *s, u32 n) {
  u32 w = 0;
  for (u32 i = 0; i < n; i++)
    w += leadW((u8)s[i]);
  return w;
}
inline u32 zlen(const char *s) {
  u32 n = 0;
  while (s[n])
    n++;
  return n;
}
// The short forms USPS writes in addresses (Publication 28): the street suffixes as ghackt listed them for 1.3.5, with Route and
// Turnpike; the directions; and the words that also stand in front of a name. Matched as whole words in any case. WAY, LOOP, MALL,
// OVAL, PARK, ROW, RUN and SPUR are their own short forms and stay as the iPhone writes them.
const char *const kSuffix[][2] = {
  { "Avenue", "AVE" },     { "Boulevard", "BLVD" }, { "Circle", "CIR" },       { "Court", "CT" },         { "Drive", "DR" },
  { "Lane", "LN" },        { "Place", "PL" },       { "Road", "RD" },          { "Square", "SQ" },        { "Street", "ST" },
  { "Terrace", "TER" },    { "Alley", "ALY" },      { "Beach", "BCH" },        { "Bend", "BND" },         { "Bluff", "BLF" },
  { "Bottom", "BTM" },     { "Bridge", "BRG" },     { "Brook", "BRK" },        { "Burg", "BG" },          { "Bypass", "BYP" },
  { "Causeway", "CSWY" },  { "Center", "CTR" },     { "Canyon", "CYN" },       { "Cape", "CPE" },         { "Crossing", "XING" },
  { "Crest", "CRST" },     { "Creek", "CRK" },      { "Crescent", "CRES" },    { "Dale", "DL" },          { "Dam", "DM" },
  { "Divide", "DV" },      { "Estate", "EST" },     { "Expressway", "EXPY" },  { "Extension", "EXT" },    { "Falls", "FLS" },
  { "Ferry", "FRY" },      { "Field", "FLD" },      { "Fort", "FT" },          { "Freeway", "FWY" },      { "Garden", "GDN" },
  { "Gateway", "GTWY" },   { "Glen", "GLN" },       { "Grove", "GRV" },        { "Harbor", "HBR" },       { "Heights", "HTS" },
  { "Highway", "HWY" },    { "Hill", "HL" },        { "Hollow", "HOLW" },      { "Inlet", "INLT" },       { "Island", "IS" },
  { "Junction", "JCT" },   { "Key", "KY" },         { "Knoll", "KNL" },        { "Lake", "LK" },          { "Landing", "LNDG" },
  { "Light", "LGT" },      { "Lock", "LCK" },       { "Manor", "MNR" },        { "Meadow", "MDW" },       { "Mill", "ML" },
  { "Mission", "MSN" },    { "Mount", "MT" },       { "Mountain", "MTN" },     { "Neck", "NCK" },         { "Orchard", "ORCH" },
  { "Parkway", "PKWY" },   { "Point", "PT" },       { "Port", "PRT" },         { "Prairie", "PR" },       { "Ranch", "RNCH" },
  { "Rapids", "RPDS" },    { "Rest", "RST" },       { "Ridge", "RDG" },        { "River", "RIV" },        { "Shoal", "SHL" },
  { "Shore", "SHR" },      { "Spring", "SPG" },     { "Springs", "SPGS" },     { "Station", "STA" },      { "Stravenue", "STRA" },
  { "Stream", "STRM" },    { "Summit", "SMT" },     { "Trace", "TRCE" },       { "Trail", "TRL" },        { "Trailer", "TRLR" },
  { "Tunnel", "TNL" },     { "Route", "RTE" },      { "Turnpike", "TPKE" },
};
const char *const kDirection[][2] = {
  { "North", "N" },      { "South", "S" },      { "East", "E" },      { "West", "W" },      { "Northeast", "NE" }, { "Northwest", "NW" },
  { "Southeast", "SE" }, { "Southwest", "SW" }, { "Northbound", "NB" }, { "Southbound", "SB" }, { "Eastbound", "EB" },
  { "Westbound", "WB" },
};
const char *const kPrefix[][2] = { { "Mount", "MT" }, { "Fort", "FT" }, { "Point", "PT" }, { "Saint", "St" } };
// w[0..n) is s, ASCII letters in any case
inline bool wordIs(const char *w, u32 n, const char *s) {
  u32 i = 0;
  for (; i < n && s[i]; i++) {
    u8 a = (u8)w[i], b = (u8)s[i];
    if (a >= 'A' && a <= 'Z')
      a = (u8)(a + 32);
    if (b >= 'A' && b <= 'Z')
      b = (u8)(b + 32);
    if (a != b)
      return false;
  }
  return i == n && !s[i];
}
template <u32 N> inline int findWord(const char *const (&tab)[N][2], const char *w, u32 n) {
  for (u32 i = 0; i < N; i++)
    if (wordIs(w, n, tab[i][0]))
      return (int)i;
  return -1;
}
// The short form of w[0..n) in tab, if it is narrower than the word: PRT is wider than Port, CRST than Crest, INLT than Inlet, TRCE
// than Trace, and HOLW as wide as Hollow; those words stay. 0 = none.
template <u32 N> inline const char *shortOf(const char *const (&tab)[N][2], const char *w, u32 n) {
  int i = findWord(tab, w, n);
  return i >= 0 && textW(tab[i][1], zlen(tab[i][1])) < textW(w, n) ? tab[i][1] : 0;
}
inline bool isDirection(const char *w, u32 n) {
  for (u32 i = 0; i < sizeof kDirection / sizeof kDirection[0]; i++)
    if (wordIs(w, n, kDirection[i][0]) || wordIs(w, n, kDirection[i][1]))
      return true;
  return false;
}
// words 0..nw-1 joined by single spaces, each in its short form if it has one; ends[i] = where word i ends. Bytes written (< cap).
inline u32 joinWords(const char *const *w, const u32 *wl, const char *const *rep, u32 nw, char *t, u32 cap, u32 *ends) {
  u32 n = 0;
  for (u32 i = 0; i < nw; i++) {
    const char *s = rep[i] ? rep[i] : w[i];
    u32 l = rep[i] ? zlen(rep[i]) : wl[i];
    if (n && n + 1 < cap)
      t[n++] = ' ';
    for (u32 q = 0; q < l && n + 1 < cap; q++)
      t[n++] = s[q];
    ends[i] = n;
  }
  t[n] = 0;
  return n;
}
// The street made to fit in width (1/1000 em, textW); out holds cap bytes. A street that fits is sent as the iPhone wrote it (its
// spaces made single). A wider one is shortened the way USPS writes addresses, as far as it takes:
//   1. the street suffix (the last word that is not a direction, a number or one or two letters: "Highway 101" HWY 101, "Fifth
//      Avenue South" Fifth AVE S) and the directions (North N, Westbound WB; not one that is the name itself: "North Avenue" North AVE)
//   2. the words that also stand in front of a name, wherever they are (Mount MT, Fort FT, Point PT, Saint St), and every direction
//   3. trailing words dropped, never below the first word that is not a direction ("N Martin")
//   4. what is left cut after its last character that fits
// the words of in, at most 24, split at spaces; with slashes also at '/', each '/' a word of its own ("N/Port" -> N / Port)
inline u32 splitWords(const char *in, bool slashes, const char **w, u32 *wl, const char **rep) {
  u32 nw = 0;
  for (const char *p = in; nw < 24;) {
    while (*p == ' ')
      p++;
    if (!*p || *p == '\n')
      break;
    u32 l = 0;
    if (slashes && *p == '/')
      l = 1;
    else
      while (p[l] && p[l] != ' ' && p[l] != '\n' && !(slashes && p[l] == '/'))
        l++;
    w[nw] = p;
    wl[nw] = l;
    rep[nw++] = 0;
    p += l;
  }
  return nw;
}
// stages 1 and 2 below (the short forms), on words that do not fit width: rep set, t joined; *suf_ = the suffix word, -1 = none
inline u32 shortForms(const char *const *w, const u32 *wl, const char **rep, u32 nw, char *t, u32 cap, u32 *ends, u32 width,
                      int *suf_) {
  int suf = -1;
  for (int i = (int)nw - 1; i >= 0; i--) {
    if (wl[i] <= 2 || (w[i][0] >= '0' && w[i][0] <= '9') || isDirection(w[i], wl[i]))
      continue;
    if (findWord(kSuffix, w[i], wl[i]) >= 0) {  // the suffix, even one that stays (Port): it is not the name
      rep[i] = shortOf(kSuffix, w[i], wl[i]);
      suf = i;
    }
    break;
  }
  u32 names = 0;
  for (u32 i = 0; i < nw; i++)
    names += (int)i != suf && !isDirection(w[i], wl[i]);
  for (u32 i = 0; i < nw && names; i++)
    if (const char *a = shortOf(kDirection, w[i], wl[i]))
      rep[i] = a;
  u32 n = joinWords(w, wl, rep, nw, t, cap, ends);
  if (textW(t, n) > width) {
    for (u32 i = 0; i < nw; i++) {
      if (!rep[i])
        rep[i] = shortOf(kPrefix, w[i], wl[i]);
      if (!rep[i])
        rep[i] = shortOf(kDirection, w[i], wl[i]);
    }
    n = joinWords(w, wl, rep, nw, t, cap, ends);
  }
  *suf_ = suf;
  return n;
}
// the last bytes of fitRoad / fitExitRoad: t[0..n) into out, never half a character, no trailing space
inline void roadOut(const char *t, u32 n, char *out, u32 cap) {
  if (n >= cap)
    n = cap - 1;
  while (n && ((u8)t[n] & 0xc0) == 0x80)
    n--;
  while (n && t[n - 1] == ' ')
    n--;
  for (u32 i = 0; i < n; i++)
    out[i] = t[i];
  out[n] = 0;
}
// 1.5.10 (bugfinderx issue #2, G30 6WB + HUD in Korea, TMAP, KakaoNavi and Naver Map): Korean signs name several places, "유덕IC /
// 나주,무안" or "여성발전센터, 5.18 자유공원 방면". A Hangul syllable is a full em, nearly two digits, so such a name rarely fits the
// field, and the words went from the end: "유덕IC /" and "여성발전센터," came out, ending on the separator, while "나주,무안" (no
// space after the comma) went as one word. Now the cut may also fall inside a word after a '/', a '·' or a comma (not one between
// digits: "1,200"), a trailing "방면" / "방향" ("toward") goes first when the line is too wide, and the line never ends on a
// separator ('/', ',', '-', '|', '·') or a space: "유덕IC / 나주", "여성발전센터", "유덕IC/나주".
inline bool sepByte(char c) {
  return c == ' ' || c == '/' || c == ',' || c == '-' || c == '|';
}
inline u32 trimSeps(const char *t, u32 n) {  // no separator or space at the end ('·' is c2 b7)
  for (;;) {
    if (n && sepByte(t[n - 1]))
      n--;
    else if (n >= 2 && (u8)t[n - 2] == 0xc2 && (u8)t[n - 1] == 0xb7)
      n -= 2;
    else
      return n;
  }
}
inline bool isToward(const char *w, u32 n) {  // 방면, 방향
  static const char a[] = "\xeb\xb0\xa9\xeb\xa9\xb4", b[] = "\xeb\xb0\xa9\xed\x96\xa5";
  if (n != 6)
    return false;
  bool ea = true, eb = true;
  for (u32 i = 0; i < 6; i++) {
    ea = ea && w[i] == a[i];
    eb = eb && w[i] == b[i];
  }
  return ea || eb;
}
inline void fitRoad(const char *in, char *out, u32 cap, u32 width) {
  const char *w[24], *rep[24];
  u32 wl[24], ends[24], nw = splitWords(in, false, w, wl, rep);
  char t[128];
  u32 n = joinWords(w, wl, rep, nw, t, sizeof t, ends);
  if (textW(t, n) > width || n >= cap) {
    if (nw > 1 && isToward(w[nw - 1], wl[nw - 1]))  // 1.5.10: "... 방면": the places say it
      nw--;
    int suf;
    n = shortForms(w, wl, rep, nw, t, sizeof t, ends, width, &suf);
    u32 first = 1;
    while (first < nw && isDirection(w[first - 1], wl[first - 1]))
      first++;
    u32 least = first > 1 ? ends[first - 2] : 0, best = 0;  // past the leading directions ("N"), which stay with the first word
    // the longest cut that fits: after a word, or (1.5.10) inside one after a '/', a '·' or a comma not between digits
    for (u32 i = least; i <= n; i++) {
      bool word = i == n || t[i] == ' ';
      bool digits = i >= 2 && t[i - 2] >= '0' && t[i - 2] <= '9' && t[i] >= '0' && t[i] <= '9';  // "1,200"
      bool inner = i > 0 && i < n && t[i] != ' ' &&
                   ((t[i - 1] == ',' && !digits) || t[i - 1] == '/' || (i >= 2 && (u8)t[i - 2] == 0xc2 && (u8)t[i - 1] == 0xb7));
      if ((word || inner) && trimSeps(t, i) > least && textW(t, i) <= width)
        best = i;
    }
    if (best) {
      n = trimSeps(t, best);
    } else {  // not even the first word: cut by width, never inside a character
      u32 sum = 0, i = 0;
      for (; i < n; i++) {  // a continuation byte adds 0: the cut falls before a character, never inside one
        u32 cw = leadW((u8)t[i]);
        if (sum + cw > width)
          break;
        sum += cw;
      }
      n = trimSeps(t, i);
    }
  }
  roadOut(t, n, out, cap);
}
// ---- the road on an exit's line (1.5.6) ----------------------------------------------------------------------------------------
// ghackt, J29 / A90: "Exit 104 Port Angeles" came out as "Exit 104  Port": fitRoad drops trailing words down to the first, and the
// first word of a place's name ("Port", "San", "New") says nothing on its own. On an exit's line the road is made of route numbers
// ("I-95", "US-101"), directions ("N") and a place's name, and those go in this order once the short forms (fitRoad's stages 1 and
// 2) are not enough:
//   1. the street suffix, while a word of the name is left ("Jefferson Davis HWY" -> "Jefferson Davis")
//   2. the name's words from its front ("Port Angeles" -> "Angeles", "I-95 N Port Angeles" -> "I-95 N Angeles"); a '/' or a lone
//      '-' between two parts goes with the part it stood next to
//   3. the words from the end ("I-95 N" -> "I-95"), then none: the line is "Exit 104" alone
// A word is never cut, so no part of a name is left that is not a whole word of it. A road that fits is as fitRoad sends it.
inline bool isRoutePart(const char *w, u32 n) {  // a route number: "I-95", "US-101", "SR-16", "101"
  for (u32 i = 0; i < n; i++)
    if (w[i] >= '0' && w[i] <= '9')
      return true;
  return false;
}
inline bool isSep(const char *w, u32 n) {
  return n == 1 && (w[0] == '/' || w[0] == '-' || w[0] == ',' || w[0] == '|');
}
// the kept words joined: a single space between two words, none on either side of a '/'
inline u32 joinKept(const char *const *w, const u32 *wl, const char *const *rep, const bool *keep, u32 nw, char *t, u32 cap) {
  u32 n = 0;
  bool slash = true;  // no space before the first word, nor after a '/'
  for (u32 i = 0; i < nw; i++) {
    if (!keep[i])
      continue;
    const char *s = rep[i] ? rep[i] : w[i];
    u32 l = rep[i] ? zlen(rep[i]) : wl[i];
    bool isSlash = l == 1 && s[0] == '/';
    if (!slash && !isSlash && n + 1 < cap)
      t[n++] = ' ';
    for (u32 q = 0; q < l && n + 1 < cap; q++)
      t[n++] = s[q];
    slash = isSlash;
  }
  t[n] = 0;
  return n;
}
// no separator first, last, or next to another one
inline void tidySeps(const char *const *w, const u32 *wl, bool *keep, u32 nw) {
  int last = -1;  // the last kept word: -1 none, else its index
  for (u32 i = 0; i < nw; i++) {
    if (!keep[i])
      continue;
    if (isSep(w[i], wl[i]) && (last < 0 || isSep(w[last], wl[last])))
      keep[i] = false;
    else
      last = (int)i;
  }
  if (last >= 0 && isSep(w[last], wl[last]))
    keep[last] = false;
}
inline void fitExitRoad(const char *in, char *out, u32 cap, u32 width) {
  const char *w[24], *rep[24];
  u32 wl[24], ends[24], nw = splitWords(in, false, w, wl, rep);
  char t[128];
  u32 n = joinWords(w, wl, rep, nw, t, sizeof t, ends);
  if (textW(t, n) <= width && n < cap) {
    roadOut(t, n, out, cap);
    return;
  }
  nw = splitWords(in, true, w, wl, rep);
  int suf;
  shortForms(w, wl, rep, nw, t, sizeof t, ends, width, &suf);
  bool keep[24], name[24];
  u32 names = 0;
  for (u32 i = 0; i < nw; i++) {  // a word of the name: not a route number, a direction, a separator or the suffix
    keep[i] = true;
    name[i] = (int)i != suf && !isRoutePart(w[i], wl[i]) && !isDirection(w[i], wl[i]) && !isSep(w[i], wl[i]);
    names += name[i];
  }
  n = joinKept(w, wl, rep, keep, nw, t, sizeof t);
  if ((textW(t, n) > width || n >= cap) && suf >= 0 && names) {  // 1: the suffix
    keep[suf] = false;
    n = joinKept(w, wl, rep, keep, nw, t, sizeof t);
  }
  for (u32 i = 0; i < nw && (textW(t, n) > width || n >= cap); i++)  // 2: the name from its front
    if (name[i]) {
      keep[i] = false;
      tidySeps(w, wl, keep, nw);
      n = joinKept(w, wl, rep, keep, nw, t, sizeof t);
    }
  for (int i = (int)nw - 1; i >= 0 && (textW(t, n) > width || n >= cap); i--)  // 3: from the end
    if (keep[i]) {
      keep[i] = false;
      tidySeps(w, wl, keep, nw);
      n = joinKept(w, wl, rep, keep, nw, t, sizeof t);
    }
  roadOut(t, n, out, cap);
}
// iAP2 maneuver types that leave a road at a numbered exit, when the iPhone names one: off ramps (8, 22, 23), keep left / right (13,
// 14), slight left / right (49, 50) and highway changes (51..53)
inline bool exitManeuver(u32 type) {
  return type == 8 || type == 13 || type == 14 || type == 22 || type == 23 || (type >= 49 && type <= 53);
}
// Metres from the distance as shown, the number and the KOMBI unit ("190" m, "0.3" km, "1,200" ft), for a view that has no metres
// (1.5.7): the lane row's position feed (Output::feed) would otherwise put the car at the turn. Whole units and one decimal; a comma
// before three digits groups thousands, else it is the decimal point. No division (ft and yd by a shift).
inline u32 metresOfText(const char *num, int unit) {
  u32 w = 0, t = 0;
  const char *p = num;
  for (;;) {
    if (*p >= '0' && *p <= '9') {
      if (w < 1000000)
        w = w * 10 + (u32)(*p - '0');
      p++;
    } else if (*p == ',' && p[1] >= '0' && p[1] <= '9' && p[2] >= '0' && p[2] <= '9' && p[3] >= '0' && p[3] <= '9' &&
               !(p[4] >= '0' && p[4] <= '9'))
      p++;
    else
      break;
  }
  if ((*p == '.' || *p == ',') && p[1] >= '0' && p[1] <= '9')
    t = (u32)(p[1] - '0');
  switch (unit) {
    case kUnitKm:
      return w * 1000 + t * 100;
    case kUnitMi:
      return w * 1609 + t * 161;
    case kUnitYd:
      return (w * 937) >> 10;  // 0.915 m
    case kUnitFt:
      return (w * 312) >> 10;  // 0.305 m
    default:
      return w;
  }
}

// the iPhone's guidance (rgview.h) -> the KOMBI's maneuver: direction, street (fitRoad; never "": the template's own street would
// stay; an exit's number in front), distance number + unit from the iPhone's text ("450 m"; without text whole metres, "0 m"
// with nothing), lanes (none rather than a lane the KOMBI cannot draw)
inline void manOf(const rg_view &v, Man &m) {
  memset(&m, 0, sizeof m);
  m.dir = direction(v.type, v.angle, v.side);
  m.index = v.index;
  m.type = v.type;
  m.step = v.step;
  m.roadFb = v.roadfb != 0;
  u32 width = roadWidth();
  {
    char r[96];
    fitRoad(v.road, r, sizeof r, width);
    copyText(m.road, sizeof m.road, r[0] ? r : " ");
  }
  char num[16] = "", unit[8] = "";
  const char *t = v.dist_s;
  while (*t == ' ')
    t++;
  if (*t) {
    u32 k = 0;
    while (*t && *t != ' ' && k < 8)
      num[k++] = *t++;
    num[k] = 0;
    while (*t == ' ')
      t++;
    copyText(unit, sizeof unit, t);
    m.unit = unitOfText(unit);
    if (m.unit < 0)
      m.unit = unitOf(v.units);
  } else if (v.dist) {
    u32 d = v.dist, k = 0;
    char r[12];
    do {
      r[k++] = (char)('0' + d % 10);
      d /= 10;
    } while (d && k < sizeof r);
    for (u32 i = 0; i < k; i++)
      num[i] = r[k - 1 - i];
    num[k] = 0;
    m.unit = kUnitM;
  }
  if (num[0] < '0' || num[0] > '9') {  // no distance (the arrival, a start marker): "0 m" (with "-" the cluster showed "-m")
    num[0] = '0';
    num[1] = 0;
    m.unit = kUnitM;
  }
  copyText(m.dist, sizeof m.dist, num);
  if (m.unit < 0)
    m.unit = kUnitM;
  {  // 1.6.5-lanes9: the destination's distance: the iPhone's text (its number, its unit word or field), else the metres in km
    const char *r = v.rem_s;
    while (*r == ' ')
      r++;
    char rn[12] = "", ru[8] = "";
    u32 k = 0;
    while (*r && *r != ' ' && k < sizeof rn - 1)
      rn[k++] = *r++;
    rn[k] = 0;
    while (*r == ' ')
      r++;
    copyText(ru, sizeof ru, r);
    if (rn[0] >= '0' && rn[0] <= '9') {
      copyText(m.rem, sizeof m.rem, rn);
      m.remUnit = unitOfText(ru);
      if (m.remUnit < 0)
        m.remUnit = unitOf(v.rem_units);
      if (m.remUnit < 0)
        m.remUnit = kUnitKm;
    } else if (v.rem) {  // "12.3" km from the metres (constant divisors only: no division helper on the head unit)
      u32 km = v.rem / 1000, tenth = v.rem % 1000 / 100;
      char d[12];
      u32 q = 0;
      do {
        d[q++] = (char)('0' + km % 10);
        km /= 10;
      } while (km && q < 8);
      u32 o = 0;
      while (q)
        m.rem[o++] = d[--q];
      m.rem[o++] = '.';
      m.rem[o++] = (char)('0' + tenth);
      m.rem[o] = 0;
      m.remUnit = kUnitKm;
    }
  }
  // An exit (an off ramp, or a keep / slight / highway change the iPhone gives an exit number): "Exit 23B I-95 N Angeles". The
  // exit number always whole and first, then the road fitted into the width left (none with less than kRoadMinW) by fitExitRoad.
  // 1.5.6: one space after the number, as "Exit 23B I-95 N" is written (two until 1.5.5: a space's room for the name)
  if (v.exitno[0] && exitManeuver(v.type)) {
    char t[96];
    u32 k = 0;
    for (const char *q = "Exit "; *q; q++)
      t[k++] = *q;
    for (const char *q = v.exitno; *q && k < 20; q++)
      t[k++] = *q;
    u32 used = textW(t, k) + leadW(' ');
    if (!v.roadfb && v.road[0] && v.road[0] != ' ' && used + kRoadMinW <= width) {  // the maneuver's road only, not the car's
      char r[96];
      fitExitRoad(v.road, r, sizeof t - k - 1, width - used);
      if (r[0]) {
        t[k++] = ' ';
        for (const char *q = r; *q && k + 1 < sizeof t; q++)
          t[k++] = *q;
      }
    }
    t[k] = 0;
    copyText(m.road, sizeof m.road, t);
  }
  if (g_ruler)  // kombi_road_ruler: the row of digits whatever the maneuver, to read the HUD's width off it
    copyText(m.road, sizeof m.road, kRuler);
  m.hasStep = true;
  m.metres = v.dist ? v.dist : metresOfText(m.dist, m.unit);  // 1.5.7: the lane row's position never at the turn for want of it
  if (v.nl && v.nl <= kLaneMax) {
    int want = turnWay(m.dir);
    m.lanes.n = v.nl;
    for (u32 i = 0; i < v.nl; i++) {
      const rg_lane &L = v.lanes[i];
      int a = L.hl != 1000 ? L.hl : L.na ? L.ang[0] : 1000;
      if (L.hl == 1000 && L.status && L.na > 1 && want != 1000)  // 1.6.4: the way to take not named
        a = nearestWay(L, want);
      if (a == 1000) {
        m.lanes.n = 0;
        break;
      }
      m.lanes.kind[i] = L.status ? kLaneTake : kLaneOther;
      m.lanes.arrow[i] = (u8)laneArrow(a);
      // 1.6.5-lanes1: every way the lane leads, as distinct arrows ordered by angle (left to right), its own arrow among them
      int angs[5];
      u32 nn = 0;
      for (u32 k = 0; k < L.na && k < 4; k++) {
        // info13 (G30, TMAP, a photo at 59 m from a left turn): TMAP's lane to take was "left (-90), also -45", drawn by TMAP as a
        // bright left arrow and a faint half-left one; the KOMBI drew that pair as one half-left arrow, a wrong way under the
        // left turn. A lighter turn to the same side as the lane's own (at most 60 degrees less) is left out: the own arrow alone.
        int w = L.ang[k], aw = w < 0 ? -w : w, aa = a < 0 ? -a : a;
        if (a != 0 && w != 0 && (w < 0) == (a < 0) && aw < aa && aa - aw <= 60 && laneArrow(w) != laneArrow(a))
          continue;
        angs[nn++] = w;
      }
      bool in = false;
      for (u32 k = 0; k < nn; k++)
        if (laneArrow(angs[k]) == m.lanes.arrow[i])
          in = true;
      if (!in)
        angs[nn++] = a;
      for (u32 x = 1; x < nn; x++)
        for (u32 y = x; y && angs[y - 1] > angs[y]; y--) {
          int t = angs[y];
          angs[y] = angs[y - 1];
          angs[y - 1] = t;
        }
      u32 c = 0;
      for (u32 k = 0; k < nn && c < 4; k++) {
        u8 w = (u8)laneArrow(angs[k]);
        bool dup = false;
        for (u32 q = 0; q < c; q++)
          if (m.lanes.more[i][q] == w)
            dup = true;
        if (!dup)
          m.lanes.more[i][c++] = w;
      }
      m.lanes.na[i] = (u8)(c > 1 ? c : 0);
    }
  }
}

// The lane row on the same maneuver (1.3.1). iOS's lane data drops out for a moment (the lane index moves on before its lane set
// arrives, LaneGuidanceShowing off between two lane events) and a row that went was sent again when it came back, each change at
// most every 3 s: on the cluster the row went off and on. A row that goes now stays kLaneGapMs, and a new row is sent once it has
// been the same on two ticks in a row (500 ms apart).
// 1.6.1 (bugfinderx issue #3, G-series HUD, TMAP: "the lane markings keep moving up and down whenever the car is moving"; a video:
// at 1.6-1.8 km from a left turn the row went off for 0.5-3 s and grew back in, again and again, and stayed while the car stood).
// Far from the turn TMAP's lanes are those of the junctions on the way, which change as the car drives, and each new row is sent
// again, which the KOMBI shows by taking the row away and drawing it in. Now:
//   * the row only within g_lanesWithin metres of the turn (800; switch kombi_lanes_within, 0 = at any distance as before), and
//     once shown until kLanesSlackM further (GPS jumps): no row from the iPhone's lanes further away;
//   * a new row on the same maneuver only after kCandTicks ticks the same (1.5 s; was 2) and kLaneChangeMs after the last graph
//     (5 s; was 3).
// rghook.c's hold (LANE_HOLD_BACK) gives way to a GPS jump of up to 250 m (was 50).
const u32 kLaneGapMs = 2500;
const u32 kLanesSlackM = 200, kCandTicks = 3, kLaneChangeMs = 5000;
// 1.6.3 (J29 / A90 Supra, Google Maps and Apple Maps: "the turn-by-turn shows wrong directional arrows and constant flickering"):
// every new arrow or street is a maneuver block on the KOMBI (a whole graph when in-place updates are refused), which redraws the
// arrow. A maneuver whose arrow or street went back and forth (an update of it without its type, rghook.c, read as straight on;
// a street with two spellings) was drawn again on each change, 4 s apart for a street. Now another arrow or street on the maneuver
// already shown (the same index) is drawn once it has been the same on kManTicks ticks in a row (1 s); a new maneuver at once.
const u32 kManTicks = 2;
inline u32 &lanesWithin() {  // g_lanesWithin (rgkombi.cpp: kombi_lanes_within), header-only
  static u32 v = 800;
  return v;
}
// 1.6.4: kombi_lane_feed_still (rgkombi.cpp): the lane row's position goes every second even when it has not moved, as 1.5.7 to
// 1.6.3 (Output::feed); without it only a moved one goes, as NBT-AAD's (car-verified on a J29)
inline bool &laneFeedStill() {
  static bool v = false;
  return v;
}
// 1.6.5 (bugfinderx issue #10, BMW G30 530i, 6WA cluster and windscreen HUD, Naver Map, a video): the car's own speed camera
// warning takes the HUD's guidance area (a camera, the limit, a countdown 70 m .. 10 m), and when it ends the area stays blank:
// no CarPlay arrow, no distance, until the next maneuver. Distance updates alone do not bring it back; the maneuver block that
// a new maneuver sends does. So on a G30 (rgkombi.cpp: Connectivity's carplay.ini, Model=G30-...) the maneuver shown is sent
// again in place every restoreMs() (10 s) when nothing else has drawn it meanwhile. Not on the J29 / A90 Supra, nor any other
// car unless asked (kombi_alert_restore); 0 = off. A warning still counting down is the navigation's to draw again on its next
// step (about every second); one that has ended stays blank 10 s at most. Not tried in a car.
inline u32 &restoreMs() {
  static u32 v = 0;
  return v;
}
// info13 (a G30 drive log, the KOMBI traffic record): the car's own warning is the BMW navigation's text to the KOMBI on the same
// service (method 0x0D, a UTF-16 text: "80 km/h구간", "과속주의 ", "30 km/h구간"), and the same message with an empty text when the
// warning goes. rgkombi.cpp's watch (a read-only tcpdump, Alert) fills this in. While it works (it has seen the BMW navigation's
// frames this session):
//   * no resend while a warning shows (the arrow, the info and the lane row's position would cover it), and none every
//     restoreMs(): the maneuver or the info goes again kAlertSettleMs and kAlertAgainMs after the warning ended (FULL-slim7), and only every kAlertFallbackMs
//     besides (a warning whose messages were missed);
//   * a warning without news for kAlertMaxMs counts as ended (rgkombi.cpp).
// Without it (no tcpdump, the switch kombi_alert_watch_off, or nothing seen yet) as before: every restoreMs().
struct AlertState {
  bool live;        // the watch runs and has seen the BMW navigation's frames this session
  bool on;          // a warning shows
  u32 endAt, ends;  // when the last one ended (nowMs), how many ended this session
  u32 warnId;       // G30-3.6: the warning model the BMW navigation named last (0x0D, 0x25nnnnnn; 0 = none seen)
  u32 bmwWhole;     // v2.0.2 (issue #37): how many times it wrote the whole of maneuver 0 (its 0x0F model), not its words alone
  u32 bmwDesc;      // v3.5: how many 0x0A the BMW navigation (client 1) wrote while its warning showed (it writes again every ~3 s)
};
// G30-3.6 (the menu's "Lanes under the car's warning (test)", off by default; file kombi_warn_lanes). The KOMBI records of every
// warning (2026-12-12 to 12-16): at its warning the BMW navigation writes maneuver 0's description anew with its warning model in
// the first list and the lane list empty, and zeroes the model 0x22 our graph filled; the lane model itself stays in the KOMBI.
// So the row went whatever the car position said (G30-3.3's wider section changed nothing, the driver 2026-12-16). With the switch,
// once for each warning model noticed: our 0x22 again and the BMW navigation's own description with our lane model in its lane
// list (Graph::warnLanes). Nothing else of ours goes under the warning; the whole graph follows after it as before.
inline bool &warnLanes() {
  static bool v = false;
  return v;
}
inline AlertState &alert() {
  static AlertState a;
  return a;
}
// FULL-slim7 (a G30's HU log with FULL-slim6, its KOMBI record): a maneuver graph sent 0.63 s / 0.73 s after the warning's end
// (the kAlertFallbackMs resend, due the moment the warning went, after a warning of over 30 s) was taken by the KOMBI (code 0)
// and not shown: the arrow, the street and the lane row stayed blank, the distance alone updated, until the next warning. The
// same frames 1.3 s .. 1.7 s after the end were shown each time. So within kAlertSettleMs of the end nothing counts as drawn
// (a graph then is sent again at kAlertSettleMs) and the fallback waits for it too; and the maneuver or the info goes once more
// kAlertAgainMs after the end (a second chance, in place; at most two a warning).
// G30-2.0 (a G30 drive, 2026-12-12: a 30 km/h zone and a section speed check showed for minutes with no new 0x0D for over 60 s;
// at 60 s our graph went over the car's warning): a warning counts as ended at its empty 0x0D, or after kAlertMaxMs without news.
const u32 kAlertSettleMs = 1000, kAlertAgainMs = 3000, kAlertFallbackMs = 30000, kAlertMaxMs = 300000;
// FULL-slim8 (a G30's HU log with FULL-slim5, and its driver: after a rear speed camera the warning stayed in the HUD until the car
// had gone on past the camera, though the BMW navigation's end (an empty 0x0D) came at the camera; then the arrow, the street and
// the lane row were gone, the distance alone shown): what goes while the KOMBI still shows the warning is taken (code 0) and not
// drawn, and in-place frames after it do not bring the arrow back (the BMW navigation's warning layout, its own root, distance and
// text elements, stays in the KOMBI's graph). So after a warning the maneuver or the info goes as a whole graph (as a route start,
// which always draws), at each of these times after its end, as long as the last graph went before that time: whichever the
// KOMBI shows first is drawn, and later ones redraw the same (a short blink of the HUD each).
// G30-2.0 (the same drive, a video: every whole graph blinks the HUD, four of them after each warning, and in a town a warning
// every few tens of seconds): fewer; G30-2.5 one at 3 s.
// G30-2.6 (the driver: a choice in the menu, "Redraw after a warning"): 1 = once 3 s after the end (default), 2 = 1.5 s and 6 s
const u32 kAlertRedraw1[] = { 3000 };
alignas(8) const u32 kAlertRedraw2[] = { 1500, 6000 };
inline u32 &alertRedraws() {
  static u32 v = 1;
  return v;
}
inline u32 alertRedrawN() {
  return alertRedraws() == 2 ? 2 : 1;
}
inline u32 alertRedrawAt(u32 i) {
  return alertRedraws() == 2 ? kAlertRedraw2[i < 2 ? i : 1] : kAlertRedraw1[0];
}
// G30-2.0 (the same drive's KOMBI record and video): while the car's warning showed, the lane row's position (0x09 info 0x11 and
// 0x21, every 100 ms) and the distance (0x0A info 0x1D) still went, as FULL-slim6 had it, and the BMW navigation wrote its
// countdown into the same elements: the whole HUD went off and on about once a second, neither the warning nor the arrow shown.
// Now nothing of ours goes while a warning shows (yield). Switch kombi_lanes_under_alert: FULL-slim6's lane row and distance under it.
inline bool &alertYield() {
  static bool v = true;
  return v;
}
// G30-2.0 (the driver: the lane row still moves up and down a little): the iPhone's distance changes only every 0.7 s or so (the
// same drive: the row's position went every 107 ms, its value changed every 720 ms), so the row stepped. Between the iPhone's
// updates the distance now goes down at the speed its last updates showed (Output::smoothM): at most kSmoothAheadM ahead of the
// iPhone's last value and kSmoothForMs after it, never back up (a larger value from the iPhone holds the row until the car is there).
// Switch kombi_no_smooth: the iPhone's distance as it comes, as G30-1.2.
inline bool &smoothOn() {
  static bool v = true;
  return v;
}
const u32 kSmoothAheadM = 40, kSmoothForMs = 2000, kSmoothMaxMps = 70, kSmoothJumpM = 300;
// G30-2.2 (the driver: the aim is a lane row that looks still, not one that moves smoothly): the row's position stays where the
// graph put it (the car at the start of its lane section) until the next graph; the position still goes every feedMs() so the
// KOMBI keeps the row. Switch kombi_lane_move: the row moves toward the car as before (with smoothOn).
inline bool &laneFixed() {
  static bool v = true;
  return v;
}
// a / b without __aeabi_uidiv (shift-subtract)
inline u32 udiv32(u32 a, u32 b) {
  if (!b)
    return 0;
  u32 q = 0, r = 0;
  for (int i = 31; i >= 0; i--) {
    r = r << 1 | (a >> i & 1);
    if (r >= b) {
      r -= b;
      q |= 1u << i;
    }
  }
  return q;
}
// a warning has ended and the KOMBI may still be taking it away
inline bool alertSettling(u32 now) {
  const AlertState &a = alert();
  return a.live && !a.on && a.ends && now - a.endAt < kAlertSettleMs;
}
// a warning ended and kAlertSettleMs (kAlertAgainMs) ago, and the last graph (t) went before that: the maneuver or info again
inline bool alertEndedSince(u32 t, u32 now) {
  const AlertState &a = alert();
  if (!a.live || a.on || !a.ends)
    return false;
  u32 d = now - a.endAt;
  for (u32 i = alertRedrawN(); i-- > 0;)  // FULL-slim8: the latest redraw time passed
    if (d >= alertRedrawAt(i))
      return (int)(a.endAt + alertRedrawAt(i) - t) > 0;
  return false;
}
inline bool alertShowing() {
  return alert().live && alert().on;
}
// G30-2.0: the kAlertFallbackMs resend not before the first redraw after a warning (that one goes as a whole graph; an in-place
// frame before it, as after a long warning, would count as drawn and is not drawn: FULL-slim7)
inline bool alertFallbackOk(u32 now) {
  const AlertState &a = alert();
  return !a.ends || a.on || now - a.endAt >= alertRedrawAt(0);
}
// G30-2.0: nothing of ours to the KOMBI now (a warning shows, alertYield), nor within kAlertSettleMs of its end
inline bool alertHold(u32 now) {  // G30-2.5: and until the first redraw after it (3 s), so nothing goes in place before it
  const AlertState &a = alert();
  return alertYield() && (alertShowing() || (a.live && a.ends && now - a.endAt < alertRedrawAt(0)));
}
// 1.6.4: hud_fill ("HUD effects > Fill toward the turn"), read per session by rgkombi.cpp: the KOMBI's own red distance bar
// (ManeuverDistance body[22], Graph::bar) fills toward the turn, the KOMBI having no way to fill its arrow (Output::barFor)
inline bool &fillBar() {
  static bool v = false;
  return v;
}
// ---- HUD info without a route (info1) -----------------------------------------------------------------------------------
// While no route guides (CarPlay's or the BMW navigation's), the menu's "HUD info without a route" (kombi_info) shows the clock
// and / or the iPhone's now playing in the street line of a route graph of our own: the destination flag (kDestination, car-
// verified), "0 m", no bar, no lanes. Any route takes over at once (rgkombi.cpp clears ours first); a graph the KOMBI refuses turns
// the info off for the session, never the arrows.
const u32 kInfoResendMs = 20000;  // info8: the HUD info sent again after a camera warning (Output::showInfo)
// the text fitted into width: whole UTF-8 characters, ".." at the end when cut
inline void fitInfo(const char *in, char *out, u32 cap, u32 width) {
  u32 n = zlen(in), k = 0, w = 0, dots = 2 * leadW('.');
  bool cut = textW(in, n) > width;
  u32 lim = cut ? (width > dots ? width - dots : 0) : width;
  while (k < n && k + 3 < cap) {
    u32 l = 1;
    u8 c = (u8)in[k];
    if (c >= 0xf0)
      l = 4;
    else if (c >= 0xe0)
      l = 3;
    else if (c >= 0xc0)
      l = 2;
    if (k + l > n || k + l + 3 > cap || w + leadW(c) > lim)
      break;
    for (u32 j = 0; j < l; j++)
      out[k + j] = in[k + j];
    w += leadW(c);
    k += l;
  }
  while (k && out[k - 1] == ' ')
    k--;
  if (cut && k + 2 < cap) {
    out[k++] = '.';
    out[k++] = '.';
  }
  out[k] = 0;
}
// "HH:MM" of the day second
inline void clockText(u32 daySec, char *o) {
  u32 h = daySec / 3600 % 24, m = daySec / 60 % 60;
  o[0] = (char)('0' + h / 10);
  o[1] = (char)('0' + h % 10);
  o[2] = ':';
  o[3] = (char)('0' + m / 10);
  o[4] = (char)('0' + m % 10);
  o[5] = 0;
}
// info2: the street line as pages when it does not fit: the clock (mode 1 / 3) in front of each, the song ("Artist - Title") cut
// at spaces into pieces that fit after it (a word longer than a page cut by characters); page k of the n returned (0: nothing)
// info6: kombi_info_note (rgkombi.cpp): a sign before the song, so it reads as media: 0 none, 1 U+266A, 2 U+266B, 3 U+25B6. The
// KOMBI draws the text in its own font; a sign it lacks may show as a blank or a box (try another in the menu).
inline u32 &infoNote() {
  static u32 v = 0;
  return v;
}
inline const char *noteSign(u32 n) {
  return n == 1 ? "\xe2\x99\xaa" : n == 2 ? "\xe2\x99\xab" : n == 3 ? "\xe2\x96\xb6" : "";
}
inline u32 infoPage(u32 mode, const char *clock, const char *artist, const char *title, u32 width, u32 k, char *o, u32 cap) {
  char pre[24], body[200];
  u32 pn = 0, bn = 0;
  if (mode & 1)
    for (const char *q = clock; *q && pn + 3 < sizeof pre; q++)
      pre[pn++] = *q;
  if ((mode & 2) && (artist[0] || title[0])) {
    for (const char *q = artist; *q && bn + 1 < sizeof body; q++)
      body[bn++] = *q;
    if (artist[0] && title[0])
      for (const char *q = " - "; *q && bn + 1 < sizeof body; q++)
        body[bn++] = *q;
    for (const char *q = title; *q && bn + 1 < sizeof body; q++)
      body[bn++] = *q;
  }
  body[bn] = 0;
  if (pn && bn) {
    pre[pn++] = ' ';
    pre[pn++] = ' ';
  }
  if (bn && infoNote()) {  // info6: the sign before the song, on every page
    for (const char *q = noteSign(infoNote()); *q && pn + 2 < sizeof pre; q++)
      pre[pn++] = *q;
    pre[pn++] = ' ';
  }
  pre[pn] = 0;
  if (!pn && !bn) {
    o[0] = 0;
    return 0;
  }
  u32 pw = textW(pre, pn), room = width > pw + 2000 ? width - pw : 2000;  // at least two characters of song a page
  u32 pages = 0, i = 0;
  char cur[200];
  u32 cn = 0;
  bool done = false;
  while (!done) {
    // one page from body[i]: whole words while they fit, else (the first word too long) characters
    while (i < bn && body[i] == ' ')
      i++;
    u32 j = i, w = 0, lastFit = i;
    while (j < bn) {
      u32 l = 1;
      u8 c = (u8)body[j];
      if (c >= 0xf0)
        l = 4;
      else if (c >= 0xe0)
        l = 3;
      else if (c >= 0xc0)
        l = 2;
      if (w + leadW(c) > room)
        break;
      w += leadW(c);
      j += l;
      if (j >= bn || body[j] == ' ')
        lastFit = j;
    }
    u32 end = j >= bn ? bn : (lastFit > i ? lastFit : j);
    if (end <= i && i < bn)
      end = j > i ? j : bn;  // nothing fits (should not happen): the rest
    if (pages == k) {
      cn = 0;
      for (u32 q = 0; q < pn && cn + 1 < sizeof cur; q++)
        cur[cn++] = pre[q];
      u32 from = i;
      if (from + 1 < end && body[from] == '-' && body[from + 1] == ' ')
        from += 2;  // the separator of "Artist - Title" never starts a page
      for (u32 q = from; q < end && cn + 1 < sizeof cur; q++)
        cur[cn++] = body[q];
      while (cn > pn && (cur[cn - 1] == ' ' || (cur[cn - 1] == '-' && cn >= 2 && cur[cn - 2] == ' ')))
        cn--;  // nor ends one
      cur[cn] = 0;
    }
    pages++;
    i = end;
    while (i < bn && body[i] == ' ')
      i++;
    done = i >= bn || pages >= 8;
  }
  if (k >= pages) {  // asked past the end: the first page
    return infoPage(mode, clock, artist, title, width, 0, o, cap);
  }
  fitInfo(cur, o, cap, width);
  return pages;
}

struct Output {
  Graph g;
  Client c;
  Batch b, all;
  bool shown, inplaceOk, failed, clearFailed;
  int lastDir, lastUnit;
  char lastRoad[96], lastDist[16];
  Lanes lastLanes;
  u32 tGraph, tPos, retryAt;
  u32 lastPos;  // the lane row's position last sent (feed, 1.6.4)
  bool hasPos;
  int lastBar;      // the distance bar last sent (barFor, 1.6.4)
  bool barRefused;  // the KOMBI refused a frame with the bar: none for the rest of the session (dropBar, 1.6.4)
  bool multiRefused;  // 1.6.5-lanes1: the KOMBI refused a lane row with shared lanes: one arrow per lane for the rest of the session
  bool destRefused;   // 1.6.5-lanes9: the KOMBI refused a destination info with our text: the template's for the rest of the session
  char lastRem[12];   // 1.6.5-lanes9: the destination text last sent, when
  u32 tDest;
  u32 infoRestores;  // info7: the HUD info sent again for the camera warning (restoreMs), this session
  u32 restores;     // the maneuver sent again for the G30's camera warning (restoreMs, 1.6.5), this session
  bool backHeld;    // 1.6.5-lanes5: a position grown back held since tBack (backHoldM, kBackHoldMs)
  u32 tBack;
  bool waiting;     // 1.6.5-lanes3: a new maneuver waiting for its lanes (laneWaitMs) since tWait
  u32 waitIdx, tWait;
  int waitDir;
  u32 lastMetres;       // 1.6.5-lanes6: the distance to the maneuver shown, last tick (hasLastMetres: known)
  bool hasLastMetres;
  Lanes candLanes;  // a new lane row seen once
  bool candValid, lanesGone, lanesNear;
  u32 tLanesGone, candTicks;
  u32 lastIndex;  // the maneuver shown (1.6.3)
  bool candManValid;  // another arrow / street for it, seen candManTicks ticks in a row
  int candDir;
  char candRoad[96];
  u32 candManTicks;
  bool infoShown;    // info1: what is shown is the info (showInfo), not a maneuver
  bool alertSeen;    // G30-3.1: the warning now showing has been noticed (its leaked distance emptied, if any)
  u32 warnLaneFor;   // G30-3.6: the warning model our lane list went into last (0 = none under this warning)
  u32 tDistOut;      // G30-3.1: when the last distance update of ours went (0 = none since the last graph)
  bool wholeNext;    // G30-1.2: the next maneuver frame goes as a whole graph (rgkombi.cpp: after the distance alone, kUnknownMs)
  bool smHave;        // G30-2.0: smoothM's state: the maneuver (smIdx), the iPhone's last value and when it came, the speed (m/s),
  u32 smIdx, smAnchor, smT, smMps, smOut;  // the last distance given out, and the iPhone's last step down and how long it took
  u32 smStep, smGap, smBackT;
  bool smBack;

  bool infoRefused;  // info1: the KOMBI refused the info's graph: no info for the rest of the session (the arrows go on)
  // G30-3.5: no flag and "0 m" for the info any more (the driver, 2026-12-15 night: "the flag came back", a song name with the
  // flag and 0 m after one refusal). A refused info is tried again after kInfoRetryMs, at most kInfoRetries times a session, then
  // the info is off for the session; the line is never shown with the flag.
  u32 infoRejects, infoRetryAt;
  int infoDirShown, infoUnitShown;

  void init() {
    g.init();
    c.init();
    reset();
    failed = clearFailed = barRefused = multiRefused = destRefused = infoRefused = false;
    infoRejects = infoRetryAt = 0;
    lastRem[0] = 0;
    tDest = 0;
    retryAt = 0;
    restores = infoRestores = 0;
  }
  void reset() {
    shown = false;
    inplaceOk = true;
    lastDir = lastUnit = -1;
    lastRoad[0] = lastDist[0] = 0;
    lastLanes.n = 0;
    tGraph = tPos = 0;
    lastPos = 0;
    hasPos = false;
    g.curPos = 0;
    lastBar = 255;
    candValid = lanesGone = lanesNear = waiting = backHeld = false;
    tBack = 0;
    waitIdx = tWait = 0;
    waitDir = -1;
    lastMetres = 0;
    hasLastMetres = false;
    candLanes.n = 0;
    tLanesGone = candTicks = 0;
    lastIndex = 0;
    candManValid = false;
    candDir = -1;
    candRoad[0] = 0;
    candManTicks = 0;
    infoShown = false;
    wholeNext = false;
    alertSeen = false;
    warnLaneFor = 0;
    tDistOut = 0;
    smHave = false;
    smIdx = smAnchor = smT = smMps = smOut = smStep = smGap = smBackT = 0;
    smBack = false;
  }
  // G30-2.0: the distance to the maneuver for the lane row's position, between the iPhone's updates (smoothOn)
  u32 smoothM(const Man &m, u32 now) {
    u32 v = m.metres;
    if (!smoothOn() || !m.hasStep || !v)
      return v;
    // the iPhone's value grown (above its last one) and staying above ours for kBackHoldMs: a real correction (as backHold's),
    // taken; a value only above our guess (the car stopped short of it) holds the row where it is
    if (smHave && m.index == smIdx && v > smOut) {
      if (!smBack && v > smAnchor) {
        smBack = true;
        smBackT = now;
      }
    } else
      smBack = false;
    bool corrected = smBack && now - smBackT >= kBackHoldMs;
    if (!smHave || m.index != smIdx || corrected || v > smOut + kSmoothJumpM || v + kSmoothJumpM < smOut) {  // a new maneuver or a jump
      smHave = true;
      smIdx = m.index;
      smAnchor = smOut = v;
      smT = now;
      smMps = smStep = smGap = 0;
      smBack = false;
      return v;
    }
    if (v != smAnchor) {  // a new value from the iPhone
      u32 dt = now - smT;
      if (v < smAnchor && dt >= 200 && dt <= 5000) {
        u32 mps = udiv32((smAnchor - v) * 1000, dt);
        smMps = mps > kSmoothMaxMps ? kSmoothMaxMps : mps;
        smStep = smAnchor - v;
        smGap = dt;
      } else
        smMps = smStep = smGap = 0;  // grew back (GPS), or too soon / too late to tell a speed: no guess until the next step down
      smAnchor = v;
      smT = now;
    }
    // ahead of the iPhone's last value: at its last speed, for no longer than its last step took and no further than that step
    // (a car slowing to a stop runs ahead by one step at most), and never back up
    u32 dt = now - smT;
    if (dt > smGap)
      dt = smGap;
    if (dt > kSmoothForMs)
      dt = kSmoothForMs;
    u32 ahead = udiv32(smMps * dt, 1000);
    if (ahead > smStep)
      ahead = smStep;
    if (ahead > kSmoothAheadM)
      ahead = kSmoothAheadM;
    u32 e = smAnchor > ahead ? smAnchor - ahead : 0;
    if (e > smOut)
      e = smOut;
    smOut = e;
    return e;
  }
  void log(const char *fmt, const char *a = "", const char *b2 = "") {
    if (!g_log)
      return;
    char m[200];
    u32 k = 0;
    for (const char *p = fmt; *p && k + 1 < sizeof m; p++) {
      if (p[0] == '%' && p[1] == 's') {
        const char *s = a;
        a = b2;
        b2 = "";
        while (*s && k + 1 < sizeof m)
          m[k++] = *s++;
        p++;
      } else
        m[k++] = *p;
    }
    m[k] = 0;
    g_log(m);
  }
  static bool eq(const char *x, const char *y) {
    while (*x && *x == *y) {
      x++;
      y++;
    }
    return *x == *y;
  }
  static void cpy(char *d, const char *s, u32 cap) {
    u32 i = 0;
    while (s[i] && i + 1 < cap) {
      d[i] = s[i];
      i++;
    }
    d[i] = 0;
  }

  int send(const char *what, const Batch &x) {
    Client::Result r = c.send(x);
    if (r != Client::kOk)
      log("CarPlayMenu: KOMBI: %s FAILED: %s", what, c.detail);
    return r;
  }
  // a link problem: the next tick tries again after 5 s, with the whole graph
  void linkLost(u32 now) {
    reset();
    c.closeFd();
    retryAt = now + 5000;
  }

  bool showManeuver(const Man &m, u32 now, bool whole = false) {
    const Lanes *lp = m.lanes.n ? &m.lanes : 0;
    bool done = false;
    g.multi = !lanesSingle() && !multiRefused;
    destFor(m);
    // 1.6.5-lanes8: the lane section from the car (posFollow), and the graph's own positions already where the car is
    g.wantSpan = posFollow() && m.metres ? (m.metres < kFollowMaxM ? m.metres : kFollowMaxM) : 0;
    if (g.wantSpan && lp && distSync() && g.p0Tmpl)
      g.curPos = g.p0Tmpl + g.wantSpan;
    if (!whole && shown && inplaceOk && g.maneuver(m.dir, m.road, m.dist, m.unit, lp, all, b)) {
      int r = send("in-place maneuver", b);
      if (r == Client::kOk)
        done = true;
      else if (r == Client::kRejected) {
        if (dropShift())
          return showManeuver(m, now, true);  // G30-3.0: the whole graph in G30-2.6's frame
        if (dropBar() || dropMulti(lp) || dropDest())
          return showManeuver(m, now, whole);  // once: the same without the bar / with one arrow per lane / the template's destination
        log("CarPlayMenu: KOMBI: in-place update rejected: whole graphs from now on");
        inplaceOk = false;
      } else {
        linkLost(now);
        return false;
      }
    }
    if (!done) {
      if (!g.start(m.dir, m.road, m.dist, m.unit, lp, b)) {
        log("CarPlayMenu: KOMBI: internal error: unexpected template layout");
        failed = true;
        return false;
      }
      int r = send("route graph", b);
      if (r == Client::kRejected) {
        if (dropShift() || dropBar() || dropMulti(lp) || dropDest())
          return showManeuver(m, now, true);
        log("CarPlayMenu: KOMBI rejected the route graph: CarPlay arrows off until the HMI restarts");
        failed = true;
        return false;
      }
      if (r != Client::kOk) {
        linkLost(now);
        return false;
      }
      // 1.6.3 (J29 / A90 Supra, USA: "randomly changes to the European speed limit sign on the cluster and the HUD, then back to
      // the US one"): a whole graph is a route start for the KOMBI (guidance state 1, then 2) and the clear its end (7, 5, 0), as
      // the BMW navigation's own. None of the fields sent names a country or a sign style that is known, and the template is a US
      // car's (miles and feet); but whether the KOMBI's sign follows the guidance state is not known either. So both are logged
      // without the debug log, with the time of day (rgkombi.cpp), to be lined up with the sign changes. Every in-place update ends
      // in guidance state 2 as well: since 1.6.3 there are fewer (no redraw for an arrow or street going back and forth; 1.6.3's
      // longer wait for a maneuver's data is gone in 1.6.4, rgkombi.cpp kUnknownMs).
      log("CarPlayMenu: KOMBI: route start (the whole graph)");
    }
    shown = true;
    tGraph = now;
    tDistOut = 0;  // G30-3.1: only a distance update of its own counts (a graph under the warning is redrawn after it anyway)
    lastBar = g.bar;
    lastDir = m.dir;
    lastIndex = m.index;
    candManValid = false;
    lastUnit = m.unit;
    cpy(lastRoad, m.road, sizeof lastRoad);
    cpy(lastDist, m.dist, sizeof lastDist);
    lastLanes = m.lanes;
    if (m.lanes.n)
      feed(m, now, true);
    return true;
  }
  // the lane row's position feed: once a second while a row is shown, so the KOMBI keeps the row on. 1.5.7 (ghackt issue #49,
  // G30: the row went about a second after it came, 190 m before the turn): also when the position has not moved. Until 1.5.6 (as
  // NBT-AAD) only a moved one went; the position stays at the section's span (180 m) while the turn is further away, and stays
  // while the car stands, so there nothing followed the update that drew the row. If the G30's KOMBI drops a row whose position
  // has gone stale (not proven: no log of it yet), this keeps it; a KOMBI that does not gets the same position again.
  // 1.6.4 (J29 / A90 Supra: "lane guidance does not stay filled and just flashes"): a position that has not moved goes no more
  // (switch kombi_lane_feed_still: every second, as 1.5.7). Far from the turn the position stays at the section's span, so from
  // 1.5.7 on the KOMBI got the same destination info every second, and it checks the lane row again on each; NBT-AAD, whose lane
  // row is car-verified on a J29, sends a moved one only. Whether the flashing came from it is not known (no video or log).
  // 1.6.5-lanes10: a lane row shown for this very maneuver (rgkombi.cpp's fast position feed between ticks)
  bool lanesShown() const {
    return shown && !infoShown && !failed && lastLanes.n;
  }
  void feedQuick(const Man &m, u32 now) {
    if (lanesShown() && tickHave && m.index == tickIdx && m.metres)
      feed(m, now, false);
  }
  u32 tickIdx = 0;        // 1.6.5-lanes10: the iPhone's maneuver index at the last tick (a renumbered turn: the tick decides first)
  bool tickHave = false;
  void feed(const Man &m, u32 now, bool force) {
    if (alertHold(now))  // G30-2.0: nothing under the car's warning (alertYield)
      return;
    // G30-3.1: in the posBmw frame the position never changes (-1) and the BMW navigation's own 0x11 (-1, every 0.2 to 0.5 s while
    // the car moves) has the KOMBI check the lane section again: one 0x11 after each graph, none between. Ours every 100 ms
    // differed from the BMW navigation's in the destination text and other bytes, and a blink from the two taking turns (as
    // info13 to G30-2.6 showed with the position) is not ruled out for those; with nothing of ours between, nothing takes turns.
    if (!force && g.shifted)
      return;
    if (!force && now - tPos < feedMs())
      return;
    // FULL-slim6: the lane row's position goes on while the car's warning shows: in a G30 the warning and the lane row are separate
    // parts of the HUD (the driver's report), so the lanes stay up to date under the warning; only the maneuver and the HUD info
    // (the street line, where the warning shows) wait until it has ended. info13 to slim5 sent no position meanwhile.
    u32 pos;
    if (!g.feedPosition(m.hasStep, laneFixed() ? 0xffffffffu : smoothM(m, now), pos))  // G30-2.2: fixed = the section's span
      return;
    if (!force && !laneFeedStill() && hasPos && pos == lastPos)
      return;
    bool held = false;
    if (!force && backHold() && hasPos && pos > lastPos && pos - lastPos <= backHoldM()) {
      // 1.6.5-lanes3/5: the distance grew back a little (GPS): the car has not driven back, the last position stays, for a while
      if (!backHeld) {
        backHeld = true;
        tBack = now;
      }
      held = now - tBack < kBackHoldMs;
    }
    if (held) {
      // info13 (a G30 drive log): until info12 nothing went while held, about 1.2 s every 8 s with TMAP, and the BMW navigation's
      // own destination info (no route) sent meanwhile stayed on the KOMBI that long. Now the last position goes again, as a
      // still one does (laneFeedStill); without that, nothing as before.
      if (!laneFeedStill())
        return;
      pos = lastPos;
    } else
      backHeld = false;
    destFor(m);  // 1.6.5-lanes9: the destination's distance with it
    if (!g.position(pos, b))
      return;
    int r = send("position", b);
    if (r == Client::kRejected && g.shifted && dropShift()) {
      showManeuver(m, now, true);  // G30-3.0: the whole graph again in G30-2.6's frame
      return;
    }
    if (r == Client::kRejected && dropDest() && g.position(pos, b))
      r = send("position", b);  // once: the same with the template's destination text
    if (r != Client::kOk) {
      linkLost(now);
      return;
    }
    if (g.destOn) {
      cpy(lastRem, m.rem, sizeof lastRem);
      tDest = now;
    }
    tPos = now;
    lastPos = pos;
    hasPos = true;
    g.curPos = pos;  // 1.6.5-lanes2: the 0x21's route distance in the blocks after it
  }
  void clear() {
    if (shown) {
      bool ok = c.cancel(g);
      clearFailed = !ok;
      log(ok ? "CarPlayMenu: KOMBI: cleared" : "CarPlayMenu: KOMBI: clear FAILED: %s", c.detail);
    }
    reset();
  }

  // info1: the info text in the street line (the flag, "0 m"); the same text again sends nothing. false = not shown (refused, the
  // link, or waiting for a retry)
  // info2: dir / dist / unit: the icon and the distance field (the menu's tests); "\x01" = an empty distance text
  bool showInfo(const char *text, u32 now, int dir = kDestination, const char *dist = "0", int unit = kUnitM) {
    if (failed || infoRefused || !text[0])
      return false;
    if (alertHold(now))  // G30-2.0: nothing under the car's warning (alertYield); after it the whole graph (FULL-slim8)
      return shown;
    if (infoRetryAt && (int)(now - infoRetryAt) < 0)
      return shown && infoShown;
    infoRetryAt = 0;
    if (retryAt && (int)(now - retryAt) < 0)
      return false;
    retryAt = 0;
    // info7: the same text again sends nothing, except after kInfoResendMs without a redraw meanwhile, while the menu's "Resend
    // after a camera warning" is on: the car's speed camera warning takes the street line and leaves it blank when it ends, as it
    // does a maneuver's (restoreMs). info8: 20 s for the info (not restoreMs' 10 s), so the warning has ended first. Sent in place
    // only; never a whole graph for it.
    bool same = shown && infoShown && eq(text, lastRoad) && dir == infoDirShown && eq(dist, lastDist) && unit == infoUnitShown;
    // info13: with the warning watch, once the warning has ended (and every kAlertFallbackMs), never while it shows
    bool due = alert().live ? !alertShowing() && !alertSettling(now) &&
                                  (alertEndedSince(tGraph, now) || (now - tGraph >= kAlertFallbackMs && alertFallbackOk(now)))
                            : now - tGraph >= kInfoResendMs;
    if (same && (!restoreMs() || !inplaceOk || !due))
      return true;
    if (!same && alertShowing() && shown && infoShown)
      return true;  // info13: the next page or another song waits until the warning has gone
    g.multi = false;
    g.wantSpan = 0;
    g.destOn = false;
    g.bar = 255;
    bool done = false;
    // FULL-slim8: after the car's warning the info goes as a whole graph (kAlertRedrawMs), as the maneuver does
    bool whole = shown && infoShown && alertEndedSince(tGraph, now);
    if (whole)
      log(same ? "CarPlayMenu: KOMBI: HUD info sent again as a whole graph: the car's warning ended"
               : "CarPlayMenu: KOMBI: HUD info as a whole graph: the car's warning ended");
    if (!whole && shown && infoShown && inplaceOk && g.maneuver(dir, text, dist, unit, 0, all, b)) {
      int r = send(same ? "info sent again" : "info update", b);
      if (r == Client::kOk) {
        done = true;
        if (same && alert().live && g_debug && g_debug())
          log(alertEndedSince(tGraph, now) ? "CarPlayMenu: KOMBI: HUD info sent again: the car's warning ended"
                                           : "CarPlayMenu: KOMBI: HUD info sent again (30 s without a redraw)");
        else if (same && !infoRestores++)  // once a session
          log("CarPlayMenu: KOMBI: HUD info sent again without a redraw (the G30's camera warning; then each time)");
      } else if (r == Client::kRejected && same) {
        inplaceOk = false;  // no whole graph for a resend: the info stays as it is
        tGraph = now;
        return true;
      } else if (r == Client::kRejected)
        inplaceOk = false;  // the whole graph below
      else {
        linkLost(now);
        return false;
      }
    }
    if (!done && same && !whole) {
      tGraph = now;  // nothing sent (no in-place frames): try again after restoreMs()
      return true;
    }
    if (!done) {
      if (shown && !infoShown)
        return false;  // a maneuver is shown: the caller clears it first
      if (!g.start(dir, text, dist, unit, 0, b)) {
        infoRefused = true;
        log("CarPlayMenu: KOMBI: info: unexpected template layout: off for this session");
        return false;
      }
      int r = send("info graph", b);
      if (r == Client::kRejected) {
        // G30-3.6 (2026-12-15 22:53: the info "refused" twice was drawn all the same and stayed for the evening, the next session
        // too): whatever the KOMBI took of it is cleared at once
        shown = true;
        clear();
      }
      if (r == Client::kRejected && ++infoRejects < kInfoRetries) {
        infoRetryAt = (now + kInfoRetryMs) | 1;
        log("CarPlayMenu: KOMBI refused the info graph: tried again in 10 s (never with the flag and 0 m)");
        return false;
      }
      if (r == Client::kRejected) {
        infoRefused = true;
        log("CarPlayMenu: KOMBI refused the info graph: HUD info off for this session (route arrows unaffected)");
        return false;
      }
      if (r != Client::kOk) {
        linkLost(now);
        return false;
      }
      if (!shown)
        log("CarPlayMenu: KOMBI: HUD info shown (no route)");
    }
    shown = true;
    infoShown = true;
    tGraph = now;
    lastDir = dir;
    infoDirShown = dir;
    infoUnitShown = unit;
    lastIndex = 0xffffffffu;
    lastUnit = unit;
    lastBar = 255;
    lastLanes.n = 0;
    cpy(lastRoad, text, sizeof lastRoad);
    cpy(lastDist, dist, sizeof lastDist);
    return true;
  }

  // one tick of the worker: have = the iPhone guides (m filled), else whatever is shown is cleared
  void tick(bool have, const Man &m, u32 now) {
    tickHave = have;
    tickIdx = m.index;
    if (failed)
      return;
    // G30-2.0: while the car's warning shows (and kAlertSettleMs after it), nothing of ours: no arrow, no distance, no lane row,
    // no clear (the route's end clears after it). What changed meanwhile goes as a whole graph after it (afterAlert below).
    if (alertHold(now)) {
      // G30-3.1 (every KOMBI record with warnings, 2026-12-10 to 12-14): the BMW navigation's warning uses maneuver 0 without an
      // arrow and with ManeuverDistance 0 (0x1D000000) emptied; the watch sees it 0.65 to 1.1 s late (tcpdump's buffer), and a
      // distance update of ours sent meanwhile (one in each G30-2.6 warning) put our distance back into it: the distance alone,
      // no arrow, under and after the warning until our graph. Once, when the warning is noticed and a distance of ours went
      // within kLeakMs before: that distance emptied again, as the BMW navigation left it. Nothing else goes under the warning.
      if (alertShowing() && !alertSeen) {
        alertSeen = true;
        if (shown && !infoShown && tDistOut && now - tDistOut < kLeakMs && g.distance("\x01", lastUnit, b)) {
          if (send("distance emptied", b) == Client::kOk)
            log("CarPlayMenu: KOMBI: our distance went as the car's warning came: emptied again (once)");
          lastDist[0] = 0;
        }
      }
      // G30-3.6: the lane row under the warning, once for each warning model (the menu's test switch)
      if (warnLanes() && alertShowing() && lanesShown() && alert().warnId && alert().warnId != warnLaneFor) {
        warnLaneFor = alert().warnId;
        if (g.warnLanes(warnLaneFor, b)) {
          if (send("lanes under the warning", b) == Client::kOk)
            log("CarPlayMenu: KOMBI: under the car's warning: its description with our lane list (once for this warning; test)");
          else
            log("CarPlayMenu: KOMBI: under the car's warning: the lane list was not taken");
        }
      }
      if (!alertShowing()) {
        alertSeen = false;
        warnLaneFor = 0;
      }
      return;
    }
    alertSeen = false;
    warnLaneFor = 0;
    if (!have) {
      if (shown)
        clear();
      return;
    }
    if (shown && infoShown)
      clear();  // info1: a route takes over: its own route start (a whole graph), never an update of the info's
    if (retryAt && (int)(now - retryAt) < 0)
      return;
    retryAt = 0;
    int bar = barFor(m);
    // A new street alone redraws the whole graph (the cluster blinks): only the maneuver's own street does, and not within 4 s of
    // the last graph; the car's current road (the maneuver names none) changes as it drives and redraws nothing. 1.6.3: on the
    // maneuver already shown, another arrow or street only once it has stayed kManTicks ticks (steadyMan); a new maneuver at once.
    bool roadSame = eq(m.road, lastRoad) || m.roadFb, sameIdx = shown && m.index == lastIndex;
    bool same = shown && m.dir == lastDir && (roadSame || now - tGraph < 4000);
    if (!same && sameIdx && !steadyMan(m))
      same = true;
    else if (same || !sameIdx)
      candManValid = false;
    // G30-1.2: a whole graph asked for (wholeNext): what the iPhone sends now goes at once, not after steadyMan or the 4 s rule
    if (wholeNext && shown && same) {
      same = false;
      candManValid = false;
    }
    static Man mm;  // m with the lane row as it is to be shown (kLaneGapMs, kCandTicks ticks)
    mm = m;
    if (same && shown) {  // what is shown stays (a change not yet steady, or a street within 4 s of the last graph)
      mm.dir = lastDir;
      if (!roadSame)
        cpy(mm.road, lastRoad, sizeof mm.road);
    }
    if (!same)
      lanesNear = false;
    if (lanesWithin() && m.metres) {  // 1.6.1: near the turn only (unknown metres: as before)
      lanesNear = m.metres <= lanesWithin() + (lanesNear ? kLanesSlackM : 0);
      if (!lanesNear)
        mm.lanes.n = 0;
    }
    if (same)
      steadyLanes(mm, now);
    else
      candValid = lanesGone = false;
    // 1.6.5-lanes3: a new maneuver (another index) on a route shown, near enough for a lane row, without lanes yet: the old one
    // stays up to laneWaitMs() for the new one's lanes, then goes with them (or without, after the wait). One graph, not two.
    // 1.6.5-lanes6: only after the turn shown was reached (its last distance within kWaitReachedM): a reroute (a turn missed or
    // left, the route found again) draws the new arrow at once, the old one is wrong then.
    if (!same && shown && !sameIdx && laneWaitMs() && !mm.lanes.n && m.metres && (!lanesWithin() || m.metres <= lanesWithin()) &&
        hasLastMetres && lastMetres <= kWaitReachedM) {
      if (!waiting || waitIdx != m.index || waitDir != m.dir) {
        waiting = true;
        waitIdx = m.index;
        waitDir = m.dir;
        tWait = now;
      }
      if (now - tWait < laneWaitMs())
        return;
    }
    waiting = false;
    if (m.metres) {  // 1.6.5-lanes6: the shown maneuver's last distance (the wait above)
      lastMetres = m.metres;
      hasLastMetres = true;
    }
    // 1.6.5: the maneuver shown, again after restoreMs() without a redraw (the G30's camera warning, restoreMs). 1.6.5-lanes3: not
    // while a lane row is shown (restoreWithLanes): each resend draws the row again.
    // info13: with the warning watch, once the warning has ended (and every kAlertFallbackMs), never while it shows
    bool due = alert().live ? !alertShowing() && !alertSettling(now) &&
                                  (alertEndedSince(tGraph, now) || (now - tGraph >= kAlertFallbackMs && alertFallbackOk(now)))
                            : now - tGraph >= restoreMs();
    bool restore = same && shown && restoreMs() && due && (!lastLanes.n || restoreWithLanes());
    // G30-2.0: after the car's warning the whole graph goes whether the maneuver is the same or not (a new maneuver or lane row that
    // came during the warning, held back then, would otherwise go in place, which the KOMBI does not draw after a warning)
    bool afterAlert = shown && (restore || alertYield()) && alertEndedSince(tGraph, now);
    // 1.6.5-lanes3: the first row for the maneuver shown goes once steady, without kLaneChangeMs after the graph
    if (!same || restore || afterAlert || (!sameLanes(mm.lanes, lastLanes) && (!lastLanes.n || now - tGraph >= kLaneChangeMs))) {
      g.bar = bar;
      bool force = wholeNext;
      bool ok = showManeuver(mm, now, afterAlert || force);  // FULL-slim8: after the car's warning, the whole graph
      if (ok && force) {
        wholeNext = false;
        log("CarPlayMenu: KOMBI: the maneuver sent as a whole graph: after the distance alone (no maneuver data from the iPhone)");
      }
      if (ok && afterAlert)
        log("CarPlayMenu: KOMBI: the maneuver sent again as a whole graph: the car's warning ended");
      else if (ok && restore && !restores++) {  // once a session, without the debug log
        char sec[4];
        u32 v = restoreMs() / 1000, k = 0;
        if (v >= 10)
          sec[k++] = (char)('0' + v / 10 % 10);
        sec[k++] = (char)('0' + v % 10);
        sec[k] = 0;
        log("CarPlayMenu: KOMBI: the maneuver sent again after %s s without a redraw (the G30's camera warning; then each time)",
            sec);
      }
      if (ok && g_debug && g_debug()) {
        char d[48];  // "02, 190 (2 lanes)": the lane row as sent (1.5.7)
        u32 k = 0;
        d[k++] = '0' + (char)(m.dir / 10 % 10);
        d[k++] = '0' + (char)(m.dir % 10);
        d[k++] = ',';
        d[k++] = ' ';
        for (const char *q = m.dist; *q && k < 30; q++)
          d[k++] = *q;
        for (const char *q = " ("; *q; q++)
          d[k++] = *q;
        d[k++] = (char)('0' + mm.lanes.n % 10);
        for (const char *q = " lanes)"; *q; q++)
          d[k++] = *q;
        d[k] = 0;
        log("CarPlayMenu: KOMBI: maneuver direction %s", d);
      }
      return;
    }
    if (!eq(m.dist, lastDist) || m.unit != lastUnit || bar != lastBar) {
      g.bar = bar;
      if (!g.distance(m.dist, m.unit, b)) {
        log("CarPlayMenu: KOMBI: internal error: distance template");
        failed = true;
        return;
      }
      int r = send("distance", b);
      if (r == Client::kRejected && g.shifted && dropShift()) {
        showManeuver(m, now, true);  // G30-3.0: the whole graph again in G30-2.6's frame
        return;
      }
      if (r == Client::kRejected && dropBar() && g.distance(m.dist, m.unit, b))
        r = send("distance", b);  // once: the same without the bar
      if (r == Client::kRejected) {
        failed = true;
        log("CarPlayMenu: KOMBI rejected a distance update: CarPlay arrows off until the HMI restarts");
        return;
      }
      if (r != Client::kOk) {
        linkLost(now);
        return;
      }
      cpy(lastDist, m.dist, sizeof lastDist);
      tDistOut = now ? now : 1;
      lastUnit = m.unit;
      lastBar = g.bar;
    }
    if (lastLanes.n)
      feed(m, now, false);
    else
      destUpdate(m, now);  // 1.6.5-lanes9
  }
  // 1.6.4: "Fill toward the turn" (fillBar, the menu's hud_fill) on the KOMBI. It draws its own arrow, so the MOST HUD's fill
  // (hud.h) cannot be had; its red distance bar (ManeuverDistance body[22]) can, which the template hides (255; NBT-AAD's
  // NBT_KOMBI_NAV_SHOW_BAR shows the template's 0). The bar is the share of the range driven, in tens: hidden outside it, 0 at
  // its start, 100 at the turn (0 m). Range as hud.h's fill (mib2q-carplay-rgi's bargraph rule): the step length, at most kFillM;
  // the start marker (type 11) none. The factory route start has 0 with its first maneuver 600 ft away, at the start of its step.
  // Not tried in a car: values between 0 and 100 have not been sent to a KOMBI before, and which way its bar moves with them is
  // its own. A frame with a bar the KOMBI refuses turns the bar off for the session (dropBar) and goes again without it, so it
  // can cost no arrow.
  enum { kFillM = 300 };
  int barFor(const Man &m) const {
    if (!fillBar() || barRefused || m.type == 11)
      return 255;
    u32 zone = m.step && m.step < kFillM ? m.step : kFillM;
    if (m.metres > zone)
      return 255;
    u32 done = zone - m.metres;
    int t = 10;  // tens of the range driven (no division: none in the ARM build without __aeabi_uidiv)
    while (t > 0 && done * 10 < zone * (u32)t)
      t--;
    return t * 10;
  }
  // 1.6.5-lanes9: the destination info's text for the frames about to go (destText, the iPhone's distance to the destination)
  void destFor(const Man &m) {
    g.destOn = destText() && !destRefused && m.rem[0];
    g.destTxt = m.rem;
    g.destUnit = m.remUnit;
  }
  // a frame with our destination text refused: the template's from now on, this session; true = send again that way (once)
  // G30-3.0: a frame in the posBmw frame refused: G30-2.6's positions for the session; true = send again that way (once)
  bool dropShift() {
    if (!g.shiftOn)
      return false;
    g.shiftOn = false;
    log("CarPlayMenu: KOMBI: the KOMBI refused the car position -1 (posBmw): G30-2.6's positions for the rest of the session");
    return true;
  }
  bool dropDest() {
    if (!g.destOn || destRefused)
      return false;
    destRefused = true;
    g.destOn = false;
    log("CarPlayMenu: KOMBI: the KOMBI refused the destination's distance: the template's for the rest of the session");
    return true;
  }
  // 1.6.5-lanes9: the destination's distance when no lane row is shown (the lane feed carries it otherwise): a 0x11 at the
  // position last sent (the template's before any), its text changed, at most every kDestMs
  void destUpdate(const Man &m, u32 now) {
    if (alertHold(now))  // G30-2.0
      return;
    if (!destText() || destRefused || !m.rem[0] || eq(m.rem, lastRem) || now - tDest < kDestMs)
      return;
    destFor(m);
    if (!g.position(g.curPos ? g.curPos : g.tmplPos, b))
      return;
    int r = send("destination", b);
    if (r == Client::kRejected && dropDest() && g.position(g.curPos ? g.curPos : g.tmplPos, b))
      r = send("destination", b);
    if (r != Client::kOk) {
      if (r != Client::kRejected)
        linkLost(now);
      return;
    }
    cpy(lastRem, m.rem, sizeof lastRem);
    tDest = now;
  }
  // 1.6.5-lanes1: a frame with shared lanes refused: one arrow per lane for the session; true = send again that way (once). Values the
  // factory frames never showed (a lane's arrow list longer than one): the arrow is never lost for them.
  bool dropMulti(const Lanes *lp) {
    if (!g.multi || multiRefused || !lp || !hasShared(*lp))
      return false;
    multiRefused = true;
    g.multi = false;
    log("CarPlayMenu: KOMBI: the KOMBI refused shared lanes (several arrows in a lane): one arrow per lane for the rest of the session");
    return true;
  }
  // a frame with the bar refused: the bar off for the session; true = send again without it (once)
  bool dropBar() {
    if (g.bar == 255 || barRefused)
      return false;
    barRefused = true;
    char pct[8];
    u32 v = (u32)g.bar, k = 0;
    if (v >= 100)
      pct[k++] = '1';
    if (v >= 10)
      pct[k++] = (char)('0' + v / 10 % 10);
    pct[k++] = (char)('0' + v % 10);
    pct[k] = 0;
    log("CarPlayMenu: KOMBI: the KOMBI refused its distance bar at %s: no bar for the rest of the session", pct);
    g.bar = 255;
    return true;
  }
  // another arrow or street for the maneuver shown: true once it has been the same kManTicks ticks in a row (1.6.3)
  bool steadyMan(const Man &m) {
    if (candManValid && candDir == m.dir && eq(candRoad, m.road))
      return ++candManTicks >= kManTicks;
    candManValid = true;
    candDir = m.dir;
    cpy(candRoad, m.road, sizeof candRoad);
    candManTicks = 1;
    return kManTicks <= 1;
  }
  // the lane row to show for the maneuver already shown: the last one through a gap shorter than kLaneGapMs, a new one only when
  // seen on kCandTicks ticks in a row (until then the last one)
  void steadyLanes(Man &m, u32 now) {
    if (!m.lanes.n) {
      candValid = false;
      if (!lastLanes.n)
        return;
      if (!lanesGone) {
        lanesGone = true;
        tLanesGone = now;
      }
      if (now - tLanesGone < kLaneGapMs)
        m.lanes = lastLanes;
      return;
    }
    lanesGone = false;
    if (sameLanes(m.lanes, lastLanes)) {
      candValid = false;
      return;
    }
    if (candValid && sameLanes(m.lanes, candLanes)) {
      if (++candTicks >= kCandTicks)
        return;  // seen kCandTicks times in a row: the new row goes out (at most every kLaneChangeMs, tick)
      m.lanes = lastLanes;
      return;
    }
    candLanes = m.lanes;
    candValid = true;
    candTicks = 1;
    m.lanes = lastLanes;
  }
};

// "a.b.c.d:port" -> an address (tests: RGHOOK_KOMBI, CPM_KOMBI_ADDR); false = keep the KOMBI's
inline bool parseAddr(const char *s, u8 *ip, u16 &port) {
  u32 v[5] = { 0, 0, 0, 0, 0 }, k = 0;
  for (; *s && k < 5; s++) {
    if (*s >= '0' && *s <= '9')
      v[k] = v[k] * 10 + (u32)(*s - '0');
    else if (*s == '.' || *s == ':')
      k++;
    else
      return false;
  }
  if (k != 4)
    return false;
  for (int i = 0; i < 4; i++)
    ip[i] = (u8)v[i];
  port = (u16)v[4];
  return true;
}

}  // namespace kombi
