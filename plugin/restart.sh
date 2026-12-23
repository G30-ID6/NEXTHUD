#!/bin/ksh
# CarPlay Advanced Settings (plugin CarPlayMenu): "Restart to apply". Started by the plugin as its own process, so it outlives the HMI.
# The switches are read when the HMI loads the plugin (knob, touchpad, HUD) and when the HMI, Connectivity or mm-ipod start (fullscreen
# layout and carplay.ini, pinch, route guidance), so those processes have to start again with the links in place: the head unit is
# restarted, and boot.sh makes the links from /bin/start_screen.sh before the HMI and Connectivity start.
# 1.6.0, faster and in this order (each step logged with the time in /dev/shmem/carplaymenu.log):
#   1. the files are flushed (libcpprobe.so CPM_SYNC=1: hu-omap has no sync command);
#   2. OnOffDSICommander appreset, the head unit's own restart, as the installer does it (/opt/core/bin, /opt/car/bin, else
#      hu-jacinto's with on -f); only appreset is ever used (its other commands switch the unit into bootloader or persistent modes).
#      It may return 0 and still not restart the unit: if the unit still runs APPRESET_WAIT seconds later,
#   3. libcpreboot.so: the ECU reset over HSFZ (1.4.2), then sysmgr_reboot.
#   Until 1.5.10: a 1 s sleep first, then only step 3 with longer timeouts (15 s before sysmgr_reboot).
#   A second press while a restart runs does nothing (RUNNING: the running one's pid).
# Measured on HMI ID5_1703-490 (NBTevo_M17345I): starterPackageCtrl -d0 -s/-e HMI only flips the package state (the HmiMain3D process
# keeps running); starterPackageCtrl -d1 -s CONN_MOCCA stops Connectivity, but its watchdog resets the unit a minute later; holding
# the volume knob does nothing on the MINI; /opt/sys/bin/sysshutdown only unmounts; OnOffDSICommander is on hu-jacinto only there.
# Without the system launcher (/dev/starter): the HMI is stopped, with the flag /dev/shmem/carplaymenu-restart for whatever starts
# it again.
P=/var/opt/hmi/data/rw/Plugins/CarPlayMenu/
# v1.5.1 beta: "update.sh remove" runs a copy of this script from outside the plugin folder (gone by then): CPM_KIT its files' prefix,
# CPM_REMOVED the folders removed (once more just before the restart: a running process may have made one again)
[ -n "$CPM_KIT" ] && P=$CPM_KIT
LOG=/dev/shmem/carplaymenu.log
RUNNING=/dev/shmem/carplaymenu-restarting
APPRESET_WAIT=5
ONOFF_BINS='/opt/core/bin/OnOffDSICommander /opt/car/bin/OnOffDSICommander'
ONOFF_JACINTO=/net/hu-jacinto/opt/car/bin/OnOffDSICommander
ONOFF_JACINTO_BIN=/opt/car/bin/OnOffDSICommander
ONOFF_JACINTO_NODE=hu-jacinto
log() { echo "CarPlayMenu: restart.sh: $(date +%T 2>/dev/null) $*" >> $LOG; }

if [ ! -e /dev/starter ]; then
  log "no system launcher: stopping the HMI"
  echo 1 > /dev/shmem/carplaymenu-restart
  slay -s SIGTERM HmiMain3D > /dev/null 2>&1
  exit 0
fi

# one restart at a time: the pid of a run still at work is in RUNNING (a pid that has ended leaves a stale file: ignored)
old=$(cat $RUNNING 2>/dev/null)
if [ -n "$old" ] && [ "$old" != "$$" ] && kill -0 "$old" 2>/dev/null; then
  log "a restart is already running (pid $old): this press does nothing"
  exit 0
fi
echo $$ > $RUNNING

# v1.3 beta: NEXTHUD clears the HUD before the restart (the cluster stays on and kept its last picture: a stray line on the HUD
# until NEXTHUD opened again): asked by /dev/shmem/nexthud.quit, answered by /dev/shmem/nexthud.closed; at most 5 s (an older
# NEXTHUD without this, or none running, does not answer: the restart goes on)
rm -f /dev/shmem/nexthud.closed
echo 1 > /dev/shmem/nexthud.quit 2>/dev/null
w=0
while [ $w -lt 5 ] && [ ! -f /dev/shmem/nexthud.closed ]; do sleep 1; w=$((w + 1)); done
if [ -f /dev/shmem/nexthud.closed ]; then log "NEXTHUD cleared the HUD"; else log "NEXTHUD did not answer in 5 s: restarting anyway"; fi
rm -f /dev/shmem/nexthud.quit /dev/shmem/nexthud.closed
for d in $CPM_REMOVED; do case "$d" in */CarPlayMenu|*/carplaymenu) rm -rf "$d" ;; esac; done
log "flushing the files"
if [ -f ${P}libcpprobe.so ]; then
  CPM_SYNC=1 LD_PRELOAD=${P}libcpprobe.so /bin/cat < /dev/null >> $LOG 2>&1
fi

ONOFF=
ONOFF_ON=
if command -v OnOffDSICommander > /dev/null 2>&1; then ONOFF=OnOffDSICommander; fi
for f in $ONOFF_BINS; do if [ -z "$ONOFF" ] && [ -f "$f" ]; then ONOFF=$f; fi; done
if [ -z "$ONOFF" ] && [ -f "$ONOFF_JACINTO" ] && command -v on > /dev/null 2>&1; then
  ONOFF=$ONOFF_JACINTO_BIN
  ONOFF_ON=$ONOFF_JACINTO_NODE
fi
if [ -n "$ONOFF" ]; then
  log "restarting the head unit: ${ONOFF_ON:+on -f $ONOFF_ON }$ONOFF appreset"
  rc=0
  if [ -n "$ONOFF_ON" ]; then
    on -f "$ONOFF_ON" "$ONOFF" appreset >> $LOG 2>&1 || rc=$?
  else
    "$ONOFF" appreset >> $LOG 2>&1 || rc=$?
  fi
  if [ "$rc" -eq 0 ]; then
    sleep $APPRESET_WAIT
    log "still running $APPRESET_WAIT s after appreset"
  else
    log "appreset failed (exit $rc)"
  fi
else
  log "no OnOffDSICommander on this unit"
fi

if [ -f ${P}libcpreboot.so ]; then
  log "restarting the head unit: ECU reset over HSFZ, else sysmgr_reboot (the links are made again by boot.sh at boot)"
  CPREBOOT_HSFZ=1 LD_PRELOAD=${P}libcpreboot.so /bin/cat < /dev/null 2>> $LOG
  log "reboot failed (libcpreboot.so returned)"
else
  log "libcpreboot.so missing: not rebooted; restart the head unit to apply"
fi
rm -f $RUNNING
exit 0
