// NEXTHUD browser simulator (v3.67): the car's own NEXTHUD code (src/nexthud.h, the pictures, the fonts, the loop) built for
// WebAssembly. Only the head unit's system is replaced (libc.c: the files, the clock, the log; the cluster's picture-in-picture is the
// page's canvas: NEXTHUD_SIM in nexthud.h / pipscreen.h). Nothing here is in the car's build.
#define NEXTHUD_SIM 1
extern "C" {
bool sim_present(const unsigned char *pic);
void sim_route_start(void);
char *getenv(const char *);
int open(const char *, int, ...);
long read(int, void *, unsigned long);
long write(int, const void *, unsigned long);
int unlink(const char *);
void _exit(int);
int snprintf(char *, unsigned long, const char *, ...);
void sync(void);
}
#include "../../src/kombi.h"
#include "../../src/rgview.h"
#include "../../src/hud.h"
#include "../../src/nexthud.h"

extern "C" __attribute__((export_name("sim_main"))) void sim_main(void) {
  nexthud::run();
}
