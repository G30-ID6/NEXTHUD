// libCarPlayMenu.so — native backend of the "CarPlay Advanced Settings" menu plugin (iDrive 5/6, HMI 006_017_006 and ID5_1703-490 Build 139).
// A native HMI plugin app, like libActiveSeating.so / libSecurityMenu.so.
//   pluginAppInfo = { u16 1, u16 0, name, vendor, u32 rhmiVersion 1, create, destroy }
//   create(IDispatcher&, const char* name, const Bundle& params, const Bundle& config) -> IPluginApp*
//   builds a bmw::PluginApp with the framework's constructor and gives it a copy of the vtable with onInit replaced,
//   to register the menu handlers (CarPlayMenu.xml). The entry button and the submenu come from the DescFile.
//   ABI mapped by the NBT-AAD project (github.com/Sq00ky/Supra-iDrive6-Android-Auto).
//
// Menu (CarPlayMenu.xml; raAction / raBoolModel; texts in texts.py):
//   CarPlay Advanced Settings
//     5 / 12   Full-screen CarPlay          MINI layout with a 1180 px CarPlay slot (pbwpatch.h), ln -sP, and the reads of the
//                                           CARPLAY_FULLSCREEN flag in CCarPlayActivity forced on (kFsCode): no coding needed
//                                           (BMW: the HMI's common layout, the whole screen; brandMini)
//     8 / 19   CarPlay directions in HUD    CarPlay maneuver (librghook) drawn on the cluster's HUDTerminal over MOST (hud.h)
//                                           (on an Ethernet KOMBI, G-series / J29: sent by librghook-kombi.so itself, src/rgkombi.cpp)
//     HUD effects
//       84 / 85  Fill toward the turn       hud_fill (hud.h): the maneuver fills with the effect colour over the last 300 m
//       88 / 89  Blink near the turn        hud_blink: it blinks route colour <-> effect colour in the last fifth
//       Effect colour                       96-98 / 99-101: Orange / Grey / White = hud_colour 5 / 3 / 4 (F54 palette at night)
//       108 / 109 HUD debug log
//       151 / 152 Show the next turn        hud_next (1.5.4, ghackt issue #44): the next turn's arrow and distance, then the street
//       155 / 156 Large lane arrows         hud_lanes_large (1.5.4, issue #44): a taller lane strip, the maneuver smaller above
//     120 > Car and HUD type (main menu, 1.4.2) 124-128 / 129-133: Automatic / BMW 6WA cluster / BMW 6WB cluster / BMW 6WB cluster + HUD /
//                                           MINI = hud_car auto / 6wa / 6wb / 6wb_hud / mini (1.4.0; hud.h readCar: the layout, the
//                                           picture box and the windscreen-HUD copies chosen instead of detected);
//                                           147 / 148: BMW 6WB, HUD only = hud_only (1.5.0, issue #1: drawn on 82/02 alone)
//                                           159 / 160: MINI + HUD = mini_hud (1.5.3, issue #45: the picture on both terminals;
//                                           147 / 148 until 1.5.7)
//     (144-146: Restart CarPlay, 1.4.3-1.5.10, removed in 1.6.0; NBT-AAD's restart of mm-ipod, cprestart.h)
//     iDrive control
//       6 / 17   Enable knob tilts          carplay_tilt patch (src/tilt_006.json) in the HMI's memory
//       Touchpad
//         7 / 18   Enable touchpad          CarPlay's own touchpad (Connectivity's carplay.ini) + the hook on CCarPlayActivity::
//                                           handleTouchInput that the three below need; one finger goes to CarPlay's touchpad
//         46 / 47  Tap touchpad as click    a short one-finger tap = knob press (CarPlay's touchpad has no select)
//         Touchpad sensitivity              52-54 / 55-57: Low / Medium / High = touchpad_mm 100 / 175 / 250 (how far a slide moves)
//         30 / 32  Two fingers tap to back  a short two-finger tap = back, two-finger slides = tilts
//       61 / 62  Enable rotation as zoom    knob rotation = a pinch on a hidden two-finger CarPlay touchscreen (libcppinch.so, pinch.c)
//     9        Restart to apply             restart.sh: makes the links again and restarts the HMI and the CarPlay drivers / Connectivity
// Test switches without a menu row (files in kCfgDir): media_gestures (two fingers: volume over MOST, hud.h, and track, iAP2PlaybackControl;
// only with "Enable touchpad" and without "Two fingers"), touchpad_tilts (one finger = tilts every kStep, as before 2026-11-12).
// The options are stored in kCfgDir (they survive an HMI restart). Addresses: per HmiMain3D build (kBuilds); every word is checked before
// it is written, so another HMI version only logs the error and changes nothing.
extern "C" {
void *malloc(__SIZE_TYPE__);
void free(void *);
void *memcpy(void *, const void *, __SIZE_TYPE__);
void *memset(void *, int, __SIZE_TYPE__);
int open(const char *, int, ...);
long write(int, const void *, unsigned long);
int close(int);
int unlink(const char *);
int mkdir(const char *, unsigned);
void *mmap(void *, unsigned long, int, int, int, long);
int munmap(void *, unsigned long);
int msync(void *, unsigned long, int);
int getpid(void);
int kill(int, int);
int snprintf(char *, unsigned long, const char *, ...);
long read(int, void *, unsigned long);
int pathmgr_symlink(const char *path, const char *symlink);
int pathmgr_unlink(const char *path);
int chmod(const char *, unsigned);
int spawnl(int, const char *, const char *, ...);
char *getenv(const char *);
long lseek(int, long, int);
int rename(const char *, const char *);
void *dlsym(void *, const char *);  // v3.0: the CDS calls found at run time (the HMI refuses a plugin with unresolved symbols)
void *dlopen(const char *, int);
}
#define O_WRONLY 1
#define O_CREAT  0x100
#define O_APPEND 8
#define O_TRUNC  0x200

inline void *operator new(__SIZE_TYPE__, void *p) {
  return p;
}  // placement new
// clang calls these EABI helpers for memsets of aligned blocks; QNX libc.so.3 does not export them (the HMI refuses the plugin:
// "Unresolved symbols"). Local to the plugin.
extern "C" __attribute__((visibility("hidden"))) void __aeabi_memclr8(void *p, __SIZE_TYPE__ n) {
  memset(p, 0, n);
}
extern "C" __attribute__((visibility("hidden"))) void __aeabi_memclr4(void *p, __SIZE_TYPE__ n) {
  memset(p, 0, n);
}
extern "C" __attribute__((visibility("hidden"))) void __aeabi_memclr(void *p, __SIZE_TYPE__ n) {
  memset(p, 0, n);
}
extern "C" __attribute__((visibility("hidden"))) void __aeabi_memcpy8(void *d, const void *s, __SIZE_TYPE__ n) {
  memcpy(d, s, n);
}
extern "C" __attribute__((visibility("hidden"))) void __aeabi_memcpy4(void *d, const void *s, __SIZE_TYPE__ n) {
  memcpy(d, s, n);
}
extern "C" __attribute__((visibility("hidden"))) void __aeabi_memcpy(void *d, const void *s, __SIZE_TYPE__ n) {
  memcpy(d, s, n);
}

namespace bmw {
class IDispatcher;
class Bundle;
class Parcel;
template <typename T>
class BasicString {
public:
  BasicString(const T *s);
  ~BasicString();
  T *m_data;
};
enum RHMIInterfaceVersion {
  RHMI_INTERFACE_VERSION_1 = 1
};
// Delegate<bool, const Parcel&, void, void, void> -> the addHandler handler (object + stub)
template <typename R, typename A1, typename A2, typename A3, typename A4>
struct Delegate {
  void *object;
  R (*stub)(void *, A1);
};
typedef Delegate<bool, const Parcel &, void, void, void> ActionDelegate;
class PluginApp {
public:
  PluginApp(IDispatcher &disp, BasicString<char> name, unsigned major, unsigned minor, RHMIInterfaceVersion rhmi,
            const Bundle &params, const Bundle &config);              // _ZN3bmw9PluginAppC1E...
  void addHandler(unsigned actionId, const ActionDelegate &handler);  // _ZN3bmw9PluginApp10addHandlerEjRK...
  void updateModel(unsigned modelId, bool value);                     // _ZN3bmw9PluginApp11updateModelEjb
  bool onInit();                                                      // _ZN3bmw9PluginApp6onInitEv (base)
  unsigned char m_storage[0x200];
};
}  // namespace bmw

namespace {

typedef unsigned u32;
typedef unsigned short u16;
typedef unsigned char u8;

const char *const kLog = "/dev/shmem/carplaymenu.log";
// "Enable fullscreen": the MINI iDrive 5 layout with the wide CarPlay slot (pbwpatch.h), written to kCfgDir and linked over the original
// with a path-manager link (ln -sP). The HMI reads the layouts when it starts: applies at the next HMI start.
// The HMI reads /opt/hmi/data/ro/... (-ro=, starter.cfg) and /opt/hmi/data is a launcher link to the ID5 folder: boot.sh links both
// paths, and so does the plugin. Both links are removed before the original is read (with only one, it read its own copy, did not
// recognise it and deleted it: fullscreen worked every other start).
const char *const kSsmPaths[2] = { "/opt/hmi/data/ro/mini/id5/widget/generated/Spec_State_Merged.pbw",
                                   "/opt/hmi/ID5/data/ro/mini/id5/widget/generated/Spec_State_Merged.pbw" };
const char *const kSsmFs = "/var/opt/hmi/data/rw/carplaymenu/Spec_State_Merged.pbw";
// BMW (and BMW i, Rolls-Royce): their brand packages have no CarPlay state for iDrive 5, the HMI's common layout has it (pbwpatch.h,
// "BMW"). Its patched copy has a name of its own, so boot.sh links each file over its own two paths.
const char *const kSsmCommonPaths[2] = { "/opt/hmi/data/ro/common/widget/generated/Spec_State_Merged.pbw",
                                         "/opt/hmi/ID5/data/ro/common/widget/generated/Spec_State_Merged.pbw" };
const char *const kSsmCommonFs = "/var/opt/hmi/data/rw/carplaymenu/Spec_State_Merged-common.pbw";
const char *const kCfgDir = "/var/opt/hmi/data/rw/carplaymenu";  // one file per option, present = on
const char *const kRestart = "/dev/shmem/carplaymenu-restart";   // restart request (when restart.sh cannot run)

void logLine(const char *s) {
  int n = 0;
  while (s[n] && n < 240)
    n++;
  int fd = open(kLog, O_WRONLY | O_CREAT | O_APPEND, 0666);
  if (fd >= 0) {
    long w = write(fd, s, n);
    (void)w;
    w = write(fd, "\n", 1);
    (void)w;
    close(fd);
  }
}

bool flagGet(const char *path) {
  int fd = open(path, 0);
  if (fd < 0)
    return false;
  close(fd);
  return true;
}
// Switch debug_log: the per-event lines (touchpad gestures, knob directions, HUD calls) only with it. Read once, on first use; also
// on the disk, as boot.sh's wrappers do, in case /var is not linked yet.
bool debugLog() {
  static int on = -1;
  if (on < 0)
    on = flagGet("/var/opt/hmi/data/rw/carplaymenu/debug_log") || flagGet("/fs/sda1/opt/hmi/data/ID5/carplaymenu/debug_log");
  return on;
}
void dlogLine(const char *s) {  // logLine with debug_log only
  if (debugLog())
    logLine(s);
}
void flagSet(const char *path, bool on) {
  if (on) {
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd >= 0) {
      long w = write(fd, "1", 1);
      (void)w;
      close(fd);
    }
  } else {
    unlink(path);
  }
}

// ---- options -----------------------------------------------------------------------------------------------------------------------
struct Option {
  const char *file;
  unsigned action, model;
  const char *label;
  bool on;
};
// The files and ids of earlier versions stay (an update keeps what was on; loadOptions converts the old menu).
enum {
  OPT_FS,
  OPT_KNOB,
  OPT_PAD,
  OPT_TAP,
  OPT_TWO,
  OPT_ZOOM,
  OPT_HUD,
  OPT_FILL,
  OPT_BLINK,
  OPT_HUDDBG,
  OPT_NEXT,   // 1.5.4 (ghackt issue #44)
  OPT_LANES,  // 1.5.4 (ghackt issue #44)
  OPT_N
};
Option g_options[OPT_N] = {
  { "fullscreen", 5, 12, "Full-screen CarPlay", false },
  { "remap_knob", 6, 17, "Enable knob tilts", false },
  { "remap_touchpad", 7, 18, "Enable touchpad", false },
  { "tap_click", 46, 47, "Tap touchpad as click", false },
  { "two_finger", 30, 32, "Two fingers tap to back", false },
  { "knob_zoom", 61, 62, "Enable rotation as zoom", false },
  { "hud_guidance", 8, 19, "CarPlay directions in the HUD", false },
  { "hud_fill", 84, 85, "Fill toward the turn", false },
  { "hud_blink", 88, 89, "Blink near the turn", false },
  { "hud_debug", 108, 109, "HUD debug log", false },      // hud.h checks the file every 5 s: in the HMI and in mm-ipod (HUD-only)
  { "hud_next", 151, 152, "Show the next turn", false },  // hud.h composeStreet, read when the HUD starts
  { "hud_lanes_large", 155, 156, "Large lane arrows", false },  // hudshapes.h laneGeom, read when the HUD starts
};
const unsigned kActRestart = 9;
bool g_media, g_padTilts;  // test switches media_gestures, touchpad_tilts

// "Touchpad sensitivity": radio buttons for the touchpad's size in Connectivity's carplay.ini (touchpad_mm, iniwide.h kConnPad); the
// iPhone moves further per slide on a bigger pad (car 2026-11-12: 50 and 100 mm slow, 250 mm good).
struct Level {
  unsigned action, model;
  u32 mm;
  const char *label;
};
const Level kSens[3] = { { 52, 55, 100, "Low" }, { 53, 56, 175, "Medium" }, { 54, 57, 250, "High" } };  // High = the car's 250
const char *const kPadMm = "/var/opt/hmi/data/rw/carplaymenu/touchpad_mm";
u32 flagNum(const char *path, u32 def, u32 lo, u32 hi);
u32 padMm() {
  return flagNum(kPadMm, 250, 10, 1000);
}
int sensLevel(u32 mm) {
  return mm < 138 ? 0 : mm < 213 ? 1 : 2;
}  // a hand-written value shows as the nearest level

// "HUD effects > Effect colour": radio buttons for hud_colour, the fill / blink colour index (hud.h); F54 palette at night
// (hud_probe.sh colours, 2026-11-13): 5 orange, 3 grey, 4 white (the route's own colour)
struct Colour {
  unsigned action, model;
  u32 index;
  const char *label;
  int pad;
};
const Colour kColours[3] = { { 96, 99, 5, "Orange", 0 }, { 97, 100, 3, "Grey", 0 }, { 98, 101, 4, "White", 0 } };
const char *const kHudColour = "/var/opt/hmi/data/rw/carplaymenu/hud_colour";
int colourLevel() {
  u32 c = flagNum(kHudColour, 5, 0, 31);
  for (int k = 0; k < 3; k++)
    if (kColours[k].index == c)
      return k;
  return -1;
}

// "Car and HUD type" (1.4.0; in the main menu since 1.4.2): radio buttons for hud_car, which hud.h reads when it starts (readCar). The words and
// what each sets are in hud.h; Automatic keeps the detection.
struct CarType {
  unsigned action, model;
  const char *word, *label;
};
// 1.5.0 (issue #1, BMW F06 with a 6WB and a windscreen HUD: "HUD only or 6WB only?"): "BMW 6WB, HUD only" draws on 82/02 alone.
// MINI + HUD (mini_hud): 1.5.3, ghackt/Carplay-advanced-installer issue #45; 1.5.8: its ids come after the menu's last (159-162,
// text 36), as upstream's 1.5.0 gave 147-150 and text 33 to "BMW 6WB, HUD only".
const int kCarN = 7;
// clang-format off
const CarType kCars[kCarN] = { { 124, 129, "auto", "Automatic" },
                               { 125, 130, "6wa", "BMW 6WA cluster" },
                               { 126, 131, "6wb", "BMW 6WB cluster" },
                               { 127, 132, "6wb_hud", "BMW 6WB cluster + HUD" },
                               { 147, 148, "hud_only", "BMW 6WB, HUD only" },
                               { 128, 133, "mini", "MINI" },
                               { 159, 160, "mini_hud", "MINI + HUD" } };
// clang-format on
const char *const kHudCar = "/var/opt/hmi/data/rw/carplaymenu/hud_car";
// the radio button for the word in hud_car (no file or a word it does not know: Automatic)
int carLevel() {
  char w[16] = { 0 };
  int fd = open(kHudCar, 0);
  if (fd < 0)
    return 0;
  long n = read(fd, w, sizeof w - 1);
  close(fd);
  if (n < 0)
    n = 0;
  w[n] = 0;
  for (long i = 0; i < n; i++) {
    if (w[i] >= 'A' && w[i] <= 'Z')
      w[i] = (char)(w[i] - 'A' + 'a');
    if (w[i] == '-')
      w[i] = '_';
    if (w[i] == '\n' || w[i] == '\r' || w[i] == ' ')
      w[i] = 0;
  }
  for (int k = kCarN - 1; k > 0; k--) {
    const char *a = w, *b = kCars[k].word;
    while (*b && *a == *b)
      a++, b++;
    if (!*b && !*a)
      return k;
  }
  return 0;
}

void optPath(int i, char *buf, unsigned cap) {
  snprintf(buf, cap, "%s/%s", kCfgDir, g_options[i].file);
}
void loadOptions() {
  char p[128];
  for (int i = 0; i < OPT_N; i++) {
    optPath(i, p, sizeof p);
    g_options[i].on = flagGet(p);
  }
  // v1.7.6 (the driver: "not for iDrive 6"): both rows are gone from the menu. Full screen: off for good (boot.sh takes its file and
  // links away). The directions: on for good, NEXTHUD's own switch (nexthud_off) stays: without this file mm-ipod runs without
  // librghook.so and the iPhone sends no route at all.
  g_options[OPT_FS].on = false;
  if (!g_options[OPT_HUD].on) {
    g_options[OPT_HUD].on = true;
    optPath(OPT_HUD, p, sizeof p);
    mkdir(kCfgDir, 0777);
    flagSet(p, true);
    logLine("CarPlayMenu: hud_guidance was off: on (v1.7.6: its row is gone; NEXTHUD on / off is in the NEXTHUD page)");
  }
  snprintf(p, sizeof p, "%s/media_gestures", kCfgDir);
  g_media = flagGet(p);
  snprintf(p, sizeof p, "%s/touchpad_tilts", kCfgDir);
  g_padTilts = flagGet(p);
  // The menu of 2026-11-12 ("iDrive control"): every touchpad gesture needs "Enable touchpad", and a tap selects only with "Tap
  // touchpad as click". Switches from the menu before that keep doing what they did: once, on the first start with this plugin.
  snprintf(p, sizeof p, "%s/menu_v2", kCfgDir);
  if (!flagGet(p)) {
    mkdir(kCfgDir, 0777);
    char q[128];
    if ((g_options[OPT_TWO].on || g_media) && !g_options[OPT_PAD].on) {
      g_options[OPT_PAD].on = true;
      optPath(OPT_PAD, q, sizeof q);
      flagSet(q, true);
    }
    if (g_options[OPT_PAD].on) {
      g_options[OPT_TAP].on = true;
      optPath(OPT_TAP, q, sizeof q);
      flagSet(q, true);
    }
    flagSet(p, true);
    logLine("CarPlayMenu: switches of the old menu carried over (Enable touchpad / Tap touchpad as click)");
  }
  unlink(kRestart);
}

// ---- code patches in HmiMain3D ----------------------------------------------------------------------------------------------------
// The executable's text cannot be made writable: the page is replaced by a private anonymous copy.
// The words are written into the temporary copy before the swap, so the page is without code only during the mmap+memcpy.
struct Word {
  u32 addr, orig, neu;
};
// kTilt006 / kTilt1703 / kTilt1607 / kTilt1811 / kTilt1903 / kTilt1807 / kTilt1803i: generated by build.sh from src/tilt_*.json
#include "out/tilt.inc"
// "Full-screen CarPlay" without the CARPLAY_FULLSCREEN coding. With it, variant 0x9C71 is set and CCarPlayActivity keeps it at +0x108
// (in the constructors, 0x43cd5c / 0x43ce68); with the flag it hides the side panel and sets IsCarPlayFullscreen in state 74001, which
// the MINI layout of fullscreenOn() uses for the 1180 px slot (the BMW common layout: the whole screen). The constructors run before
// the plugin loads, so the reads of the flag are what is forced "on": the six ldrb [rN, #0x108] in CCarPlayActivity and the variant
// query at 0x43c0c0 (blx -> mov r0, #1).
// clang-format off
const Word kFsCode[] = {
  { 0x43bbe0, 0xe5d00108, 0xe3a00001 },  // ldrb r0, [r0, #0x108] -> mov r0, #1
  { 0x43bbfc, 0xe5d00108, 0xe3a00001 },
  { 0x43c9ec, 0xe5d43108, 0xe3a03001 },  // ldrb r3, [r4, #0x108] -> mov r3, #1
  { 0x43d1f0, 0xe5d43108, 0xe3a03001 },
  { 0x43e4d0, 0xe5d43108, 0xe3a03001 },
  { 0x43e974, 0xe5d43108, 0xe3a03001 },
  { 0x43c0c0, 0xe12fff33, 0xe3a00001 },  // isVariantSet(0x9C71): blx r3 -> mov r0, #1
};
// The same seven places in ID5_1903-490-1837J Build 41 (issue #10): the getters, the reads in CCarPlayActivity and the variant query
// (movw r1, #0x9c71 before it). The fifth read is ldrb r3, [r5, #0x108] (the activity in r5, 006: r4), which is why the installer's
// scan (window f5) does not find the flag code in this build; mapped by hand from the stock file (sha256 027cf939...).
const Word kFsCode1903[] = {
  { 0x44d0dc, 0xe5d00108, 0xe3a00001 },  // ldrb r0, [r0, #0x108] -> mov r0, #1
  { 0x44d0f8, 0xe5d00108, 0xe3a00001 },
  { 0x44defc, 0xe5d43108, 0xe3a03001 },  // ldrb r3, [r4, #0x108] -> mov r3, #1
  { 0x44e770, 0xe5d43108, 0xe3a03001 },
  { 0x44fa40, 0xe5d53108, 0xe3a03001 },  // ldrb r3, [r5, #0x108] -> mov r3, #1
  { 0x44fee8, 0xe5d43108, 0xe3a03001 },
  { 0x44d5d0, 0xe12fff33, 0xe3a00001 },  // isVariantSet(0x9C71): blx r3 -> mov r0, #1
};
// The same seven places in ID5_1807-490-1809H Build 29 (BMW F11 retrofit, ghackt/Carplay-advanced-installer issue #2): 006_017_006's
// code moved by 0x2f28 (the last two reads by 0x2f40), all found by the installer's scan (f1..f7) and checked against the stock file
// (sha256 5e74cde5...); the variant query follows movw r1, #0x9c71 as in 006.
const Word kFsCode1807[] = {
  { 0x43eb08, 0xe5d00108, 0xe3a00001 },  // ldrb r0, [r0, #0x108] -> mov r0, #1
  { 0x43eb24, 0xe5d00108, 0xe3a00001 },
  { 0x43f914, 0xe5d43108, 0xe3a03001 },  // ldrb r3, [r4, #0x108] -> mov r3, #1
  { 0x440118, 0xe5d43108, 0xe3a03001 },
  { 0x441410, 0xe5d43108, 0xe3a03001 },
  { 0x4418b4, 0xe5d43108, 0xe3a03001 },
  { 0x43efe8, 0xe12fff33, 0xe3a00001 },  // isVariantSet(0x9C71): blx r3 -> mov r0, #1
};
// The same seven places in ID5_1803-510-1749I Build 66 (BMW F30 335d, issue #22): the installer's HMI scan of the car's own
// HmiMain3D (sha256 084d0d32..., scan 2d921287...), with which the full install ran in that car (full screen, tilts, touchpad).
const Word kFsCode1803i[] = {
  { 0x43bc38, 0xe5d00108, 0xe3a00001 },  // ldrb r0, [r0, #0x108] -> mov r0, #1
  { 0x43bc54, 0xe5d00108, 0xe3a00001 },
  { 0x43ca44, 0xe5d43108, 0xe3a03001 },  // ldrb r3, [r4, #0x108] -> mov r3, #1
  { 0x43d248, 0xe5d43108, 0xe3a03001 },
  { 0x43e528, 0xe5d43108, 0xe3a03001 },
  { 0x43e9cc, 0xe5d43108, 0xe3a03001 },
  { 0x43c118, 0xe12fff33, 0xe3a00001 },  // isVariantSet(0x9C71): blx r3 -> mov r0, #1
};
// clang-format on

// ID5_1811-490-1827D Build 34: the CARPLAY_FULLSCREEN flag reads, forced on (read from the car; same six ldrb + the variant query).
// clang-format off
const Word kFsCode1811[] = {
  { 0x4427d8, 0xe5d00108, 0xe3a00001 },  // ldrb r0, [r0, #0x108] -> mov r0, #1
  { 0x4427f4, 0xe5d00108, 0xe3a00001 },
  { 0x4435e4, 0xe5d43108, 0xe3a03001 },  // ldrb r3, [r4, #0x108] -> mov r3, #1
  { 0x443de8, 0xe5d43108, 0xe3a03001 },
  { 0x4450e0, 0xe5d43108, 0xe3a03001 },
  { 0x445584, 0xe5d43108, 0xe3a03001 },
  { 0x442cb8, 0xe12fff33, 0xe3a00001 },  // isVariantSet(0x9C71): blx r3 -> mov r0, #1
};
// clang-format on

// ---- HMI builds ---------------------------------------------------------------------------------------------------------------------
// Addresses and offsets that depend on HmiMain3D. The build is chosen from version.txt; every word is still checked before it is written.
//   006_017_006  ID5_1803-510-1749MA Build 71
//   1703         ID5_1703-490-1650ZD Build 139 (NBTevo_M17345I, read from a car), mapped by matching functions with 006_017_006.
//                CCarPlayActivity::handleTouchInput 0x8f55cc and handleControllerInput 0x8f5e94 have the same code; CTouchData has one
//                more field before the finger list (list at +8/+0xc, origin at +0x1c, time at +0x18, each field 4 bytes later).
//                The CARPLAY_FULLSCREEN flag does not exist in this build's CCarPlayActivity (the getters return constants): "Full-screen
//                CarPlay" only changes the size, the layout's slot and side panel (names in strings; MINI pbw::patchFixed, BMW
//                pbw::patchCommon1703) and carplay.ini; no HMI word is written.
//   1607         ID5_1607-490-1610T Build 153 (NBTevo_ID5_1607_Release, BMW F20, read from a car; issue #8), mapped from 1703.
//                handleTouchInput 0x8b4d24 is restructured (each finger copied into the activity's own lists at +0xb8 / +0xc4 before
//                the send), but takes the same CTouchData (list +8/+0xc, origin +0x1c, 10-byte fingers) and has the same entry.
//                handleControllerInput 0x8b568c is 1703's code; the proxies of *(activity + 0xb0) sit 0xfc lower (controller +0x4d64,
//                playback +0x51b4, touchpad +0x4dd0, touchscreen +0x4e3c); the two send functions (0x1ec2a24 controller, 0x1ec2984
//                playback) are 0xa0 apart as in 1703 and serialise the same fields. No CARPLAY_FULLSCREEN flag. Its common layout
//                (202 KB) names everything by index (no LT_State_CarPlay string): pbw::patchCommon1607 widens the CarPlay state
//                (index 21238) as patchCommon1703 does (pbwBmw 3; tested in a BMW F20, 1.2.12), carplay.ini to 1440 / 1280. Its MINI
//                layout (17 KB) has no such state: a MINI of this build keeps the option off (pbw 0).
//   1903         ID5_1903-490-1837J Build 41 (NBTevo_ID5_1903_Release, head unit NBTevo_Q18491I; BMW F25 X3 issue #9, BMW F36 issue #10).
//                Found by the installer's scan and checked by hand against the stock HmiMain3D (sha256 027cf939...): handleTouchInput
//                0x44d53c and handleControllerInput 0x44e644 are 006's code (CTouchData +4/+8, origin +0x18), the proxies are 006's
//                (+0x4e60, +0x52b0), the send functions 0x2137d88 / 0x2137ce8; the controller send keeps "pressed" in r7 (tilt_1903.json).
//                It has 006's CARPLAY_FULLSCREEN flag (+0x108, kFsCode1903). Its common layout names its operands with strings (as
//                1703) but is already keyed on IsCarPlayFullscreen like 006's (pbw::hasFullscreenNamed): the flag is all it takes.
//   1807         ID5_1807-490-1809H Build 29 (NBTevo_ID5_1807_Release; BMW F11 NBT Evo retrofit, 6WB cluster with HUD;
//                ghackt/Carplay-advanced-installer issue #2). The installer's scan finds every place; checked by hand against the stock
//                HmiMain3D (sha256 5e74cde5...): handleTouchInput 0x43ef54 and handleControllerInput are 006_017_006's code moved by
//                0x2f28 (CTouchData +4/+8, time +0x14, origin +0x18; proxies +0x4e60 / +0x52b0), the send functions 0x1fd9fe4 /
//                0x1fd9f44 (0xa0 apart, the hook prologue push {r4-r8,fp,lr}; add fp,sp,#0x18 checked); "pressed" in r7 as in 1903
//                (tilt_1807.json). 006's CARPLAY_FULLSCREEN flag (+0x108, kFsCode1807). Its layouts and carplay.ini were not seen:
//                pbw 1 / pbwBmw 1 as 006 (the layout is checked, nothing written if it is not keyed on IsCarPlayFullscreen), ini 1
//                (iniwide.h only rewrites the narrow 900_540 / 800_480 sections and writes nothing if they are not there).
//   1803i        ID5_1803-510-1749I Build 66 (NBTevo_N18032I, 006_016_002; BMW F30 335d, issue #22): the installer's HMI scan of the car's
//                own HmiMain3D (sha256 084d0d32...), every value as the scan found it and as the full install ran in the car (full screen,
//                knob tilts, touchpad, onInit OK): 006_017_006's code ("pressed" in r8, CTouchData +4/+8, time +0x14, origin +0x18,
//                proxies +0x4e60 / +0x52b0) at its own addresses, its CARPLAY_FULLSCREEN flag (kFsCode1803i).
struct Build {
  const char *id, *tag;
  u32 touchFn, ctlSetFn, ctlProxy, playFn, playObj;  // see the touchpad hook below
  u32 tdFirst, tdEnd, tdTime, tdOrigin;  // CTouchData: finger list [first, end), time (ms), origin (1 screen, 2/3 touchpad)
  const Word *tilt;
  u32 tiltN;
  const Word *fs;
  u32 fsN;     // CARPLAY_FULLSCREEN flag reads forced on (0 = no flag)
  u32 pbw;     // MINI layout: 1 = pbw::patch (006, IsCarPlayFullscreen ?), 2 = pbw::patchFixed
  u32 pbwBmw;  // common layout (BMW): 1 = already "IsCarPlayFullscreen ? screenW" (pbw::hasFullscreen006 / hasFullscreenNamed,
               // nothing written),
               // 2 = pbw::patchCommon1703, 3 = pbw::patchCommon1607 (names as indices)
  u32 ini;     // 1 = carplay.ini full width too (iniwide.h: 1184 on the MINI, 1440 / 1280 on a BMW); 0 = layout only
};
// clang-format off
const Build kBuilds[] = {
  { "ID5_1803-510-1749MA Build 71", "006_017_006",
    /* touchFn, ctlSetFn, ctlProxy, playFn, playObj */ 0x43c02c, 0x1fd0d8c, 0x4e60, 0x1fd0cec, 0x52b0,
    /* tdFirst, tdEnd, tdTime, tdOrigin */             4, 8, 0x14, 0x18,
    /* tilt */ kTilt006, sizeof kTilt006 / sizeof kTilt006[0],
    /* fs */   kFsCode, sizeof kFsCode / sizeof kFsCode[0],
    /* pbw, pbwBmw, ini */ 1, 1, 1 },
  { "ID5_1703-490-1650ZD Build 139", "1703-490 Build 139",
    /* touchFn, ctlSetFn, ctlProxy, playFn, playObj */ 0x8f55cc, 0x20d9e50, 0x4e60, 0x20d9db0, 0x52b0,
    /* tdFirst, tdEnd, tdTime, tdOrigin */             8, 0xc, 0x18, 0x1c,
    /* tilt */ kTilt1703, sizeof kTilt1703 / sizeof kTilt1703[0],
    /* fs */   0, 0,                      // no CARPLAY_FULLSCREEN flag in this build
    /* pbw, pbwBmw, ini */ 2, 2, 1 },     // ini 1: the iPhone renders 1184 wide in the car (2026-11-12); 1180 kept it at "connecting"
  { "ID5_1811-490-1827D Build 34", "1811-490",
    /* touchFn, ctlSetFn, ctlProxy, playFn, playObj */ 0x442c24, 0x1fec17c, 0x4e60, 0x1fec0dc, 0x52b0,
    /* tdFirst, tdEnd, tdTime, tdOrigin */             4, 8, 0x14, 0x18,   // CTouchData like 006; pressed reg r7 (handled in tilt words)
    /* tilt */ kTilt1811, sizeof kTilt1811 / sizeof kTilt1811[0],
    /* fs */   kFsCode1811, sizeof kFsCode1811 / sizeof kFsCode1811[0],
    /* pbw, pbwBmw, ini */ 1, 1, 1 },
  { "ID5_1607-490-1610T Build 153", "1607-490 Build 153",
    /* touchFn, ctlSetFn, ctlProxy, playFn, playObj */ 0x8b4d24, 0x1ec2a24, 0x4d64, 0x1ec2984, 0x51b4,
    /* tdFirst, tdEnd, tdTime, tdOrigin */             8, 0xc, 0x18, 0x1c,
    /* tilt */ kTilt1607, sizeof kTilt1607 / sizeof kTilt1607[0],
    /* fs */   0, 0,                      // no CARPLAY_FULLSCREEN flag in this build
    /* pbw, pbwBmw, ini */ 0, 3, 1 },     // common layout by index (patchCommon1607); the MINI layout has no CarPlay state
  { "ID5_1903-490-1837J Build 41", "1903-490 Build 41",
    /* touchFn, ctlSetFn, ctlProxy, playFn, playObj */ 0x44d53c, 0x2137d88, 0x4e60, 0x2137ce8, 0x52b0,
    /* tdFirst, tdEnd, tdTime, tdOrigin */             4, 8, 0x14, 0x18,
    /* tilt */ kTilt1903, sizeof kTilt1903 / sizeof kTilt1903[0],
    /* fs */   kFsCode1903, sizeof kFsCode1903 / sizeof kFsCode1903[0],
    /* pbw, pbwBmw, ini */ 1, 1, 0 },     // common layout keyed on IsCarPlayFullscreen (checked, nothing written); MINI: not seen;
                                          // ini 0: its carplay.ini is already 1440 / 1280 wide in every section (as 007's)
  { "ID5_1807-490-1809H Build 29", "1807-490 Build 29",
    /* touchFn, ctlSetFn, ctlProxy, playFn, playObj */ 0x43ef54, 0x1fd9fe4, 0x4e60, 0x1fd9f44, 0x52b0,
    /* tdFirst, tdEnd, tdTime, tdOrigin */             4, 8, 0x14, 0x18,
    /* tilt */ kTilt1807, sizeof kTilt1807 / sizeof kTilt1807[0],
    /* fs */   kFsCode1807, sizeof kFsCode1807 / sizeof kFsCode1807[0],
    /* pbw, pbwBmw, ini */ 1, 1, 1 },     // as 006_017_006, whose code it is
  { "ID5_1803-510-1749I Build 66", "1803-510 Build 66",
    /* touchFn, ctlSetFn, ctlProxy, playFn, playObj */ 0x43c084, 0x1fd081c, 0x4e60, 0x1fd077c, 0x52b0,
    /* tdFirst, tdEnd, tdTime, tdOrigin */             4, 8, 0x14, 0x18,
    /* tilt */ kTilt1803i, sizeof kTilt1803i / sizeof kTilt1803i[0],
    /* fs */   kFsCode1803i, sizeof kFsCode1803i / sizeof kFsCode1803i[0],
    /* pbw, pbwBmw, ini */ 1, 1, 1 },     // the scan's values, as the car ran them (issue #22)
};
// clang-format on
const Build *g_build;  // 0 = unknown build: menu only, nothing is written into the HMI

const char *const kVersion = "/opt/hmi/ID5/data/ro/version.txt";
bool contains(const char *s, const char *w) {
  for (; *s; s++) {
    int k = 0;
    while (w[k] && s[k] == w[k])
      k++;
    if (!w[k])
      return true;
  }
  return false;
}
// build.tab: the installer's scan of an HMI build that is not in kBuilds (hmi_scan in carplay-advanced.sh, from HmiMain3D itself).
// It is used only when its first line ("hmi <version line>") is the running HMI's version line; every word is still compared with
// its expected original before it is written (patchWords), so a wrong scan changes nothing. Lines: "<name> <hex>" for the Build
// values, "tilt|fs <addr> <orig> <new>" for the patch words, "#" comments.
const char *const kBuildTab = "/var/opt/hmi/data/rw/Plugins/CarPlayMenu/build.tab";
Build g_tab;
Word g_tabTilt[40], g_tabFs[16];
char g_tabText[4096];

const char *hexWord(const char *p, u32 *out) {
  while (*p == ' ')
    p++;
  u32 n = 0;
  int k = 0;
  for (;; p++, k++) {
    int d = *p >= '0' && *p <= '9' ? *p - '0' : *p >= 'a' && *p <= 'f' ? *p - 'a' + 10 : -1;
    if (d < 0)
      break;
    n = n * 16 + (u32)d;
  }
  *out = n;
  return k ? p : 0;
}
u32 strLen(const char *s) {
  u32 n = 0;
  while (s[n])
    n++;
  return n;
}
bool startsWith(const char *s, const char *w) {
  while (*w)
    if (*s++ != *w++)
      return false;
  return true;
}
bool loadBuildTab(const char *version) {
  int fd = open(kBuildTab, 0);
  if (fd < 0)
    return false;
  long n = read(fd, g_tabText, sizeof g_tabText - 1);
  close(fd);
  if (n <= 0)
    return false;
  g_tabText[n] = 0;
  static const char *const kNames[] = { "touchFn",  "ctlSetFn", "ctlProxy", "playFn", "playObj", "tdFirst",
                                        "tdEnd",    "tdTime",   "tdOrigin", "pbw",    "pbwBmw",  "ini" };
  u32 *const fields[] = { &g_tab.touchFn, &g_tab.ctlSetFn, &g_tab.ctlProxy, &g_tab.playFn, &g_tab.playObj, &g_tab.tdFirst,
                          &g_tab.tdEnd,   &g_tab.tdTime,   &g_tab.tdOrigin, &g_tab.pbw,    &g_tab.pbwBmw,  &g_tab.ini };
  u32 seen = 0, nt = 0, nf = 0;
  bool hmiOk = false, bad = false;
  for (char *l = g_tabText; *l && !bad;) {
    char *e = l;
    while (*e && *e != '\n')
      e++;
    char *next = *e ? e + 1 : e;
    *e = 0;
    if (startsWith(l, "hmi ")) {
      const char *a = l + 4, *b = version;
      while (*a && *a == *b)
        a++, b++;
      hmiOk = !*a && !*b;
    } else if (startsWith(l, "tilt ") || startsWith(l, "fs ")) {
      bool tilt = l[0] == 't';
      Word w;
      const char *p = hexWord(l + (tilt ? 5 : 3), &w.addr);
      p = p ? hexWord(p, &w.orig) : 0;
      p = p ? hexWord(p, &w.neu) : 0;
      if (!p || (tilt ? nt >= sizeof g_tabTilt / sizeof g_tabTilt[0] : nf >= sizeof g_tabFs / sizeof g_tabFs[0]))
        bad = true;
      else if (tilt)
        g_tabTilt[nt++] = w;
      else
        g_tabFs[nf++] = w;
    } else if (*l && *l != '#') {
      u32 i = 0;
      while (i < sizeof kNames / sizeof kNames[0] && !(startsWith(l, kNames[i]) && l[strLen(kNames[i])] == ' '))
        i++;
      if (i == sizeof kNames / sizeof kNames[0] || !hexWord(l + strLen(kNames[i]), fields[i]))
        bad = true;
      else
        seen |= 1u << i;
    }
    l = next;
  }
  char b[240];
  if (bad || !hmiOk || seen != (1u << (sizeof kNames / sizeof kNames[0])) - 1) {
    snprintf(b, sizeof b, "CarPlayMenu: build.tab not used (%s)", bad ? "unreadable line" : !hmiOk ? "for another HMI build" : "values missing");
    logLine(b);
    return false;
  }
  g_tab.id = version;
  g_tab.tag = "scanned (build.tab)";
  g_tab.tilt = nt ? g_tabTilt : 0;
  g_tab.tiltN = nt;
  g_tab.fs = nf ? g_tabFs : 0;
  g_tab.fsN = nf;
  return true;
}

void detectBuild() {
  static char v[160];   // g_tab.id points here when build.tab is used
  int fd = open(kVersion, 0);
  long n = fd >= 0 ? read(fd, v, sizeof v - 1) : -1;
  if (fd >= 0)
    close(fd);
  if (n < 0)
    n = 0;
  v[n] = 0;
  for (long i = 0; i < n; i++)
    if (v[i] == '\n' || v[i] == '\r') {
      v[i] = 0;
      break;
    }
  g_build = 0;
  for (u32 i = 0; i < sizeof kBuilds / sizeof kBuilds[0]; i++)
    if (contains(v, kBuilds[i].id))
      g_build = &kBuilds[i];
  if (!g_build && loadBuildTab(v))
    g_build = &g_tab;
  char b[240];
  if (g_build)
    snprintf(b, sizeof b, "CarPlayMenu: HMI build %s (%s)", g_build->tag, v);
  else
    snprintf(b, sizeof b, "CarPlayMenu: HMI build '%s' unknown: menu only, nothing is patched", v);
  logLine(b);
}

#define PROT_RW              0x300
#define PROT_RWX             0x700
#define MAP_PRIV_ANON        0x80002
#define MAP_PRIV_ANON_FIXED  0x80012
#define MS_INVALIDATE_ICACHE 0x10

bool writePage(u32 pg, const Word *w, u32 n) {
  u8 *tmp = (u8 *)mmap(0, 0x1000, PROT_RW, MAP_PRIV_ANON, -1, 0);
  if ((long)tmp == -1) {
    logLine("CarPlayMenu: patch: mmap tmp failed");
    return false;
  }
  memcpy(tmp, (void *)pg, 0x1000);
  for (u32 i = 0; i < n; i++)
    if ((w[i].addr & ~0xfffu) == pg)
      *(u32 *)(tmp + (w[i].addr & 0xfff)) = w[i].neu;
  void *r = mmap((void *)pg, 0x1000, PROT_RWX, MAP_PRIV_ANON_FIXED, -1, 0);
  if ((long)r == -1) {
    munmap(tmp, 0x1000);
    logLine("CarPlayMenu: patch: mmap fixed failed");
    return false;
  }
  memcpy((void *)pg, tmp, 0x1000);
  munmap(tmp, 0x1000);
  msync((void *)pg, 0x1000, MS_INVALIDATE_ICACHE);
  return true;
}
// Checks all originals (a word that already has the new value counts as done); nothing is written if any differs.
bool patchWords(const char *name, const Word *w, u32 n) {
  char b[160];
  for (u32 i = 0; i < n; i++) {
    u32 cur = *(volatile u32 *)w[i].addr;
    if (cur != w[i].orig && cur != w[i].neu) {
      snprintf(b, sizeof b, "CarPlayMenu: %s: word at %x is %x, expected %x: other HMI build, nothing written", name, w[i].addr,
               cur, w[i].orig);
      logLine(b);
      return false;
    }
  }
  u32 done[16];
  u32 nd = 0;
  for (u32 i = 0; i < n; i++) {
    u32 pg = w[i].addr & ~0xfffu, k = 0;
    while (k < nd && done[k] != pg)
      k++;
    if (k < nd)
      continue;
    if (nd == 16 || !writePage(pg, w, n))
      return false;
    done[nd++] = pg;
  }
  snprintf(b, sizeof b, "CarPlayMenu: %s: %u words written", name, n);
  logLine(b);
  return true;
}

// ---- controller touchpad ("Enable touchpad" and its options) --------------------------------------------------------------------
// CCarPlayActivity::handleTouchInput (0x43c02c) gets the CTouchData of the controller's touchpad (origin 2/3) and sends it to CarPlay as
// CarPlayTouchPadInput. With "Enable touchpad" (OPT_PAD) the hook decides per gesture (from the first finger down to the last one up)
// what goes to CarPlay:
//   * one finger goes on to CarPlay's touchpad (declared in Connectivity's carplay.ini, iniwide.h); with the test switch touchpad_tilts it
//     scrolls instead: every kStep of slide from the anchor is a tilt in the dominant direction, already while moving, and the anchor
//     moves along. The tilt goes out through the same send handleControllerInput uses (CAuxIn_CarPlayControllerInput,
//     0x1fd0d8c: proxy, rotation, press, back, up, down, left, right, voice).
//   * "Tap touchpad as click" (OPT_TAP): a short one-finger tap = press (CarPlay's touchpad has no select).
//   * "Two fingers" (OPT_TWO): two-finger slides (their centre) = tilts, a short two-finger tap = back.
//   * test switch media_gestures (without "Two fingers"): two fingers up/down change the volume every kVolStep while sliding
//     (AudioMaster VolumeActual over MOST, hud.h); right/left, once per gesture, next/previous track (the
//     CAuxIn_iAP2PlaybackControl request to the iPhone that the HMI uses for the steering wheel's track buttons).
// Two fingers only become a slide if the centre moves more than the distance between them changes; otherwise it is a pinch and goes to
// CarPlay as a two-finger touchpad (original code + libcppinch.so in Connectivity; in the car the controller does not report the second
// finger's position, so this does not happen). Screen touches (origin 1) and the touchpad without "Enable touchpad" go to the original code.
// Per build (Build): touchFn = CCarPlayActivity::handleTouchInput(this, CTouchData**); ctlSetFn = CPxyAuxiliaryInput::
// CAuxIn_CarPlayControllerInput "Set", at *(activity + 0xb0) + ctlProxy (as in handleControllerInput); playFn =
// CAuxIn_iAP2PlaybackControl "StartResult"(u8 code), at *(activity + 0xb0) + playObj (CDevExternalDevicesSkipDevice: +0x52b0).
const int kStep = 64;     // slide per tilt, of 0..511
const int kVolStep = 40;  // vertical two-finger slide per volume step
const int kTrack = 90;    // horizontal two-finger slide to change track
const int kDecide = 24;   // movement before deciding between slide and pinch
const u32 kTapMs = 350;   // tap: shorter than this and without moving kDecide

typedef void (*TouchFn)(void *, void **);
typedef void (*CtlSetFn)(void *, u32 rot, u32 press, u32 back, u32 up, u32 down, u32 left, u32 right, u32 voice);
typedef int (*PlayFn)(void *, u32 code);
TouchFn g_touchOrig;
bool g_touchHooked;

struct Finger {
  bool on;
  int x0, y0, x, y;
};
Finger g_fingers[2];
enum Mode {
  M_NONE,
  M_ONE,
  M_UNDECIDED,
  M_PINCH,
  M_ARROWS,
  M_VOLUME,
  M_TRACK,
  M_PASS
};
struct Gesture {
  bool active;
  u32 t0;
  int maxF, first;
  bool moved;
  int travel;
  int ax, ay;
  Mode two;
  bool fwd;
  int dist0;
};  // first: id of the 1st finger
Gesture g_gesture;

void ctlSend(void *act, u32 rot, int dir, u32 on, u32 press = 0, u32 back = 0) {
  void *proxy = (void *)(*(u32 *)((u8 *)act + 0xb0) + g_build->ctlProxy);
  u32 d[4] = { 0, 0, 0, 0 };
  if (dir >= 0)
    d[dir] = on;
  ((CtlSetFn)g_build->ctlSetFn)(proxy, rot, press, back, d[0], d[1], d[2], d[3], 0);
}
void ctlDirection(void *act, int dir) {  // 0 up, 1 down, 2 left, 3 right
  static const char *const nm[4] = { "up", "down", "left", "right" };
  char b[80];
  snprintf(b, sizeof b, "CarPlayMenu: touchpad -> %s", nm[dir]);
  dlogLine(b);
  ctlSend(act, 0, dir, 1);
  ctlSend(act, 0, dir, 0);
}
void ctlButton(void *act, bool back) {
  dlogLine(back ? "CarPlayMenu: touchpad two-finger tap -> back" : "CarPlayMenu: touchpad tap -> select");
  if (back) {
    ctlSend(act, 0, -1, 0, 0, 1);
    ctlSend(act, 0, -1, 0, 0, 0);
  } else {
    ctlSend(act, 0, -1, 0, 1, 0);
    ctlSend(act, 0, -1, 0, 0, 0);
  }
}
void playControl(void *act, bool next) {  // track button: press (0x80 | code) and release (code); 2 next, 3 previous
  void *obj = (void *)(*(u32 *)((u8 *)act + 0xb0) + g_build->playObj);
  u32 c = next ? 2 : 3;
  dlogLine(next ? "CarPlayMenu: media gesture -> next track" : "CarPlayMenu: media gesture -> previous track");
  ((PlayFn)g_build->playFn)(obj, 0x80 | c);
  ((PlayFn)g_build->playFn)(obj, c);
}
void mediaVolume(int steps);  // hud.h: AudioMaster VolumeActual Increment / Decrement
int absInt(int v) {
  return v < 0 ? -v : v;
}
// direction of a slide (dx, dy): 0 up, 1 down, 2 left, 3 right
int dirOf(int dx, int dy) {
  return absInt(dx) > absInt(dy) ? (dx > 0 ? 3 : 2) : (dy > 0 ? 1 : 0);
}

void padWrite(const Finger *f);
// Calls the original code with each finger's state changed: from -> to (0 = all) — "move" becomes "down" in the first send of a gesture
// that starts in the middle, and all become "up" (3) when the gesture stops going to CarPlay.
void origWith(void *self, void **ref, u8 from, u8 to) {
  u8 *td = (u8 *)*ref, *e = *(u8 **)(td + g_build->tdEnd);
  u8 saved[2] = { 0, 0 };
  int k = 0;
  for (u8 *q = *(u8 **)(td + g_build->tdFirst); q && q + 10 <= e && k < 2; q += 10, k++) {
    saved[k] = q[7];
    if (!from || q[7] == from)
      q[7] = to;
  }
  g_touchOrig(self, ref);
  k = 0;
  for (u8 *q = *(u8 **)(td + g_build->tdFirst); q && q + 10 <= e && k < 2; q += 10, k++)
    q[7] = saved[k];
}

// The first event after the hook goes to the log with the start of the CTouchData, to check the build's offsets in a car.
void logTouchHeader(const u8 *td) {
  alignas(8) static bool done;
  if (done || !td)
    return;
  done = true;
  const u32 *w = (const u32 *)td;
  char b[200];
  snprintf(b, sizeof b, "CarPlayMenu: touch data (%s): %x %x %x %x %x %x %x %x", g_build->tag, w[0], w[1], w[2], w[3], w[4], w[5],
           w[6], w[7]);
  logLine(b);
}

// Test switch touch_log: the first 120 touchpad events after the HMI starts go to the log raw (origin, time, entry bytes), to read
// how the car's controller reports one and two fingers.
void logTouchRaw(const u8 *td) {
  static int left = -1;
  if (left < 0) {
    char p[128];
    snprintf(p, sizeof p, "%s/touch_log", kCfgDir);
    left = flagGet(p) ? 120 : 0;
  }
  if (left <= 0 || !td)
    return;
  left--;
  const u8 *f = *(u8 *const *)(td + g_build->tdFirst), *e = *(u8 *const *)(td + g_build->tdEnd);
  long n = (f && e > f) ? (long)(e - f) : 0;
  if (n > 48)
    n = 48;
  char b[200];
  int o = snprintf(b, sizeof b, "CarPlayMenu: touch raw org %u t %u n %ld:", *(const u32 *)(td + g_build->tdOrigin),
                   *(const u32 *)(td + g_build->tdTime), (long)((f && e > f) ? e - f : 0));
  for (long i = 0, k = 0; i < n && o < (int)sizeof b - 4; i++, k = k == 9 ? 0 : k + 1)  // a space before each 10-byte entry
    o += snprintf(b + o, sizeof b - o, "%s%02x", k ? "" : " ", f[i]);
  logLine(b);
}

void touchHook(void *self, void **ref) {
  u8 *td = ref ? (u8 *)*ref : 0;
  logTouchHeader(td);
  logTouchRaw(td);
  u32 origin = td ? *(u32 *)(td + g_build->tdOrigin) : 0;
  bool pad = g_options[OPT_PAD].on, tapClick = g_options[OPT_TAP].on, two = g_options[OPT_TWO].on, media = g_media && !two;
  if (!pad || (origin != 2 && origin != 3)) {
    g_touchOrig(self, ref);
    return;
  }
  u32 now = *(u32 *)(td + g_build->tdTime);  // time of the touch (ms), from the CTouchData
  Gesture &gesture = g_gesture;
  u8 *f = *(u8 **)(td + g_build->tdFirst), *e = *(u8 **)(td + g_build->tdEnd);
  int fingersBefore = g_fingers[0].on + g_fingers[1].on;  // fingers before this event: the last movement may come with the release
  // finger: u16 x, u16 y, u16 z, u8 type, u8 state (1 down, 2 move, 3 up), u8 id. In the car (HMI 1703, touch_log 2026-11-12) the
  // second finger comes without a position: x = y = z = 0xffff and the same id 0 as the first; it counts as finger 2 resting on finger 1
  // (the two-finger slide moves with the first one's point; a pinch cannot be measured).
  for (int k = 0; f && f + 10 <= e; f += 10, k++) {
    u32 id = f[8];
    int x = *(u16 *)f, y = *(u16 *)(f + 2);
    u8 st = f[7];
    bool blind = x == 0xffff && y == 0xffff;
    if (blind) {
      if (k == 0)
        continue;
      id = 1;
      x = g_fingers[0].x;
      y = g_fingers[0].y;
    }
    if (id > 1)
      continue;
    Finger &g = g_fingers[id];
    if (st == 1 || (st == 2 && !g.on)) {
      g.on = true;
      g.x0 = g.x = x;
      g.y0 = g.y = y;
    } else if (st == 2) {
      g.x = x;
      g.y = y;
    } else {
      g.on = false;
      g.x = x;
      g.y = y;
    }
  }
  int fingersDown = g_fingers[0].on + g_fingers[1].on;
  if (fingersDown && !gesture.active) {  // start of the gesture
    gesture.active = true;
    gesture.t0 = now;
    gesture.maxF = 0;
    gesture.moved = false;
    gesture.travel = 0;
    gesture.two = M_NONE;
    gesture.fwd = false;
    gesture.first = g_fingers[0].on ? 0 : 1;
    gesture.ax = g_fingers[gesture.first].x;
    gesture.ay = g_fingers[gesture.first].y;
  }
  bool oneMine = g_padTilts && !two;  // one finger: our tilts (touchpad_tilts); otherwise it goes to CarPlay as touchpad
  if (fingersDown > gesture.maxF) {
    gesture.maxF = fingersDown;
    if (fingersDown == 2) {  // the second finger came: anchor at the centre, starting distance for the pinch
      gesture.ax = (g_fingers[0].x + g_fingers[1].x) / 2;
      gesture.ay = (g_fingers[0].y + g_fingers[1].y) / 2;
      gesture.dist0 = absInt(g_fingers[0].x - g_fingers[1].x) + absInt(g_fingers[0].y - g_fingers[1].y);
      gesture.two = M_UNDECIDED;
      if (gesture.fwd) {
        origWith(self, ref, 0, 3);
        gesture.fwd = false;
      }  // the finger that went to CarPlay leaves; two fingers wait for the decision
    }
  }
  bool lift = fingersDown < fingersBefore;  // the final position of the finger that lifted still counts (an idle HMI merges events)
  if (gesture.maxF == 1 && (fingersDown == 1 || (lift && fingersBefore == 1))) {  // ---- one finger ----
    const Finger &a = g_fingers[gesture.first];
    gesture.travel =
        absInt(a.x - a.x0) + absInt(a.y - a.y0) > gesture.travel ? absInt(a.x - a.x0) + absInt(a.y - a.y0) : gesture.travel;
    if (oneMine) {
      int dx = a.x - gesture.ax, dy = a.y - gesture.ay;
      if (absInt(dx) >= kStep || absInt(dy) >= kStep) {
        ctlDirection(self, dirOf(dx, dy));
        gesture.ax = a.x;
        gesture.ay = a.y;
        gesture.moved = true;
      }
    } else {
      g_touchOrig(self, ref);
      gesture.fwd = fingersDown > 0;
    }
  } else if (gesture.maxF == 2 && (fingersDown == 2 || (lift && fingersBefore == 2))) {  // ---- two fingers ----
    int cx = (g_fingers[0].x + g_fingers[1].x) / 2, cy = (g_fingers[0].y + g_fingers[1].y) / 2, dx = cx - gesture.ax,
        dy = cy - gesture.ay;
    int dd = absInt(g_fingers[0].x - g_fingers[1].x) + absInt(g_fingers[0].y - g_fingers[1].y) - gesture.dist0;
    if (gesture.two == M_UNDECIDED && (absInt(dx) >= kDecide || absInt(dy) >= kDecide || absInt(dd) >= kDecide)) {
      bool slide = absInt(dx) + absInt(dy) > absInt(dd);
      if (!slide)
        gesture.two = M_PINCH;
      else if (two)
        gesture.two = M_ARROWS;
      else if (media)
        gesture.two = absInt(dx) > absInt(dy) ? M_TRACK : M_VOLUME;
      else
        gesture.two = M_PASS;
      gesture.moved = true;
      if (gesture.two == M_PINCH)
        dlogLine("CarPlayMenu: touchpad two fingers -> pinch to CarPlay");
      if (gesture.two == M_PASS)
        dlogLine("CarPlayMenu: touchpad two fingers -> passed to CarPlay");
    }
    if (gesture.two == M_PINCH || gesture.two == M_PASS) {
      if (gesture.fwd)
        g_touchOrig(self, ref);
      else if (!lift) {
        origWith(self, ref, 2, 1);
        gesture.fwd = true;
      }
    } else if (gesture.two == M_ARROWS) {
      if (absInt(dx) >= kStep || absInt(dy) >= kStep) {
        ctlDirection(self, dirOf(dx, dy));
        gesture.ax = cx;
        gesture.ay = cy;
      }
    } else if (gesture.two == M_VOLUME) {
      if (absInt(dy) >= kVolStep) {
        int n = dy / kVolStep;
        mediaVolume(-n);
        gesture.ay += n * kVolStep;
      }  // up (smaller y) = louder
    } else if (gesture.two == M_TRACK) {
      if (absInt(dx) >= kTrack) {
        playControl(self, dx > 0);
        gesture.two = M_NONE;
      }  // once per gesture
    }
  } else if (gesture.fwd)
    g_touchOrig(self, ref);              // a finger leaving a gesture that went to CarPlay
  if (!fingersDown && gesture.active) {  // ---- end of the gesture ----
    gesture.active = false;
    bool tap = !gesture.moved && now - gesture.t0 < kTapMs && gesture.travel < kDecide &&
               (gesture.two == M_UNDECIDED || gesture.two == M_NONE);
    if (tap && gesture.maxF == 2 && two)
      ctlButton(self, true);
    else if (tap && gesture.maxF == 1 && (tapClick || oneMine))
      ctlButton(self, false);  // CarPlay's touchpad has no select (car)
    if (gesture.fwd)
      gesture.fwd = false;
  }
  padWrite(g_fingers);  // both fingers for libcppinch.so (pinch in Connectivity)
}

// ---- knob directions ------------------------------------------------------------------------------------------------------------
// Up/down/left/right never reach the iPhone through the HMI's controller message: Connectivity turns it into a KnobEvent without
// directions (button type, rotation, pressed), and the knob HID has X/Y only with [KnobInput] NudgeSupport (iniwide.h). Found in the car
// (HMI ID5_1703-490) and the same in 006_017_006. So the send function (CAuxIn_CarPlayControllerInput "Set", g_build->ctlSetFn) is hooked:
// every direction there — the controller tilts once the carplay_tilt patch routes them here, and the touchpad gestures (ctlSend) —
// goes to /dev/shmem/carplaymenu-knob, where libcppinch.so in Connectivity turns it into CCarplayServiceMgr::setKnobEvt(..., x, y, 0)
// (src/pinch.c); the HMI's own call goes on with the directions cleared (they came out as "select" otherwise).
const char *const kKnob = "/dev/shmem/carplaymenu-knob";
void knobWrite(int x, int y, u32 released = 0) {  // struct knob in pinch.c; "ms" carries the flag: 1 = the direction x, y let go
  struct {
    u32 magic, seq, ms;
    int x, y;
  } r;
  static u32 seq;
  r.magic = 0x4b4e4231u;
  r.seq = ++seq;
  r.ms = released;
  r.x = x;
  r.y = y;
  int fd = open(kKnob, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  if (fd < 0)
    return;
  long w = write(fd, &r, sizeof r);
  (void)w;
  close(fd);
}
CtlSetFn g_ctlOrig;
bool g_ctlHooked;
// A call without a direction after one is its release: written with the flag, so libcppinch can repeat a held tilt until then (its
// test switch knob_repeat); the direction goes with it, in case the press was overwritten before libcppinch read it (the touchpad
// sends both at once). The test switch ctl_log logs every call (to see what the controller sends while a tilt is held).
bool g_ctlHeld;
int g_ctlX, g_ctlY;
void controllerHook(void *proxy, u32 rot, u32 press, u32 back, u32 up, u32 down, u32 left, u32 right, u32 voice) {
  static int logLeft = -1;
  if (logLeft < 0) {
    char p[128];
    snprintf(p, sizeof p, "%s/ctl_log", kCfgDir);
    logLeft = flagGet(p) ? 200 : 0;
  }
  if (logLeft > 0) {
    logLeft--;
    char b[120];
    snprintf(b, sizeof b, "CarPlayMenu: ctl #%d rot=%d press=%u back=%u up=%u down=%u left=%u right=%u voice=%u", 200 - logLeft,
             (int)rot, press, back, up, down, left, right, voice);
    logLine(b);
  }
  if (up || down || left || right) {
    int x = right ? 1 : left ? -1 : 0, y = down ? 1 : up ? -1 : 0;
    knobWrite(x, y);
    g_ctlHeld = true;
    g_ctlX = x;
    g_ctlY = y;
    char b[64];
    snprintf(b, sizeof b, "CarPlayMenu: knob direction x=%d y=%d", x, y);
    dlogLine(b);
  } else if (g_ctlHeld) {
    knobWrite(g_ctlX, g_ctlY, 1);
    g_ctlHeld = false;
  }
  if (rot || press || back || voice || !(up || down || left || right))  // a direction alone is not passed on
    g_ctlOrig(proxy, rot, press, back, 0, 0, 0, 0, voice);
}
// Entry hook: the first two instructions (push {r4-r8,fp,lr}; add fp,sp,#0x18 in both builds) go to a trampoline.
bool installCtlHook() {
  if (g_ctlHooked)
    return true;
  if (!g_build) {
    logLine("CarPlayMenu: knob: unknown HMI build, not hooked");
    return false;
  }
  u32 fn = g_build->ctlSetFn, *p = (u32 *)fn;
  if (p[0] != 0xe92d49f0 || p[1] != 0xe28db018) {
    logLine("CarPlayMenu: knob: controller send not found (other HMI build), not hooked");
    return false;
  }
  u32 *t = (u32 *)mmap(0, 0x1000, PROT_RWX, MAP_PRIV_ANON, -1, 0);
  if ((long)t == -1) {
    logLine("CarPlayMenu: knob: mmap failed");
    return false;
  }
  t[0] = p[0];
  t[1] = p[1];
  t[2] = 0xe51ff004;
  t[3] = fn + 8;
  msync(t, 0x1000, MS_INVALIDATE_ICACHE);
  g_ctlOrig = (CtlSetFn)(void *)t;
  Word w[2] = { { fn, 0xe92d49f0, 0xe51ff004 }, { fn + 4, 0xe28db018, (u32)(void *)&controllerHook } };
  g_ctlHooked = patchWords("knob directions hook", w, 2);
  return g_ctlHooked;
}

bool installTouchHook() {
  if (g_touchHooked)
    return true;
  if (!g_build) {
    logLine("CarPlayMenu: touchpad: unknown HMI build, not hooked");
    return false;
  }
  const u32 kTouchFn = g_build->touchFn;
  u32 *p = (u32 *)kTouchFn;
  if (p[0] != 0xe92d4ff0 || p[1] != 0xe28db020 || *(u32 *)g_build->ctlSetFn != 0xe92d49f0 ||
      *(u32 *)g_build->playFn != 0xe92d4870) {
    logLine("CarPlayMenu: touchpad: handleTouchInput / controller send not found (other HMI build), not hooked");
    return false;
  }
  u32 *t = (u32 *)mmap(0, 0x1000, PROT_RWX, MAP_PRIV_ANON, -1, 0);  // trampoline: the 2 original instructions and the jump back
  if ((long)t == -1) {
    logLine("CarPlayMenu: touchpad: mmap failed");
    return false;
  }
  t[0] = p[0];
  t[1] = p[1];
  t[2] = 0xe51ff004;
  t[3] = kTouchFn + 8;  // ldr pc,[pc,#-4]
  msync(t, 0x1000, MS_INVALIDATE_ICACHE);
  g_touchOrig = (TouchFn)(void *)t;
  Word w[2] = { { kTouchFn, 0xe92d4ff0, 0xe51ff004 }, { kTouchFn + 4, 0xe28db020, (u32)(void *)&touchHook } };
  g_touchHooked = patchWords("touchpad hook", w, 2);
  return g_touchHooked;
}

}  // namespace
#include "pbwpatch.h"
#include "iniwide.h"
#include "hud.h"
#include "mirror.h"
#include "voice.h"
namespace {

bool touchAny() {
  return g_options[OPT_PAD].on;
}  // the touchpad options act only with "Enable touchpad"
// "Media gestures", volume: the same request as a volume control on MOST, AudioMaster (0x20/00) VolumeActual (0x200) Increment /
// Decrement with the number of steps (u8, like the Increment sends of the HMI's CPxyAudioMaster proxy), through hud.h's MOST client.
void mediaVolume(int steps) {
  if (!steps)
    return;
  char b[80];
  snprintf(b, sizeof b, "CarPlayMenu: media gesture -> volume %s%d", steps > 0 ? "+" : "", steps);
  dlogLine(b);
  if (!hud::volume(steps))
    logLine("CarPlayMenu: media gesture: AudioMaster not reachable on MOST");
}

// The size the iPhone draws comes from Connectivity's carplay.ini (section 750_480 on the MINI, 711_480 with display resolution 1; the same
// file in 006_017_006 and 1703): without changing it, the 750 px video would be stretched over the 1180 slot. A copy with both sections at
// 1184 (Width, PhysicalWidth 194; dstw 1180: the iPhone declines 1180, iniwide.h) is linked over it (ln -sP); Connectivity reads it when
// it starts (restart.sh restarts the CONN_MOCCA package; boot.sh makes the link again). On a BMW the sections are 900_540 (10.25") and
// 800_480 (8.8"), made 1440 x 540 and 1280 x 480: the whole screen, as the common layout's full-width slot.
const char *const kIni = "/opt/conn/data/carplay/carplay.ini";
const char *const kIniFs = "/var/opt/hmi/data/rw/carplaymenu/carplay.ini";
bool fsAvailable();
bool g_fsOk;  // fullscreenOn() put the wide layout in place (or the HMI's own full-width slot is there)
bool brandMini();
bool knobDirs() {
  return g_options[OPT_KNOB].on || touchAny();
}  // the knob directions are used (tilts or touchpad gestures)
bool needConn() {
  return knobDirs() || g_options[OPT_ZOOM].on;
}  // Connectivity with libcppinch.so (directions, rotation as zoom)
// Connectivity's working copy (ini::patchConn): what CarPlay reads, once, when Connectivity starts; boot.sh links the plugin's copy
// before that. The template copy below stays for the case Connectivity writes the working copy anew (coding change).
const char *const kConn = "/var/opt/conn/carplay/carplay.ini";
const char *const kConnFs = "/var/opt/hmi/data/rw/carplaymenu/carplay-conn.ini";
// a number in a test switch file (e.g. touchpad_mm "80"), def if absent or out of lo..hi
u32 flagNum(const char *path, u32 def, u32 lo, u32 hi) {
  int fd = open(path, 0);
  if (fd < 0)
    return def;
  char b[16];
  long n = read(fd, b, sizeof b - 1);
  close(fd);
  u32 v = 0;
  bool any = false;
  for (long i = 0; i < n && b[i] >= '0' && b[i] <= '9' && v < 100000; i++) {
    v = v * 10 + (u32)(b[i] - '0');
    any = true;
  }
  return any && v >= lo && v <= hi ? v : def;
}
bool connIniApply(bool wide, bool nudge, bool pad, bool ts) {
  pathmgr_unlink(kConn);  // reads Connectivity's own file
  if (!wide && !nudge && !pad && !ts) {
    unlink(kConnFs);
    logLine("CarPlayMenu: Connectivity's carplay.ini: original");
    return true;
  }
  int fd = open(kConn, 0);
  if (fd < 0) {
    unlink(kConnFs);
    logLine("CarPlayMenu: Connectivity's carplay.ini not there (yet)");
    return false;
  }
  const u32 cap = 64 * 1024;
  u8 *b = (u8 *)malloc(cap), *o = (u8 *)malloc(cap + 512);
  u32 n = 0, m = 0;
  long r;
  while (b && o && n < cap && (r = read(fd, b + n, cap - n)) > 0)
    n += (u32)r;
  close(fd);
  // the touchpad's size for the iPhone, which scales a slide by it ("Touchpad sensitivity"; 50 and 100 mm felt slow in the car, 250 better)
  u32 mm = padMm();
  char ps[200];
  snprintf(ps, sizeof ps, ini::kConnPad, mm, mm);
  // test switch screen_size "<width> <height> <mm wide> <mm high>" (with Full-screen): what the iPhone is told, for size tries
  char sw[24], sh[24], spw[32], sph[32];
  const char *scr[4] = { 0, 0, 0, 0 };
  char sl[64] = "";
  const char *ww = "Width=1184";  // the full-screen width patchConn used
  {
    u32 v[4] = { 0, 0, 0, 0 };
    int k = 0;
    int fd = open("/var/opt/hmi/data/rw/carplaymenu/screen_size", 0);
    if (fd >= 0) {
      char t[64];
      long r = read(fd, t, sizeof t - 1);
      close(fd);
      for (long j = 0; j < r && k < 4; j++)
        if (t[j] >= '0' && t[j] <= '9') {
          v[k] = v[k] * 10 + (u32)(t[j] - '0');
          if (j + 1 == r || t[j + 1] < '0' || t[j + 1] > '9')
            k++;
        }
    }
    if (k >= 1 && v[0] >= 320 && v[0] <= 4096) {
      snprintf(sw, sizeof sw, "Width=%u", v[0]);
      scr[0] = sw;
    }
    if (k >= 2 && v[1] >= 240 && v[1] <= 2160) {
      snprintf(sh, sizeof sh, "Height=%u", v[1]);
      scr[1] = sh;
    }
    if (k >= 3 && v[2] >= 50 && v[2] <= 1000) {
      snprintf(spw, sizeof spw, "PhysicalWidth=%u", v[2]);
      scr[2] = spw;
    }
    if (k >= 4 && v[3] >= 20 && v[3] <= 1000) {
      snprintf(sph, sizeof sph, "PhysicalHeight=%u", v[3]);
      scr[3] = sph;
    }
    if (wide && k)
      snprintf(sl, sizeof sl, " screen_size %u x %u, %u x %u mm", v[0], v[1], v[2], v[3]);
  }
  if (b && o && n < cap)
    m = ini::patchConn(b, n, o, wide, nudge, pad ? ps : 0, ts, scr, &ww);
  if (m) {
    int w = open(kConnFs, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (w < 0 || write(w, o, m) != (long)m)
      m = 0;
    if (w >= 0)
      close(w);
  }
  free(b);
  free(o);
  if (!m) {
    unlink(kConnFs);
    logLine("CarPlayMenu: Connectivity's carplay.ini: not the expected sections, left as it is");
    return false;
  }
  if (pathmgr_symlink(kConnFs, kConn) != 0) {
    logLine("CarPlayMenu: Connectivity's carplay.ini: ln -sP failed");
    return false;
  }
  char lb[220];
  snprintf(lb, sizeof lb, "CarPlayMenu: Connectivity's carplay.ini linked:%s%s%s%s%s%s%s (read when Connectivity starts)",
           wide ? " " : "", wide ? ww + 6 : "", wide ? " wide" : "", sl, nudge ? " NudgeSupport" : "", pad ? " touchpad" : "",
           ts ? " touchscreen" : "");
  logLine(lb);
  if (pad) {
    snprintf(lb, sizeof lb, "CarPlayMenu: touchpad for CarPlay: 0..511, %u x %u mm, primary input", mm, mm);
    logLine(lb);
  }
  return true;
}
// The copies of carplay.ini for what is switched on: 1184 wide (fullscreen, on builds with ini 1 or the test switch fullscreen_ini),
// NudgeSupport (knob directions) and, in the working copy, the touchpad ("Enable touchpad") and the hidden touchscreen that "Enable
// rotation as zoom" pinches on. Nothing: the originals again.
bool iniApply() {
  // only with the wide layout in place: a full-width picture in the stock slot would be cut off (e.g. a scanned build whose layout
  // pbwpatch.h does not know)
  bool wide = g_options[OPT_FS].on && fsAvailable() && g_fsOk &&
              (g_build->ini || flagGet("/var/opt/hmi/data/rw/carplaymenu/fullscreen_ini"));
  bool nudge = knobDirs();
  connIniApply(wide, nudge, touchAny(), g_options[OPT_ZOOM].on);
  pathmgr_unlink(kIni);  // reads the original
  if (!wide && !nudge) {
    unlink(kIniFs);
    logLine("CarPlayMenu: carplay.ini: original");
    return true;
  }
  int fd = open(kIni, 0);
  if (fd < 0) {
    logLine("CarPlayMenu: carplay.ini not found");
    return false;
  }
  const u32 cap = 64 * 1024;
  u8 *b = (u8 *)malloc(cap), *o = (u8 *)malloc(cap + 64);
  u32 n = 0, m = 0;
  long r;
  while (b && o && n < cap && (r = read(fd, b + n, cap - n)) > 0)
    n += (u32)r;
  close(fd);
  if (b && o && n < cap)
    m = ini::patch(b, n, o, wide, nudge, !brandMini());
  if (m) {
    int w = open(kIniFs, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (w < 0 || write(w, o, m) != (long)m)
      m = 0;
    if (w >= 0)
      close(w);
  }
  free(b);
  free(o);
  if (!m) {
    unlink(kIniFs);
    logLine("CarPlayMenu: carplay.ini: not the expected sections, left as it is");
    return false;
  }
  if (pathmgr_symlink(kIniFs, kIni) != 0) {
    logLine("CarPlayMenu: carplay.ini: ln -sP failed");
    return false;
  }
  char lb[120];
  snprintf(lb, sizeof lb, "CarPlayMenu: carplay.ini linked:%s%s (Connectivity reads it when it starts)",
           !wide         ? ""
           : brandMini() ? " 1184 wide"
                         : " full width (900_540 1440, 800_480 1280)",
           nudge ? " NudgeSupport" : "");
  logLine(lb);
  return true;
}

// Which layout has the CarPlay state: MINI's own (mini/id5, kSsmPaths) or the HMI's common one (BMW, BMW i, Rolls-Royce;
// kSsmCommonPaths). The launcher exports the coded brand to the processes it starts (sloginfo "StarterPlugin: ENV: HMI_BRAND=02" on
// the MINI; the others by the order of the coding's va_HMI_BRAND values: 00 BMW, 01 BMW i, 03 Rolls-Royce, 04 BMW M, 05 J29; only 02
// seen in a car). The folder alone does not say it: which brand packages a unit carries follows its part number (the smaller-screen
// parts carry the MINI one whatever the car). Without the variable, a unit with the MINI layout counts as a MINI (the behaviour
// before BMW support).
u8 g_brand;  // 0 = not looked up yet, 1 = MINI, 2 = other
bool brandMini() {
  if (!g_brand) {
    const char *v = getenv("HMI_BRAND");
    char b[120];
    if (v && v[0] == '0' && v[1] >= '0' && v[1] <= '5' && !v[2]) {
      g_brand = v[1] == '2' ? 1 : 2;
      snprintf(b, sizeof b, "CarPlayMenu: brand HMI_BRAND=%s: %s layout", v, g_brand == 1 ? "MINI" : "common (BMW)");
    } else {
      int fd = open(kSsmPaths[0], 0);
      if (fd < 0)
        fd = open(kSsmPaths[1], 0);
      if (fd >= 0)
        close(fd);
      g_brand = fd >= 0 ? 1 : 2;
      snprintf(b, sizeof b, "CarPlayMenu: brand: HMI_BRAND %s, %s layout", v ? "has an unknown value" : "not set",
               g_brand == 1 ? "MINI layout present: MINI" : "no MINI layout: common (BMW)");
    }
    logLine(b);
  }
  return g_brand == 1;
}
// The layout patch of this build for this car's brand (0 = none)
u32 fsLayout() {
  return !g_build ? 0 : brandMini() ? g_build->pbw : g_build->pbwBmw;
}
bool fsAvailable() {
  return fsLayout() != 0;
}
// MINI: writes kSsmFs from the original MINI layout and links both MINI paths (kSsmPaths) to it. BMW: the same with the common layout
// (kSsmCommonFs, kSsmCommonPaths), or on 006_017_006 only checks that the common layout already has the full-width slot. The original
// is read without the links, removed first; the other brand's links and copy go.
bool fullscreenLayout();
bool fullscreenOn() {
  g_fsOk = fullscreenLayout();
  return g_fsOk;
}
bool fullscreenLayout() {
  if (!fsAvailable()) {
    logLine("CarPlayMenu: fullscreen: not available on this HMI build, nothing changed");
    return false;
  }
  bool mini = brandMini();
  const char *const *paths = mini ? kSsmPaths : kSsmCommonPaths;
  const char *fs = mini ? kSsmFs : kSsmCommonFs;
  u32 kind = fsLayout();
  for (int i = 0; i < 2; i++) {
    pathmgr_unlink(kSsmPaths[i]);
    pathmgr_unlink(kSsmCommonPaths[i]);
  }
  unlink(mini ? kSsmCommonFs : kSsmFs);
  {  // made again every time from the original: a plugin update changes it (1703: + the panel)
    int fd = -1;
    for (int i = 0; i < 2 && fd < 0; i++)
      fd = open(paths[i], 0);
    if (fd < 0) {
      logLine(mini ? "CarPlayMenu: fullscreen: MINI layout not found" : "CarPlayMenu: fullscreen: common layout not found");
      return false;
    }
    const u32 cap = mini ? 256 * 1024 : 1024 * 1024;  // the common layout: 223 KB (006), 429 KB (1703), 453 KB (1903)
    u8 *b = (u8 *)malloc(cap), *o = (u8 *)malloc(cap + 256);
    u32 n = 0;
    long r;
    while (b && o && n < cap && (r = read(fd, b + n, cap - n)) > 0)
      n += (u32)r;
    close(fd);
    if (!mini && kind == 1) {  // 006 / 1903: the HMI's own full-width slot, nothing to write
      bool ok = b && o && n < cap && (pbw::hasFullscreen006(b, n) || pbw::hasFullscreenNamed(b, n));
      free(b);
      free(o);
      unlink(fs);
      logLine(ok ? "CarPlayMenu: fullscreen: common layout has the full-width slot (IsCarPlayFullscreen), no layout change"
                 : "CarPlayMenu: fullscreen: not the common iDrive 5 layout of this HMI build, nothing changed");
      return ok;
    }
    u32 m = (b && o && n < cap) ? (!mini       ? (kind == 3 ? pbw::patchCommon1607(b, n, o) : pbw::patchCommon1703(b, n, o))
                                   : kind == 2 ? pbw::patchFixed(b, n, o)
                                               : pbw::patch(b, n, o))
                                : 0;
    if (m) {
      int w = open(fs, O_WRONLY | O_CREAT | O_TRUNC, 0644);
      if (w < 0 || write(w, o, m) != (long)m)
        m = 0;
      if (w >= 0)
        close(w);
    }
    // a layout keyed on IsCarPlayFullscreen needs the HMI's flag code (kind 1), which the build table (or the scan) did not give
    bool keyed = !m && !mini && b && n < cap && pbw::hasFullscreenNamed(b, n);
    free(b);
    free(o);
    if (!m) {
      unlink(fs);
      logLine(keyed  ? "CarPlayMenu: fullscreen: the common layout is keyed on IsCarPlayFullscreen, but no CARPLAY_FULLSCREEN flag "
                       "code is known for this HMI build, nothing changed"
              : mini ? "CarPlayMenu: fullscreen: not the MINI iDrive 5 layout of this HMI build, nothing changed"
                     : "CarPlayMenu: fullscreen: not the common iDrive 5 layout of this HMI build, nothing changed");
      return false;
    }
    logLine("CarPlayMenu: fullscreen: wide CarPlay layout written");
  }
  int linked = 0;
  for (int i = 0; i < 2; i++)
    linked += pathmgr_symlink(fs, paths[i]) == 0;
  if (!linked) {
    logLine("CarPlayMenu: fullscreen: ln -sP failed");
    return false;
  }
  logLine("CarPlayMenu: fullscreen: layout linked (HMI reads it when it starts)");
  return true;
}
// "Add route guidance to HUD", part 1: the iPhone only sends guidance to an accessory that declares it in its iAP2 identification. That is
// done by librghook.so (src/rghook.c) inside mm-ipod, the iAP2 process Connectivity starts: it puts the route guidance messages and a
// RouteGuidanceDisplayComponent into IdentificationInformation, asks for StartRouteGuidanceUpdates and writes what arrives to
// /dev/shmem/carplaymenu-routeguidance. To get into mm-ipod whoever starts it, /opt/conn/bin/carplay/mm-ipod is shadowed (ln -sP) by a script
// that puts librghook.so in front of LD_PRELOAD (it passes the other write() calls on) and runs a copy of the original binary. Applies at mm-ipod's next start.
const char *const kMmipod = "/opt/conn/bin/carplay/mm-ipod";
const char *const kMmipodBin = "/var/opt/hmi/data/rw/carplaymenu/bin/mm-ipod";  // same name: slay/pidin find it
const char *const kMmipodWrap = "/var/opt/hmi/data/rw/carplaymenu/mm-ipod";
const char *const kRghook = "/var/opt/hmi/data/rw/Plugins/CarPlayMenu/librghook.so";
long fileSize(const char *path) {  // -1 = no such file (or not readable)
  int fd = open(path, 0);
  if (fd < 0)
    return -1;
  long n = lseek(fd, 0, 2 /* SEEK_END */);
  close(fd);
  return n;
}
long elfSize(const char *path) {  // the size of an ELF file; -1 = none, or not ELF (a script: another installer's wrapper)
  int fd = open(path, 0);
  if (fd < 0)
    return -1;
  u8 m[4] = { 0, 0, 0, 0 };
  long k = read(fd, m, 4);
  long n = k == 4 && m[0] == 0x7f && m[1] == 'E' && m[2] == 'L' && m[3] == 'F' ? lseek(fd, 0, 2 /* SEEK_END */) : -1;
  close(fd);
  return n;
}
// The copy is made as <to>.tmp, checked against the original's size and only then renamed into place (1.4.4). Until then it was
// written under its own name: a power cut during the copy (1-2 MB) left a cut binary that was never copied again (only a missing copy
// was), so mm-ipod or Connectivity could not start while the option stayed on.
bool copyFile(const char *from, const char *to, unsigned mode) {
  char tmp[160];
  snprintf(tmp, sizeof tmp, "%s.tmp", to);
  int in = open(from, 0);
  if (in < 0)
    return false;
  int out = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, mode);
  if (out < 0) {
    close(in);
    return false;
  }
  static u8 b[16384];
  long r, total = 0;
  bool ok = true;
  while ((r = read(in, b, sizeof b)) > 0) {
    if (write(out, b, (unsigned long)r) != r) {
      ok = false;
      break;
    }
    total += r;
  }
  long want = lseek(in, 0, 2 /* SEEK_END */);
  close(in);
  close(out);
  if (!ok || r < 0 || total != want || fileSize(tmp) != want) {
    unlink(tmp);
    return false;
  }
  chmod(tmp, mode);
  if (rename(tmp, to) != 0) {
    unlink(tmp);
    return false;
  }
  return true;
}
// A system binary shadowed (ln -sP) by a script that puts a library of ours in front of LD_PRELOAD and runs a copy of the original
// (same name, for slay/pidin/starter). Applies at the process's next start; boot.sh makes the link again at every boot.
struct Shadow {
  const char *sys, *bin, *wrap, *preload, *pre, *label;
};
const Shadow kRouteGuidanceShadow = {
  kMmipod, kMmipodBin, kMmipodWrap, kRghook, "[ -d /var/iap ] || mkdir -p /var/iap\n", "route guidance: mm-ipod"
};
// "Remap iDrive touch panel", two-finger pinch: libcppinch.so (src/pinch.c) in Connectivity replaces CarPlay's touchpad HID
// with a two-finger one; the second finger comes from the file touchHook writes (kPad).
const Shadow kConnectivityShadow = { "/opt/conn/bin/Connectivity",
                                     "/var/opt/hmi/data/rw/carplaymenu/bin/Connectivity",
                                     "/var/opt/hmi/data/rw/carplaymenu/Connectivity",
                                     "/var/opt/hmi/data/rw/Plugins/CarPlayMenu/libcppinch.so",
                                     "",
                                     "touchpad pinch: Connectivity" };
bool shadowOn(const Shadow &s) {
  char b[200];
  if (!flagGet(s.preload)) {
    snprintf(b, sizeof b, "CarPlayMenu: %s: %s missing in the plugin folder", s.label, s.preload);
    logLine(b);
    return false;
  }
  pathmgr_unlink(s.sys);  // reads the original, not its own script
  mkdir("/var/opt/hmi/data/rw/carplaymenu/bin", 0777);
  // The copy again when it is missing or not a binary, or when its size is not the original's (1.4.4): a copy cut by a power cut, or
  // one from before a software update of the head unit (an old binary with the new libraries) kept mm-ipod / Connectivity from
  // running. Only ever from an ELF original: a system path that is not one (another installer's script) leaves a good copy alone.
  long want = elfSize(s.sys), have = elfSize(s.bin);
  if (have < 0 || (want > 0 && have != want)) {
    if (want <= 0) {
      snprintf(b, sizeof b, "CarPlayMenu: %s: %s is not a binary%s", s.label, s.sys, have < 0 ? ": nothing to copy" : ": the copy kept");
      logLine(b);
      if (have < 0)
        return false;
    } else {
      if (have >= 0 || flagGet(s.bin)) {
        snprintf(b, sizeof b, "CarPlayMenu: %s: the copy (%ld bytes) is not the original (%ld bytes): copied again", s.label, have,
                 want);
        logLine(b);
      }
      if (!copyFile(s.sys, s.bin, 0755)) {
        snprintf(b, sizeof b, "CarPlayMenu: %s: binary not copied", s.label);
        logLine(b);
        return false;
      }
    }
  }
  // In the car /var is a link the launcher makes during boot: the wrapper uses the same files on the disk if it does not exist yet.
  const char *rw = "/var/opt/hmi/data/rw/";
  u32 rl = 0;
  while (rw[rl])
    rl++;
  const char *pre = s.preload, *bin = s.bin;
  bool rel = true;
  for (u32 k = 0; k < rl; k++)
    if (pre[k] != rw[k] || bin[k] != rw[k])
      rel = false;
  // 1.4.4: the process starts even when a file of ours is gone: without the library if it is missing, and the original binary from
  // the disk (/fs/sda0, not through this link) if the copy is missing (before, exec failed and CarPlay / Connectivity did not start).
  char sc[1024];
  int n;
  if (rel)
    n = snprintf(sc, sizeof sc,
                 "#!/bin/ksh\n# CarPlayMenu: %s with %s\nR=/var/opt/hmi/data/rw; [ -d $R ] || R=/fs/sda1/opt/hmi/data/ID5\n"
                 "%sL=$R/%s\nB=$R/%s\n[ -x $B ] || B=/fs/sda0%s\n[ -f $L ] && export LD_PRELOAD=$L${LD_PRELOAD:+:$LD_PRELOAD}\n"
                 "exec $B \"$@\"\n",
                 s.label, s.preload, s.pre, pre + rl, bin + rl, s.sys);
  else
    n = snprintf(sc, sizeof sc,
                 "#!/bin/ksh\n# CarPlayMenu: %s with %s\n%sL=%s\nB=%s\n[ -x $B ] || B=/fs/sda0%s\n"
                 "[ -f $L ] && export LD_PRELOAD=$L${LD_PRELOAD:+:$LD_PRELOAD}\nexec $B \"$@\"\n",
                 s.label, s.preload, s.pre, s.preload, s.bin, s.sys);
  int fd = n > 0 && n < (int)sizeof sc ? open(s.wrap, O_WRONLY | O_CREAT | O_TRUNC, 0755) : -1;
  if (fd < 0 || write(fd, sc, (unsigned long)n) != n) {
    if (fd >= 0)
      close(fd);
    snprintf(b, sizeof b, "CarPlayMenu: %s: wrapper not written", s.label);
    logLine(b);
    return false;
  }
  close(fd);
  chmod(s.wrap, 0755);
  if (pathmgr_symlink(s.wrap, s.sys) != 0) {
    snprintf(b, sizeof b, "CarPlayMenu: %s: ln -sP failed", s.label);
    logLine(b);
    return false;
  }
  snprintf(b, sizeof b, "CarPlayMenu: %s now loads %s (from its next start)", s.label, s.preload);
  logLine(b);
  return true;
}
void shadowOff(const Shadow &s) {
  pathmgr_unlink(s.sys);
  unlink(s.wrap);
  char b[160];
  snprintf(b, sizeof b, "CarPlayMenu: %s: original binary again (from its next start)", s.label);
  logLine(b);
}
bool routeGuidanceOn() {
  return shadowOn(kRouteGuidanceShadow);
}
// Connectivity with libcppinch.so: knob directions (tilts, touchpad gestures), rotation as zoom and the two-finger touchpad (pinch).
// The test switch no_pinch in kCfgDir only keeps the one-finger touchpad HID (the library reads it); the rest still needs the library.
bool connOn() {
  return shadowOn(kConnectivityShadow);
}
void routeGuidanceOff() {
  shadowOff(kRouteGuidanceShadow);
}

// Both touchpad fingers for libcppinch.so in Connectivity (struct pad in pinch.c), at every touchpad event.
const char *const kPad = "/dev/shmem/carplaymenu-pad";
void padWrite(const Finger *f) {
  struct {
    u32 magic, seq, ms;
    u16 x1, y1, x2, y2;
    u8 down1, down2, pad[2];
  } r;
  static u32 seq;
  r.magic = 0x50414432u;
  r.seq = ++seq;
  r.ms = hud::nowMs();
  r.x1 = (u16)f[0].x;
  r.y1 = (u16)f[0].y;
  r.x2 = (u16)f[1].x;
  r.y2 = (u16)f[1].y;
  r.down1 = f[0].on;
  r.down2 = f[1].on;
  r.pad[0] = r.pad[1] = 0;
  int fd = open(kPad, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  if (fd < 0)
    return;
  long w = write(fd, &r, sizeof r);
  (void)w;
  close(fd);
}

void fullscreenOff() {
  g_fsOk = false;
  for (int i = 0; i < 2; i++) {
    pathmgr_unlink(kSsmPaths[i]);
    pathmgr_unlink(kSsmCommonPaths[i]);
  }
  unlink(kSsmFs);
  unlink(kSsmCommonFs);
  logLine("CarPlayMenu: fullscreen: original layout");
}

// Bootloop guard (boot.sh): boot.sh writes boot_pending at every boot; a boot counts as good once the HMI has run kStableS with the
// plugin, and then the file goes. Three failed boots in a row put boot.sh in safe mode (safe_mode): nothing below is applied, the menu
// only saves the switches. "Restart to apply" leaves safe mode, and its reboot does not count as a failed boot.
const char *const kBootPending = "/var/opt/hmi/data/rw/carplaymenu/boot_pending";
const char *const kSafeMode = "/var/opt/hmi/data/rw/carplaymenu/safe_mode";
const u32 kStableS = 60;
bool g_safe;
void *stableThread(void *) {
  for (u32 i = 0; i < kStableS * 2; i++)
    usleep(500000);
  unlink(kBootPending);
  logLine(g_safe ? "CarPlayMenu: boot guard: HMI up for a minute (safe mode stays until Restart to apply)"
                 : "CarPlayMenu: boot guard: HMI up for a minute, this boot counts as good");
  return 0;
}
void startStableTimer() {
  int t;
  if (pthread_create(&t, 0, stableThread, 0) == 0)
    return;
  unlink(kBootPending);  // no timer: the old rule (the plugin started)
  logLine("CarPlayMenu: boot guard: timer thread failed, boot counted as good now");
}

// Applied when the plugin loads (HMI start), from what was stored: hence "Restart to apply".
// v1.7.2 (the driver: "do not split it, make it the same"): one plugin and one menu for every install. The HUD-only one (its own build and a
// shorter menu, the default on iDrive 6) left this function before the door mirrors and the lever were started, and three pages of
// the menu were missing in it (issue #13).
const bool kHudOnly = false;
inline bool inHudMenu(int i) {
  return i == OPT_HUD || i == OPT_FILL || i == OPT_BLINK || i == OPT_HUDDBG || i == OPT_NEXT || i == OPT_LANES ||
         i == OPT_PAD;
}
// The HUD-only menu's "Enable touchpad" and "Touchpad sensitivity" (1.5.0, issue #29: BMW F06, iDrive 6 HMI ID5_2403-525-2403A
// Build 1, a --hud install): iDrive 6's HMI passes the touchpad to CarPlay itself, but Connectivity's carplay.ini there had no
// [TouchPadInput] and its coding could not add one, so the touchpad did nothing in CarPlay. Its owner put a copy with the section
// (iniwide.h kConnPad) as carplaymenu/carplay-conn.ini, which boot.sh already links over the working copy at boot: a swipe then
// moved CarPlay's selection. This writes that copy (connIniApply, the touchpad only; Restart to apply, then Connectivity reads it).
// Only on iDrive 6 (the installer's marker idrive6): iDrive 5's HMI needs the full plugin's touch hook. A copy is removed only when
// this wrote it (carplay-conn.ours), so one made by hand stays.
const char *const kIdrive6 = "/var/opt/hmi/data/rw/carplaymenu/idrive6";
const char *const kConnOurs = "/var/opt/hmi/data/rw/carplaymenu/carplay-conn.ours";
void hudPadApply() {
  bool pad = g_options[OPT_PAD].on;
  if (!flagGet(kIdrive6)) {
    if (pad)
      logLine("CarPlayMenu: touchpad: the HUD-only menu sets it up on iDrive 6 only (iDrive 5 needs the full install's hook)");
    return;
  }
  if (!pad && !flagGet(kConnOurs))
    return;  // not ours: left as it is
  if (connIniApply(false, false, pad, false) && pad)
    flagSet(kConnOurs, true);
  else if (!pad)
    flagSet(kConnOurs, false);
}

void applyAtStart() {
  char b[200];
  if (kHudOnly) {
    snprintf(b, sizeof b, "CarPlayMenu: start (HUD-only menu): hud=%d fill=%d blink=%d colour=%u touchpad=%d (%u mm)%s",
             g_options[OPT_HUD].on, g_options[OPT_FILL].on, g_options[OPT_BLINK].on, flagNum(kHudColour, 5, 0, 31),
             g_options[OPT_PAD].on, padMm(), flagGet(kIdrive6) ? " iDrive 6" : "");
    logLine(b);
    hud::g_log = logLine;
    hud::g_debug = debugLog;
    hud::learnSetup();  // 1.4.9 (issue #13): the navigation's set-up, now, for mm-ipod's handles; only listens
    hudPadApply();      // 1.5.0: Connectivity's carplay.ini copy for the next boot (iDrive 6)
    return;  // nothing else to apply: mm-ipod reads the switches when CarPlay connects
  }
  if (g_safe) {
    logLine("CarPlayMenu: SAFE MODE (boot.sh: 3 failed boots in a row): no switch applied; Restart to apply leaves safe mode");
    return;
  }
  snprintf(b, sizeof b, "CarPlayMenu: start: fullscreen=%d knob=%d touchpad=%d (%u mm) tap=%d two-finger=%d zoom=%d hud=%d%s%s",
           g_options[OPT_FS].on, g_options[OPT_KNOB].on, g_options[OPT_PAD].on, padMm(), g_options[OPT_TAP].on,
           g_options[OPT_TWO].on, g_options[OPT_ZOOM].on, g_options[OPT_HUD].on, g_media ? " media_gestures" : "",
           g_padTilts ? " touchpad_tilts" : "");
  logLine(b);
  if (debugLog())
    logLine("CarPlayMenu: debug_log: per-event lines on");
  hud::g_log = logLine;
  hud::g_debug = debugLog;
  // v1.7: the door mirrors' lamps and the gear lever (mirror.h); before the MOST client opens (its registry comes once)
  mir::start(flagGet("/var/opt/hmi/data/rw/carplaymenu/nexthud_no_mirror"));
  voi::start();  // v1.7: "CarPlay voice without a route": its copy of Connectivity checked, 90 s from now
  if (g_options[OPT_HUD].on) {
    routeGuidanceOn();
    hud::enable(true);
  } else if (hud::kombiOnly())  // the iPhone sends guidance (librghook) + drawing on the HUDTerminal (hud.h)
    hud::start();  // v1.7.2: the MOST client alone (nothing drawn): the door mirrors and the lever are read over it
  if (g_options[OPT_FS].on && fsAvailable()) {
    fullscreenOn();  // the link goes away at a reboot: made again for the next HMI start
    if (g_build->fsN)
      patchWords("carplay_fullscreen (no CARPLAY_FULLSCREEN coding needed)", g_build->fs, g_build->fsN);
  } else if (g_options[OPT_FS].on)
    logLine("CarPlayMenu: fullscreen: not available on this HMI build");
  if (g_options[OPT_KNOB].on) {
    if (g_build)
      patchWords("carplay_tilt", g_build->tilt, g_build->tiltN);
    else
      logLine("CarPlayMenu: carplay_tilt: unknown HMI build");
  }
  if (touchAny())
    installTouchHook();
  if (knobDirs())
    installCtlHook();
  if (needConn())
    connOn();  // directions and zoom: Connectivity with libcppinch.so (its next start)
  iniApply();  // width, NudgeSupport, touchpad, touchscreen (Connectivity's next start)
  if (g_media && touchAny() && !g_options[OPT_TWO].on)
    hud::start();  // MOST client for the volume
}

// ---- menu handlers ------------------------------------------------------------------------------------------------------------------
bmw::PluginApp *g_app;

void setOpt(int i, bool on) {
  Option &o = g_options[i];
  o.on = on;
  char p[128];
  optPath(i, p, sizeof p);
  mkdir(kCfgDir, 0777);
  flagSet(p, on);
  g_app->updateModel(o.model, on);
}
// What applies at once: the HUD drawing and "Tap touchpad as click" / "Two fingers" with the touchpad hook already installed (it reads the
// options at every touch). After "Restart to apply": full screen (layout read at the HMI start), controller tilts (patch at the plugin's
// start), the touchpad, the sensitivity and the zoom (carplay.ini and libcppinch.so, read when Connectivity starts) and the iPhone's
// guidance (mm-ipod with librghook.so).
bool toggle(int i) {
  bool on = !g_options[i].on;
  setOpt(i, on);
  if (g_safe) {  // saved only: applied after Restart to apply, which leaves safe mode
    char b[160];
    snprintf(b, sizeof b, "CarPlayMenu: %s -> %s (safe mode: applies after restart)", g_options[i].label, on ? "ON" : "OFF");
    logLine(b);
    return true;
  }
  if (i == OPT_HUDDBG) {  // no restart: the HUD (here, or in mm-ipod with the HUD-only menu) sees the file within 5 s
    char b[200];
    snprintf(b, sizeof b, "CarPlayMenu: %s -> %s (HUDTerminal calls and answers go to %s)", g_options[i].label, on ? "ON" : "OFF",
             kHudOnly ? "/var/iap/rghook.log" : "this log");
    logLine(b);
    return true;
  }
  if (kHudOnly && i == OPT_PAD) {
    hudPadApply();
    char b[160];
    snprintf(b, sizeof b, "CarPlayMenu: %s -> %s (applies after Restart to apply)", g_options[i].label, on ? "ON" : "OFF");
    logLine(b);
    return true;
  }
  if (kHudOnly) {  // the HUD-only menu: mm-ipod (route guidance and drawing) reads it all when CarPlay connects
    if (i == OPT_HUD) {
      if (on)
        routeGuidanceOn();
      else
        routeGuidanceOff();
    }
    char b[160];
    snprintf(b, sizeof b, "CarPlayMenu: %s -> %s (applies at the next CarPlay connection)", g_options[i].label, on ? "ON" : "OFF");
    logLine(b);
    return true;
  }
  bool now = i == OPT_HUD;
  if (i == OPT_FS) {
    if (on && !fsAvailable()) {
      setOpt(OPT_FS, false);
      fullscreenOn();
      return true;
    }  // logs why, the switch goes back to off
    if (on)
      fullscreenOn();
    else
      fullscreenOff();
    iniApply();
  }
  if (i == OPT_HUD) {
    if (on)
      routeGuidanceOn();
    else
      routeGuidanceOff();
    hud::enable(on);
  }
  if (i == OPT_FILL || i == OPT_BLINK || i == OPT_NEXT || i == OPT_LANES) {  // read when the HUD starts
    char b[160];
    snprintf(b, sizeof b, "CarPlayMenu: %s -> %s (applies after restart)", g_options[i].label, on ? "ON" : "OFF");
    logLine(b);
    return true;
  }
  if (i == OPT_KNOB || i == OPT_PAD || i == OPT_TAP || i == OPT_TWO || i == OPT_ZOOM) {
    if ((i == OPT_TAP || i == OPT_TWO) && g_touchHooked)
      now = true;
    if (touchAny())
      installTouchHook();
    if (knobDirs())
      installCtlHook();
    if (needConn())
      connOn();
    else
      shadowOff(kConnectivityShadow);  // Connectivity and carplay.ini: after the restart
    iniApply();
  }
  char b[160];
  snprintf(b, sizeof b, "CarPlayMenu: %s -> %s%s", g_options[i].label, on ? "ON" : "OFF", now ? "" : " (applies after restart)");
  logLine(b);
  return true;
}
// "Touchpad sensitivity": one of the radio buttons; the others go off (the HMI does not do it for a plugin's models)
bool setSens(int k) {
  char v[16];
  int n = snprintf(v, sizeof v, "%u", kSens[k].mm);
  mkdir(kCfgDir, 0777);
  int fd = open(kPadMm, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  if (fd >= 0) {
    long w = write(fd, v, (unsigned long)n);
    (void)w;
    close(fd);
  }
  for (int j = 0; j < 3; j++)
    g_app->updateModel(kSens[j].model, j == k);
  if (kHudOnly)
    hudPadApply();  // iDrive 6: the touchpad's size in the carplay.ini copy
  else if (touchAny() && !g_safe)
    iniApply();  // the touchpad's size in Connectivity's carplay.ini
  char b[120];
  snprintf(b, sizeof b, "CarPlayMenu: Touchpad sensitivity -> %s (%u mm, applies after restart)", kSens[k].label, kSens[k].mm);
  logLine(b);
  return true;
}
bool setColour(int k) {
  char v[16];
  int n = snprintf(v, sizeof v, "%u", kColours[k].index);
  mkdir(kCfgDir, 0777);
  int fd = open(kHudColour, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  if (fd >= 0) {
    long w = write(fd, v, (unsigned long)n);
    (void)w;
    close(fd);
  }
  for (int j = 0; j < 3; j++)
    g_app->updateModel(kColours[j].model, j == k);
  char b[120];
  snprintf(b, sizeof b, "CarPlayMenu: Effect colour -> %s (%u, applies after restart)", kColours[k].label, kColours[k].index);
  logLine(b);
  return true;
}
bool onColOrange(void *, const bmw::Parcel &) {
  return setColour(0);
}
bool onColGrey(void *, const bmw::Parcel &) {
  return setColour(1);
}
bool onColWhite(void *, const bmw::Parcel &) {
  return setColour(2);
}
bool setCar(int k) {
  mkdir(kCfgDir, 0777);
  int fd = open(kHudCar, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  if (fd >= 0) {
    unsigned long n = 0;
    while (kCars[k].word[n])
      n++;
    long w = write(fd, kCars[k].word, n);
    (void)w;
    close(fd);
  }
  for (int j = 0; j < kCarN; j++)
    g_app->updateModel(kCars[j].model, j == k);
  char b[160];
  snprintf(b, sizeof b, "CarPlayMenu: Car and HUD type -> %s (hud_car %s; %s)", kCars[k].label, kCars[k].word,
           kHudOnly ? "applies at the next CarPlay connection, or Restart to apply" : "applies after Restart to apply");
  logLine(b);
  return true;
}
bool onCar0(void *, const bmw::Parcel &) {
  return setCar(0);
}
bool onCar1(void *, const bmw::Parcel &) {
  return setCar(1);
}
bool onCar2(void *, const bmw::Parcel &) {
  return setCar(2);
}
bool onCar3(void *, const bmw::Parcel &) {
  return setCar(3);
}
bool onCar4(void *, const bmw::Parcel &) {
  return setCar(4);
}
bool onCar5(void *, const bmw::Parcel &) {
  return setCar(5);
}
bool onCar6(void *, const bmw::Parcel &) {
  return setCar(6);
}
bool onFullscreen(void *, const bmw::Parcel &) {
  return toggle(OPT_FS);
}
bool onKnob(void *, const bmw::Parcel &) {
  return toggle(OPT_KNOB);
}
bool onPad(void *, const bmw::Parcel &) {
  return toggle(OPT_PAD);
}
bool onTap(void *, const bmw::Parcel &) {
  return toggle(OPT_TAP);
}
bool onTwo(void *, const bmw::Parcel &) {
  return toggle(OPT_TWO);
}
bool onZoom(void *, const bmw::Parcel &) {
  return toggle(OPT_ZOOM);
}
bool onHud(void *, const bmw::Parcel &) {
  return toggle(OPT_HUD);
}
bool onFill(void *, const bmw::Parcel &) {
  return toggle(OPT_FILL);
}
bool onHudDbg(void *, const bmw::Parcel &) {
  return toggle(OPT_HUDDBG);
}
bool onBlink(void *, const bmw::Parcel &) {
  return toggle(OPT_BLINK);
}
bool onNext(void *, const bmw::Parcel &) {
  return toggle(OPT_NEXT);
}
bool onLanes(void *, const bmw::Parcel &) {
  return toggle(OPT_LANES);
}
bool onSensLow(void *, const bmw::Parcel &) {
  return setSens(0);
}
bool onSensMid(void *, const bmw::Parcel &) {
  return setSens(1);
}
bool onSensHigh(void *, const bmw::Parcel &) {
  return setSens(2);
}
// "Restart to apply": restart.sh (in the plugin folder) in a process of its own, which outlives the HMI. It makes the links again (boot.sh)
// and restarts the HMI and the CarPlay drivers through the system starter (starterPackageCtrl), which does not start them again by
// itself. Without restart.sh the HMI is stopped directly.
// v1.8: spawnl()'s path, arguments and the update's word 8-byte aligned too
alignas(8) const char kKshPath[] = "/bin/ksh", kKshArg0[] = "ksh", kWhatUsb[] = "usb", kWhatBack[] = "back", kWhatRemove[] = "remove";
alignas(8) const char kRestartSh[] = "/var/opt/hmi/data/rw/Plugins/CarPlayMenu/restart.sh";  // v1.8: 8-byte aligned (spawnl)
bool onRestart(void *, const bmw::Parcel &) {
  logLine("CarPlayMenu: Restart to apply -> restart.sh");
  unlink(kBootPending);  // a reboot asked for, not a failed boot (bootloop guard)
  if (g_safe) {
    unlink(kSafeMode);
    logLine("CarPlayMenu: leaving safe mode: the switches apply after the restart");
  }
  if (flagGet(kRestartSh) && spawnl(3 /* P_NOWAITO */, kKshPath, kKshArg0, kRestartSh, (char *)0) != -1)
    return true;
  logLine("CarPlayMenu: restart.sh not started: stopping the HMI directly");
  flagSet(kRestart, true);
  kill(getpid(), 15);
  return true;
}

// G30-3.0: "Update from USB > Install from USB and restart" and "Go back to the previous version > Go back and restart": update.sh
// (in the plugin folder) in a process of its own, as restart.sh. It checks everything first and changes nothing unless it can finish:
// the new folder is staged and compared, the current one moved to a backup (as the installer does), then the head unit restarts.
alignas(8) const char kUpdateSh[] = "/var/opt/hmi/data/rw/Plugins/CarPlayMenu/update.sh";  // v1.8: 8-byte aligned (spawnl)
// G30-3.4: in the car the HMI process could not start update.sh itself (2026-12-15, G30-3.3: "update.sh not started"; spawnl -1).
// The press now only leaves a request file ("usb" / "back"); boot.sh's update helper (a ksh loop started at boot, its pid in
// kUpdatePid) finds it within 2 s and runs update.sh. Without a helper (pid file missing: an older boot.sh ran at this boot) the
// old way is still tried and its failure logged.
const char *const kUpdateReq = "/dev/shmem/carplaymenu-update.req";
const char *const kUpdatePid = "/dev/shmem/carplaymenu-update.pid";
const unsigned kActUsb = 404, kActBack = 409, kActRemove = 1211;  // v1.1 beta: the gear lever test (1140, v3.50) gone
bool runUpdate(const char *what) {
  if (!flagGet(kUpdateSh)) {
    logLine("CarPlayMenu: update.sh missing: nothing done");
    return true;
  }
  if (flagGet(kUpdatePid)) {
    int n = 0;
    while (what[n])
      n++;
    int fd = open(kUpdateReq, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd >= 0) {
      long w = write(fd, what, n);
      (void)w;
      w = write(fd, "\n", 1);
      (void)w;
      close(fd);
      logLine("CarPlayMenu: request left for the update helper (boot.sh), it starts update.sh within 2 s");
      return true;
    }
    logLine("CarPlayMenu: the request file could not be written: starting update.sh from here");
  } else {
    logLine("CarPlayMenu: no update helper at this boot (no pid file): starting update.sh from here");
  }
  if (spawnl(3 /* P_NOWAITO */, kKshPath, kKshArg0, kUpdateSh, what, (char *)0) == -1)
    logLine("CarPlayMenu: update.sh not started");
  return true;
}
// v1.8: the "Map" page: the request to boot.sh's helper, which tells on the HUD
const unsigned kActMapInfo = 1541, kActMapUsb = 1542, kActMapDel = 1543;
bool mapAsk(const char *what) {
  if (!flagGet(kUpdatePid)) {
    logLine("CarPlayMenu: map: no helper at this boot: nothing done");
    return true;
  }
  int n = 0, fd = open(kUpdateReq, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  while (what[n])
    n++;
  if (fd >= 0) {
    long w = write(fd, what, n);
    (void)w;
    close(fd);
    logLine("CarPlayMenu: map: request left for the helper (boot.sh)");
  }
  return true;
}
bool onMapInfo(void *, const bmw::Parcel &) { return mapAsk("mapinfo\n"); }
bool onMapUsb(void *, const bmw::Parcel &) { return mapAsk("mapusb\n"); }
bool onMapDel(void *, const bmw::Parcel &) { return mapAsk("mapdel\n"); }
// v1.8-test22 (the driver): "the vehicles around" of the drive view (nexthudcamq.h): on / off at once; in the memory: off again at every start
// (test19's switch for the driving test in one with it). Off: none drawn, nothing asked of the camera
const unsigned kActCamRun = 1563, kModelCamRun = 1566;
bool onCamRun(void *, const bmw::Parcel &) {
  const char *f = "/dev/shmem/nexthud.camrun";
  int fd = open(f, 0);
  bool on = false;
  if (fd >= 0) {
    close(fd);
    unlink(f);
  } else if ((fd = open(f, O_WRONLY | O_CREAT | O_TRUNC, 0666)) >= 0) {
    on = true;
    long w = write(fd, "1\n", 2);
    (void)w;
    close(fd);
  }
  g_app->updateModel(kModelCamRun, on);
  logLine(on ? "CarPlayMenu: the vehicles around: on" : "CarPlayMenu: the vehicles around: off");
  return true;
}
bool onUsbUpdate(void *, const bmw::Parcel &) {
  logLine("CarPlayMenu: Install from USB and restart -> update.sh usb");
  return runUpdate(kWhatUsb);
}
bool onGoBack(void *, const bmw::Parcel &) {
  logLine("CarPlayMenu: Go back to the previous version -> update.sh back");
  return runUpdate(kWhatBack);
}
bool onRemove(void *, const bmw::Parcel &) {  // v1.5.1 beta: the second of two pages asked first
  logLine("CarPlayMenu: Remove the patch -> update.sh remove");
  return runUpdate(kWhatRemove);
}

// ---- 1.6.5-lanes7: "Lane row tuning" (main menu, both menus): the Ethernet KOMBI's lane row (kombi.h), files in kCfgDir that
// librghook-kombi.so reads again at each route start (rgkombi.cpp readTuning): a change applies from the next route, no restart.
// Four choices of four (radio buttons; the value written as a number; 0 = off), three switches whose file is the 1.6.5 behaviour
// (on = no file), and "Recommended settings" (every file removed: the defaults).
struct Tune {
  const char *file, *off;  // the value's file; a switch file of the same setting removed with any choice (the menu decides)
  unsigned action0, model0;  // actions action0..+3, raBoolModels model0..+3
  u32 val[7];
  int def;
  const char *label;
  unsigned action4, model4;  // info6: a fifth choice (its own ids, val[4]); 0 = four choices
  unsigned action5, model5;  // a sixth choice (its own ids, val[5])
  unsigned action6, model6;  // v1.8: a seventh (val[6])
};
inline int tuneCount(int t);
inline unsigned tuneAction(int t, int k);
inline unsigned tuneModel(int t, int k);
const int kTuneN = 38, kLaneTuneN = 4;  // v1.3 beta: +nexthud_mtv_gauge  // v1.1 beta: +nexthud_near  // v3.14: +nexthud_route_style  // v3.3: +nexthud_theme  // the first kLaneTuneN: Lane row tuning (its "Recommended settings" resets these only)  // v2.7: +nexthud_greet  // v2.9: +nexthud_gear_line
const Tune kTunes[kTuneN] = {
  // info15: a fifth choice, 1 = always and every junction's lanes, as TMAP shows them (rgkombi.cpp readTuning) (action 364, model 366)
  { "kombi_lanes_within", 0, 205, 213, { 300, 500, 800, 0, 1 }, 2, "Lane row from", 364, 366 },
  { "kombi_back_hold_m", "kombi_no_back_hold", 221, 229, { 0, 20, 30, 50 }, 2, "GPS jitter hold" },
  { "kombi_lane_wait_ms", 0, 237, 245, { 0, 1000, 1500, 2000 }, 2, "Wait for lanes after a turn" },
  { "kombi_alert_restore", "kombi_no_alert_restore", 253, 261, { 0, 5, 10, 20 }, 2, "Resend after a camera warning" },
  // HUD info without a route: 0 off, 1 clock, 2 now playing, 3 both; the KOMBI worker reads it every 2 s (no restart, no route)
  { "kombi_info", 0, 284, 292, { 0, 1, 2, 3 }, 0, "HUD info without a route" },
  { "kombi_clock_utc", 0, 304, 312, { 9, 0, 8, 10 }, 0, "Clock time zone (UTC+)" },
  // info5: the song: 0 title in parts, 1 title cut, 2 title and artist in turn (cut), 3 "Artist - Title" in parts;
  // info6: 4 "Title - Artist" (info9: one line, cut as "Title (long: cut)") (action 340, model 342)
  { "kombi_info_song", 0, 324, 332, { 0, 1, 2, 3, 4 }, 0, "Song display", 340, 342 },
  // info6: a sign before the song: 0 none, 1 U+266A, 2 U+266B, 3 U+25B6 (kombi.h infoNote)
  { "kombi_info_note", 0, 348, 356, { 0, 1, 2, 3 }, 0, "Sign before the song" },
  // G30-2.6: "Redraw after a warning": 1 = once 3 s after its end (default), 2 = 1.5 s and 6 s (rgkombi.cpp readTuning, each
  // route); two radio buttons on its page, the other two ids defined (actions 382, 383, models 386, 387) and never shown
  { "kombi_alert_redraw", 0, 380, 384, { 1, 2, 101, 102 }, 0, "Redraw after a warning" },
  // v1.7: NEXTHUD (src/nexthud.h reads them every 2 s): the car picture (no page any more: it follows the theme; its place in the table kept),
  // the top / bottom info line with several items (0 in turn, 1 joined and scrolling; two rows); the fourth ids defined, never shown
  { "nexthud_car", 0, 481, 485, { 0, 4, 2, 3, 5 }, 0, "NEXTHUD: car picture", 1129, 1130 },  // v3.34: 4 front + close-up (its second radio, was 1 the plain side, never shown), 5 rear + close-up
  { "nexthud_top_mode", 0, 501, 505, { 0, 1, 2, 3 }, 0, "NEXTHUD: top line, several" },
  { "nexthud_bot_mode", 0, 541, 545, { 0, 1, 2, 3 }, 1, "NEXTHUD: bottom line, several" },
  // v2.1: during a route, its own top / bottom line with several items; the speed warning from 0 the car, 1 the police's cameras,
  // 2 the car's, else the cameras (three rows)
  { "nexthud_rtop_mode", 0, 723, 727, { 0, 1, 2, 3 }, 0, "NEXTHUD: route top line, several" },
  { "nexthud_rbot_mode", 0, 763, 767, { 0, 1, 2, 3 }, 1, "NEXTHUD: route bottom line, several" },
  { "nexthud_speed_src", 0, 803, 807, { 0, 1, 2, 3 }, 0, "NEXTHUD: speed warning" },
  { "nexthud_greet", 0, 960, 965, { 0, 1, 5, 7 }, 0, "NEXTHUD: greeting phrase" },  // v2.9: 0 random (of 8), else a fixed phrase (1 행복한 하루, 5 풀악셀 안전, 7 GOOD VIBES)
  { "nexthud_gear_line", 0, 1001, 1005, { 0, 1, 2, 3 }, 0, "NEXTHUD: gear row" },   // v2.9: 0 off, 1 top line, 2 bottom line; v3.3: 3 a column left
  // 0 basic, 8 M TrackView (action 1044), 7 the close-up; 10 the M light (action 1042); the id 1043 defined, never shown
  { "nexthud_theme", 0, 1041, 1045, { 0, 10, 11, 8, 7, 12 }, 0, "NEXTHUD: HUD theme", 1121, 1122, 1584, 1585 },  // v2.1: 12 the M line  // v1.8: 11 the drive view (action 1043)
  // v3.14: a route: 1 the KOMBI's own arrows (NEXTHUD closed during a route); two radios, the other ids unused
  // v1.1 beta: a fifth choice 9 = not shown (the usual screen stays during a route) (action 1143, model 1144)
  { "nexthud_route_style", 0, 1090, 1094, { 5, 1, 6, 7, 9, 10, 11 }, 0, "NEXTHUD: route guidance", 1143, 1144, 1234, 1235, 1518, 1519 },  // v3.37: 5 basic (the carpet), 1 KOMBI, 6 floating, 7 cards; none / 0: basic
  // v1.1 beta: the distance screen from the parking sensors: 0 automatic, 1 in R only, 2 off (three radios; the fourth id unused); v1.7.7: automatic also while driving forward
  { "nexthud_near", 0, 1145, 1149, { 0, 1, 2, 3 }, 0, "NEXTHUD: distance screen" },
  // v1.3 beta: M TrackView's gauge: 0 at the top (the info lines below), 1 at the bottom (the info above, the gear small under the
  // gauge's right end); two radios, the other ids unused
  { "nexthud_mtv_gauge", 0, 1170, 1174, { 0, 1, 2, 3 }, 0, "NEXTHUD: M TrackView gauge" },
  // the M light's width: 3 the M mark's stripes side by side, 2 apart, 1 a thick line, 0 a thin one
  { "nexthud_mbeam", 0, 1226, 1230, { 0, 1, 2, 3 }, 0, "NEXTHUD: M light width" },
  // the engine: 0 petrol, 2 diesel (the gauges' engine speeds, nexthud.h rpmEq); two radios, the other ids unused
  { "nexthud_engine", 0, 1253, 1257, { 0, 2, 3, 4 }, 0, "NEXTHUD: engine" },
  // v1.7.1 (issue #12): the next turn's arrow and distance: 0 normal (none; "small" to v1.7.2), 1 large; the other ids unused
  { "nexthud_next_size", 0, 1283, 1287, { 0, 1, 2, 3 }, 0, "NEXTHUD: next turn size" },
  // from where the route's arrow turns: 0 300 m, 1 500 m, 2 1 km, 3 always
  { "nexthud_turn_from", 0, 1291, 1295, { 0, 1, 2, 3 }, 0, "NEXTHUD: turn arrow from" },
  // v1.7.3 (issue #16): the info lines' letters (the song, the date, the trip, the street): 0 normal (none), 1 large; the others unused
  { "nexthud_info_size", 0, 1333, 1337, { 0, 1, 2, 3 }, 0, "NEXTHUD: info text size" },
  // v1.7.3 (issue #15): the blind spot's warning: 0 the mirror lamp's triangle, 1 a car (none), 2 the light at the edge (v1.7); the fourth unused
  { "nexthud_blind_pic", 0, 1350, 1354, { 0, 1, 2, 3 }, 1, "NEXTHUD: blind spot warning" },
  // v1.7.3: the junction's and the place's names: 0 with the distance (none), 1 normal, 2 large; the fourth unused
  { "nexthud_name_size", 0, 1369, 1373, { 0, 1, 2, 3 }, 0, "NEXTHUD: name text size" },
  // v1.7.4: a route's gauge in its bottom line: 0 none, 1 the gear alone, 2 the sport gauges, 3 the engine speed's bar and the items, 4 M TrackView
  { "nexthud_route_gauge", 0, 1391, 1396, { 0, 1, 2, 3, 4 }, 0, "NEXTHUD: route gauge", 1395, 1400 },
  // v1.7.7: the colours with the lights on: 1 automatic (as the car's own HUD), 0 as by day; two radios, the other ids unused
  { "nexthud_night", 0, 1416, 1420, { 1, 0, 2, 3 }, 0, "NEXTHUD: colours with the lights on" },
  // v1.8 (issue #18): the drive view's camera: 0 by itself (back before a junction), 1 near, 2 far; the fourth unused
  { "nexthud_drive_zoom", 0, 1530, 1534, { 0, 1, 2, 3 }, 0, "NEXTHUD: drive view size" },
  // v1.7.8 (issue #24): the speed warning's letters: 0 normal, 1 large; two radios, the other ids unused
  { "nexthud_warn_size", 0, 1444, 1448, { 0, 1, 2, 3 }, 0, "NEXTHUD: speed warning size" },
  // v2.0 (issue #29): the HUD's words: 0 as the car's language, 1 Korean, 2 English; three radios, the fourth unused
  { "nexthud_lang", 0, 1461, 1465, { 0, 1, 2, 3 }, 0, "NEXTHUD: language" },
  // v2.0-test15: the real map on the HUD: 0 on, 1 off (the file stays); two radios, the other ids unused
  { "nexthud_map_off", 0, 1567, 1571, { 0, 1, 2, 3 }, 0, "NEXTHUD: real map" },
  // v2.1 (issue #31): the M line's shape: 0 a curve, 1 a thin line, 2 bars aslant; three radios, the fourth unused
  { "nexthud_mhz", 0, 1590, 1594, { 0, 1, 2, 3 }, 0, "NEXTHUD: M line shape" },
  // v2.0.2 (issue #35): the engine speeds of the M light's and the M line's three parts: 0 as until now, 1 relaxed, 2 sport; the fourth unused
  { "nexthud_mb_range", 0, 1609, 1613, { 0, 1, 2, 3 }, 0, "NEXTHUD: M light / M line range" },
  // v2.0.2 (issue #36): the units (0 metric, 1 US: mph, ft, F) and the date (0 as until now, 1 12/30/2026), one page; two radios each, the others unused
  { "nexthud_units", 0, 1628, 1632, { 0, 1, 2, 3 }, 0, "NEXTHUD: units" },
  { "nexthud_date_style", 0, 1636, 1640, { 0, 1, 2, 3 }, 0, "NEXTHUD: date" },
};
const int kTuneRedraw = 8;
inline int tuneCount(int t) {
  return kTunes[t].action6 ? 7 : kTunes[t].action5 ? 6 : kTunes[t].action4 ? 5 : 4;
}
inline unsigned tuneAction(int t, int k) {
  return k < 4 ? kTunes[t].action0 + (unsigned)k : k == 4 ? kTunes[t].action4 : k == 5 ? kTunes[t].action5 : kTunes[t].action6;
}
inline unsigned tuneModel(int t, int k) {
  return k < 4 ? kTunes[t].model0 + (unsigned)k : k == 4 ? kTunes[t].model4 : k == 5 ? kTunes[t].model5 : kTunes[t].model6;
}
struct Flip {  // on = no file (presentOn: on = the file, off by default; 1.6.5-lanes9)
  const char *file;
  unsigned action, model;
  const char *label;
  bool presentOn;
};
const int kFlipN = 30, kLaneFlipN = 5;  // v3.14: +nexthud_song_once  // v3.5: +nexthud_no_turn_rear  // the first kLaneFlipN: Lane row tuning (its "Recommended settings" resets these only)  // v2.9: +nexthud_legacy_route
alignas(8) const Flip kFlips[kFlipN] = {
  { "kombi_lanes_single", 190, 192, "Shared lane arrows", false },
  { "kombi_no_dist_sync", 194, 196, "Sync lane position", false },
  { "kombi_no_restore_with_lanes", 198, 200, "Resend while lanes shown", false },
  { "kombi_pos_template", 269, 271, "Lane position follows distance", false },  // 1.6.5-lanes8
  { "kombi_dest_text", 273, 275, "Destination distance", true },                 // 1.6.5-lanes9
  // G30-2.3 (the driver: the switches as menu rows, no files made by hand): rgkombi.cpp reads them at each route start
  { "kombi_lane_move", 368, 371, "Lane row moves toward the turn", true },
  { "kombi_warn_lanes", 369, 372, "Lanes under the car's warning (test)", true },  // G30-3.6 (kombi.h warnLanes); the old file is not read
  { "kombi_pos_dest", 396, 397, "Lane position as before (may blink)", true },  // G30-2.7 (rgkombi.cpp, kombi.h posDest)
  // G30-3.9: NEXTHUD (src/nexthud.h, its loop started by boot.sh; it reads these every 2 s)
  { "nexthud_off", 419, 420, "NEXTHUD on", false },
  { "nexthud_artist", 423, 424, "NEXTHUD: show the artist", true },  // v1.0 (was the warning pause of G30-3.9 / 3.10)
  { "nexthud_no_song", 427, 428, "NEXTHUD: show the song", false },
  { "nexthud_no_clock", 431, 432, "NEXTHUD: show the time", false },
  { "nexthud_no_date", 435, 436, "NEXTHUD: show the date", false },  // v1.0
  { "nexthud_side", 439, 440, "NEXTHUD: the car from the side", true },  // v1.0: off = from the front
  { "nexthud_wheels", 443, 444, "NEXTHUD: the wheels turning", true },   // v1.0: the side view's wheels
  { "nexthud_no_intro", 447, 448, "NEXTHUD: the greeting", false },  // v1.0
  { "nexthud_no_place", 451, 452, "NEXTHUD: show the place", false },  // v1.0
  { "nexthud_no_drive", 455, 456, "NEXTHUD: show the drive time", false },  // v1.0
  { "nexthud_no_dist", 459, 460, "NEXTHUD: show the distance", false },  // v1.0
  { "nexthud_split", 463, 464, "NEXTHUD: the song on its own line", true },  // v1.1
  { "nexthud_no_learn", 467, 468, "NEXTHUD: keep where the car's warnings come", false },  // v2.1 (v1.1 .. v2.0: nexthud_route_info)
  { "nexthud_legacy_route", 1030, 1031, "NEXTHUD: legacy route guidance (KOMBI arrows)", true },
  { "nexthud_no_turn_rear", 1070, 1071, "NEXTHUD: turn signal: the car turns to its rear", false },
  { "nexthud_song_once", 1102, 1103, "NEXTHUD: the song only 5 s when it changes", true },  // v3.14  // v3.5: on (no file) = the front car turns  // v2.9: on = the flat maneuver arrow instead of the AR road
  { "nexthud_no_cds", 1207, 1208, "Car data (gear, lamps, rpm; after a restart)", false },  // v1.5
  { "nexthud_gauges", 1270, 1271, "NEXTHUD: the Sport gauges in every drive mode", true },
  { "nexthud_mtv_engine", 1440, 1441, "NEXTHUD: M TrackView: torque, power, temperatures, range", true },  // v1.7.8
  { "nexthud_wide", 1654, 1655, "NEXTHUD: drive view: the wide view (map, time, song beside the road)", true },  // v2.0.2-test38
  { "nexthud_black_car", 1658, 1659, "NEXTHUD: the car black", true },  // v2.0.2-test54
  { "nexthud_lane_row", 1662, 1663, "NEXTHUD: the car's own lanes under the speed line (test)", true },  // v2.0.4
};
const unsigned kActTuneReset = 202;
const unsigned kActVoice = 1279, kModelVoice = 1280;  // v1.7: "CarPlay voice without a route" (voice.h)
const char *const kTuneOther[] = { "kombi_feed_ms", "kombi_feed_slow" };  // no menu row; "Recommended settings" removes it too
// v1.7: NEXTHUD's info items, each on the top line (1), the bottom line (2) or off (0): one file each; a check box on each line's
// page (the same items on both); ticking one on a line takes it off the other
struct LineItem {
  const char *file;
  u32 def;
  unsigned action[2], model[2];  // the top / bottom line's check box
  const char *label;
};
const int kLineN = 7;
alignas(8) const LineItem kLines[kLineN] = {
  { "nexthud_line_date", 1, { 511, 551 }, { 518, 558 }, "date" },   { "nexthud_line_time", 1, { 512, 552 }, { 519, 559 }, "time" },
  { "nexthud_line_song", 2, { 513, 553 }, { 520, 560 }, "song" },   { "nexthud_line_artist", 2, { 514, 554 }, { 521, 561 }, "artist" },
  { "nexthud_line_place", 1, { 515, 555 }, { 522, 562 }, "place" }, { "nexthud_line_drive", 1, { 516, 556 }, { 523, 563 }, "drive time" },
  { "nexthud_line_dist", 1, { 517, 557 }, { 524, 564 }, "distance" },
};
// v2.1: during a route, its own items (the street, what is left, the seven): top (right of the distance), bottom (under the route), off
const int kRLineN = 9;
alignas(8) const LineItem kRLines[kRLineN] = {
  { "nexthud_rline_street", 1, { 731, 771 }, { 740, 780 }, "route: street" },  { "nexthud_rline_rem", 0, { 732, 772 }, { 741, 781 }, "route: left" },
  { "nexthud_rline_date", 0, { 733, 773 }, { 742, 782 }, "route: date" },      { "nexthud_rline_time", 0, { 734, 774 }, { 743, 783 }, "route: time" },
  { "nexthud_rline_song", 2, { 735, 775 }, { 744, 784 }, "route: song" },      { "nexthud_rline_artist", 2, { 736, 776 }, { 745, 785 }, "route: artist" },
  { "nexthud_rline_place", 0, { 737, 777 }, { 746, 786 }, "route: place" },    { "nexthud_rline_drive", 0, { 738, 778 }, { 747, 787 }, "route: drive time" },
  { "nexthud_rline_dist", 0, { 739, 779 }, { 748, 788 }, "route: distance" },
};

void cfgPath(const char *name, char *buf, unsigned cap) {
  snprintf(buf, cap, "%s/%s", kCfgDir, name);
}
// the radio button for the setting's file: none = the default; a value of no button (written by hand) = none lit
const int kTuneTheme = 17, kTuneRoute = 18, kTuneMtvGauge = 20;
int tuneLevel(int t);
int routeLevel() {
  char p[128];
  cfgPath(kTunes[kTuneRoute].file, p, sizeof p);
  u32 v = flagGet(p) ? flagNum(p, 0, 0, 100000) : 0;
  if (v != 1 && v != 9 && v != 10 && v != 11 && (v < 5 || v > 7))  // none yet (or the old 0): basic (v1.1 beta: 9 not shown, its own)
    v = 5;
  for (int k = 0; k < tuneCount(kTuneRoute); k++)  // v1.1 beta: the fifth (표시 안 함) too (was 4: its tick never showed)
    if (kTunes[kTuneRoute].val[k] == v)
      return k;
  return 0;
}
int tuneLevel(int t) {
  if (t == kTuneRoute)
    return routeLevel();
  if (t == kTuneTheme) {  // the themes no longer there (1 .. 6) show as 기본
    char q[128];
    cfgPath(kTunes[t].file, q, sizeof q);
    u32 kept = flagGet(q) ? flagNum(q, 0, 0, 100000) : 0;
    if (kept != 7 && kept != 8 && kept != 10 && kept != 11 && kept != 12)
      return 0;
  }
  char p[128];
  cfgPath(kTunes[t].file, p, sizeof p);
  if (!flagGet(p)) {
    if (kTunes[t].off) {
      char q[128];
      cfgPath(kTunes[t].off, q, sizeof q);
      if (flagGet(q))
        return 0;  // the switch file: off
    }
    return kTunes[t].def;
  }
  u32 v = flagNum(p, 0xffffffffu, 0, 100000);
  if (t == kTuneMtvGauge && v == 2)  // a kept 2 (v1.5-test's second bottom one): the bottom one
    v = 1;
  if (kTunes[t].action0 == 1283 && v == 2)  // a kept 2 (v1.7.1's x 2): large
    v = 1;
  if (kTunes[t].action0 == 1253 && v == 1)  // a kept 1 (v1.7's tests: petrol beside "automatic"): petrol
    v = 0;
  for (int k = 0; k < tuneCount(t); k++)
    if (kTunes[t].val[k] == v)
      return k;
  return -1;
}
void tuneModels(int t) {
  int lv = tuneLevel(t);
  for (int k = 0; k < tuneCount(t); k++)
    g_app->updateModel(tuneModel(t, k), k == lv);
}
bool flipOn(int f) {
  char p[128];
  cfgPath(kFlips[f].file, p, sizeof p);
  return flagGet(p) == kFlips[f].presentOn;
}
// a number into a setting's file (v1.7: apart from setTune, for the info lines too)
void writeNum(const char *name, u32 val) {
  alignas(8) char p[128], v[16];
  mkdir(kCfgDir, 0777);
  cfgPath(name, p, sizeof p);
  int n = snprintf(v, sizeof v, "%u", val);
  // info7: written whole to a side file, then renamed over the setting: the KOMBI worker, which reads the HUD info's every 2 s, never
  // reads it empty (truncated, not yet written); the plain write if the rename fails
  alignas(8) char tp[136];
  snprintf(tp, sizeof tp, "%s.new", p);
  int fd = open(tp, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  bool ok = false;
  if (fd >= 0) {
    ok = write(fd, v, (unsigned long)n) == n;
    close(fd);
    ok = ok && rename(tp, p) == 0;
    if (!ok)
      unlink(tp);
  }
  if (!ok) {
    fd = open(p, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd >= 0) {
      long w = write(fd, v, (unsigned long)n);
      (void)w;
      close(fd);
    }
  }
}
// v1.1 beta (the driver: "a change of the guidance style during a route must show at once"): a poke for nexthud, which reads its
// settings again at once when it sees it (else every 2 s); in /dev/shmem (RAM, no flash writes)
void pokeNexthud() {
  int fd = open("/dev/shmem/nexthud_cfg_now", O_WRONLY | O_CREAT | O_TRUNC, 0666);
  if (fd >= 0)
    close(fd);
}
// v1.7.3-test4: the gear row at the top or the bottom (nexthud_gear_line 1, 2) is now chosen in each bottom line's own page (2 there):
// the old choice carried over once
// v1.7.4: a route's gear is in its gauge page (nexthud_route_gauge 1): v1.7.3's own choice (nexthud_rbot_mode 2) too
void gearCarry() {
  char p[128];
  cfgPath("nexthud_gear_line", p, sizeof p);
  const u32 v = flagGet(p) ? flagNum(p, 0, 0, 100000) : 0;
  const bool old = v == 1 || v == 2;
  if (old) {
    writeNum("nexthud_bot_mode", 2);
    writeNum("nexthud_gear_line", 0);
  }
  cfgPath("nexthud_rbot_mode", p, sizeof p);
  const bool own = flagGet(p) && flagNum(p, 0, 0, 100000) == 2;
  if (own)
    writeNum("nexthud_rbot_mode", 1);
  if (old || own) {
    writeNum("nexthud_route_gauge", 1);
    logLine("CarPlayMenu: the gear row's old place carried over to the bottom lines' pages");
  }
}
bool setTune(int t, int k) {
  alignas(8) char p[128];
  writeNum(kTunes[t].file, kTunes[t].val[k]);
  if (kTunes[t].off) {
    cfgPath(kTunes[t].off, p, sizeof p);
    unlink(p);
  }
  tuneModels(t);
  pokeNexthud();
  char b[160];
  snprintf(b, sizeof b, "CarPlayMenu: %s -> %s%u (%s)", kTunes[t].label, kTunes[t].val[k] || t >= kLaneTuneN ? "" : "off, ",
           kTunes[t].val[k], t < kLaneTuneN || t == kTuneRedraw ? "applies from the next route" : "applies at once");
  logLine(b);
  return true;
}
bool setFlip(int f) {
  char p[128];
  mkdir(kCfgDir, 0777);
  cfgPath(kFlips[f].file, p, sizeof p);
  bool on = !flipOn(f);                        // the new state
  flagSet(p, kFlips[f].presentOn ? on : !on);  // the file: on (presentOn) or off
  g_app->updateModel(kFlips[f].model, on);
  const bool nhOff = startsWith(kFlips[f].file, "nexthud_off");
  if (nhOff) {  // v2.0.3: at once, and off and on within its 2 s opens the HUD again all the same (a user's log of 2026-12-31: that was not seen)
    if (on) {
      const int fd = open("/dev/shmem/nexthud_reopen", O_WRONLY | O_CREAT | O_TRUNC, 0666);
      if (fd >= 0)
        close(fd);
    }
    pokeNexthud();
  }
  char b[160];
  snprintf(b, sizeof b, "CarPlayMenu: %s -> %s (%s)", kFlips[f].label, on ? "ON" : "OFF", nhOff ? "applies at once" : "applies from the next route");
  logLine(b);
  return true;
}
// v1.7: an info item's line: 0 off, 1 top, 2 bottom
u32 lineOf(const LineItem &t) {
  alignas(8) char p[128];
  cfgPath(t.file, p, sizeof p);
  return flagNum(p, t.def, 0, 2);
}
void lineModels(const LineItem &t) {
  u32 v = lineOf(t);
  g_app->updateModel(t.model[0], v == 1);
  g_app->updateModel(t.model[1], v == 2);
}
// ticked on line (1 top, 2 bottom): onto it (and off the other), or off it when there already (v2.1: kLines or kRLines)
bool setLine(const LineItem &t, u32 line) {
  u32 v = lineOf(t) == line ? 0 : line;
  writeNum(t.file, v);
  lineModels(t);
  // v3.17: one check for the song and its artist (the artist rows left the menu): the artist follows the song
  const LineItem *art = &t == &kLines[2] ? &kLines[3] : &t == &kRLines[4] ? &kRLines[5] : nullptr;
  if (art) {
    writeNum(art->file, v);
    lineModels(*art);
  }
  alignas(8) char b[128];
  pokeNexthud();
  snprintf(b, sizeof b, "CarPlayMenu: NEXTHUD %s -> %s (applies at once)", t.label, v == 1 ? "top line" : v == 2 ? "bottom line" : "off");
  logLine(b);
  return true;
}
bool tuneReset() {
  char p[128];
  for (int t = 0; t < kLaneTuneN; t++) {
    cfgPath(kTunes[t].file, p, sizeof p);
    unlink(p);
    if (kTunes[t].off) {
      cfgPath(kTunes[t].off, p, sizeof p);
      unlink(p);
    }
    tuneModels(t);
  }
  for (int f = 0; f < kLaneFlipN; f++) {
    cfgPath(kFlips[f].file, p, sizeof p);
    unlink(p);
    g_app->updateModel(kFlips[f].model, !kFlips[f].presentOn);
  }
  for (unsigned i = 0; i < sizeof kTuneOther / sizeof kTuneOther[0]; i++) {
    cfgPath(kTuneOther[i], p, sizeof p);
    unlink(p);
  }
  logLine("CarPlayMenu: Lane row tuning -> recommended settings (applies from the next route)");
  return true;
}
#define TUNE_STUB(t, k)                                \
  bool onTune##t##k(void *, const bmw::Parcel &) {     \
    return setTune(t, k);                              \
  }
TUNE_STUB(0, 0)
TUNE_STUB(0, 1)
TUNE_STUB(0, 2)
TUNE_STUB(0, 3)
TUNE_STUB(0, 4)  // info16: "Always, every junction" (info15 left its handler out: a tap stopped the HMI)
TUNE_STUB(1, 0)
TUNE_STUB(1, 1)
TUNE_STUB(1, 2)
TUNE_STUB(1, 3)
TUNE_STUB(2, 0)
TUNE_STUB(2, 1)
TUNE_STUB(2, 2)
TUNE_STUB(2, 3)
TUNE_STUB(3, 0)
TUNE_STUB(3, 1)
TUNE_STUB(3, 2)
TUNE_STUB(3, 3)
TUNE_STUB(4, 0)
TUNE_STUB(4, 1)
TUNE_STUB(4, 2)
TUNE_STUB(4, 3)
TUNE_STUB(5, 0)
TUNE_STUB(5, 1)
TUNE_STUB(5, 2)
TUNE_STUB(5, 3)
TUNE_STUB(6, 0)
TUNE_STUB(6, 1)
TUNE_STUB(6, 2)
TUNE_STUB(6, 3)
TUNE_STUB(6, 4)
TUNE_STUB(7, 0)
TUNE_STUB(7, 1)
TUNE_STUB(7, 2)
TUNE_STUB(7, 3)
TUNE_STUB(8, 0)  // G30-2.6: Redraw after a warning (3 s once; 1.5 s and 6 s)
TUNE_STUB(8, 1)
TUNE_STUB(8, 2)
TUNE_STUB(8, 3)
TUNE_STUB(9, 0)  // v1.7: NEXTHUD car picture
TUNE_STUB(9, 1)
TUNE_STUB(9, 2)
TUNE_STUB(9, 3)
TUNE_STUB(9, 4)  // v3.34: rear + close-up
TUNE_STUB(10, 0)  // v1.7: NEXTHUD top line, several
TUNE_STUB(10, 1)
TUNE_STUB(10, 2)
TUNE_STUB(10, 3)
TUNE_STUB(11, 0)  // v1.7: NEXTHUD bottom line, several
TUNE_STUB(11, 1)
TUNE_STUB(11, 2)
TUNE_STUB(11, 3)
TUNE_STUB(12, 0)  // v2.1: NEXTHUD route top line, several
TUNE_STUB(12, 1)
TUNE_STUB(12, 2)
TUNE_STUB(12, 3)
TUNE_STUB(13, 0)  // v2.1: NEXTHUD route bottom line, several
TUNE_STUB(13, 1)
TUNE_STUB(13, 2)
TUNE_STUB(13, 3)
TUNE_STUB(14, 0)  // v2.1: NEXTHUD speed warning
TUNE_STUB(14, 1)
TUNE_STUB(14, 2)
TUNE_STUB(14, 3)
TUNE_STUB(15, 0)  // v2.7: NEXTHUD greeting phrase
TUNE_STUB(15, 1)
TUNE_STUB(15, 2)
TUNE_STUB(15, 3)
TUNE_STUB(16, 0)  // v2.9: NEXTHUD gear row (off / top / bottom)
TUNE_STUB(16, 1)
TUNE_STUB(16, 2)
TUNE_STUB(16, 3)  // v3.3: the gear column
TUNE_STUB(18, 0)  // v3.14: NEXTHUD route guidance (the theme / the KOMBI's arrows)
TUNE_STUB(18, 1)
TUNE_STUB(18, 2)
TUNE_STUB(18, 3)
TUNE_STUB(18, 4)  // v1.1 beta: route guidance not shown
TUNE_STUB(18, 6)  // v1.8: the drive view
TUNE_STUB(18, 5)  // the basic one in the M colours
TUNE_STUB(21, 0)  // the M light's width
TUNE_STUB(21, 1)
TUNE_STUB(21, 2)
TUNE_STUB(21, 3)
TUNE_STUB(22, 0)  // the engine: automatic, petrol, diesel
TUNE_STUB(22, 1)
TUNE_STUB(22, 2)
TUNE_STUB(22, 3)
TUNE_STUB(23, 0)
TUNE_STUB(23, 1)
TUNE_STUB(23, 2)
TUNE_STUB(23, 3)
TUNE_STUB(24, 0)
TUNE_STUB(24, 1)
TUNE_STUB(24, 2)
TUNE_STUB(24, 3)
TUNE_STUB(25, 0)
TUNE_STUB(25, 1)
TUNE_STUB(25, 2)
TUNE_STUB(25, 3)
TUNE_STUB(26, 0)
TUNE_STUB(26, 1)
TUNE_STUB(26, 2)
TUNE_STUB(26, 3)
TUNE_STUB(27, 0)
TUNE_STUB(27, 1)
TUNE_STUB(27, 2)
TUNE_STUB(27, 3)
TUNE_STUB(28, 0)
TUNE_STUB(28, 1)
TUNE_STUB(28, 2)
TUNE_STUB(28, 3)
TUNE_STUB(28, 4)
TUNE_STUB(29, 0)  // v1.7.7: the colours with the lights on: automatic / off
TUNE_STUB(29, 1)
TUNE_STUB(30, 0)
TUNE_STUB(30, 1)
TUNE_STUB(30, 2)
TUNE_STUB(30, 3)
TUNE_STUB(19, 0)  // v1.1 beta: the distance screen
TUNE_STUB(19, 1)
TUNE_STUB(19, 2)
TUNE_STUB(19, 3)
TUNE_STUB(20, 0)  // v1.3 beta: M TrackView's gauge
TUNE_STUB(20, 1)
TUNE_STUB(20, 2)
TUNE_STUB(20, 3)
TUNE_STUB(17, 0)  // v3.3: NEXTHUD HUD theme
TUNE_STUB(17, 1)
TUNE_STUB(17, 2)
TUNE_STUB(17, 3)  // M TrackView
TUNE_STUB(17, 4)  // v3.36: close-up
TUNE_STUB(17, 5)  // v2.1: the M line
TUNE_STUB(31, 0)
TUNE_STUB(31, 1)
TUNE_STUB(31, 2)
TUNE_STUB(31, 3)
TUNE_STUB(32, 0)
TUNE_STUB(32, 1)
TUNE_STUB(32, 2)
TUNE_STUB(32, 3)
TUNE_STUB(33, 0)  // v2.0-test15: the real map on / off
TUNE_STUB(33, 1)
TUNE_STUB(33, 2)
TUNE_STUB(33, 3)
TUNE_STUB(34, 0)  // v2.1: the M line's shape
TUNE_STUB(34, 1)
TUNE_STUB(34, 2)
TUNE_STUB(34, 3)
TUNE_STUB(35, 0)  // v2.0.2: the M light's and the M line's range
TUNE_STUB(35, 1)
TUNE_STUB(35, 2)
TUNE_STUB(35, 3)
TUNE_STUB(36, 0)
TUNE_STUB(36, 1)
TUNE_STUB(36, 2)
TUNE_STUB(36, 3)
TUNE_STUB(37, 0)
TUNE_STUB(37, 1)
TUNE_STUB(37, 2)
TUNE_STUB(37, 3)
#undef TUNE_STUB
#define LINE_STUB(i)                                 \
  bool onLineTop##i(void *, const bmw::Parcel &) {   \
    return setLine(kLines[i], 1);                    \
  }                                                  \
  bool onLineBot##i(void *, const bmw::Parcel &) {   \
    return setLine(kLines[i], 2);                    \
  }
LINE_STUB(0)
LINE_STUB(1)
LINE_STUB(2)
LINE_STUB(3)
LINE_STUB(4)
LINE_STUB(5)
LINE_STUB(6)
#undef LINE_STUB
#define RLINE_STUB(i)                                \
  bool onRLineTop##i(void *, const bmw::Parcel &) {  \
    return setLine(kRLines[i], 1);                   \
  }                                                  \
  bool onRLineBot##i(void *, const bmw::Parcel &) {  \
    return setLine(kRLines[i], 2);                   \
  }
RLINE_STUB(0)
RLINE_STUB(1)
RLINE_STUB(2)
RLINE_STUB(3)
RLINE_STUB(4)
RLINE_STUB(5)
RLINE_STUB(6)
RLINE_STUB(7)
RLINE_STUB(8)
#undef RLINE_STUB
bool onFlip0(void *, const bmw::Parcel &) {
  return setFlip(0);
}
bool onFlip1(void *, const bmw::Parcel &) {
  return setFlip(1);
}
bool onFlip2(void *, const bmw::Parcel &) {
  return setFlip(2);
}
bool onFlip3(void *, const bmw::Parcel &) {
  return setFlip(3);
}
bool onFlip4(void *, const bmw::Parcel &) {
  return setFlip(4);
}
bool onFlip5(void *, const bmw::Parcel &) {
  return setFlip(5);
}
bool onFlip6(void *, const bmw::Parcel &) {
  return setFlip(6);
}
bool onFlip8(void *, const bmw::Parcel &) {  // G30-3.9: NEXTHUD on
  return setFlip(8);
}
bool onFlip9(void *, const bmw::Parcel &) {
  return setFlip(9);
}
bool onFlip10(void *, const bmw::Parcel &) {
  return setFlip(10);
}
bool onFlip11(void *, const bmw::Parcel &) {
  return setFlip(11);
}
bool onFlip12(void *, const bmw::Parcel &) {  // v1.0: NEXTHUD show the date
  return setFlip(12);
}
bool onFlip13(void *, const bmw::Parcel &) {  // v1.0: NEXTHUD side view
  return setFlip(13);
}
bool onFlip14(void *, const bmw::Parcel &) {  // v1.0: NEXTHUD wheels turning
  return setFlip(14);
}
bool onFlip15(void *, const bmw::Parcel &) {  // v1.0: NEXTHUD: the greeting
  return setFlip(15);
}
bool onFlip16(void *, const bmw::Parcel &) {  // v1.0: NEXTHUD: show the place
  return setFlip(16);
}
bool onFlip17(void *, const bmw::Parcel &) {  // v1.0: NEXTHUD: show the drive time
  return setFlip(17);
}
bool onFlip18(void *, const bmw::Parcel &) {  // v1.0: NEXTHUD: show the distance
  return setFlip(18);
}
bool onFlip19(void *, const bmw::Parcel &) {  // v1.1: NEXTHUD: the song on its own line
  return setFlip(19);
}
bool onFlip20(void *, const bmw::Parcel &) {  // v2.1: NEXTHUD: keep where the car's warnings come (v1.1: info in turn during a route)
  return setFlip(20);
}
bool onFlip21(void *, const bmw::Parcel &) {  // v2.9: NEXTHUD: legacy route guidance (flat arrow)
  return setFlip(21);
}
bool onFlip22(void *, const bmw::Parcel &) {  // v3.5: NEXTHUD: the front car turns to its rear for the turn signal
  return setFlip(22);
}
bool onFlip23(void *, const bmw::Parcel &) {  // v3.14: NEXTHUD: the song only 5 s when it changes
  return setFlip(23);
}
bool onFlip24(void *, const bmw::Parcel &) {  // v1.5: the car data on / off (after a restart)
  return setFlip(24);
}
bool onFlip25(void *, const bmw::Parcel &) {  // NEXTHUD: the Sport gauges in every drive mode
  return setFlip(25);
}
bool onFlip26(void *, const bmw::Parcel &) {  // v1.7.8: M TrackView: torque, power, temperatures, range
  return setFlip(26);
}
bool onFlip27(void *, const bmw::Parcel &) {  // v2.0.2-test48: the drive view's wide view (its row of test38 had no handler: nothing happened)
  return setFlip(27);
}
bool onFlip28(void *, const bmw::Parcel &) {  // v2.0.2-test54: the car's pictures black
  return setFlip(28);
}
bool onFlip29(void *, const bmw::Parcel &) {  // v2.0.4: the instruments' own lane row
  return setFlip(29);
}
bool onFlip7(void *, const bmw::Parcel &) {  // G30-2.7: Lane position as before
  return setFlip(7);
}
bool onTuneReset(void *, const bmw::Parcel &) {
  return tuneReset();
}

// own vtable: a copy of bmw::PluginApp's vtable with onInit replaced.
enum {
  kSlotOnInit = 22,
  kVtblSlots = 41
};  // vtable _ZTVN3bmw9PluginAppE = 0xac = 2 header + 41 slots
void *g_vtbl[2 + kVtblSlots];

// info16: mm-ipod's core (/var/dump/mm-ipod.core, by the system's dumper), once per new one, as hex into kLog, which the HU log
// collector prints: info15 stopped mm-ipod in a G30 and the collector cannot fetch a binary file. Read only; on its own thread, so
// the HMI's start does not wait; a file over 1 MB or already shown this boot (its size and checksum in /dev/shmem/carplaymenu-core_seen) is skipped.
void *coreThread(void *) {
  const char *path = "/var/dump/mm-ipod.core";
  int fd = open(path, 0);
  if (fd < 0)
    return 0;
  long size = lseek(fd, 0, 2 /* SEEK_END */);
  lseek(fd, 0, 0);
  long got = 0;
  u8 *buf = size > 0 && size <= (1 << 20) ? (u8 *)malloc((unsigned long)size) : 0;
  if (buf)
    while (got < size) {
      long r = read(fd, buf + got, (unsigned long)(size - got));
      if (r <= 0)
        break;
      got += r;
    }
  close(fd);
  if (!buf || got != size) {
    free(buf);
    return 0;
  }
  u32 h = 2166136261u;
  for (long i = 0; i < size; i++)
    h = (h ^ buf[i]) * 16777619u;
  char mark[48], seen[48] = { 0 }, mp[128];
  int mn = snprintf(mark, sizeof mark, "%ld %08x", size, h);
  // FULL-slim1: the mark in /dev/shmem (gone at a reboot, as kLog): the core is written again after each reboot, so a log taken any time
  // after one has it (info16 kept it in kCfgDir: the hex written before a reboot was lost with kLog and never written again)
  // v3.1: the mark kept in kCfgDir again: an old core (2026-12-17: one from the info15/16 days, the mm-ipod of rw/carplaymenu/bin)
  // was written whole into the log at every boot (2000 lines). Each core is shown once, at the boot after it was made (the USB log
  // copies the plugin log every minute, so a stick in the car keeps it).
  snprintf(mp, sizeof mp, "%s/core_seen", kCfgDir);
  int sf = open(mp, 0);
  if (sf >= 0) {
    long r = read(sf, seen, sizeof seen - 1);
    (void)r;
    close(sf);
  }
  bool same = true;
  for (int i = 0; i <= mn; i++)
    if (mark[i] != seen[i])
      same = false;
  if (same) {
    free(buf);
    return 0;
  }
  char line[200];
  snprintf(line, sizeof line, "CarPlayMenu: %s: %ld bytes (checksum %08x), as hex (core <offset>: 64 bytes)", path, size, h);
  logLine(line);
  int lf = open(kLog, O_WRONLY | O_CREAT | O_APPEND, 0666);
  if (lf >= 0) {
    static const char hx[] = "0123456789abcdef";
    for (long o = 0; o < size; o += 64) {
      int k = snprintf(line, sizeof line, "core %06lx: ", o);
      for (long i = o; i < o + 64 && i < size; i++) {
        line[k++] = hx[buf[i] >> 4];
        line[k++] = hx[buf[i] & 15];
      }
      line[k++] = '\n';
      long w = write(lf, line, (unsigned long)k);
      (void)w;
    }
    close(lf);
  }
  logLine("CarPlayMenu: mm-ipod.core end");
  int wf = open(mp, O_WRONLY | O_CREAT | O_TRUNC, 0666);
  if (wf >= 0) {
    long w = write(wf, mark, (unsigned long)mn);
    (void)w;
    close(wf);
  }
  free(buf);
  return 0;
}
// ---- v3.0: the car's own values for NEXTHUD from the head unit's Car Data Service (CDS) --------------------------------------
// The HMI's plugin framework lets a plugin subscribe to CDS properties by name (bmw::PluginApp::cdsAddPropertyChangedEventHandler);
// the values come back as JSON text on the plugin thread (this plugin's connector has asyncCallbacks yes). No socket, no sign-in:
// the same call the open NBT EVO plugins (NbtAad, nbt-evo-apps, the Gauge App) use for driving.gear. Read only. Both framework calls
// are looked up at run time (dlsym): a firmware without them only logs it, and the plugin still loads (a missing symbol would make
// the HMI refuse the whole plugin). The values go to /dev/shmem/nexthud.car, which NEXTHUD (in mm-ipod) reads. File
// nexthud_no_cds in the settings folder turns it off.
alignas(8) const char *const kCdsProps[31] = { "controls.turnSignal", "controls.headlights", "controls.lights", "driving.gear",
                                            "driving.brakeContact", "driving.mode",
                                            // v3.18: the parking sensors (the reverse view): each side's six zones, and their status
                                            "sensors.PDCRangeFront", "sensors.PDCRangeRear", "sensors.PDCStatus",
                                            // v3.21: the engine (the AR theme's sport screen) and the newer drive mode (driving.mode
                                            // never came on the 2026-12-18 drive)
                                            "engine.RPMSpeed", "engine.torque", "driving.mode35up",
                                            // v3.37: the first ones never came (2026-12-18, reversing too): the second pair
                                            "sensors.PDCRangeFront2", "sensors.PDCRangeRear2",
                                            // v3.38 (the driver: "the gear as S1, M2 in S / M"): driving.gear never says S or M
                                            "driving.shiftIndicator",
                                            // v3.43: S / M not in the gear nor the shift indicator (the M drive of 2026-12-18)
                                            "driving.drivingStyle",
                                            // v1.5: the 20 candidates of v3.50 / v3.66 (logged only: the lever, the pedal, the steering wheel ...)
                                            // are gone: about half of all the values that came, none of them on the HUD
                                            "driving.speedActual",
                                            // v1.7.7 (issue #26: the car's own radio and USB music on the HUD): a file of their own
                                            // (mediaWrite); the last four are only logged: which of them this car fills
                                            "entertainment.multimedia", "entertainment.radioStation", "entertainment.radioFrequency",
                                            "entertainment.md.statusMetaInfo", "entertainment.md.statusCurrentSource",
                                            "entertainment.tuner.statusCurrentSource", "entertainment.descriptionCurrentSource",  // test72: was rhmi.*, never told; only logged
                                            // v1.8-test27: the way it points, also standing (the map from the first fix on); its place
                                            "navigation.GPSExtendedInfo", "navigation.GPSPosition",
                                            // v1.7.8 (issue #27): the coolant and the oil, the range
                                            "engine.temperature", "sensors.fuel",
                                            "vehicle.units", "vehicle.time",
                                            // v2.0.3 (the driver: "with the driver assistance on the way as a rainbow"): the cruise control, "status"
                                            // 0 off, 1 waiting, 2 on, 7 not known (BMWAppKit's header), "desiredSpeed"; nothing tells the steering's help
                                            "controls.cruiseControl" };  // v2.0.2-test39 (issue #36): the car's own clock  // v2.0 (issue #29): the car's language in it  // v3.82: the car's own speed, km/h
enum { kCdsTurn, kCdsHead, kCdsLights, kCdsGear, kCdsBrake, kCdsMode, kCdsPdcF, kCdsPdcR, kCdsPdcS, kCdsRpm, kCdsTorque, kCdsMode35, kCdsPdcF2, kCdsPdcR2, kCdsShift, kCdsStyle, kCdsSpeed, kCdsMedia, kCdsStation, kCdsFreq, kCdsMedia2, kCdsSrc2, kCdsMedia3, kCdsSrc3, kCdsGeo, kCdsPos, kCdsTemp, kCdsFuel, kCdsUnits, kCdsTime, kCdsCruise, kCdsN, kCdsCand0 = kCdsN, kCdsFast0 = kCdsN };  // v1.5: no candidates
// v3.50: the gear lever test (menu Update and tools): its start (CLOCK_MONOTONIC ms, 0 none), in the car file for NEXTHUD's steps;
// 5 s to get ready, seven steps of 15 s, 5 s "done" (nexthud.h kGtTotal; v3.72: S and M only)
const u32 kGtTotal = 115000;
alignas(8) u32 g_gtStart = 0;
alignas(8) u32 g_cdsLogMs[40];  // v3.66: 40 (37 values)  // v3.50: each value's last logged time (the fast ones once a second)
alignas(8) bool g_gtSummed = true;
const u32 kCdsText = 400;  // v1.7.7: 400 (a song's names in UTF-8), was 160
alignas(8) char g_cdsVal[kCdsN][kCdsText];
alignas(8) u32 g_cdsCount[kCdsN];
struct CdsDelegate {  // bmw::Delegate<bool, const bmw::BasicString<unsigned short>&, void, void, void>: object + stub
  void *object;
  bool (*stub)(void *, const void *);
};
typedef void (*CdsAddFn)(bmw::PluginApp *, bmw::BasicString<char> &, unsigned, const CdsDelegate &);
typedef void (*PostFn)(bmw::PluginApp *, void *, unsigned);
CdsAddFn g_cdsAdd;
PostFn g_post;
alignas(8) void *g_runVtbl[5];  // bmw::Runnable's vtable copied: [offset, typeinfo, D1, D0, run]
struct RunObj {
  void **vptr;
};
alignas(8) RunObj g_run;
bool g_cdsDone;

// the number after "key": in a CDS value's JSON text; -1 none
int cdsNum(const char *s, const char *key) {
  u32 kn = 0;
  while (key[kn])
    kn++;
  for (const char *q = s; *q; q++) {
    if (*q != '"')
      continue;
    u32 k = 0;
    while (k < kn && q[1 + k] == key[k])
      k++;
    if (k < kn || q[1 + kn] != '"')
      continue;
    const char *v = q + 2 + kn;
    while (*v == ' ' || *v == ':')
      v++;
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

// v1.8-test29: a number of degrees as 1e-5 degree, 0 none
// a longitude in whole degrees with its sign (west below 0); 999: none (cdsDeg takes the east only)
int cdsWest(const char *s, const char *key) {
  u32 kn = 0;
  while (key[kn])
    kn++;
  for (const char *q = s; *q; q++) {
    if (*q != '"')
      continue;
    u32 k = 0;
    while (k < kn && q[1 + k] == key[k])
      k++;
    if (k < kn || q[1 + kn] != '"')
      continue;
    const char *v = q + 2 + kn;
    while (*v == ' ' || *v == ':')
      v++;
    const bool west = *v == '-';
    v += west;
    if (*v < '0' || *v > '9')
      return 999;
    int n = 0;
    for (; *v >= '0' && *v <= '9' && n < 1000; v++)
      n = n * 10 + (*v - '0');
    return n > 180 ? 999 : west ? -n : n;
  }
  return 999;
}
int cdsDeg(const char *s, const char *key) {
  u32 kn = 0;
  while (key[kn])
    kn++;
  for (const char *q = s; *q; q++) {
    if (*q != '"')
      continue;
    u32 k = 0;
    while (k < kn && q[1 + k] == key[k])
      k++;
    if (k < kn || q[1 + kn] != '"')
      continue;
    const char *v = q + 2 + kn;
    while (*v == ' ' || *v == ':')
      v++;
    int n = 0, d = -1;
    for (; (*v >= '0' && *v <= '9') || *v == '.'; v++) {
      if (*v == '.')
        d = 0;
      else if (d < 5) {
        n = n * 10 + (*v - '0');
        d += d >= 0;
        if (n > 18000000)
          return 0;
      } else {
        n += *v >= '5';  // the sixth: rounded
        break;
      }
    }
    if (d < 0)
      d = 0;
    for (; d < 5; d++)
      n *= 10;
    return n;
  }
  return 0;
}
// v3.5: the brake's value whatever its form (its key unknown until a log shows it): true / false, else the first number after a ':';
// -1 none yet
int cdsAny(const char *s) {
  for (const char *q = s; *q; q++) {
    if (q[0] == 't' && q[1] == 'r' && q[2] == 'u' && q[3] == 'e')
      return 1;
    if (q[0] == 'f' && q[1] == 'a' && q[2] == 'l' && q[3] == 's' && q[4] == 'e')
      return 0;
  }
  for (const char *q = s; *q; q++)
    if (*q == ':') {
      const char *v = q + 1;
      while (*v == ' ')
        v++;
      if (*v >= '0' && *v <= '9') {
        int n = 0;
        while (*v >= '0' && *v <= '9' && n < 100000)
          n = n * 10 + (*v++ - '0');
        return n;
      }
    }
  return -1;
}
// v3.68 (the driver: "the hazards, switched on the first time, were not shown"): the 2026-12-19 log: at the first press the CDS
// value flickered 3 0 3 0 3 0 within 0.5 s and then stayed 0 (the lamps blinking on) until a later steady 3. Such a flicker (two
// or more 3s each under 0.7 s, within 1.2 s) latches the hazards on until a steady 3 ends, a left / right signal, another flicker
// or 90 s. Read only: the car file's turn alone.
alignas(8) u32 g_hazRise[2] = { 0, 0 };
alignas(8) u32 g_hazOnMs = 0, g_hazLatchMs = 0;
alignas(8) int g_hazLast = 0;
alignas(8) bool g_hazLatch = false;
void hazardSeen(int v, u32 now) {
  if (v == 3 && g_hazLast != 3) {
    g_hazRise[0] = g_hazRise[1];
    g_hazRise[1] = now ? now : 1;
    g_hazOnMs = now ? now : 1;
  } else if (v == 0 && g_hazLast == 3) {
    u32 dur = now - g_hazOnMs;
    bool flicker = dur < 700 && g_hazRise[0] && now - g_hazRise[0] < 1200;
    if (flicker) {
      g_hazLatch = !g_hazLatch;
      g_hazLatchMs = now ? now : 1;
      g_hazRise[0] = g_hazRise[1] = 0;
      logLine(g_hazLatch ? "CarPlayMenu: the turn signal flickered 3 / 0: the hazards held on" : "CarPlayMenu: the turn signal flickered again: the hazards let go");
    } else if (dur >= 700 && g_hazLatch) {
      g_hazLatch = false;
      logLine("CarPlayMenu: a steady 3 ended: the hazards let go");
    }
  } else if ((v == 1 || v == 2) && g_hazLatch) {
    g_hazLatch = false;
    logLine("CarPlayMenu: a left / right signal: the hazards let go");
  }
  g_hazLast = v;
}
int turnOut(u32 now) {
  int v = cdsNum(g_cdsVal[kCdsTurn], "turnSignal");
  if (g_hazLatch && now - g_hazLatchMs >= 90000) {
    g_hazLatch = false;
    logLine("CarPlayMenu: the held hazards let go after 90 s");
  }
  return g_hazLatch && v <= 0 ? 3 : v;
}
// v1.7.7 (issue #26: no car data on some drives, gone after an install; no log then): what became of the car data, kept on the disk through
// restarts: <settings>/nexthud_car.log (begun again past 12 KB, at most 40 lines a start), with the wall clock
void carNote(const char *s) {
  logLine(s);
  alignas(8) static u32 n = 0;
  if (++n > 40)
    return;
  alignas(8) char p[128], b[300];
  alignas(8) hud_timespec wall;
  const u32 w = clock_gettime(0, &wall) == 0 ? (u32)wall.sec + 9 * 3600 : 0, d = w % 86400u;
  int l = snprintf(b, sizeof b, "day %u %02u:%02u:%02u up %u s: %s\n", w / 86400u, d / 3600, d / 60 % 60, d % 60, hud::nowMs() / 1000, s);
  if (l <= 0)
    return;
  if (l >= (int)sizeof b)
    l = sizeof b - 1;
  cfgPath("nexthud_car.log", p, sizeof p);
  int fd = open(p, O_WRONLY | O_CREAT | O_APPEND, 0666);
  if (fd < 0)
    return;
  if (lseek(fd, 0, 2) > 12288) {
    close(fd);
    fd = open(p, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0)
      return;
  }
  long k = write(fd, b, (u32)l);
  (void)k;
  close(fd);
}
// v1.7.7: whether the car data comes (carThread cdsWatch)
alignas(8) u32 g_cdsAsked = 0, g_cdsGood = 0, g_cdsAnyMs = 0, g_cdsFlow = 0, g_cdsBeat = 0;  // asked: how often; good: values that are no error
// all the values at once, whole (a side file renamed over it)
alignas(8) u32 g_lampBeat = 0;  // counts on while a lamp is lit: NEXTHUD takes a standing count (this thread gone) as "not known"
bool cdsError(const char *s);
void cdsWrite() {
  alignas(8) static char b[1536];  // v1.8-test37: 1424 (the beat, the way and the place)  // v1.7: 1344 (the lever, the mirrors); v3.50: 1152 (the gear test's line); v3.58: 1280, NEXTHUD reads 1300 (v1.7: 1400)  // v3.18: 240 -> 400 (the parking sensors); v3.20: 1024 (their raw values too); NEXTHUD reads 1100; v3.38: 1088 (the shift indicator)
  alignas(8) char pf[64], pr[64];
  alignas(8) static const char *const kZ[6] = { "outLeft", "left", "middleLeft", "middleRight", "right", "outRight" };
  // v3.37: the second pair when the first never came
  u32 fi = !g_cdsCount[kCdsPdcF] && g_cdsCount[kCdsPdcF2] ? (u32)kCdsPdcF2 : (u32)kCdsPdcF;
  u32 ri = !g_cdsCount[kCdsPdcR] && g_cdsCount[kCdsPdcR2] ? (u32)kCdsPdcR2 : (u32)kCdsPdcR;
  // v3.38 (the 2026-12-18 log): the second pair has eight zones, "left1" .. "left4", "right4" .. "right1" (left1 the outer left), in
  // cm, 253 nothing there, 254 off: into the six of the view, the middle two of each half by the nearer
  alignas(8) int z6[2][6];
  for (int s = 0; s < 2; s++) {
    u32 i = s ? ri : fi;
    if (i == (u32)kCdsPdcF2 || i == (u32)kCdsPdcR2) {
      alignas(8) static const char *const k8[8] = { "left1", "left2", "left3", "left4", "right4", "right3", "right2", "right1" };
      alignas(8) int v[8];
      for (int k = 0; k < 8; k++)
        v[k] = cdsNum(g_cdsVal[i], k8[k]);
      z6[s][0] = v[0], z6[s][1] = v[1];
      z6[s][2] = v[2] < 0 ? v[3] : v[3] < 0 ? v[2] : v[2] < v[3] ? v[2] : v[3];
      z6[s][3] = v[4] < 0 ? v[5] : v[5] < 0 ? v[4] : v[4] < v[5] ? v[4] : v[5];
      z6[s][4] = v[6], z6[s][5] = v[7];
    } else
      for (int k = 0; k < 6; k++)
        z6[s][k] = cdsNum(g_cdsVal[i], kZ[k]);
  }
  snprintf(pf, sizeof pf, "%d %d %d %d %d %d", z6[0][0], z6[0][1], z6[0][2], z6[0][3], z6[0][4], z6[0][5]);
  snprintf(pr, sizeof pr, "%d %d %d %d %d %d", z6[1][0], z6[1][1], z6[1][2], z6[1][3], z6[1][4], z6[1][5]);
  int n = snprintf(b, sizeof b, "nexthud-car 1\ngtest %u\nbeat %u\nlever %d %d\nlamps %d %d %u\nturn %d %u\nhead %d %u\nbrights %d\nparking %d\ngear %d %u\ncruise %d %d %u\nbrake %d %u\nmode %d %u\nghead %d %u\ngpos %d %d %u\nclock %d %d %d %d %d %d %d %u\n"  // clock: test39
                   "pdcf %s %u\npdcr %s %u\npdcs %d %u\n"
                   // v3.20: the raw values as they came (the first drive's car log was empty; v3.19's front / rear and mode never came)
                   "rawf %.70s\nrawr %.70s\nraws %.50s\nrawm %.50s\nrawf2 %.90s\nrawr2 %.90s\nrawsh %.50s\nrawds %.50s\n"  // v3.37: the second pair; v3.38: the shift indicator
                   "rpm %d %u\ntorque %d %u\nrawe %.60s | %.60s\nrawm35 %.60s\ncspeed %d %u\ntemps %d %d %d\nlang %d\nnight %d\nend\n",  // v3.21; v3.82: the car's speed
                   g_gtStart, g_cdsBeat, mir::leverNow(hud::nowMs()), mir::g_taps, mir::lampNow(false, hud::nowMs()), mir::lampNow(true, hud::nowMs()), g_lampBeat, turnOut(hud::nowMs()), g_cdsCount[kCdsTurn] + (g_hazLatch ? 1000000u : 0u), cdsNum(g_cdsVal[kCdsHead], "headlights"),
                   g_cdsCount[kCdsHead], cdsNum(g_cdsVal[kCdsLights], "brights"), cdsNum(g_cdsVal[kCdsLights], "parking"),
                   cdsNum(g_cdsVal[kCdsGear], "gear"), g_cdsCount[kCdsGear], cdsNum(g_cdsVal[kCdsCruise], "status"), cdsNum(g_cdsVal[kCdsCruise], "desiredSpeed"), g_cdsCount[kCdsCruise], cdsAny(g_cdsVal[kCdsBrake]), g_cdsCount[kCdsBrake],
                   cdsNum(g_cdsVal[kCdsMode], "mode") >= 0 ? cdsNum(g_cdsVal[kCdsMode], "mode") : cdsAny(g_cdsVal[kCdsMode35]),
                   g_cdsCount[kCdsMode] + g_cdsCount[kCdsMode35], cdsNum(g_cdsVal[kCdsGeo], "heading"), g_cdsCount[kCdsGeo], cdsDeg(g_cdsVal[kCdsPos], "latitude"), cdsDeg(g_cdsVal[kCdsPos], "longitude"), g_cdsCount[kCdsPos],
                   cdsNum(g_cdsVal[kCdsTime], "year"), cdsNum(g_cdsVal[kCdsTime], "month"), cdsNum(g_cdsVal[kCdsTime], "date"), cdsNum(g_cdsVal[kCdsTime], "hour"),
                   cdsNum(g_cdsVal[kCdsTime], "minute"), cdsNum(g_cdsVal[kCdsTime], "second"), cdsWest(g_cdsVal[kCdsPos], "longitude"), g_cdsCount[kCdsTime], pf, g_cdsCount[fi], pr, g_cdsCount[ri],
                   cdsNum(g_cdsVal[kCdsPdcS], "PDCStatus"), g_cdsCount[kCdsPdcS], g_cdsVal[kCdsPdcF][0] ? g_cdsVal[kCdsPdcF] : "-",
                   g_cdsVal[kCdsPdcR][0] ? g_cdsVal[kCdsPdcR] : "-", g_cdsVal[kCdsPdcS][0] ? g_cdsVal[kCdsPdcS] : "-",
                   g_cdsVal[kCdsMode][0] ? g_cdsVal[kCdsMode] : "-", g_cdsVal[kCdsPdcF2][0] ? g_cdsVal[kCdsPdcF2] : "-",
                   g_cdsVal[kCdsPdcR2][0] ? g_cdsVal[kCdsPdcR2] : "-", g_cdsVal[kCdsShift][0] ? g_cdsVal[kCdsShift] : "-",
                   g_cdsVal[kCdsStyle][0] ? g_cdsVal[kCdsStyle] : "-",
                   cdsAny(g_cdsVal[kCdsRpm]), g_cdsCount[kCdsRpm],
                   cdsAny(g_cdsVal[kCdsTorque]), g_cdsCount[kCdsTorque], g_cdsVal[kCdsRpm][0] ? g_cdsVal[kCdsRpm] : "-",
                   g_cdsVal[kCdsTorque][0] ? g_cdsVal[kCdsTorque] : "-", g_cdsVal[kCdsMode35][0] ? g_cdsVal[kCdsMode35] : "-",
                   cdsNum(g_cdsVal[kCdsSpeed], "speedActual"), g_cdsCount[kCdsSpeed],
                   g_cdsVal[kCdsTemp][0] && !cdsError(g_cdsVal[kCdsTemp]) ? cdsNum(g_cdsVal[kCdsTemp], "oil") : -99,  // v1.7.8: -99 none
                   g_cdsVal[kCdsTemp][0] && !cdsError(g_cdsVal[kCdsTemp]) ? cdsNum(g_cdsVal[kCdsTemp], "engine") : -99, cdsNum(g_cdsVal[kCdsFuel], "range"),
                   cdsNum(g_cdsVal[kCdsUnits], "language"), (int)hud::g_night);  // v2.0.2: the night mode the car gives CarPlay: -1 not told yet, 0 day, 1 night
  if (n <= 0)
    return;
  // v3.1: one fixed record written over the old one at offset 0, NUL padded (as rghook.c's route file): QNX's /dev/shmem has no
  // rename() (v3.0 wrote nexthud.car.tmp and the rename failed: NEXTHUD never saw a value), and O_TRUNC leaves a moment with an empty
  // file. NEXTHUD reads up to the first NUL and needs the header and the "end" line, so it never takes a cut record.
  // v3.58 (the error check: at their longest the raw values could fill it): cut, the record still ends with its "end" line (NEXTHUD
  // takes no record without it: every value would have stopped)
  if (n >= (int)sizeof b - 6) {
    n = (int)sizeof b - 6;
    b[n++] = '\n', b[n++] = 'e', b[n++] = 'n', b[n++] = 'd', b[n++] = '\n';
  }
  for (int i = n; i < (int)sizeof b; i++)
    b[i] = 0;
  int fd = open("/dev/shmem/nexthud.car", O_WRONLY | O_CREAT, 0666);
  long w = fd >= 0 ? write(fd, b, sizeof b) : -1;
  if (fd >= 0)
    close(fd);
  alignas(8) static bool failed = false;  // v1.7.7: told once, and once when it works again (written every 2 s anyway: the beat)
  if ((w != (long)sizeof b) != failed) {
    failed = !failed;
    carNote(failed ? (fd < 0 ? "CarPlayMenu: car data: nexthud.car cannot be opened" : "CarPlayMenu: car data: nexthud.car cannot be written") : "CarPlayMenu: car data: nexthud.car written again");
  }
}

// v1.5: every plugin's callbacks run on the HMI's few shared "Looper" threads (libCoreFramework's dispatcher, above the HMI's main
// thread). Only the one at the head of its idle list takes due work; when that one misses its wake-up it sleeps on (60 s) while the
// others go round with a wait of 0 and starve the whole HMI: the watchdog then restarts the head unit (another car, 2026-12-21 / 22:
// two Loopers at 40 % each, two asleep; the same analysis in NBT-AAD's PR #370). So: the callback below only puts the value into a
// ring (no file, no log), our own thread (carThread) does the rest, and it kicks the Loopers every 2 s.
struct CarEv {
  u32 seq, i, ms, n;  // seq: the ticket + 1 once whole
  char v[kCdsText];
};
const u32 kRing = 128;
alignas(8) CarEv g_ring[kRing];
alignas(8) volatile u32 g_ringHead = 0;
alignas(8) volatile bool g_carThread = false;  // our thread runs
alignas(8) bool g_carDirty = false;
bool carTake(u32 i, u32 now, const char *nv, u32 n);
// the CDS callback (a Looper thread; two may run at once): the value's UTF-16 JSON as ASCII into the ring
bool cdsChanged(void *obj, const void *val) {
  u32 i = (u32)(unsigned long)obj;
  if (i >= kCdsN || !g_carThread)
    return true;
  const u16 *p = val ? *(const u16 *const *)val : 0;  // BasicString's first member: its characters
  u32 t = __sync_fetch_and_add(&g_ringHead, 1u);
  CarEv &e = g_ring[t & (kRing - 1)];
  e.seq = 0;
  __sync_synchronize();
  u32 n = 0;
  if (i < kCdsMedia)
    while (p && p[n] && n + 1 < 160) {
      u16 c = p[n];
      e.v[n] = (c >= 0x20 && c < 0x7f) ? (char)c : '?';
      n++;
    }
  else  // v1.7.7: the songs' and stations' names: UTF-8
    for (u32 k = 0; p && p[k] && n + 4 < sizeof e.v; k++) {
      const u16 c = p[k];
      if (c < 0x20 || (c >= 0xD800 && c < 0xE000))
        e.v[n++] = c < 0x20 ? ' ' : '?';
      else if (c < 0x80)
        e.v[n++] = (char)c;
      else if (c < 0x800)
        e.v[n++] = (char)(0xC0 | c >> 6), e.v[n++] = (char)(0x80 | (c & 63));
      else
        e.v[n++] = (char)(0xE0 | c >> 12), e.v[n++] = (char)(0x80 | (c >> 6 & 63)), e.v[n++] = (char)(0x80 | (c & 63));
    }
  e.v[n] = 0;
  e.i = i, e.ms = hud::nowMs(), e.n = n;
  __sync_synchronize();
  e.seq = t + 1;
  return true;
}
bool sameText(const char *a, const char *b) {
  while (*a && *a == *b)
    a++, b++;
  return *a == *b;
}
bool cdsError(const char *s) {  // {"error":401}: the car knows the name and has no value
  for (; *s; s++)
    if (s[0] == '"' && s[1] == 'e' && s[2] == 'r' && s[3] == 'r' && s[4] == 'o' && s[5] == 'r' && s[6] == '"')
      return true;
  return false;
}
// the text of "key": in a CDS value's JSON (its escapes undone), without spaces at its ends; false: no such key
bool cdsText(const char *s, const char *key, char *out, u32 cap) {
  u32 kn = 0;
  while (key[kn])
    kn++;
  out[0] = 0;
  for (const char *q = s; *q; q++) {
    if (*q != '"')
      continue;
    u32 k = 0;
    while (k < kn && q[1 + k] == key[k])
      k++;
    if (k < kn || q[1 + kn] != '"')
      continue;
    const char *v = q + 2 + kn;
    while (*v == ' ' || *v == ':')
      v++;
    if (*v != '"')
      continue;
    v++;
    while (*v == ' ')
      v++;
    u32 n = 0;
    while (*v && *v != '"' && n + 4 < cap) {
      if (*v == '\\' && v[1]) {
        v++;
        if (*v == 'u') {
          u32 c = 0, h = 0;
          while (h < 4 && v[1 + h]) {
            const char x = v[1 + h];
            c = c << 4 | (u32)(x >= '0' && x <= '9' ? x - '0' : (x | 32) >= 'a' && (x | 32) <= 'f' ? (x | 32) - 'a' + 10 : 0);
            h++;
          }
          v += 1 + h;
          if (c < 0x80)
            out[n++] = c < 0x20 ? ' ' : (char)c;
          else if (c < 0x800)
            out[n++] = (char)(0xC0 | c >> 6), out[n++] = (char)(0x80 | (c & 63));
          else if (c < 0xD800 || c >= 0xE000)
            out[n++] = (char)(0xE0 | c >> 12), out[n++] = (char)(0x80 | (c >> 6 & 63)), out[n++] = (char)(0x80 | (c & 63));
          continue;
        }
        out[n++] = *v == 'n' || *v == 't' || *v == 'r' ? ' ' : *v;
        v++;
      } else
        out[n++] = *v++;
    }
    while (n && (out[n - 1] == ' ' || ((u8)out[n - 1] & 0xC0) == 0x80)) {  // spaces, and a character cut in the middle
      if (out[n - 1] == ' ') {
        n--;
        continue;
      }
      u32 b = n - 1;
      while (b && ((u8)out[b] & 0xC0) == 0x80)
        b--;
      const u8 h = (u8)out[b];
      const u32 want = h >= 0xF0 ? 4 : h >= 0xE0 ? 3 : h >= 0xC0 ? 2 : 1;
      if (n - b == want)
        break;
      n = b;
    }
    out[n] = 0;
    return true;
  }
  return false;
}
// v1.7.7: what the car itself plays, for NEXTHUD's song line: /dev/shmem/nexthud.media. The one that changed last counts (which source is
// on is not known yet); kind 1 a song (USB, Bluetooth), 2 the radio, 0 nothing; t: when it changed (CLOCK_MONOTONIC ms)
alignas(8) char g_medTitle[160], g_medArtist[128], g_medStation[96];
alignas(8) int g_medFreq = 0, g_medSrc = -1;  // v1.7.8: the multimedia value's "source": 1 the radio (44 USB music, 130 CarPlay, 0 none)
alignas(8) u32 g_medT = 0, g_radT = 0;
alignas(8) bool g_medLeft = false;  // the radio has just been left (mediaTake)
alignas(8) int g_cpOn = -1;     // hud.h g_entCp, settled
alignas(8) int g_radioOn = -1;  // the connection table's word (hud.h g_ent), settled: -1 not told, 0 not heard, 1 heard
void mediaWrite();
void mediaTake(u32 i, u32 now) {
  if (i > kCdsFreq || cdsError(g_cdsVal[i]))
    return;
  alignas(8) static char a[160], b[160];
  bool ch = false;
  if (i == kCdsMedia) {
    cdsText(g_cdsVal[i], "title", a, sizeof g_medTitle);
    cdsText(g_cdsVal[i], "artist", b, sizeof g_medArtist);
    if (!sameText(a, g_medTitle) || !sameText(b, g_medArtist))
      g_medT = now, ch = true;
    // v1.7.8 (the driver: "radio, USB, radio again: the HUD did not follow"): back on the radio only the source changes, the station
    // does not come again
    const int src = cdsNum(g_cdsVal[i], "source");
    if (src != g_medSrc) {
      alignas(8) static u32 first = 0;
      if (!first)
        first = now ? now : 1;
      // without the connection table: this value comes a change late (the driver, twice: "muted it stands there, playing it does not"): 1 is the radio
      // just left, unless it follows a song (USB, then the radio) or the start
      g_medLeft = src == 1 && !g_medTitle[0] && now - first > 3000;
      if (src == 1)
        g_radT = now, ch = true;
      else if (a[0])
        g_medT = now;
      g_medSrc = src, ch = true;
    }
    snprintf(g_medTitle, sizeof g_medTitle, "%s", a);
    snprintf(g_medArtist, sizeof g_medArtist, "%s", b);
  } else {
    const int f = i == kCdsFreq ? cdsNum(g_cdsVal[i], "radioFrequency") : cdsNum(g_cdsVal[i], "frequency");
    if (i == kCdsStation) {
      cdsText(g_cdsVal[i], "name", a, sizeof g_medStation);
      if (!sameText(a, g_medStation))
        g_radT = now, ch = true;
      snprintf(g_medStation, sizeof g_medStation, "%s", a);
    }
    if (f > 0 && f != g_medFreq)
      g_medFreq = f, g_radT = now, ch = true;
  }
  if (ch)
    mediaWrite();
}
void mediaWrite() {
  const bool song = g_medTitle[0] && g_medT, radio = (g_medStation[0] || g_medFreq > 0) && g_radT && (g_radioOn >= 0 ? g_radioOn == 1 : !g_medLeft && !g_medTitle[0]);
  const int kind = radio ? 2 : song ? 1 : 0;
  alignas(8) static char o[640];
  int n = snprintf(o, sizeof o, "nexthud-media 1\nkind %d\nt %u\nfreq %d\ntitle %s\nartist %s\nstation %s\ncp %d\nend\n", kind, kind == 1 ? g_medT : g_radT, g_medFreq,
                   g_medTitle, g_medArtist, g_medStation, g_cpOn);
  if (n <= 0 || n >= (int)sizeof o)
    return;
  for (int k = n; k < (int)sizeof o; k++)
    o[k] = 0;
  int fd = open("/dev/shmem/nexthud.media", O_WRONLY | O_CREAT, 0666);
  if (fd < 0)
    return;
  long w = write(fd, o, sizeof o);
  (void)w;
  close(fd);
}
void mediaStep(u32 now) {  // every pass of carThread: a change of the table stands for 0.7 s (a switch goes by an empty one), a prompt over the radio 12 s
  const int e = hud::g_ent;
  const u32 since = now - hud::g_entMs;
  if (e < 0 || since > 0x7fffffffu || since < (e == 2 ? 12000u : 700u))
    return;
  const int on = e == 1, cp = hud::g_entCp;
  if (on == g_radioOn && cp == g_cpOn)
    return;
  g_radioOn = on, g_cpOn = cp;
  alignas(8) char m[96];
  snprintf(m, sizeof m, "CarPlayMenu: t=%u the radio is %s (%d), the sound is %s", now / 1000, on ? "heard" : "not heard", e, cp == 1 ? "CarPlay's" : cp == 0 ? "the car's" : "nobody's");
  logLine(m);
  mediaWrite();
}
// a value taken from the ring (carThread): into its slot, logged (the first 40 of each, then every 200th)
bool carTake(u32 i, u32 now, const char *nv, u32 n) {
  char *d = g_cdsVal[i];
  bool same = true;  // v3.50: the candidates logged only when they change
  for (u32 k = 0; k <= n; k++) {
    if (d[k] != nv[k])
      same = false;
    d[k] = nv[k];
  }
  u32 c = ++g_cdsCount[i];
  g_cdsAnyMs = now ? now : 1;
  if (!cdsError(nv)) {
    if (!g_cdsGood++) {
      alignas(8) char m[160];
      snprintf(m, sizeof m, "CarPlayMenu: car data: the first value %s", kCdsProps[i]);
      carNote(m);
    }
    if (i == kCdsRpm)
      g_cdsFlow++;
  }
  if (i == kCdsTurn)
    hazardSeen(cdsNum(nv, "turnSignal"), now);  // v3.68
  if (i == kCdsRpm)
    mir::g_rpm = cdsAny(nv), mir::g_rpmMs = now;
  bool inTest = g_gtStart && now - g_gtStart < kGtTotal + 5000;  // v3.50: during the gear test every change, with the time
  bool want;
  if (i == kCdsTime)  // every 5 s
    want = c <= 3 || c % 720 == 0;
  else if (i >= kCdsMedia)
    want = !same && c <= 300;
  else if (i == kCdsSpeed)
    want = (c == 1 || !same) && now - g_cdsLogMs[i] >= 1000 && c <= 600;
  else
    want = c <= (i == kCdsGear ? 400u : i == kCdsBrake ? 100u : ((i >= kCdsPdcF && i <= kCdsPdcS) || i >= kCdsPdcF2) ? 300u : 40u) || c % 200 == 0 ||
           (inTest && !same && i != kCdsRpm && i != kCdsTorque);  // v3.18: the parking sensors 300 (their units, their no-object values)  // v3.5: the brake 100 (its form)  // v3.1: the gear 400 (every shift of a drive: the D gear numbers)
  // v1.5 (another car's restarts, the HMI's threads busy: are our values the cause?): how many of each came, once a minute
  alignas(8) static u32 tSum = 0, sumWas[kCdsN];
  if (!tSum)
    tSum = now ? now : 1;
  else if (now - tSum >= 60000) {
    alignas(8) char sb[240];
    int sn = snprintf(sb, sizeof sb, "CarPlayMenu: t=%u CDS in %u s:", now / 1000, (now - tSum) / 1000);
    u32 all = 0;
    for (u32 k = 0; k < (u32)kCdsN; k++) {
      u32 dc = g_cdsCount[k] - sumWas[k];
      sumWas[k] = g_cdsCount[k];
      all += dc;
      if (dc && sn > 0 && sn < (int)sizeof sb - 48) {
        const char *nm = kCdsProps[k];
        for (const char *q = nm; *q; q++)
          if (*q == '.')
            nm = q + 1;
        sn += snprintf(sb + sn, sizeof sb - (u32)sn, " %s %u", nm, dc);
      }
    }
    if (sn > 0 && sn < (int)sizeof sb - 16)
      snprintf(sb + sn, sizeof sb - (u32)sn, ", all %u", all);
    logLine(sb);
    tSum = now;
  }
  if (want) {
    g_cdsLogMs[i] = now;
    alignas(8) char b[240];
    snprintf(b, sizeof b, "CarPlayMenu: t=%u.%u CDS %s #%u = %s", now / 1000, now % 1000 / 100, kCdsProps[i], c, d);  // v3.50: the time
    logLine(b);
  }
  // v3.50: the rpm with the gear once a second the whole drive (S holds a gear to higher revs than D)
  if (i == kCdsRpm && now - g_cdsLogMs[i] >= 1000) {
    g_cdsLogMs[i] = now;
    alignas(8) char b[120];
    snprintf(b, sizeof b, "CarPlayMenu: t=%u rpm %d gear %d shift %d", now / 1000, cdsAny(g_cdsVal[kCdsRpm]), cdsNum(g_cdsVal[kCdsGear], "gear"),
             cdsAny(g_cdsVal[kCdsShift]));
    logLine(b);
  }
  // v3.50: the gear test's end: each candidate's count and last value (never came: #0)
  if (!g_gtSummed && g_gtStart && now - g_gtStart >= kGtTotal) {
    g_gtSummed = true;
    logLine("CarPlayMenu: gear lever test done: the candidates (count, last value):");
    for (u32 k = kCdsCand0; k < (u32)kCdsN; k++) {
      alignas(8) char b[240];
      snprintf(b, sizeof b, "CarPlayMenu:   %s #%u = %s", kCdsProps[k], g_cdsCount[k], g_cdsVal[k][0] ? g_cdsVal[k] : "-");
      logLine(b);
    }
  }
  if (i >= kCdsTemp) {  // v1.7.8
    g_carDirty = g_carDirty || !same;
    return true;
  }
  if (i >= kCdsMedia) {
    mediaTake(i, now);
    return true;
  }
  if (i >= kCdsCand0 && i != kCdsSpeed)
    return true;  // v3.50: the candidates are not in the car file (and the fast ones would rewrite it many times a second)
  if (i == kCdsSpeed) {  // v3.82: the car's own speed in the car file (NEXTHUD: M at a standstill; the GPS's is 0 in a car park),
    static u32 lastSpeed = 0, speedWas = 0xffffffffu;  // at most every 200 ms, at once from or to 0
    u32 t = now;
    u32 v = (u32)cdsNum(g_cdsVal[kCdsSpeed], "speedActual");
    bool edge = (v == 0) != (speedWas == 0);
    speedWas = v;
    if (!edge && t - lastSpeed < 200)
      return true;
    lastSpeed = t;
  }
  // v3.21: the engine's values come many times a second: the car file at most every 100 ms for them (each write is an open, a
  // 1 kB write and a close on the HMI's thread)
  if (i == kCdsRpm || i == kCdsTorque) {
    static u32 lastEngine = 0;
    u32 t = now;
    if (t - lastEngine < 100)
      return true;
    lastEngine = t;
  }
  g_carDirty = true;  // v1.5: written by carThread, once a pass
  return true;
}

// ---- v1.5: the Loopers' kick and watch (carThread) ------------------------------------------------------------------------------
typedef int (*NameFn)(int, char *, int);
typedef int (*PrioFn)(int, int);
typedef int (*CpuFn)(int, int *);
NameFn g_nameOf;    // pthread_getname_np
PrioFn g_setPrio;   // pthread_setschedprio
CpuFn g_cpuClock;   // pthread_getcpuclockid
alignas(8) int g_loopTid[8];
alignas(8) u32 g_loopN = 0;
alignas(8) void *g_kickVtbl[5];
alignas(8) RunObj g_kick;
alignas(8) volatile u32 g_kickRan = 0;
void kickRun(void *) { __sync_fetch_and_add(&g_kickRan, 1u); }  // on a Looper thread: only counts
// the HMI's Looper threads by their name (once, some seconds after the start)
void loopFind() {
  g_loopN = 0;
  if (!g_nameOf)
    return;
  for (int t = 1; t <= 64 && g_loopN < 8; t++) {
    alignas(8) char nm[104];
    for (u32 k = 0; k < sizeof nm; k++)
      nm[k] = 0;
    if (g_nameOf(t, nm, (int)sizeof nm - 1) != 0)
      continue;
    static const char want[] = "bmw::Looper";
    u32 k = 0;
    while (want[k] && nm[k] == want[k])
      k++;
    if (!want[k])
      g_loopTid[g_loopN++] = t;
  }
}
// each Looper's CPU time in 10 ms steps, into v; false: not known here
bool loopCpu(u32 *v) {
  if (!g_cpuClock || !g_loopN)
    return false;
  for (u32 k = 0; k < g_loopN; k++) {
    alignas(8) int clk = 0;
    alignas(8) hud_timespec ts;
    v[k] = 0;
    if (g_cpuClock(g_loopTid[k], &clk) != 0 || clock_gettime(clk, &ts) != 0)
      return false;
    v[k] = (u32)ts.sec * 100u + (u32)ts.nsec / 10000000u;
  }
  return true;
}
// a line kept through a restart: <settings>/nexthud_looper.log (at most 20 a start; begun again past 8 KB)
void loopNote(const char *s) {
  logLine(s);
  alignas(8) static u32 n = 0;
  if (++n > 20)
    return;
  alignas(8) char p[128];
  cfgPath("nexthud_looper.log", p, sizeof p);
  int fd = open(p, O_WRONLY | O_CREAT | O_APPEND, 0666);
  if (fd < 0)
    return;
  if (lseek(fd, 0, 2) > 8192) {
    close(fd);
    fd = open(p, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0)
      return;
  }
  u32 l = 0;
  while (s[l])
    l++;
  long w = write(fd, s, l);
  w = write(fd, "\n", 1);
  (void)w;
  close(fd);
}
void loopPrio(int prio) {
  u32 ok = 0;
  for (u32 k = 0; g_setPrio && k < g_loopN; k++)
    ok += g_setPrio(g_loopTid[k], prio) == 0;
  alignas(8) char b[120];
  snprintf(b, sizeof b, "CarPlayMenu: Looper threads: priority %d set on %u of %u", prio, ok, g_loopN);
  loopNote(b);
}
// what came last before a stall, for the note
void loopWhat(char *b, u32 cap, u32 now) {
  int n = snprintf(b, cap, "CarPlayMenu: before it:");
  for (u32 q = 0; q < 6 && n > 0 && n < (int)cap - 40; q++) {
    u32 h = g_ringHead;
    if (h <= q)
      break;
    const CarEv &e = g_ring[(h - 1 - q) & (kRing - 1)];
    if (e.i < kCdsN)
      n += snprintf(b + n, cap - (u32)n, " %s %u ms ago;", kCdsProps[e.i], now - e.ms);
  }
}
alignas(8) volatile u32 g_dvStuck = 0;  // v1.8-test1
void cdsWatch(u32 now, bool busy, bool woke);
void *carThread(void *) {
  u32 tail = 0, ranAt = 0, tKick = 0, tWait = 0, retries = 0, tLow = 0, worst = 0, slow = 0, t0 = hud::nowMs(), tMin = t0;
  alignas(8) static u32 cpuWas[8], cpuNow[8];
  bool have = false, noted = false, sent = false, told = false, wokeUp = false;
  u32 tPass = t0, evLast = 0;
  for (;;) {
    usleep(50000);
    u32 now = hud::nowMs();
    // this thread itself stood still (the head unit's standby, or held up): the waits start again, no false "stuck"
    if (now - tPass > 10000)
      wokeUp = true;  // v1.7.7
    if (now - tPass > 2000) {
      alignas(8) char b[120];
      snprintf(b, sizeof b, "CarPlayMenu: t=%u our thread stood still %u ms (standby?): the Looper watch starts again", now / 1000, now - tPass);
      logLine(b);
      tKick = tWait = now;
      if (tLow)
        tLow = now ? now : 1;
    }
    tPass = now;
    // the values that came
    alignas(8) static CarEv ev;
    for (u32 g = 0; g < kRing; g++) {
      u32 h = g_ringHead;
      if (h == tail)
        break;
      if (h - tail > kRing - 8)  // we were held up: the oldest ones are overwritten
        tail = h - (kRing - 8);
      const CarEv &e = g_ring[tail & (kRing - 1)];
      if (e.seq != tail + 1) {
        if ((int)(e.seq - (tail + 1)) > 0) {
          tail++;
          continue;
        }
        break;  // being written: at the next pass
      }
      __sync_synchronize();
      memcpy(&ev, &e, sizeof ev);
      __sync_synchronize();
      if (e.seq == tail + 1 && ev.i < kCdsN && ev.n < sizeof ev.v) {
        if (evLast && (int)(ev.ms - evLast) < 0)  // two came at once, their times the other way round
          ev.ms = evLast;
        evLast = ev.ms;
        carTake(ev.i, ev.ms, ev.v, ev.n);
      }
      tail++;
    }
    mediaStep(now);
    {  // v1.7: the mirrors' lamps and the gear lever: written as soon as they change (also when they go stale)
      alignas(8) static int was[4] = { -9, -9, -9, -9 };
      int is[4] = { mir::leverNow(now), mir::g_taps, mir::lampNow(false, now), mir::lampNow(true, now) };
      for (int k = 0; k < 4; k++)
        if (is[k] != was[k])
          was[k] = is[k], g_carDirty = true;
      alignas(8) static u32 tBeat = 0;
      if ((is[2] > 0 || is[3] > 0) && now - tBeat >= 500) {
        tBeat = now;
        g_lampBeat = g_lampBeat >= 9999 ? 0 : g_lampBeat + 1;
        g_carDirty = true;
      }
    }
    {  // v1.7.7: every 2 s anyway: NEXTHUD sees by the beat that the values are kept up (none for 10 s: not known any more)
      alignas(8) static u32 tLive = 0;
      if (now - tLive >= 2000)
        tLive = now, g_cdsBeat = g_cdsBeat >= 99999 ? 1 : g_cdsBeat + 1, g_carDirty = true;
    }
    if (g_carDirty) {
      g_carDirty = false;
      cdsWrite();
    }
    // the kick: an empty job every 2 s. A Looper that missed its wake-up gets a new one with it; not run within 300 ms: again
    if (now - t0 < 10000)
      continue;
    if (!g_loopN && !noted) {
      noted = true;
      loopFind();
      alignas(8) char b[160];
      snprintf(b, sizeof b, "CarPlayMenu: Looper watch: %u threads (first %d), name %s, priority %s, cpu %s", g_loopN, g_loopN ? g_loopTid[0] : 0,
               g_nameOf ? "yes" : "no", g_setPrio ? "yes" : "no", g_cpuClock ? "yes" : "no");
      logLine(b);
    }
    u32 ran = g_kickRan;
    if (sent && ran != ranAt) {  // it ran: the Loopers are awake
      u32 took = now - tWait;
      if (took > worst)
        worst = took;
      if (retries) {
        slow++;
        alignas(8) char b[160];
        snprintf(b, sizeof b, "CarPlayMenu: t=%u Looper: the empty job ran after %u ms and %u more kicks", now / 1000, took, retries);
        if (took >= 1000)
          loopNote(b);  // kept on the disk only when it was held up over 1 s (20 lines a start: short delays would fill them)
        else
          logLine(b);
      }
      sent = false;
      retries = 0;
      tKick = now;
    }
    if (!sent) {
      if (now - tKick >= 2000) {
        tKick = tWait = now;
        sent = true;
        told = false;
        ranAt = ran;
        g_post(g_app, &g_kick, 1);
      }
    } else if (now - tKick >= (retries < 40 ? 300u : 5000u)) {
      tKick = now;
      retries++;
      if (retries == 1) {
        alignas(8) char b[120];
        snprintf(b, sizeof b, "CarPlayMenu: t=%u Looper: an empty job waits %u ms: kicked again", now / 1000, now - tWait);
        logLine(b);
      }
      if (!told && now - tWait >= 1000) {
        told = true;
        alignas(8) char b[320];
        alignas(8) hud_timespec wall;
        u32 u = clock_gettime(0, &wall) == 0 ? (u32)wall.sec + 9 * 3600 : 0;
        snprintf(b, sizeof b, "CarPlayMenu: t=%u (%02u:%02u:%02u KST) Looper STUCK? an empty job waits %u ms, %u kicks", now / 1000, u / 3600 % 24,
                 u / 60 % 60, u % 60, now - tWait, retries);
        loopNote(b);
        loopWhat(b, sizeof b, now);
        loopNote(b);
      }
      g_post(g_app, &g_kick, 1);
    }
    cdsWatch(now, tLow || (sent && now - tWait >= 1000), wokeUp);
    wokeUp = false;
    // still stuck after 3 s: the Loopers below everything else, so that they cannot starve the HMI; back 10 s after they are well
    if (sent && now - tWait >= 3000 && !tLow) {
      g_dvStuck = g_dvStuck + 1;  // v1.8-test1
      tLow = now ? now : 1;
      loopPrio(9);
    } else if (tLow && sent && now - tWait >= 3000)
      tLow = now ? now : 1;
    else if (tLow && now - tLow >= 10000) {
      tLow = 0;
      loopPrio(11);
    }
    // once a minute: one line (the Loopers' CPU time, the slowest kick)
    if (now - tMin >= 60000) {
      alignas(8) char b[240];
      int n = snprintf(b, sizeof b, "CarPlayMenu: t=%u Looper: kick at most %u ms, late %u;", now / 1000, worst, slow);
      if (loopCpu(cpuNow)) {
        for (u32 k = 0; k < g_loopN && n > 0 && n < (int)sizeof b - 24; k++) {
          u32 dc = have ? cpuNow[k] - cpuWas[k] : cpuNow[k];
          n += snprintf(b + n, sizeof b - (u32)n, " %d %u.%02u s", g_loopTid[k], dc / 100, dc % 100);
          cpuWas[k] = cpuNow[k];
        }
        have = true;
      }
      logLine(b);
      tMin = now, worst = 0, slow = 0;
    }
  }
  return 0;
}

typedef void (*CdsRemoveFn)(bmw::PluginApp *, bmw::BasicString<char> &);
CdsRemoveFn g_cdsRemove;
void cdsRegister() {
  const bool again = g_cdsAsked != 0;
  g_cdsAsked++;
  for (u32 i = 0; i < kCdsN; i++) {
    bmw::BasicString<char> nm(kCdsProps[i]);
    if (again && g_cdsRemove)
      g_cdsRemove(g_app, nm);  // the old one first: never two of the same
    alignas(8) CdsDelegate dl;
    dl.object = (void *)(unsigned long)i;
    dl.stub = &cdsChanged;
    g_cdsAdd(g_app, nm, 0, dl);
  }
  logLine("CarPlayMenu: CDS: turnSignal, headlights, lights, gear, brakeContact, mode, PDCRangeFront / Rear (and 2), PDCStatus, the engine, the speed registered");
}
void runNoop(void *) {}
alignas(8) volatile bool g_cdsWant = false;  // v1.7.7: carThread wants the values asked for again
void runRun(void *) {  // the plugin thread, 1.5 s after onInit (as the open plugins do: the connector is up by then)
  if (!g_cdsDone || g_cdsWant) {
    g_cdsDone = true;
    g_cdsWant = false;
    cdsRegister();
  }
}
// v1.7.7 (issue #26): the values asked for once at the start and never again: when none came then, or they ended (the head unit's
// standby), there were none for the whole drive. Now asked for again (the old ones taken off first; each asking brings the values of the
// moment): none at all 15 s after an asking; none for 20 s while the car drives (the GPS speed) or its engine ran; 3 s after this
// thread stood still over 10 s (standby). A parked car's silence is no reason. Further apart each time it does not help (15 s .. 5 min), 60
// times a start at most, and never while the Loopers are held up (busy)
int gpsSpeed() {  // km/h x10 from NEXTHUD's state file (rgkombi.cpp); -1 not known
  alignas(8) static char b[2048];
  int fd = open("/dev/shmem/nexthud.state", 0);
  if (fd < 0)
    return -1;
  long n = read(fd, b, sizeof b - 1);
  close(fd);
  b[n > 0 ? n : 0] = 0;
  for (const char *q = b; *q; q++)
    if (q[0] == '\n' && q[1] == 's' && q[2] == 'p' && q[3] == 'e' && q[4] == 'e' && q[5] == 'd' && q[6] == '=') {
      int v = 0;
      for (q += 7; *q >= '0' && *q <= '9' && v < 100000; q++)
        v = v * 10 + (*q - '0');
      return q[-1] == '=' ? -1 : v;
    }
  return -1;
}
void cdsWatch(u32 now, bool busy, bool woke) {
  alignas(8) static u32 tLook = 0, tAsk = 0, gap = 15000, askedSeen = 0, goodAt = 0, flowAt = 0, tWake = 0;
  alignas(8) static bool lost = false, wake = false;
  if (woke)
    wake = true, tWake = now;
  if (now - tLook < 1000)
    return;
  tLook = now;
  if (g_cdsAsked != askedSeen) {  // an asking went through
    askedSeen = g_cdsAsked;
    tAsk = now;
    flowAt = g_cdsFlow;  // (goodAt: from before the asking: its answers may be here already)
    if (askedSeen == 1)
      carNote("CarPlayMenu: car data: asked for the values");
    return;
  }
  if (lost && g_cdsGood != goodAt) {
    lost = false;
    alignas(8) char m[120];
    snprintf(m, sizeof m, "CarPlayMenu: car data: values again after asking %u times", g_cdsAsked);
    carNote(m);
  }
  if (g_cdsFlow - flowAt >= 20)  // the engine speed runs: well
    gap = 15000;
  if (busy || g_cdsAsked >= 60)
    return;
  const u32 quiet = now - (g_cdsAnyMs && (int)(g_cdsAnyMs - tAsk) > 0 ? g_cdsAnyMs : tAsk);
  const char *why = 0;
  if (wake && now - tWake >= 3000)
    why = "the head unit woke";
  else if (now - tAsk < gap)
    return;
  else if (!g_cdsGood || g_cdsGood == goodAt)
    why = !g_cdsAsked ? "never asked yet" : g_cdsAnyMs && !g_cdsGood ? "only errors came" : "none came";
  else if (quiet >= 20000 && ((mir::g_rpm >= 300 && mir::g_rpm < 10000) || gpsSpeed() >= 50))
    why = "they ended while driving";
  if (!why)
    return;
  if (why[0] == 't' && why[4] != 'h')  // ended while driving: the old ones are not true any more (the gear, the lamps)
    for (u32 i = 0; i < kCdsMedia; i++)
      g_cdsVal[i][0] = 0, g_carDirty = true;
  alignas(8) char m[200];
  snprintf(m, sizeof m, "CarPlayMenu: car data: asked for again (%s; silent %u s, asked %u, values %u)", why, quiet / 1000, g_cdsAsked, g_cdsGood);
  carNote(m);
  wake = false;
  lost = true;
  goodAt = g_cdsGood;
  tAsk = now;
  gap = gap >= 150000 ? 300000 : gap * 2;
  g_cdsWant = true;
  g_post(g_app, &g_run, 1);
}
void *cdsSym(const char *name) {
  void *f = dlsym((void *)-2 /* RTLD_DEFAULT on QNX */, name);
  if (!f) {
    void *h = dlopen(0, 2);
    if (h)
      f = dlsym(h, name);
  }
  return f;
}
void steerStart();
void cdsStart(bmw::PluginApp *self) {
  alignas(8) char p[128];
  cfgPath("nexthud_no_cds", p, sizeof p);
  int fd = open(p, 0);
  if (fd >= 0) {
    close(fd);
    carNote("CarPlayMenu: CDS: off (nexthud_no_cds)");
    return;
  }
  g_cdsAdd = (CdsAddFn)cdsSym("_ZN3bmw9PluginApp33cdsAddPropertyChangedEventHandlerERNS_11BasicStringIcEEjRKNS_8DelegateIbRKNS1_ItEEvvvEE");
  g_cdsRemove = (CdsRemoveFn)cdsSym("_ZN3bmw9PluginApp36cdsRemovePropertyChangedEventHandlerERNS_11BasicStringIcEE");
  g_post = (PostFn)cdsSym("_ZN3bmw9PluginApp4postEPNS_8RunnableEj");
  void **base = (void **)cdsSym("_ZTVN3bmw8RunnableE");
  alignas(8) char b[160];
  snprintf(b, sizeof b, "CarPlayMenu: CDS: subscribe %s, post %s, Runnable vtable %s", g_cdsAdd ? "found" : "MISSING",
           g_post ? "found" : "MISSING", base ? "found" : "missing");
  logLine(b);
  carNote(b);
  if (!g_cdsAdd || !g_post)
    return;
  if (base)
    memcpy(g_runVtbl, base, sizeof g_runVtbl);
  else
    g_runVtbl[0] = g_runVtbl[1] = 0;
  g_runVtbl[2] = (void *)&runNoop;
  g_runVtbl[3] = (void *)&runNoop;
  g_runVtbl[4] = (void *)&runRun;
  g_run.vptr = g_runVtbl + 2;
  memcpy(g_kickVtbl, g_runVtbl, sizeof g_kickVtbl);
  g_kickVtbl[4] = (void *)&kickRun;
  g_kick.vptr = g_kickVtbl + 2;
  g_nameOf = (NameFn)cdsSym("pthread_getname_np");
  g_setPrio = (PrioFn)cdsSym("pthread_setschedprio");
  g_cpuClock = (CpuFn)cdsSym("pthread_getcpuclockid");
  int ct;
  g_carThread = true;
  if (pthread_create(&ct, 0, carThread, 0) != 0) {
    g_carThread = false;
    logLine("CarPlayMenu: CDS: our thread could not be started: off");
    return;
  }
  g_post(self, &g_run, 1500);
  steerStart();  // v1.8-test1
}

// ---- v1.8: the steering wheel's angle for the drive view's roads (driving.steeringWheel {"angle":-10.5,...} degrees): which way the car
// turns off as it does. Only once the drive view is chosen (theme or route style 11), and as little as can be on the HMI's Looper threads
// (v1.5: many values there held the head unit up): the callback takes one number out of the text; our own thread hands it to NEXTHUD
alignas(8) volatile int g_steer10 = 0;
alignas(8) volatile u32 g_steerN = 0;
alignas(8) volatile bool g_steerOff = false;
alignas(8) void *g_steerVtbl[5];
alignas(8) RunObj g_steerRunObj;
bool steerChanged(void *, const void *val) {
  if (g_steerOff)
    return true;
  const u16 *p = val ? *(const u16 *const *)val : 0;
  for (u32 i = 0; p && p[i] && i < 80; i++) {
    if (p[i] != '"' || p[i + 1] != 'a' || p[i + 2] != 'n' || p[i + 3] != 'g' || p[i + 4] != 'l' || p[i + 5] != 'e' || p[i + 6] != '"')
      continue;
    i += 7;
    while (p[i] == ' ' || p[i] == ':')
      i++;
    const bool neg = p[i] == '-';
    i += neg;
    if (p[i] < '0' || p[i] > '9')
      break;
    int v = 0;
    while (p[i] >= '0' && p[i] <= '9' && v < 100000)
      v = v * 10 + (p[i++] - '0');
    v *= 10;
    if (p[i] == '.' && p[i + 1] >= '0' && p[i + 1] <= '9')
      v += p[i + 1] - '0';
    if (v <= 9000)  // 900 degrees; more: no value
      g_steer10 = neg ? -v : v, g_steerN = g_steerN + 1;
    break;
  }
  return true;
}
void steerRun(void *) {  // the plugin thread
  bmw::BasicString<char> nm("driving.steeringWheel");
  alignas(8) CdsDelegate dl;
  dl.object = 0;
  dl.stub = &steerChanged;
  g_cdsAdd(g_app, nm, 0, dl);
}
bool steerWanted() {
  alignas(8) char p[128];
  cfgPath("nexthud_theme", p, sizeof p);
  if (flagGet(p) && flagNum(p, 0, 0, 100000) == 11)
    return true;
  cfgPath("nexthud_route_style", p, sizeof p);
  const int r = flagGet(p) ? (int)flagNum(p, 0, 0, 100000) : 0;
  return r == 11 || r == 5 || r == 10;  // v1.8-test19: the basic and the M light guidance too: on the map as well
}
void *steerThread(void *) {
  u32 t0 = hud::nowMs(), tLook = 0, was = 0, tW = 0, tNew = 0;
  bool sub = false, want = false;
  for (;;) {
    usleep(want ? 50000 : 500000);
    const u32 now = hud::nowMs();
    if (now - tLook >= 2000) {
      tLook = now;
      want = now - t0 > 25000 && g_cdsDone && steerWanted();
      if (g_dvStuck >= 2 && !g_steerOff) {
        g_steerOff = true;
        logLine("CarPlayMenu: the steering wheel's angle: off (the HMI's threads were held up twice)");
      }
      if (want && !sub && !g_steerOff) {
        sub = true;
        g_post(g_app, &g_steerRunObj, 1);
        logLine("CarPlayMenu: the steering wheel's angle: asked for (the drive view)");
      }
    }
    if (g_steerN != was)
      tNew = now;
    if (!want || g_steerOff || !g_steerN || (g_steerN == was && (now - tW < 1000 || now - tNew > 3000)))  // none for 3 s: the HMI is held up
      continue;
    if (!was) {
      alignas(8) char m[96];
      snprintf(m, sizeof m, "CarPlayMenu: the steering wheel's angle: comes (%d / 10 degrees)", g_steer10);
      logLine(m);
    }
    was = g_steerN, tW = now;
    alignas(8) char b[48];
    int n = snprintf(b, sizeof b, "steer %d %u end\n", g_steer10, now);
    for (int i = n < 0 ? 0 : n; i < 48; i++)
      b[i] = 0;
    const int fd = open("/dev/shmem/nexthud.steer", O_WRONLY | O_CREAT, 0666);
    if (fd < 0)
      continue;
    const long w = write(fd, b, sizeof b);
    (void)w;
    close(fd);
  }
  return 0;
}
void steerStart() {
  memcpy(g_steerVtbl, g_runVtbl, sizeof g_steerVtbl);
  g_steerVtbl[4] = (void *)&steerRun;
  g_steerRunObj.vptr = g_steerVtbl + 2;
  int t;
  if (pthread_create(&t, 0, steerThread, 0) != 0)
    logLine("CarPlayMenu: the steering wheel's angle: its thread could not be started");
}

bool onVoice(void *, const bmw::Parcel &) {
  bool on = voi::press();
  g_app->updateModel(kModelVoice, on);
  logLine(on ? "CarPlayMenu: CarPlay voice without a route -> ON (after a restart)" : "CarPlayMenu: CarPlay voice without a route -> OFF (after a restart)");
  return true;
}
bool appOnInit(bmw::PluginApp *self) {
  {
    int t;
    pthread_create(&t, 0, coreThread, 0);
  }
  typedef bool (*Stub)(void *, const bmw::Parcel &);
  static const Stub stubs[OPT_N] = { onFullscreen, onKnob, onPad,   onTap,    onTwo,  onZoom,
                                     onHud,        onFill, onBlink, onHudDbg, onNext, onLanes };
  static const Stub sens[3] = { onSensLow, onSensMid, onSensHigh };
  for (int i = 0; i < OPT_N; i++) {
    if (kHudOnly && !inHudMenu(i))
      continue;  // rows the HUD-only menu does not have
    if (i == OPT_FS || i == OPT_HUD)
      continue;  // v1.7.6: no rows any more
    bmw::ActionDelegate d;
    d.object = self;
    d.stub = stubs[i];
    self->addHandler(g_options[i].action, d);
  }
  for (int k = 0; k < 3; k++) {  // the HUD-only menu has them too (1.5.0, iDrive 6)
    bmw::ActionDelegate d;
    d.object = self;
    d.stub = sens[k];
    self->addHandler(kSens[k].action, d);
  }
  static const Stub cols[3] = { onColOrange, onColGrey, onColWhite };
  for (int k = 0; k < 3; k++) {
    bmw::ActionDelegate d;
    d.object = self;
    d.stub = cols[k];
    self->addHandler(kColours[k].action, d);
  }
  static const Stub cars[kCarN] = { onCar0, onCar1, onCar2, onCar3, onCar4, onCar5, onCar6 };
  for (int k = 0; k < kCarN; k++) {
    bmw::ActionDelegate d;
    d.object = self;
    d.stub = cars[k];
    self->addHandler(kCars[k].action, d);
  }
  {  // 1.6.5-lanes7: Lane row tuning, both menus
    static const Stub tunes[kTuneN][7] = { { onTune00, onTune01, onTune02, onTune03, onTune04 },
                                           { onTune10, onTune11, onTune12, onTune13 },
                                           { onTune20, onTune21, onTune22, onTune23 },
                                           { onTune30, onTune31, onTune32, onTune33 },
                                           { onTune40, onTune41, onTune42, onTune43 },
                                           { onTune50, onTune51, onTune52, onTune53 },
                                           { onTune60, onTune61, onTune62, onTune63, onTune64 },
                                           { onTune70, onTune71, onTune72, onTune73 },
                                           { onTune80, onTune81, onTune82, onTune83 },
                                           { onTune90, onTune91, onTune92, onTune93, onTune94 },
                                           { onTune100, onTune101, onTune102, onTune103 },
                                           { onTune110, onTune111, onTune112, onTune113 },
                                           { onTune120, onTune121, onTune122, onTune123 },
                                           { onTune130, onTune131, onTune132, onTune133 },
                                           { onTune140, onTune141, onTune142, onTune143 },
                                           { onTune150, onTune151, onTune152, onTune153 },
                                           { onTune160, onTune161, onTune162, onTune163 },
                                           { onTune170, onTune171, onTune172, onTune173, onTune174, onTune175 },
                                           { onTune180, onTune181, onTune182, onTune183, onTune184, onTune185, onTune186 },
                                           { onTune190, onTune191, onTune192, onTune193 },
                                           { onTune200, onTune201, onTune202, onTune203 },
                                           { onTune210, onTune211, onTune212, onTune213 },
                                           { onTune220, onTune221, onTune222, onTune223 },
                                           { onTune230, onTune231, onTune232, onTune233 },
                                           { onTune240, onTune241, onTune242, onTune243 },
                                           { onTune250, onTune251, onTune252, onTune253 },
                                           { onTune260, onTune261, onTune262, onTune263 },
                                           { onTune270, onTune271, onTune272, onTune273 },
                                           { onTune280, onTune281, onTune282, onTune283, onTune284 },
                                           { onTune290, onTune291 },
                                           { onTune300, onTune301, onTune302, onTune303 },
                                           { onTune310, onTune311, onTune312, onTune313 },
                                           { onTune320, onTune321, onTune322, onTune323 },
                                           { onTune330, onTune331, onTune332, onTune333 },
                                           { onTune340, onTune341, onTune342, onTune343 },
                                           { onTune350, onTune351, onTune352, onTune353 },
                                           { onTune360, onTune361, onTune362, onTune363 },
                                           { onTune370, onTune371, onTune372, onTune373 } };
    for (int t = 0; t < kTuneN; t++)
      for (int k = 0; k < tuneCount(t); k++) {
        if (!tunes[t][k])
          continue;  // info16: never a handler without a function
        bmw::ActionDelegate d;
        d.object = self;
        d.stub = tunes[t][k];
        self->addHandler(tuneAction(t, k), d);
      }
    static const Stub flips[] = { onFlip0, onFlip1, onFlip2, onFlip3, onFlip4, onFlip5, onFlip6, onFlip7, onFlip8, onFlip9, onFlip10, onFlip11, onFlip12, onFlip13, onFlip14, onFlip15, onFlip16, onFlip17, onFlip18, onFlip19, onFlip20, onFlip21, onFlip22, onFlip23, onFlip24, onFlip25, onFlip26, onFlip27, onFlip28, onFlip29 };
    static_assert(sizeof flips / sizeof *flips == kFlipN, "a check box without a handler");
    for (int f = 0; f < kFlipN; f++) {
      bmw::ActionDelegate d;
      d.object = self;
      d.stub = flips[f];
      self->addHandler(kFlips[f].action, d);
    }
    static const Stub lines[kLineN][2] = { { onLineTop0, onLineBot0 }, { onLineTop1, onLineBot1 }, { onLineTop2, onLineBot2 },
                                           { onLineTop3, onLineBot3 }, { onLineTop4, onLineBot4 }, { onLineTop5, onLineBot5 },
                                           { onLineTop6, onLineBot6 } };  // v1.7
    for (int i = 0; i < kLineN; i++)
      for (int l = 0; l < 2; l++) {
        bmw::ActionDelegate d;
        d.object = self;
        d.stub = lines[i][l];
        self->addHandler(kLines[i].action[l], d);
      }
    static const Stub rlines[kRLineN][2] = { { onRLineTop0, onRLineBot0 }, { onRLineTop1, onRLineBot1 }, { onRLineTop2, onRLineBot2 },
                                             { onRLineTop3, onRLineBot3 }, { onRLineTop4, onRLineBot4 }, { onRLineTop5, onRLineBot5 },
                                             { onRLineTop6, onRLineBot6 }, { onRLineTop7, onRLineBot7 }, { onRLineTop8, onRLineBot8 } };  // v2.1
    for (int i = 0; i < kRLineN; i++)
      for (int l = 0; l < 2; l++) {
        bmw::ActionDelegate d;
        d.object = self;
        d.stub = rlines[i][l];
        self->addHandler(kRLines[i].action[l], d);
      }
    bmw::ActionDelegate r;
    r.object = self;
    r.stub = onTuneReset;
    self->addHandler(kActTuneReset, r);
    bmw::ActionDelegate vo;
    vo.object = self;
    vo.stub = onVoice;
    self->addHandler(kActVoice, vo);
  }
  {  // both menus (1.5.0: the HUD-only install has restart.sh too, for the touchpad's carplay.ini)
    bmw::ActionDelegate r;
    r.object = self;
    r.stub = onRestart;
    self->addHandler(kActRestart, r);
    if (g_safe && flagGet("/dev/shmem/carplaymenu-saferow"))  // v2.0.3-test67: the row boot.sh puts at the menu's top in safe mode
      self->addHandler(1666, r);
    bmw::ActionDelegate u;  // G30-3.0
    u.object = self;
    u.stub = onUsbUpdate;
    self->addHandler(kActUsb, u);
    bmw::ActionDelegate g;
    g.object = self;
    g.stub = onGoBack;
    self->addHandler(kActBack, g);
    bmw::ActionDelegate x;  // v1.5.1 beta
    x.object = self;
    x.stub = onRemove;
    self->addHandler(kActRemove, x);
    bmw::ActionDelegate m;  // v1.8: the map
    m.object = self;
    m.stub = onMapInfo;
    self->addHandler(kActMapInfo, m);
    m.stub = onMapUsb;
    self->addHandler(kActMapUsb, m);
    m.stub = onMapDel;
    self->addHandler(kActMapDel, m);
    m.stub = onCamRun;
    self->addHandler(kActCamRun, m);
  }
  bool ok = self->onInit();  // non-virtual call = the base implementation
  cdsStart(self);  // v3.0: the car data for NEXTHUD (CDS), 1.5 s later on the plugin thread
  for (int i = 0; i < OPT_N; i++)
    if (i != OPT_FS && i != OPT_HUD && (!kHudOnly || inHudMenu(i)))
      self->updateModel(g_options[i].model, g_options[i].on);
  int lv = sensLevel(padMm());
  for (int k = 0; k < 3; k++)
    self->updateModel(kSens[k].model, k == lv);
  int cl = colourLevel();
  for (int k = 0; k < 3; k++)
    self->updateModel(kColours[k].model, k == cl);
  int ct = carLevel();
  for (int k = 0; k < kCarN; k++)
    self->updateModel(kCars[k].model, k == ct);
  gearCarry();
  for (int t = 0; t < kTuneN; t++) {  // 1.6.5-lanes7
    int tl = tuneLevel(t);
    for (int k = 0; k < tuneCount(t); k++)
      self->updateModel(tuneModel(t, k), k == tl);
  }
  for (int f = 0; f < kFlipN; f++)
    self->updateModel(kFlips[f].model, flipOn(f));
  self->updateModel(kModelVoice, voi::ticked());
  {
    const int fd = open("/dev/shmem/nexthud.camrun", 0);  // the HMI started again within one start of the car
    if (fd >= 0)
      close(fd);
    self->updateModel(kModelCamRun, fd >= 0);
  }
  for (int i = 0; i < kLineN; i++) {  // v1.7
    u32 v = lineOf(kLines[i]);
    self->updateModel(kLines[i].model[0], v == 1);
    self->updateModel(kLines[i].model[1], v == 2);
  }
  for (int i = 0; i < kRLineN; i++) {  // v2.1
    u32 v = lineOf(kRLines[i]);
    self->updateModel(kRLines[i].model[0], v == 1);
    self->updateModel(kRLines[i].model[1], v == 2);
  }
  logLine("CarPlayMenu: onInit, handlers registered");
  return ok;
}

}  // namespace

extern "C" void *CarPlayMenu_create(bmw::IDispatcher &disp, const char *name, const bmw::Bundle &params,
                                    const bmw::Bundle &config) {
  void *obj = malloc(0x200);
  if (!obj)
    return 0;
  memset(obj, 0, 0x200);
  new (obj) bmw::PluginApp(disp, bmw::BasicString<char>(name ? name : "CarPlayMenu"), 1, 0, bmw::RHMI_INTERFACE_VERSION_1, params,
                           config);
  void **base = *reinterpret_cast<void ***>(obj);  // bmw::PluginApp's vtable (entry point)
  memcpy(g_vtbl, base - 2, sizeof(g_vtbl));        // [offset-to-top, typeinfo, 41 slots]
  g_vtbl[2 + kSlotOnInit] = reinterpret_cast<void *>(&appOnInit);
  *reinterpret_cast<void ***>(obj) = g_vtbl + 2;
  g_app = reinterpret_cast<bmw::PluginApp *>(obj);
  logLine("CarPlayMenu: create ok");
  mkdir(kCfgDir, 0777);
  flagSet("/var/opt/hmi/data/rw/carplaymenu/menu_started", true);  // v1.7.2: this car starts the menu: boot.sh's guard may count on it
  detectBuild();
  loadOptions();
  g_safe = flagGet(kSafeMode);
  applyAtStart();
  startStableTimer();  // boot.sh's bootloop guard: boot_pending goes after kStableS
  return obj;
}
extern "C" void CarPlayMenu_destroy(void *app) {
  if (!app)
    return;
  void **vt = *reinterpret_cast<void ***>(app);  // vtable[0] = complete destructor (~D1), without free
  reinterpret_cast<void (*)(void *)>(vt[0])(app);
  free(app);
}

struct pai {
  unsigned version;
  const char *name;
  const char *vendor;
  unsigned rhmi;
  void *create;
  void *destroy;
};
__attribute__((used, visibility("default"))) struct pai pluginAppInfo = {
  1, "CarPlay Advanced Settings", "CarPlay Advanced", 1, (void *)CarPlayMenu_create, (void *)CarPlayMenu_destroy
};
