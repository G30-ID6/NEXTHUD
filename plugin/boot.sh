#!/bin/ksh
# CarPlay Advanced Settings (plugin CarPlayMenu): the links its switches need, made before the HMI starts.
#
# The switches are files in $D (the plugin writes them; this script only reads them). Two of them work through path-manager links
# (ln -sP), which the system forgets at every reboot, so this runs at every boot, before the HMI and before the CarPlay drivers:
#   one line at the top of /bin/start_screen.sh (carplay-advanced.sh install); the HMI process needs /dev/screen, which that script
#   creates, so the line always runs first
# It is also run by restart.sh ("Restart to apply"). Running it twice is harmless: a link is replaced, never a real file.
# In the car /var (-> /fs/sda1), /opt/hmi/data and the HMI's rw (-> ID5) are path-manager links the launcher makes AFTER
# /bin/start_screen.sh runs (seen on HMI ID5_1703-490), so at boot the switches are read from the disk itself; the links made here
# point there too. The disk is mounted long before (devb-sdmmc, fs-qnx6 /fs/sda1).
D=${CPM_DIR:-/var/opt/hmi/data/rw/carplaymenu}          # CPM_DIR, CPM_PLUGIN_DIR, CPM_LOG: tests only
[ -d $D ] || D=/fs/sda1/opt/hmi/data/ID5/carplaymenu
PL=${CPM_PLUGIN_DIR:-${D%/carplaymenu}/Plugins/CarPlayMenu}
LOG=${CPM_LOG:-/dev/shmem/carplaymenu.log}
log() { echo "CarPlayMenu: boot.sh: $*" >> $LOG; }
export TZ=KST-9  # v2.8: log timestamps in Korean time (UTC+9). If the head unit's date ignores TZ, the logs just stay UTC, no harm
# v1.9: "boot.sh usblog": the USB log alone (no links, no helper, no guard). NEXTHUD's worker in mm-ipod (rgkombi.cpp usbLogKeep)
# runs it when the logger's beat stopped for 5 minutes: the head unit wakes from standby without a boot, and the logger started at
# the last boot was gone (2026-12-17: nothing written in the morning drive, the night before's folder only).
ONLY=$1
# v2.3: no head, grep, sed, find or uptime on the head unit (G30, 2026-12-17: "cannot execute"): ksh's own reads instead
lim() { n=0; while [ $n -lt $1 ] && IFS= read -r l; do echo "$l"; n=$((n + 1)); done; cat > /dev/null; }  # lim N: the first N lines
isksh() { case "$(pidin -p "$1" 2>/dev/null)" in *ksh*) return 0 ;; esac; return 1; }                       # pid $1 is a ksh
running() { case "$(pidin -p "$1" 2>/dev/null)" in *"$1"*) return 0 ;; esac; return 1; }                    # a process named $1
# v2.4: the interface names from "ifconfig -a" (no sed). A function: the head unit's ksh (pdksh) cannot parse a case inside $( ... )
# (its ")" ends the $( early); v2.3 had it there, and update.sh refused that boot.sh ("the new boot.sh does not parse")
ifnames() { while IFS= read -r l; do case "$l" in [A-Za-z]*:*) echo "${l%%:*}" ;; esac; done; }
on=; for f in fullscreen remap_knob remap_touchpad two_finger media_gestures hud_guidance; do [ -f $D/$f ] && on="$on $f"; done
[ "$ONLY" = helper ] || log "start, switches in $D:${on:- none}"
# v1.3 beta: the route log on the head unit's disk kept small when the disk is short of room (rghook.c moves it to rghook.log.1 past
# 3 MB at a session's start; a long session grows past that). Less than 40 MB free: rghook.log.1 goes, and a rghook.log over 1 MB
# is started again; otherwise a rghook.log over 6 MB is. Only at a boot (not "boot.sh usblog" / "helper").
if [ -z "$ONLY" ]; then
  for rl in /var/iap/rghook.log /fs/sda1/iap/rghook.log; do [ -f "$rl" ] && break; done
  if [ -f "$rl" ]; then
    fk=; t=/dev/shmem/carplaymenu-bootdf.$$
    df -k "${rl%/*}" > $t 2>/dev/null
    while read a b c d e; do case "$d" in ''|*[!0-9]*) ;; *) fk=$d ;; esac; done < $t
    rm -f $t
    fsize() { set -- $(ls -l "$1" 2>/dev/null); echo "$5"; }  # in a function: the script's own $1 stays
    rsz=$(fsize "$rl")
    case "$rsz" in ''|*[!0-9]*) rsz=0 ;; esac
    cap=6291456
    if [ -n "$fk" ] && [ "$fk" -lt 40960 ]; then cap=1048576; rm -f "$rl.1"; log "disk short of room (${fk} KB free): rghook.log.1 removed"; fi
    if [ "$rsz" -gt "$cap" ]; then : > "$rl"; log "rghook.log was $rsz bytes (cap $cap): started again"; fi
  fi
fi

# G30-3.4: the update helper. The menu's "Update from USB" and "Go back to the previous version" could not start update.sh from the
# HMI process in the car (2026-12-15: "update.sh not started"), so the menu only leaves a request file and this loop, started here
# at boot (and by the installer's run), runs update.sh for it. One helper at a time (its pid file; a pid that is not a ksh any more
# is stale). It runs before the bootloop guard, so "Go back" also works in safe mode. Tests: only with CPM_HELPER=1.
REQ=${CPM_REQ:-/dev/shmem/carplaymenu-update.req}
# v3.28: the install's own log on the disk (kept through a restart and a power cut; /dev/shmem's log is gone then), 200 KB, then .old
ULOG=${CPM_ULOG:-$D/update.log}
ulog() { [ -f "$ULOG" ] && [ $(wc -c < "$ULOG" 2>/dev/null || echo 0) -gt 204800 ] && mv -f "$ULOG" "$ULOG.old"; echo "$(date '+%m-%d %H:%M:%S' 2>/dev/null) boot.sh: $*" >> "$ULOG" 2>/dev/null; echo "CarPlayMenu: boot.sh: $*" >> $LOG; }
# v3.28: a line on the HUD (NEXTHUD shows /dev/shmem/nexthud.note "title|message" while it is there), gone after $2 s (6)
hudmsg() { ( echo "$1" > /dev/shmem/nexthud.note; sleep ${2:-6}; [ "$(cat /dev/shmem/nexthud.note 2>/dev/null)" = "$1" ] && rm -f /dev/shmem/nexthud.note ) > /dev/null 2>&1 & }
# v1.8: the roads (nexthud.map, about 60 MB, a zip of its own): from a stick onto the head unit, into a folder of its own that no
# version's install, update or go-back touches (only "Remove the patch"): an older version put on and 1.8 again finds it there.
# nexthud.map.txt beside it says "YYMMDDnn bytes". By itself only when the car has none (and it was not deleted in the menu); a newer
# one by the menu's "Map" page (the helper below: mapusb, mapinfo, mapdel). NEXTHUD takes the new one at once (nexthud.mapnew)
MAPD=/var/opt/nexthud-map; [ -d /var/opt ] || MAPD=/fs/sda1/opt/nexthud-map
[ -n "$CPM_DIR" ] && MAPD=$CPM_DIR/nexthud-map
MAPLK=${CPM_MAPLK:-/dev/shmem/nexthud-map.pid}
NOTE=/dev/shmem/nexthud.note
MAPNO='|'
fbytes() { set -- $(ls -l "$1" 2>/dev/null); echo "$5"; }
mapdate() { md=; [ -f "$1.txt" ] && read -r md mdx < "$1.txt"; case "$md" in ''|*[!0-9]*) md=0 ;; esac; echo $md; }
mapday() { case "$1" in ????????) dy=${1%??????}; dm=${1#??}; dm=${dm%????}; dd=${1#????}; dd=${dd%??}; echo "20$dy.$dm.$dd" ;; *) echo "날짜 모름" ;; esac; }
mapbusy() { mb=$(cat $MAPLK 2>/dev/null); case "$mb" in ''|*[!0-9]*) return 1 ;; esac; kill -0 "$mb" 2>/dev/null; }
# told once the opening is over (NEXTHUD: nexthud.up; at most a minute): it covered them (2026-12-27); a menu press's at once
mapnote() { if [ "$MAPBY" = menu ]; then hudmsg "$1" "$2"; else ( w=0; while [ ! -f /dev/shmem/nexthud.up ] && [ $w -lt 60 ]; do sleep 1; w=$((w + 1)); done; hudmsg "$1" "$2" ) > /dev/null 2>&1 & fi; }
mapfind() {  # the newest on the sticks: mqf, its date mqs, its bytes mqa
  mqf=; mqs=-1; mqa=
  for mqm in /mnt/* /fs/* /media/* $CPM_STICKS; do
    case "$mqm" in /fs/sda*|/fs/mmc*|/fs/etfs*|/mnt/data|/mnt/share|/mnt/quota) continue ;; esac
    for mqx in "$mqm"/nexthud.map "$mqm"/*/nexthud.map; do
      [ -f "$mqx" ] || continue
      mqd=$(mapdate "$mqx"); mqb=$(fbytes "$mqx")
      case "$mqb" in ''|0|*[!0-9]*) continue ;; esac
      [ "$mqd" -gt "$mqs" ] && mqf=$mqx mqs=$mqd mqa=$mqb
    done
  done
  [ -n "$mqf" ]
}
mapput() {  # mqf onto the head unit: the room looked at, a copy beside the old one with how far it is on the HUD, then in its place
  fk=; mqt=/dev/shmem/nexthud-mapdf.$MAPBY
  mkdir -p "$MAPD" 2>/dev/null
  df -k "$MAPD" > $mqt 2>/dev/null
  while read c1 c2 c3 c4 c5; do case "$c4" in ''|*[!0-9]*) ;; *) fk=$c4 ;; esac; done < $mqt
  if [ -z "$fk" ] && [ -f "$PL/libcpprobe.so" ]; then
    CPM_DF="$MAPD" LD_PRELOAD=$PL/libcpprobe.so /bin/cat < /dev/null > $mqt 2>/dev/null
    while IFS= read -r mql; do case "$mql" in *"avail "*" KB"*) mql=${mql#*avail }; fk=${mql%% KB*} ;; esac; done < $mqt
    case "$fk" in ''|*[!0-9]*) fk= ;; esac
  fi
  rm -f $mqt
  if [ -n "$fk" ] && [ "$fk" -lt $((mqa / 1024 + 102400)) ]; then  # 100 MB stay free
    log "map: only $fk KB free: not copied"
    mapnote "지도|저장 공간 부족" 4; return 1
  fi
  mqh=$(mapdate "$MAPD/nexthud.map"); mqo=$(fbytes "$MAPD/nexthud.map")
  rm -f "$MAPD/nexthud.map.new"
  cp "$mqf" "$MAPD/nexthud.map.new" 2>/dev/null &
  mqp=$!; echo $mqp > $MAPLK; mqw=0; mql=
  while kill -0 $mqp 2>/dev/null; do
    if [ "$MAPBY" = menu ] || [ -f /dev/shmem/nexthud.up ]; then
      mqn=$(fbytes "$MAPD/nexthud.map.new"); case "$mqn" in ''|*[!0-9]*) mqn=0 ;; esac
      mqn=$((mqn / (mqa / 100 + 1)))
      if [ "$mqn" != "$mql" ]; then mql=$mqn; mqx="지도 복사 중 $mqn%|USB를 빼지 마세요"; echo "$mqx" > $NOTE; fi
    fi
    sleep 1; mqw=$((mqw + 1))
    [ $mqw -ge 300 ] && { log "map: the copy hung 5 minutes: ended"; kill -9 $mqp 2>/dev/null; break; }
  done
  wait $mqp 2>/dev/null; mqr=$?
  case "$(cat $NOTE 2>/dev/null)" in "지도 복사 중"*) rm -f $NOTE ;; esac
  if [ $mqr = 0 ] && [ "$(fbytes "$MAPD/nexthud.map.new")" = "$mqa" ] && mv -f "$MAPD/nexthud.map.new" "$MAPD/nexthud.map"; then
    echo "$mqs $mqa" > "$MAPD/nexthud.map.txt"; rm -f "$MAPD/none"
    echo 1 > /dev/shmem/nexthud.mapnew
    log "map $mqs (was $mqh): $mqa bytes copied in $mqw s ($fk KB were free)"
    if [ -n "$mqo" ]; then mapnote "지도 업데이트 완료|$(mapday $mqs)" 3; else mapnote "지도 복사 완료|$(mapday $mqs)" 3; fi
    rm -f $MAPLK; return 0
  fi
  rm -f "$MAPD/nexthud.map.new" $MAPLK
  log "map: the copy failed ($mqr)"
  mapnote "지도|복사 실패" 4; return 1
}
mapcopy() {  # by itself: only a first map
  [ -d "$PL" ] || return 0  # the patch is being removed: not copied again from the stick still in
  [ -f "$MAPD/nexthud.map" ] || [ -f "$MAPD/none" ] || mapbusy && return 0
  MAPBY=auto; mapfind || return 0
  case "$MAPNO" in *"|$mqs.$mqa|"*) return 0 ;; esac
  mapput || MAPNO="$MAPNO$mqs.$mqa|"
  return 0
}
mapmenu() {  # the menu's "Map" page
  MAPBY=menu; mqh=$(mapdate "$MAPD/nexthud.map"); mqo=$(fbytes "$MAPD/nexthud.map")
  log "map: menu: $1 (installed: $mqh ${mqo:-none})"
  if [ "$1" = mapinfo ]; then
    if [ -n "$mqo" ]; then hudmsg "설치된 지도|$(mapday $mqh) · $((mqo / 1048576))MB" 3; else hudmsg "설치된 지도|없음" 3; fi
  elif mapbusy; then hudmsg "지도|복사 중입니다" 3
  elif [ "$1" = mapdel ]; then
    mkdir -p "$MAPD" 2>/dev/null; echo 1 > "$MAPD/none"  # not again by itself
    rm -f "$MAPD/nexthud.map" "$MAPD/nexthud.map.txt" "$MAPD/nexthud.map.new"
    echo 1 > /dev/shmem/nexthud.mapnew
    if [ -f "$MAPD/nexthud.map" ]; then hudmsg "지도|삭제 실패" 4; else hudmsg "지도|삭제 완료" 3; fi
  elif ! mapfind; then hudmsg "지도 업데이트|USB에 지도가 없습니다" 3
  elif [ -n "$mqo" ] && [ "$mqs" -le "$mqh" ]; then hudmsg "최신 지도입니다|$(mapday $mqh)" 3
  else mapput; fi
  return 0
}
[ -z "$ONLY" ] && ! mapbusy && rm -f "$MAPD/nexthud.map.new"  # a copy cut short
HPID=${CPM_HPID:-/dev/shmem/carplaymenu-update.pid}
# v2.3: helper_up: starts the helper unless one runs (its pid a live ksh). At boot, by "boot.sh usblog" (NEXTHUD's worker after a wake
# from standby, when the helper was gone too: "Install from USB and restart" did nothing until the stick was put in again), and by
# the USB logger at every look. A request left while none ran is kept and done (it is at most a few minutes old then).
helper_up() {
  h=$(cat $HPID 2>/dev/null)
  case "$h" in ''|*[!0-9]*) h= ;; esac
  if [ -n "$h" ] && kill -0 "$h" 2>/dev/null && isksh "$h"; then
    return 0
  fi
  [ "$1" = boot ] && rm -f $REQ /dev/shmem/nexthud.note  # v3.28: and an install's note left on the HUD
  (
    trap '' HUP
    while :; do
      if [ -f $REQ ]; then
        a=$(cat $REQ 2>/dev/null); rm -f $REQ
        case "$a" in
          usb|back|remove)
            U=${CPM_UPDATE_SH:-/var/opt/hmi/data/rw/Plugins/CarPlayMenu/update.sh}
            [ -f $U ] || U=/fs/sda1/opt/hmi/data/ID5/Plugins/CarPlayMenu/update.sh
            ulog "update helper (pid $$): request '$a' -> $U"
            if [ "$a" = usb ]; then hudmsg "USB 설치|요청 받음: 패치를 찾는 중" 3
            elif [ "$a" = remove ]; then hudmsg "패치 삭제|요청 받음" 3
            else hudmsg "이전 버전으로|요청 받음" 3; fi
            # v3.28: a watchdog: an update.sh still running after 4 minutes (a stick gone stale after standby hangs every read of it) is
            # ended, so the helper takes the next press; not once it handed over to restart.sh (it removed its running file then)
            ksh $U $a &
            up=$!
            ( sleep 240; [ -f /dev/shmem/carplaymenu-updating ] && kill -0 $up 2>/dev/null && { kill -9 $up; rm -f /dev/shmem/carplaymenu-updating
              echo "$(date '+%m-%d %H:%M:%S' 2>/dev/null) boot.sh: update.sh (pid $up) hung 4 minutes: ended" >> "$ULOG"; } ) > /dev/null 2>&1 &
            wp=$!
            wait $up
            r=$?
            kill $wp 2>/dev/null
            ulog "update helper: update.sh ended ($r), waiting again" ;;
          mapusb|mapinfo|mapdel) mapmenu $a ;;
          *) ulog "update helper: unknown request '$a' ignored" ;;
        esac
      fi
      sleep 2
    done
  ) > /dev/null 2>&1 < /dev/null &
  echo $! > $HPID
  log "update helper started (pid $!${1:+, $1})"
  echo "$(date '+%m-%d %H:%M:%S' 2>/dev/null) boot.sh: update helper started (pid $!${1:+, $1})" >> "$ULOG" 2>/dev/null
}
if [ -z "$CPM_DIR" ] || [ -n "$CPM_HELPER" ]; then
  # v3.1: "boot.sh helper": the helper alone, by NEXTHUD's worker (rgkombi.cpp updateKick) when a request waited unanswered (after a
  # wake from standby the helper was gone, and "Install from USB" did nothing until the stick was put in again)
  if [ "$ONLY" = usblog ]; then helper_up "again after standby"; elif [ "$ONLY" = helper ]; then helper_up "a request waited"; else helper_up boot; fi
fi
[ "$ONLY" = helper ] && exit 0

# G30-3.7: the drive log on a USB stick (NEXTHUD; G30-3.8: the folder NEXTHUD_LOG). Only when the stick has a
# folder NEXTHUD_LOG at its top (or one folder down);
# without it this loop only looks for one (every 10 s for 10 minutes, then every 60 s) and does nothing else. Read only: nothing is
# sent to the car; everything here is a ksh and the system's own tools (no spawn() of ours). Each boot gets its own folder
# NEXTHUD_LOG/<date_time>: the KOMBI link in full (vlan73, 160.48.199.96, service discovery included, 1600 bytes a packet; files of
# 20000 packets, at most 2000; v1.0: logging again when the stick is put back), a short sample of every network interface at 1.5 and 10 minutes (where the car's speed, gear and
# fuel come from), and every 60 s rghook.log, the plugin log, the route guidance file and the system facts; every 5 minutes
# sloginfo, the CPU load (hogs) and the plugin's own KOMBI record. The files are flushed every 60 s (libcpprobe.so CPM_SYNC=1), so
# a switched-off car loses a minute at most. sloginfo holds the CarPlay Wi-Fi passphrase: the stick is not for sharing as it is.
# G30-3.9: G30-3.8's test picture is gone (NEXTHUD runs on its own, below); its log and state file are copied to the stick.
# One logger at a time (v1.0: by a token, below). Tests: only with CPM_USBLOG=1.
LPID=${CPM_LPID:-/dev/shmem/carplaymenu-usblog.pid}
# v1.0 (no log in the first drive of v1.0): no "already running" by its pid any more. An installed update restarts the HMI, not the
# head unit: /dev/shmem stays, and the last logger (it ignores HUP) could go on with the old code, or end and leave its pid to some
# other ksh, so that no logger ran. Now every run of this script starts its own logger and writes a new token; a logger whose
# token is no longer the current one ends at its next look (at most 60 s).
LGEN=${CPM_LGEN:-/dev/shmem/carplaymenu-usblog.gen}
# v1.9: the beat: a number the logger writes anew at every look (waiting for a stick or writing to it, at most 60 s apart), read
# by rgkombi.cpp usbLogKeep: unchanged for 5 minutes = no logger, one is started again (boot.sh usblog)
LBEAT=${CPM_LBEAT:-/dev/shmem/carplaymenu-usblog.beat}
# v1.5 (another car: up to four loggers at once, each copying everything again): started again by NEXTHUD while the last logger still
# lives (only slow, its beat late): that one goes on, no second. Four times in a row (12 minutes without a beat): it hangs, it is
# ended and a new one starts. Any other run ends the old one first.
LSTALL=${CPM_LSTALL:-/dev/shmem/carplaymenu-usblog.stall}
SKIPLOG=
if [ -z "$CPM_DIR" ] || [ -n "$CPM_USBLOG" ]; then
  op=$(cat $LPID 2>/dev/null)
  case "$op" in ''|*[!0-9]*) op= ;; esac
  if [ -n "$op" ] && kill -0 "$op" 2>/dev/null && isksh "$op"; then
    if [ "$ONLY" = usblog ]; then
      sb=; sn=0; [ -f $LSTALL ] && read sb sn < $LSTALL
      cb=$(cat $LBEAT 2>/dev/null); cb=${cb##* }
      case "$sn" in ''|*[!0-9]*) sn=0 ;; esac
      [ "$sb" = "$cb" ] || sn=0
      sn=$((sn + 1)); echo "$cb $sn" > $LSTALL
      if [ $sn -lt 4 ]; then
        SKIPLOG=1; log "USB log: the logger (pid $op) is still there, only slow: no second one ($sn)"
      else
        kill -9 "$op" 2>/dev/null; rm -f $LSTALL; log "USB log: the logger (pid $op) hung 12 minutes: ended, a new one"
      fi
    else
      kill -9 "$op" 2>/dev/null
    fi
  fi
fi
if [ -z "$SKIPLOG" ] && { [ -z "$CPM_DIR" ] || [ -n "$CPM_USBLOG" ]; }; then
  TOK="$$.$(date +%H%M%S 2>/dev/null)"
  echo "$TOK" > $LGEN
  rm -f /dev/shmem/nexthud.test  # v1.3: a signal test cut short (its logger gone) leaves nothing on the HUD
  [ -f /dev/shmem/carplaymenu-updating ] || rm -f /dev/shmem/nexthud.note  # v3.28: an install's note left (none running)
  {
    (
      trap '' HUP
      mine() { [ "$(cat $LGEN 2>/dev/null)" = "$TOK" ]; }  # v1.0: still the current logger
      B=0; beat() { B=$((B + 1)); echo "$TOK $B" > $LBEAT 2>/dev/null; { [ -n "$CPM_DIR" ] && [ -z "$CPM_HELPER" ]; } || helper_up; }  # v1.9; v2.3: and the update helper
      # v1.9: TEST (or test, Test ...) in NEXTHUD_LOG or beside it at the top of the stick
      # v2.3: once done, not again: the test writes "done" into its TEST folder (delete that file for one more test)
      hastest() {
        for d in "$U"/* "${U%/*}"/*; do
          [ -d "$d" ] || continue
          case "${d##*/}" in [Tt][Ee][Ss][Tt]) [ -f "$d/done" ] && continue; TESTD=$d; return 0 ;; esac
        done
        return 1
      }
      # v1.9: a line on the HUD for 6 s (NEXTHUD shows /dev/shmem/nexthud.test while it is there): the stick was seen with TEST
      hudnote() { ( echo "$1" > /dev/shmem/nexthud.test; sleep 6; [ "$(cat /dev/shmem/nexthud.test 2>/dev/null)" = "$1" ] && rm -f /dev/shmem/nexthud.test ) & }
      PATH=/bin:/usr/bin:/sbin:/usr/sbin:/proc/boot:/opt/core/bin:/opt/car/bin:/usr/photon/bin:$PATH  # G30-3.9: uptime, hogs, ls
      stick() {
        for m in /mnt/* /fs/* /media/*; do
          case "$m" in /fs/sda*|/fs/mmc*|/fs/etfs*) continue ;; esac
          [ -d "$m" ] || continue
          for c in "$m"/NEXTHUD_LOG "$m"/nexthud_log "$m"/*/NEXTHUD_LOG "$m"/*/nexthud_log; do
            [ -d "$c" ] && { echo "$c"; return 0; }
          done
        done
        return 1
      }
      # v1.5.1 beta: a folder NEXTHUD_REMOVE at the top of a stick takes the patch off, for a car whose menu does not show: 30 s on the HUD
      # first (the stick pulled out: cancelled), then the request the menu leaves too; once a boot
      RMASKED=
      rmstick() {
        for m in /mnt/* /fs/* /media/*; do
          case "$m" in /fs/sda*|/fs/mmc*|/fs/etfs*) continue ;; esac
          [ -d "$m/NEXTHUD_REMOVE" ] && return 0
        done
        return 1
      }
      rmcheck() {
        [ -z "$RMASKED" ] && rmstick || return 0
        echo "CarPlayMenu: boot.sh: NEXTHUD_REMOVE on a stick: the patch goes in 30 s" >> $LOG
        hudmsg "패치 삭제|30초 뒤 삭제 (취소: USB 빼기)" 30
        sleep 30
        if rmstick; then RMASKED=1; echo remove > $REQ; sleep 20
        else echo "CarPlayMenu: boot.sh: the stick went: not removed" >> $LOG; hudmsg "패치 삭제|취소됨" 3; fi
      }
      # v2.0.4: a folder NEXTHUD_RESET at the top of a stick puts the patch back on after the bootloop guard below took it off (no menu then) or
      # put it in safe mode: the manifest back, the counts gone, the head unit restarted. Once a folder: it is renamed NEXTHUD_RESET_DONE first; on a
      # stick that cannot be written $D/reset_done says so until the stick was away for 2 minutes. Nothing to put back: nothing is done
      RSAWAY=0
      rsstick() {
        RSM=
        for m in /mnt/* /fs/* /media/* $CPM_STICK; do
          case "$m" in /fs/sda*|/fs/mmc*|/fs/etfs*) continue ;; esac
          [ -d "$m/NEXTHUD_RESET" ] && { RSM=$m; return 0; }
        done
        return 1
      }
      rscheck() {
        if ! rsstick; then
          [ -f $D/reset_done ] && { RSAWAY=$((RSAWAY + 1)); [ $RSAWAY -ge 12 ] && rm -f $D/reset_done; }
          return 0
        fi
        RSAWAY=0
        [ -f $D/reset_done ] && return 0
        [ -f $D/safe_mode ] || { [ ! -f $PL/CarPlayMenu.manifest ] && [ -f $PL/CarPlayMenu.manifest.disabled ]; } || return 0
        sleep ${CPM_RSWAIT:-15}  # the boot's own writing (the guard below) is over
        rsstick || return 0
        ulog "NEXTHUD_RESET on a stick: the patch on again (safe mode: $([ -f $D/safe_mode ] && echo yes || echo no), menu: $([ -f $PL/CarPlayMenu.manifest ] && echo on || echo off))"
        rm -rf "$RSM/NEXTHUD_RESET_DONE" 2>/dev/null
        mv "$RSM/NEXTHUD_RESET" "$RSM/NEXTHUD_RESET_DONE" 2>/dev/null
        if [ -d "$RSM/NEXTHUD_RESET" ]; then
          echo 1 > $D/reset_done
          [ -f $D/reset_done ] || { ulog "neither the stick nor the settings can be written: nothing done"; return 0; }
        fi
        [ -f $PL/CarPlayMenu.manifest ] || mv $PL/CarPlayMenu.manifest.disabled $PL/CarPlayMenu.manifest
        rm -f $D/safe_mode $D/boot_strikes $D/boot_pending
        ksh $PL/restart.sh > /dev/null 2>&1 < /dev/null &
        sleep 20
      }
      # v1.0: the whole drive, and again when the stick comes back (a new folder each time)
      while :; do
        n=0; U=; CP=
        while :; do
          mine || exit 0
          beat
          rscheck
          rmcheck
          mapcopy
          U=$(stick) && break
          n=$((n + 1)); if [ $n -lt 60 ]; then sleep 10; else sleep 60; fi
        done
        mine || exit 0
        st=$(date +%Y%m%d_%H%M%S 2>/dev/null); [ -n "$st" ] || st=boot$$
        S=$U/$st; [ -d "$S" ] && S=${S}_$$
        if ! mkdir -p "$S" 2>/dev/null || ! echo "NEXTHUD log $(cat $PL/version 2>/dev/null) started $(date 2>/dev/null)" > "$S/usblog.txt" 2>/dev/null; then
          echo "CarPlayMenu: boot.sh: USB log: cannot write $S (stick read-only or full?)" >> $LOG
          echo "$(date 2>/dev/null): cannot make $S (read-only or full?)" >> "$U/status.txt" 2>/dev/null
          sleep 60; continue
        fi
        echo "$(date 2>/dev/null): logger $TOK ($(cat $PL/version 2>/dev/null)${ONLY:+, started again by NEXTHUD}) writes to $st" >> "$U/status.txt" 2>/dev/null  # v1.0
        hastest && { echo "signal test: TEST seen, it starts in 3 minutes" >> "$S/usblog.txt"; hudnote "0/10|3분 뒤 시작 (정차 후 대기)"; }  # v1.9
        L=$S/usblog.txt
        echo "CarPlayMenu: boot.sh: USB log: writing to $S" >> $LOG
        flush() { CPM_SYNC=1 LD_PRELOAD=$PL/libcpprobe.so /bin/cat < /dev/null > /dev/null 2>&1; }
        if [ -f $D/hud_debug ] || [ -f $D/debug_log ]; then echo "HUD debug log: on" >> $L
        else echo "HUD debug log: OFF (menu: turn it on; without it rghook.log has no route guidance lines)" >> $L; fi
        T=; for d in /usr/sbin /usr/bin /bin /sbin; do [ -x $d/tcpdump ] && T=$d/tcpdump; done
        [ -n "$T" ] || echo "no tcpdump: no packet records" >> $L
        # the system facts, once
        {
          echo "== uname"; uname -a; echo "== df"; df -k 2>/dev/null || CPM_DF="$PL /var/opt/hmi/data/rw /var /fs/sda0 /fs/sda1 /fs/mmc0 /fs/mmc1 /fs/mmc2 /fs/etfs /opt / /tmp /dev/shmem $S" LD_PRELOAD=$PL/libcpprobe.so /bin/cat < /dev/null  # v3.27: no df on the head unit
          echo "== ifconfig"; ifconfig -a; echo "== netstat -rn"; netstat -rn
          echo "== switches $D"; ls $D; echo "== plugin $PL"; ls -l $PL
          echo "== /dev"; ls /dev; echo "== /dev/shmem"; ls -l /dev/shmem
          echo "== pidin arg"; pidin arg
        } > "$S/system.txt" 2>&1
        # the KOMBI link, in full: files of 20000 packets while the stick is there (-U: each packet written as it comes; once
        # without it if tcpdump refuses -U, as rghook.c's capture)
        if [ -n "$T" ]; then
          (
            i=100; UO=-U
            while [ $i -lt 2100 ] && [ -d "$S" ] && mine; do  # v1.0: up to 2000 files (a long drive), as long as the stick is there
              i=$((i + 1)); f=$S/kombi_$i.pcap
              $T -p -n $UO -s 1600 -c 20000 -i vlan73 -w "$f" host 160.48.199.96 < /dev/null > /dev/null 2>> "$S/tcpdump.err"
              r=$?
              if [ $r != 0 ]; then
                echo "kombi_$i.pcap: tcpdump ended ($r) $(date 2>/dev/null)" >> "$S/tcpdump.err"
                if [ -n "$UO" ] && [ ! -s "$f" ]; then UO=; else sleep 30; fi
              fi
            done
          ) &
          CP=$!
          # issue #45: our own address (ours, or nobody's answer for it), what we ask from it and what is answered, and the gestures the gateway
          # tells the head unit: three files at most. Only listened to
          (
            i=0; UO=-U
            while [ $i -lt 3 ] && [ -d "$S" ] && mine; do
              i=$((i + 1)); f=$S/own_$i.pcap
              $T -p -n $UO -s 400 -c 20000 -i vlan73 -w "$f" 'arp or (udp port 30490 and (host 160.48.199.16 or net 160.48.199.120/29)) or (src host 160.48.199.16 and udp[8:2]=0xb530)' < /dev/null > /dev/null 2>> "$S/tcpdump.err"
              r=$?
              [ $r != 0 ] && { echo "own_$i.pcap: tcpdump ended ($r) $(date 2>/dev/null)" >> "$S/tcpdump.err"; UO=; }
            done
          ) &
          CPO=$!
        fi
        # v2.7: a read-only look for the turn signal's source. The whole /pps tree is walked (it can list directories; NEXTHUD cannot)
        # and every leaf node is read; the nodes whose name or value mentions the turn signal are written to TURNF, which NEXTHUD polls
        # live to draw the arrow. Also the owner of 4004/4099. Nothing is written to the car and nothing is sent. The caller runs this
        # fully detached with a hard timeout, so no single read can stall the USB logger (v2.6: netstat / the /dev listing hung it).
        TURNF=/dev/shmem/nexthud_turn_nodes
        turnpick() {  # turnpick <path> <value>: a turn-signal-looking node -> TURNF.tmp (case in a function: pdksh cannot parse it inside $( ))
          case "$1 $2" in
            *[Tt]urn[Ss]ignal*|*[Tt]urnsignal*|*[Tt]urn[Ll]ight*|*[Ii]ndicator*|*[Bb]linker*) echo "$1" >> "$TURNF.tmp" 2>/dev/null ;;
          esac
        }
        ppswalk() {  # ppswalk <dir>: print every leaf "== path" + its value, collect turn-ish paths
          for e in "$1"/*; do
            [ -e "$e" ] || continue
            if [ -d "$e" ]; then
              ppswalk "$e"
            else
              v=$(cat "$e" 2>/dev/null)
              echo "== $e"
              echo "$v"
              turnpick "$e" "$v"
            fi
          done
        }
        probe() {
          rm -f "$TURNF.tmp" 2>/dev/null
          {
            echo "== probe $1 min $(date 2>/dev/null)"
            echo "== /pps (full walk, values, read only)"
            ppswalk /pps
            echo "== 4004/4099 owner"; pidin -F '%a %N %p' 2>&1 | lim 400
            echo "== end $(date 2>/dev/null)"
          } > "$S/probe_$1.txt" 2>&1
          mv -f "$TURNF.tmp" "$TURNF" 2>/dev/null || rm -f "$TURNF" 2>/dev/null  # the turn nodes, complete, for NEXTHUD
          flush
        }
        # v1.0 beta: the copy of the head unit's own car pictures (vehimg, v3.24 .. v3.81) taken out: no longer needed
        # v3.71: NEXTHUD's request for the logs (the gear test's end) answered at once, also inside the interfaces' sample (the
        # 2026-12-19 test ended during it: no copy for minutes)
        logreq() {
          if [ -f /dev/shmem/nexthud.logwant ] && [ -d "$S" ]; then
            rm -f /dev/shmem/nexthud.logwant
            echo "$(date 2>/dev/null): the logs copied on request (the gear test's end)" >> $L
            copyall
            echo "saved $(date 2>/dev/null)" > /dev/shmem/nexthud.logsaved
          fi
        }
        sample() {  # sample <suffix>: 20 s or 2000 packets of each interface but lo, 256 bytes a packet, one after another
          [ -n "$T" ] || return
          ifs=$(ifconfig -l 2>/dev/null); [ -n "$ifs" ] || ifs=$(ifconfig -a 2>/dev/null | ifnames)
          for i in $ifs; do
            case "$i" in lo*) continue ;; esac
            [ -d "$S" ] || return
            $T -p -n -s 256 -c 2000 -i $i -w "$S/if_${i}_$1.pcap" < /dev/null > /dev/null 2>> "$S/tcpdump.err" &
            p=$!; for w in 1 2 3 4; do sleep 5; logreq; done; kill $p 2>/dev/null; beat  # v1.9; v3.71: the request meanwhile
          done
          echo "interfaces sampled ($1) $(date 2>/dev/null)" >> $L
        }
        # v1.3: the signal test (only with a folder TEST in NEXTHUD_LOG; once, 3 minutes after the stick was found): where the turn
        # signals, the hazard lights and the gear come from. NEXTHUD shows each step (/dev/shmem/nexthud.test); meanwhile every
        # interface but lo and Wi-Fi is recorded in full (256 bytes a packet), each step's start time goes to test_steps.txt, and
        # the shared system state (/pps, every object's first 3000 bytes) and the system log are taken at each step. Read only.
        sigtest() {
          [ -n "$T" ] || { echo "signal test: no tcpdump" >> $L; return; }
          TD=$S/signal_test; mkdir -p "$TD" 2>/dev/null || return
          echo "signal test started $(date 2>/dev/null)" >> $L
          ifs=$(ifconfig -l 2>/dev/null); [ -n "$ifs" ] || ifs=$(ifconfig -a 2>/dev/null | ifnames)
          P=
          for i in $ifs; do
            case "$i" in lo*|uap*|wfd*|pflog*) continue ;; esac
            $T -p -n -s 256 -i $i -w "$TD/if_$i.pcap" < /dev/null > /dev/null 2>> "$TD/tcpdump.err" &
            P="$P $!"
          done
          step() {  # step <n/total> <seconds> <what to do>
            beat  # v1.9
            echo "$1|$3" > /dev/shmem/nexthud.test
            echo "$(date 2>/dev/null) step $1: $3 ($2 s)" >> "$TD/test_steps.txt"
            for f in /pps/* /pps/*/* /pps/*/*/* /pps/*/*/*/*; do
              [ -f "$f" ] || continue
              echo "== $f"; dd if="$f" bs=3000 count=1 2>/dev/null; echo
            done > "$TD/pps_step_${1%%/*}.txt" 2>&1
            sleep $2
          }
          step 1/10 20 "아무것도 켜지 마세요"
          step 2/10 20 "왼쪽 깜빡이를 켜세요"
          step 3/10 20 "오른쪽 깜빡이를 켜세요"
          step 4/10 20 "비상등을 켜세요"
          step 5/10 15 "모두 끄세요"
          step 6/10 12 "기어 P"
          step 7/10 12 "기어 R"
          step 8/10 12 "기어 N"
          step 9/10 12 "기어 D"
          step 10/10 8 "기어 P로 두세요: 끝"
          rm -f /dev/shmem/nexthud.test
          for p in $P; do kill $p 2>/dev/null; done
          sloginfo > "$TD/sloginfo.txt" 2>&1
          echo "$(date 2>/dev/null) end" >> "$TD/test_steps.txt"
          echo "signal test ended $(date 2>/dev/null)" >> $L
          echo "signal test done $(date 2>/dev/null) ($st): delete this file for one more" > "$TESTD/done" 2>/dev/null  # v2.3
          flush
        }
        # v3.28: the logs to the stick, safe against a power cut: each copied as name.new, flushed, then renamed over the last good copy
        # and flushed again (2026-12-18: carplaymenu.log came back as 11 KB of zero bytes: the car went off between the copy and the
        # flush, and FAT kept the new size without the data). Also the install's own log (on the disk), its backups' operation logs,
        # and a state snapshot (the update helper, the request, the running install, the plugin's ksh processes). Right when the
        # stick is found, then every minute.
        copyall() {
          [ -d "$S" ] || return
          {
            echo "== state $(date 2>/dev/null) ($(cat $PL/version 2>/dev/null))"
            echo "== update helper pid $(cat $HPID 2>/dev/null)"; h=$(cat $HPID 2>/dev/null); [ -n "$h" ] && pidin -p "$h" 2>&1 | lim 5
            echo "== request: $(cat $REQ 2>/dev/null || echo none); running install: $(cat /dev/shmem/carplaymenu-updating 2>/dev/null || echo none)"
            echo "== note on the HUD: $(cat /dev/shmem/nexthud.note 2>/dev/null || echo none)"
            echo "== ksh processes"; pidin arg 2>/dev/null | grep -i -e ksh -e cpprobe -e NEXTHUD | lim 40
            echo "== /dev/shmem"; ls -l /dev/shmem 2>/dev/null | lim 200
            echo "== backups"; ls -l /var/opt/carplay-advanced-backups /fs/sda1/opt/carplay-advanced-backups 2>/dev/null | lim 60
          } > "$S/state.txt.new" 2>&1
          # v3.69 (the 2026-12-19 gear test: the stick pulled while rghook.log.1, 3 MB, was still being copied: every .new lost, the
          # logs a minute old): the small logs first, put in place at once; then rghook.log, and rghook.log.1 only when it changed
          for f in /dev/shmem/carplaymenu.log /dev/shmem/nexthud.log /dev/shmem/carplaymenu-routeguidance /dev/shmem/nexthud.state \
                   /dev/shmem/nexthud.car /dev/shmem/kombi_alert.err /dev/shmem/kombi_cap.pcap.err /dev/shmem/kombi_cap.pcap.err.old \
                   "$ULOG" "$ULOG.old" "$D/boot_pending" "$D/cluster" "$D/nexthud_fail.log" "$D/nexthud_looper.log" "$D/nexthud_car.log" /dev/shmem/nexthud.media; do
            [ -f "$f" ] && cp -f "$f" "$S/${f##*/}.new" 2>/dev/null
            beat  # v3.77: alive while copying (the keeper started a second logger after 90 s without a beat: 2026-12-19 14:40 .. 14:47)
          done
          for b in $(ls -d /var/opt/carplay-advanced-backups/* /fs/sda1/opt/carplay-advanced-backups/* 2>/dev/null | tail -3); do
            [ -f "$b/operation.log" ] && cp -f "$b/operation.log" "$S/operation_${b##*/}.log.new" 2>/dev/null
          done
          flush
          for f in "$S"/*.new; do [ -f "$f" ] && mv -f "$f" "${f%.new}" 2>/dev/null; done
          flush; beat
          [ -f /var/iap/rghook.log ] && cp -f /var/iap/rghook.log "$S/rghook.log.new" 2>/dev/null
          beat
          r1=$(ls -l /var/iap/rghook.log.1 2>/dev/null)
          if [ ${t:-0} -ge 10 ] && [ -f /var/iap/rghook.log.1 ] && [ "$r1" != "$R1WAS" ]; then cp -f /var/iap/rghook.log.1 "$S/rghook.log.1.new" 2>/dev/null && R1WAS=$r1; fi
          beat; flush
          for f in "$S"/*.new; do [ -f "$f" ] && mv -f "$f" "${f%.new}" 2>/dev/null; done
          flush
        }
        R1WAS=
        fkey() { set -- "${1##*/}" $(ls -l "$1" 2>/dev/null); FS=$6; FK="$1 $6 $7 $8 $9"; case "$FS" in ''|*[!0-9]*) FS=0 ;; esac; }  # v1.5
        DSEEN='|'; [ -f "$U/dumps_seen.txt" ] && while IFS= read -r l; do DSEEN="$DSEEN$l|"; done < "$U/dumps_seen.txt"
        copyall
        echo "$S" > /dev/shmem/nexthud.logdir  # v3.71: NEXTHUD knows a logger is there (the gear test's copy)
        t=0; s0=$SECONDS
        while [ -d "$S" ]; do
          # v3.69: the minute in 5 s steps: NEXTHUD asks for the logs at once at the gear test's end (nexthud.logwant): copied, then
          # nexthud.logsaved tells it (the HUD: "USB 빼도 됩니다")
          w=0
          while [ $w -lt 12 ]; do
            sleep 5; w=$((w + 1)); logreq
          done
          t=$((t + 1)); beat
          rmcheck; [ -n "$RMASKED" ] && s0=$SECONDS
          mapcopy
          [ -d "$S" ] || break
          # v1.9: a wake from standby (the minute took more than 5): this drive in a folder of its own (and its signal test)
          if [ $((SECONDS - s0)) -gt 300 ]; then
            echo "$(date 2>/dev/null): woke from standby ($((SECONDS - s0)) s for a minute): a new folder" >> $L
            break
          fi
          if ! mine; then  # v1.0: a newer logger took over
            echo "$(date 2>/dev/null): logger $TOK ends (a newer one runs)" >> $L
            [ -n "$CP" ] && kill $CP $CPO 2>/dev/null
            exit 0
          fi
          echo "== $t min $(date 2>/dev/null)" >> "$S/uptime.txt"
          [ $t = 1 ] && hastest && hudnote "0/10|2분 뒤 시작 (정차 후 대기)"  # v1.9
          [ $t = 2 ] && hastest && hudnote "0/10|1분 뒤 시작 (정차 후 대기)"
          [ $t = 3 ] && hastest && sigtest  # v1.3; v1.9: TEST in any case, in NEXTHUD_LOG or at the stick's top
          # v2.7: detached with a 25 s hard kill, so a blocking read can never stall the logger (v2.6 hung here at 1 min)
          [ $t = 1 ] && { probe 1 & pp=$!; ( sleep 25; kill -9 $pp 2>/dev/null ) & }
          # v2.2: with TEST the interfaces' sample after the signal test (at 2 minutes it took 3 .. 5 minutes, and the test "in
          # 1 minute" came 4 .. 6 minutes late)
          # v1.5: without TEST no samples of the interfaces any more (minutes of tcpdump, for the turn signal's source: known since v3.0)
          [ $t = 6 ] && hastest && sample 1
          # v1.5: no more sloginfo, process list and KOMBI copies every 5 minutes, no per-thread times by pidin (the menu plugin writes one
          # line a minute itself): the memory of the processes we live in, every 5 minutes
          if [ $((t % 5)) = 0 ]; then
            { echo "== $t min $(date 2>/dev/null)"; pidin info 2>/dev/null | lim 4
              for p in mm-ipod HmiMain3D cat; do pidin -P $p mem 2>/dev/null | lim 12; done; } >> "$S/mem.txt" 2>&1
          fi
          # the head unit's crash dumps and watchdog reports, each once: v1.5: also over the folders (dumps_seen.txt beside them: name,
          # size, date), and none over 3 MB (scp.core, 47 MB, was copied into every folder again: 738 of 825 MB)
          for f in /var/dump/* /var/dumps/* /fs/sda1/dump/*; do
            [ -f "$f" ] || continue
            [ -f "$S/dumps/${f##*/}" ] && continue
            fkey "$f"
            case "$DSEEN" in *"|$FK|"*) continue ;; esac
            DSEEN="$DSEEN$FK|"
            mkdir -p "$S/dumps" 2>/dev/null
            if [ "$FS" -gt 3145728 ]; then
              echo "${f##*/}: $FS bytes: not copied (over 3 MB)" >> "$S/dumps/not_copied.txt"
            else
              cp -f "$f" "$S/dumps/${f##*/}" 2>/dev/null || { rm -f "$S/dumps/${f##*/}"; continue; }
            fi
            echo "$FK" >> "$U/dumps_seen.txt"
            beat
          done
          copyall  # v3.28: every log, safely (copied as .new, flushed, then put in place)
          s0=$SECONDS  # v1.9: from here (a sample or the signal test takes minutes of its own)
        done
        [ -n "$CP" ] && kill $CP $CPO 2>/dev/null
        rm -f /dev/shmem/nexthud.logdir  # v3.71
        echo "CarPlayMenu: boot.sh: USB log: the stick went (or a wake from standby): waiting for it again" >> $LOG
      done
    ) > /dev/null 2>&1 < /dev/null &
    echo $! > $LPID
    log "USB log started (pid $!, token $TOK): waits for a stick with NEXTHUD_LOG"
  }
fi

[ "$ONLY" = usblog ] && exit 0  # v1.9: the USB log alone

# v1.8-test19: the camera's own lane messages to the head unit (service d024, 4 a second, all the time), for the drive view (nexthudplace.h): only
# listened to (tcpdump -p on vlan73), in the memory, 10 minutes a file (1 MB); only while the drive view is chosen. Nothing is sent
if [ -z "$ONLY" ] && [ -z "$CPM_DIR" ]; then
  LANEP=/dev/shmem/nexthud.lanepid
  op=$(cat $LANEP 2>/dev/null); case "$op" in ''|*[!0-9]*) op= ;; esac
  [ -n "$op" ] && kill -0 "$op" 2>/dev/null && isksh "$op" && LANEUP=1 || LANEUP=  # an update without a restart: the one there goes on
  [ -n "$LANEUP" ] || {
  (
    trap '' HUP
    T=; for d in /usr/sbin /usr/bin /bin /sbin; do [ -x $d/tcpdump ] && T=$d/tcpdump; done
    [ -n "$T" ] || exit 0
    sleep 20
    while :; do
      a=; b=; [ -f $D/nexthud_theme ] && read -r a < $D/nexthud_theme; [ -f $D/nexthud_route_style ] && read -r b < $D/nexthud_route_style
      if [ "$a" = 11 ] || [ "$b" = 11 ]; then
        c0=$SECONDS
        # v2.0.3: the camera's base message, 4 a second: what its pace is judged by (nexthudplace.h). Begun and ended with the lanes'
        $T -p -n -U -s 80 -c 9600 -i vlan73 -w /dev/shmem/nexthud.cycle 'udp and src host 160.48.199.93 and udp[8:4]=0xd0228002' < /dev/null > /dev/null 2>&1 &
        CY=$!
        $T -p -n -U -s 400 -c 2400 -i vlan73 -w /dev/shmem/nexthud.lane 'udp and src host 160.48.199.93 and udp[8:4]=0xd0248001' < /dev/null > /dev/null 2>&1
        kill $CY 2>/dev/null; wait $CY 2>/dev/null
        [ $((SECONDS - c0)) -lt 5 ] && sleep 60
      else
        rm -f /dev/shmem/nexthud.lane /dev/shmem/nexthud.cycle; sleep 30
      fi
    done
  ) > /dev/null 2>&1 < /dev/null &
  echo $! > $LANEP
  }
fi

# Issue #45: an address of our own on the car's network for what NEXTHUD asks of the gateway and the camera (src/nexthudown.h says why): one of
# 160.48.199.122 .. 126 on vlan73, only while the drive view is chosen. First NEXTHUD sends a byte to it: whoever had it would stand in the
# address table with a hardware address then, and the next one is tried. Nothing is written anywhere: a restart is without it
if [ -z "$ONLY" ] && { [ -z "$CPM_DIR" ] || [ -n "$CPM_ADDR" ]; }; then
  ADP=${CPM_ADP:-/dev/shmem/nexthud.addrpid}; ADF=${CPM_ADF:-/dev/shmem/nexthud.addr}
  op=$(cat $ADP 2>/dev/null); case "$op" in ''|*[!0-9]*) op= ;; esac
  [ -n "$op" ] && kill -0 "$op" 2>/dev/null && isksh "$op" && ADUP=1 || ADUP=  # an update without a restart: the one there goes on
  [ -n "$ADUP" ] || {
  (
    trap '' HUP
    N=160.48.199; MY=; BAD=0; OFF=0
    adhas() { ifconfig vlan73 2>/dev/null | grep "inet.* $N\\.$1 " > /dev/null 2>&1; }
    addrop() {  # NEXTHUD ends its subscriptions first (it reads the file once a second)
      rm -f $ADF; sleep 3
      adhas $MY && ifconfig vlan73 inet $N.$MY -alias > /dev/null 2>&1
      log "address $N.$MY taken away again"; MY=
    }
    rm -f $ADF ${ADF}did
    sleep ${CPM_ADW:-20}
    while :; do
      a=; b=; [ -f $D/nexthud_theme ] && read -r a < $D/nexthud_theme; [ -f $D/nexthud_route_style ] && read -r b < $D/nexthud_route_style
      if { [ "$a" = 11 ] || [ "$b" = 11 ]; } && [ ! -f $D/nexthud_off ]; then
        OFF=0
        if [ -n "$MY" ]; then
          sleep ${CPM_ADW:-20}
          adhas $MY || { log "address $N.$MY is no longer there"; rm -f $ADF; MY=; sleep 3; }
          continue
        fi
        [ $BAD -ge 3 ] && { sleep 60; continue; }
        adhas 119 || { sleep 10; continue; }
        WHY="all in use"
        for n in 122 123 124 125 126; do
          adhas $n && continue  # another program's
          rm -f ${ADF}did; echo "try $n" > $ADF
          w=0
          while [ "$(cat ${ADF}did 2>/dev/null)" != $n ]; do  # until NEXTHUD draws the drive view
            sleep 2; w=$((w + 1)); [ $w -ge 30 ] && break
          done
          [ "$(cat ${ADF}did 2>/dev/null)" = $n ] || { WHY=; break; }
          sleep 2
          netstat -rn > ${ADF}tab 2>/dev/null
          grep "^$N\\.[0-9]* .*:.*:.*vlan73" ${ADF}tab > /dev/null 2>&1 || { WHY="no address table"; break; }
          grep "^$N\\.$n .*:.*:" ${ADF}tab > /dev/null 2>&1 && { log "address $N.$n: somebody has it"; continue; }
          arp -d $N.$n > /dev/null 2>&1
          e=$(ifconfig vlan73 inet $N.$n netmask 255.255.255.255 alias 2>&1)
          if adhas $n && adhas 119; then
            MY=$n; WHY=; BAD=0; echo $n > $ADF; log "address $N.$n is ours"
            break
          fi
          WHY="not taken: $e"; log "address $N.$n $WHY"
          ifconfig vlan73 inet $N.$n -alias > /dev/null 2>&1
        done
        rm -f ${ADF}tab
        [ -n "$WHY" ] && { BAD=$((BAD + 1)); echo "none $WHY" > $ADF; log "no address of our own: $WHY"; sleep 20; }
        [ -z "$MY$WHY" ] && rm -f $ADF
      else
        BAD=0; OFF=$((OFF + 1))
        [ -n "$MY" ] && [ $OFF -ge 3 ] && addrop
        [ -z "$MY" ] && rm -f $ADF
        sleep ${CPM_ADP2:-10}
      fi
    done
  ) > /dev/null 2>&1 < /dev/null &
  echo $! > $ADP
  }
fi

# Bootloop guard. This script writes $D/boot_pending at every boot; the plugin deletes it once the HMI has run with it for a minute
# (kStableS in cpm.cpp), and "Restart to apply" deletes it before its reboot. Still there at the next boot = that boot failed (an HMI
# crash and watchdog reset, or a power cut within the first minute). $D/boot_strikes counts failed boots in a row:
#   * 3 in a row: SAFE MODE ($D/safe_mode): no links from here, and the plugin applies none of its switches (no code patches, no
#     hooks); the menu still works. It stays until "Restart to apply" (the plugin deletes safe_mode) or `rm $D/safe_mode`.
#   * 3 more in a row while in safe mode (the plugin itself is the problem): the plugin is disabled, its manifest renamed to
#     CarPlayMenu.manifest.disabled. Rename it back to enable it again.
# One failed boot alone changes nothing (before, it disabled the plugin at once).
# Only at boot: run while HmiMain3D is up (the installer's relink) it leaves the count and boot_pending alone.
# v1.7.6 (issue #22): the picture in front of the menu row: $IMG, put out by libcpprobe.so (CPM_ICON: see src/probe.cpp). Without it the
# manifest and the menu must not name it: noicon takes those lines out (no sed on every unit: line by line), until the next update.
IMG=$PL/CarPlayMenu_ALL_Images.zip
noicon() {
  grep ImageDBFile $PL/CarPlayMenu.manifest > /dev/null 2>&1 || return 0
  for f in CarPlayMenu.xml CarPlayMenu.manifest; do
    while IFS= read -r l; do
      case "$l" in
        *'<ImageDBFile>'*|*'<imageIdModel id="478"'*) ;;
        *'<entryButton '*' imageModel="478"'*) echo '    <entryButton action="2" id="1" model="10" text="CarPlay Advanced Settings"/>' ;;
        *) echo "$l" ;;
      esac
    done < $PL/$f > $PL/$f.new
    if [ -s $PL/$f.new ]; then mv $PL/$f.new $PL/$f; else rm -f $PL/$f.new; fi
  done
  log "the menu row without its picture: $1"
}
icon() {
  grep ImageDBFile $PL/CarPlayMenu.manifest > /dev/null 2>&1 || return 0
  [ -s $IMG ] && return 0
  [ -f $PL/libcpprobe.so ] && CPM_ICON=$IMG LD_PRELOAD=$PL/libcpprobe.so /bin/cat < /dev/null > /dev/null 2>&1
  if [ -s $IMG ]; then log "the menu row's picture put out"; else noicon "its file could not be written"; fi
}
# v2.0.4: in safe mode the menu begins with a row that says so and leaves it (the plugin's onRestart); never there otherwise. Put in and taken out
# here, before the HMI reads the menu, as noicon does; $SROW tells the plugin that it is there
SROW=${CPM_SROW:-/dev/shmem/carplaymenu-saferow}
saferow() {
  rm -f $SROW
  X=$PL/CarPlayMenu.xml; [ -f $X ] || return 0
  h=; grep 'id="1668"' $X > /dev/null 2>&1 && h=1
  if [ -f $D/safe_mode ]; then
    if [ -z "$h" ]; then
      k=0
      while IFS= read -r l; do
        case "$l" in
          *'<button action="414" id="416"'*) echo '          <button action="1666" id="1668" model="1667" text=""/>'; k=$((k + 1)) ;;
        esac
        echo "$l"
        case "$l" in
          *'<raAction id="9"/>'*) echo '      <raAction id="1666"/>'; k=$((k + 1)) ;;
          *'<textIdModel id="16" '*) echo '      <textIdModel id="1667" textId="303"><synonyms/></textIdModel>'; k=$((k + 1)) ;;
          *'</pluginApp>'*) k=$((k + 10)) ;;
        esac
      done < $X > $X.new
      if [ $k = 13 ] && grep '</pluginApp>' $X.new > /dev/null 2>&1; then mv $X.new $X && h=1; else rm -f $X.new; log "safe mode: no row for it in the menu ($k)"; fi
    fi
    [ -n "$h" ] && echo 1 > $SROW
  elif [ -n "$h" ]; then
    while IFS= read -r l; do
      case "$l" in *'id="1666"'*|*'id="1667"'*|*'id="1668"'*) ;; *) echo "$l" ;; esac
    done < $X > $X.new
    if grep '</pluginApp>' $X.new > /dev/null 2>&1; then mv $X.new $X; else rm -f $X.new; fi
  fi
  return 0
}
guard() {
  n=0; [ -f $D/boot_strikes ] && read n < $D/boot_strikes
  case "$n" in [0-9]|[0-9][0-9]) ;; *) n=0 ;; esac
  if [ -f $D/boot_pending ]; then n=$((n + 1)); log "the last boot did not run a minute with the plugin (failed boots in a row: $n)"; else n=0; fi
  if [ $n -ge 3 ]; then
    if [ ! -f $D/safe_mode ]; then
      echo 1 > $D/safe_mode && log "SAFE MODE: $n failed boots in a row; the switches are not applied until Restart to apply"
    elif [ -f $PL/CarPlayMenu.manifest ]; then
      mv $PL/CarPlayMenu.manifest $PL/CarPlayMenu.manifest.disabled && log "PLUGIN DISABLED: $n failed boots in a row in safe mode"
    fi
    n=0
  fi
  [ $n -ge 2 ] && noicon "$n failed boots in a row"  # v1.7.6: the newest thing the HMI loads goes first
  echo $n > $D/boot_strikes
  rm -f $D/boot_pending
  [ -f $PL/CarPlayMenu.manifest ] && echo 1 > $D/boot_pending
}
# v1.7.2: no HUD-only install any more (one menu for all); its marker, set by an earlier update.sh, goes
[ -f $PL/hud_only ] && rm -f $PL/hud_only && log "an earlier HUD-only install: the whole menu now"
if [ ! -f $D/menu_started ]; then
  # the HMI has not started the menu yet (a car not coded for apps never does): no guard, or it would end in safe mode
  rm -f $D/boot_pending $D/boot_strikes
elif running HmiMain3D; then
  log "HMI running: not a boot, bootloop guard left as it is"
else
  guard
  saferow
fi
icon
# G30-3.9: NEXTHUD (src/nexthud.h, libcpprobe.so with NEXTHUD_RUN=1): our pictures in the G30 HUD through the picture-in-picture,
# while CarPlay runs and the menu's "NEXTHUD on" is ticked (the loop reads the switches itself and stays idle otherwise). One loop
# at a time (its pid file); not in safe mode. If it stops, the KOMBI worker's CarPlay arrows come back by themselves (rgkombi.cpp
# nhAlive). Its log: /dev/shmem/nexthud.log. Tests: only with CPM_NEXTHUD=1.
NPID=${CPM_NPID:-/dev/shmem/carplaymenu-nexthud.pid}
if { [ -z "$CPM_DIR" ] || [ -n "$CPM_NEXTHUD" ]; } && [ ! -f $D/safe_mode ] && [ -f $PL/libcpprobe.so ]; then
  h=$(cat $NPID 2>/dev/null)
  case "$h" in ''|*[!0-9]*) h= ;; esac
  if [ -n "$h" ] && kill -0 "$h" 2>/dev/null && isksh "$h"; then
    log "NEXTHUD already running (keeper pid $h)"
  else
    # G30-3.10: a NEXTHUD that ends (taken for the drop in the car, 2026-12-16: the plugin's own song line came back and stayed)
    # is started again after 10 s, five times a boot at most; each end goes to the log
    (
      trap '' HUP
      n=0
      while [ $n -lt 5 ]; do
        NEXTHUD_RUN=1 LD_PRELOAD=$PL/libcpprobe.so /bin/cat < /dev/null > /dev/null 2>&1
        r=$?
        n=$((n + 1))
        echo "CarPlayMenu: boot.sh: NEXTHUD ended ($r), run $n of 5$( [ $n -lt 5 ] && echo ': again in 10 s')" >> $LOG
        echo "nexthud: the process ended ($r)" >> /dev/shmem/nexthud.log
        rm -f /dev/shmem/nexthud.alive
        sleep 10
      done
    ) > /dev/null 2>&1 < /dev/null &
    echo $! > $NPID
    log "NEXTHUD started (keeper pid $!)"
  fi
fi

if [ -f $D/safe_mode ]; then log "safe mode: no links"; exit 0; fi

# relink <file in $D> <system path> <switch>: the system path resolves to our file while the switch is on, to the original otherwise
relink() {
  [ -L "$2" ] && rm -f "$2"          # only an earlier path-manager link, never the real file
  [ -f "$D/$3" ] && [ -f "$D/$1" ] && ln -sP "$D/$1" "$2" && log "linked $2 -> $D/$1"
}

# v1.7.6: "Full-screen CarPlay" and "CarPlay directions in HUD" are gone from the menu (iDrive 6 has no use for the first; the second is
# what NEXTHUD gets its route by, so it stays on: NEXTHUD's own switch is nexthud_off)
[ -f $D/fullscreen ] && { rm -f $D/fullscreen $D/Spec_State_Merged.pbw $D/Spec_State_Merged-common.pbw; log "fullscreen: off (v1.7.6: no longer in the menu)"; }
[ -d $D ] && [ ! -f $D/hud_guidance ] && echo 1 > $D/hud_guidance && log "hud_guidance: on (v1.7.6: always)"

# Enable fullscreen: the MINI iDrive 5 layout with the wide CarPlay slot (written by the plugin, src/pbwpatch.h)
# The HMI reads it as /opt/hmi/data/ro/... (-ro=, starter.cfg); /opt/hmi/data may not exist yet at boot, so both spellings are linked
# (ln -sP does not need the path to exist; the longer registered path wins)
relink Spec_State_Merged.pbw /opt/hmi/data/ro/mini/id5/widget/generated/Spec_State_Merged.pbw fullscreen
relink Spec_State_Merged.pbw /opt/hmi/ID5/data/ro/mini/id5/widget/generated/Spec_State_Merged.pbw fullscreen
# ... on a BMW the HMI's common layout instead (the plugin writes one of the two files, by the car's brand)
relink Spec_State_Merged-common.pbw /opt/hmi/data/ro/common/widget/generated/Spec_State_Merged.pbw fullscreen
relink Spec_State_Merged-common.pbw /opt/hmi/ID5/data/ro/common/widget/generated/Spec_State_Merged.pbw fullscreen
# carplay.ini as the plugin wrote it for what is on (1180 wide for fullscreen, NudgeSupport for the knob directions; Connectivity reads
# it when it starts). The plugin deletes its copy when nothing needs it, so the file itself is the switch.
relink carplay.ini /opt/conn/data/carplay/carplay.ini carplay.ini
# ... and Connectivity's working copy, which is what CarPlay reads (once, when Connectivity starts): NudgeSupport, the touchpad. Connectivity
# writes it from the template only when coded values change, so the template above alone never reached CarPlay in the car (2026-11-12).
# /var is not there yet at boot: the link is registered anyway, and the longer path wins once the launcher links /var.
relink carplay-conn.ini /var/opt/conn/carplay/carplay.ini carplay-conn.ini

# Add route guidance to HUD: mm-ipod with librghook.so, so the iPhone sends route guidance (script and binary copy by the plugin)
[ -f $D/bin/mm-ipod ] && relink mm-ipod /opt/conn/bin/carplay/mm-ipod hud_guidance

# Knob directions and two-finger touchpad: Connectivity with libcppinch.so (the plugin writes the wrapper $D/Connectivity while a
# controller or touchpad option is on, and deletes it otherwise). Whether Connectivity was already running is logged: then it only gets
# the library from the next boot.
if [ -f $D/Connectivity ] && [ -f $D/bin/Connectivity ]; then
  running Connectivity && log "Connectivity was already running"
  relink Connectivity /opt/conn/bin/Connectivity Connectivity
elif [ -f $D/voice_link ] && [ -f $D/bin/voice/Connectivity ]; then
  # v1.7: "CarPlay voice without a route" (src/voice.h): a copy of Connectivity with one instruction changed, in its place until the
  # next restart; the head unit's own file stays as it is. Not when that file has another size than the copy (a software update;
  # voice.h compares the two whole after each start), nor after 3 starts in a row that Connectivity did not live through 2 minutes ($D/voice_try).
  VO=${CPM_VOICE_ORIG:-/fs/sda0/opt/conn/bin/Connectivity}
  read vs < $D/voice_link
  now=$(ls -l "$VO" 2>/dev/null)
  vsize() { set -- $(ls -l "$1" 2>/dev/null); echo "$5"; }
  vt=0; [ -f $D/voice_try ] && read vt < $D/voice_try
  case "$vt" in [0-9]) ;; *) vt=0 ;; esac
  [ -L /opt/conn/bin/Connectivity ] && rm -f /opt/conn/bin/Connectivity   # only an earlier link
  if [ -z "$now" ] || [ "$(vsize "$VO")" != "$vs" ] || [ "$(vsize $D/bin/voice/Connectivity)" != "$vs" ]; then
    log "voice without a route: the sizes differ ($vs; the head unit's: $now): not linked"
    rm -f $D/voice_link
  elif [ $vt -ge 3 ]; then
    log "voice without a route: Connectivity did not live 2 minutes at $vt starts: not linked until it is chosen again"
    rm -f $D/voice_link $D/voice_want
  else
    if ! running HmiMain3D; then
      echo $((vt + 1)) > $D/voice_try
      ( trap '' HUP; sleep ${CPM_VOICE_WAIT:-120}; if running Connectivity; then echo 0 > $D/voice_try; echo "CarPlayMenu: boot.sh: voice without a route: Connectivity runs" >> $LOG; else echo "CarPlayMenu: boot.sh: voice without a route: Connectivity does NOT run" >> $LOG; fi ) > /dev/null 2>&1 < /dev/null &
    fi
    running Connectivity && log "Connectivity was already running (the voice from the next start)"
    ln -sP $D/bin/voice/Connectivity /opt/conn/bin/Connectivity && log "linked /opt/conn/bin/Connectivity -> $D/bin/voice/Connectivity (voice without a route)"
  fi
fi
exit 0
