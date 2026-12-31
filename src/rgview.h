/* rgview.h — the iPhone's current route guidance as librghook.so (src/rghook.c, C) hands it to its KOMBI sender
   (src/rgkombi.cpp, kombi.h): the same fields hud.h reads from the routeguidance file, taken under rghook's lock. */
#ifndef RGVIEW_H
#define RGVIEW_H

#ifdef __cplusplus
extern "C" {
#endif

struct rg_lane { unsigned status, na; int hl, ang[4]; };   /* status 0 not good, 1 good, 2 preferred; hl 1000 = none */
struct rg_view {
  int active, hold;              /* a maneuver on an active route (route state 1, 5, 6); Loading / Locating (3, 4): keep the last */
  unsigned index, type, side;    /* maneuver index, iAP2 maneuver type, driving side (1 = left-hand traffic) */
  int angle;                     /* exit angle, positive = right */
  unsigned dist, units;          /* metres to the maneuver, iAP2 units of the iPhone's text (0 km, 1 mi, 2 m, 3 yd, 4 ft) */
  char dist_s[32], road[128];    /* the iPhone's distance text ("450 m"), the maneuver's road (else the current road) */
  unsigned char roadfb;          /* 1 = road is the current road (the maneuver names none): it changes as the car drives */
  char exitno[16];               /* the maneuver's exit number (ExitInfo, else "Take exit 23B" -> "23B"), "" = none */
  unsigned nl;                   /* lanes the iPhone shows now, left to right */
  struct rg_lane lanes[8];
  unsigned rs;                   /* the route state as the iPhone sent it (0 none, 1 set, 2 arrived, 3 loading, 4 locating, 5 rerouting,
                                    6 proceed to route) */
  unsigned known;                /* 1 = the current maneuver's own data (0x5202) arrived */
  unsigned lane_index;           /* the iPhone's current lane guidance index */
  unsigned step;                 /* 1.6.4: the maneuver's step length (0x5202 field 5, metres; 0 = none): the KOMBI's distance
                                    bar */
  unsigned rem, rem_units;       /* 1.6.5-lanes9: the distance to the destination (RouteGuidanceUpdate 7, metres) and the units of
                                    the iPhone's text for it (9: 0 km, 1 mi, 2 m, 3 yd, 4 ft) */
  char rem_s[32];                /* its text as the iPhone shows it (8, "12.3") */
  unsigned lanes_live;           /* v3.5 (NEXTHUD): 1 = the lanes are the set the iPhone shows now (0: held, 1.5.5 / 1.6.4) */
  unsigned lanes_own;            /* v3.5: that set's junction: 0 not judged, 1 the turn's own, 2 another on the way, 3 no distance */
  unsigned angle_txt;            /* v1.5.2: 1 = the angle is the description's clock direction ("1시 방향"), not the iPhone's exit angle */
  unsigned lanes_m;              /* v1.5.2: metres to the lanes' own junction when it is not the maneuver's (before or after it), else 0 */
  unsigned next_known, next_type, next_side, next_dist; /* v2.0.2-test49 (issue #40): the maneuver after this one; metres from this one to it */
  int next_angle;
  unsigned left_s;               /* v2.0.2-test53 (issue #40): seconds left to the destination (RouteGuidanceUpdate 6); 0 = not told */
};

int rg_view_get(struct rg_view *v);                        /* rghook.c: 1 = guidance state filled in, 0 = none yet */
int rg_file_read(const char *path, char *buf, unsigned cap); /* rghook.c: bytes read (NUL-terminated), -1 = no file */
int rg_file_write(const char *path, const char *text);     /* rghook.c: 0 ok */
void rg_file_unlink(const char *path);
long rg_fd_read(int fd, void *buf, unsigned n);            /* rghook.c: libc's read() (this library's own read() is the hook) */
void rg_log_line(const char *s);                           /* rghook.c: one line to rghook.log */
int rg_lower_priority(int max);                            /* rghook.c: the calling thread's priority to at most max; the old one */
void rg_lanes_any_junction(int on);                       /* rghook.c: info15, every junction's lanes (kombi_lanes_within 1) */
int rg_debug_log(void);                                    /* rghook.c: 1 = switch debug_log set (per-event lines), read once */
unsigned rg_np_get(char *title, unsigned tcap, char *artist, unsigned acap, unsigned *status); /* rghook.c: HUD info, CarPlay now playing; changes */
void rg_devname_get(char *d, unsigned cap);                /* rghook.c: NEXTHUD v1.0, the iPhone's name ("" unknown) */
void rg_pos_get(int *lat, int *lon);                       /* rghook.c: NEXTHUD v1.0, where the car is (1e-5 degree; 0 0 unknown) */
int rg_course_get(void);                                    /* rghook.c: NEXTHUD v2.1, the course (whole degrees from north; -1 none) */
unsigned rg_speed_get(unsigned *kmh10);                    /* rghook.c: NEXTHUD v1.0, the GPS speed (km/h x10, 0xffffffff unknown); changes */
void rgk_kick(void);                                       /* rgkombi.cpp: guidance arrived; starts the KOMBI worker once */
void rgh_kick(void);                                       /* rghud.cpp: guidance arrived; starts the MOST HUD drawing once */
/* rghook.c (KOMBI / MOST variants): once per mm-ipod, a watcher that outlives it and, when its pid has ended, runs libcpprobe.so with
   CPM_CLEAR=<pid>: an arrow it left on the KOMBI or the MOST HUDTerminal (markers below, holding that pid) is cleared */
void rg_watch_once(void);
void rg_capture_once(void);                                 /* rghook.c (KOMBI): info10, the KOMBI traffic record (hud_debug) */
#define RG_KOMBI_MARKER "/dev/shmem/carplaymenu-kombi.shown"
#define RG_MOST_MARKER "/dev/shmem/carplaymenu-most.shown"

#ifdef __cplusplus
}
#endif

#endif
