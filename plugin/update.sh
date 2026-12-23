#!/bin/ksh
# CarPlay Advanced Settings (plugin CarPlayMenu), G30-3.0: the menu's "Update from USB" and "Go back to the previous version".
# Started by the plugin as its own process (as restart.sh), so it outlives the HMI:
#   update.sh usb    the plugin folder from a USB stick: the patch zip unpacked onto the stick as it comes (its folder
#                    nbtevo-carplay-advanced/plugin, at the top of the stick or one folder down)
#   update.sh back   the plugin folder the last install, update or go-back replaced (the newest backup in
#                    /var/opt/carplay-advanced-backups); pressed again it goes forward to the one just left
#   update.sh remove v1.5.1 beta: the whole patch taken off the head unit (menu "Remove the patch", or a folder NEXTHUD_REMOVE on a
#                    USB stick: boot.sh); see remove_all below
# As the installer (carplay-advanced.sh): every file is staged in a new backup folder and compared before anything changes; the
# running folder is moved to that backup (the running HMI and mm-ipod keep their open files), the staged one put in its place, the
# links made again with its boot.sh, then the head unit restarts (restart.sh). Nothing outside the plugin folder is changed: the
# menu settings stay, and the boot hook in /bin/start_screen.sh is the same line in every version. A version that needs more than
# the plugin folder is installed with G30 HUD Installer. Each step goes to /dev/shmem/carplaymenu.log.
R=/var/opt/hmi/data/rw
[ -d $R ] || R=/fs/sda1/opt/hmi/data/ID5
P=$R/Plugins/CarPlayMenu
D=$R/carplaymenu
BACKUPS=/var/opt/carplay-advanced-backups
[ -d /var/opt ] || BACKUPS=/fs/sda1/opt/carplay-advanced-backups
LOG=/dev/shmem/carplaymenu.log
RUNNING=/dev/shmem/carplaymenu-updating
FILES_FULL='CarPlayMenu.manifest CarPlayMenu.xml CarPlayMenu_ALL_Texts.zip libCarPlayMenu.so librghook.so librghook-kombi.so librghook-most.so librghook-both.so libcppinch.so libcpreboot.so libcpprobe.so boot.sh restart.sh update.sh version'
FILES_HUD='CarPlayMenu.manifest CarPlayMenu-hud.xml CarPlayMenu_ALL_Texts.zip libCarPlayMenu-hud.so librghook.so librghook-kombi.so librghook-most.so librghook-both.so libcpprobe.so libcpreboot.so boot.sh restart.sh update.sh version'
ULOG=$D/update.log  # v3.28: on the disk too (the /dev/shmem log is gone after a restart or a power cut)
log() { echo "CarPlayMenu: update.sh: $*" >> $LOG; [ -n "$OPLOG" ] && echo "$*" >> "$OPLOG"
  echo "$(date '+%m-%d %H:%M:%S' 2>/dev/null) update.sh: $*" >> "$ULOG" 2>/dev/null; return 0; }
OPLOG=
# v3.28: the step on the HUD (NEXTHUD shows /dev/shmem/nexthud.note "title|message"), gone after $2 s (8; 0 = stays: the restart)
note() {
  echo "$1" > /dev/shmem/nexthud.note 2>/dev/null
  [ "${2:-8}" = 0 ] && return 0
  ( sleep ${2:-8}; [ "$(cat /dev/shmem/nexthud.note 2>/dev/null)" = "$1" ] && rm -f /dev/shmem/nexthud.note ) > /dev/null 2>&1 &
}
TITLE="USB 설치"; [ "$1" = back ] && TITLE="이전 버전으로"; [ "$1" = remove ] && TITLE="패치 삭제"
fail() { log "NOT DONE: $*"; note "$TITLE|실패: ${HUDWHY:-기록을 확인하세요}" 12; [ -n "$STAGE" ] && [ -d "$STAGE" ] && rm -rf "$STAGE"; rm -f $RUNNING; exit 1; }

# v1.3 beta (a forum post: an install failed after ~70 updates, the head unit's disk full of backups): the free space and the backups
# freekb DIR: the free KB of DIR's partition in $fk (empty: unknown); df, else libcpprobe.so's CPM_DF (statvfs)
freekb() {
  fk=; t=/dev/shmem/carplaymenu-df.$$
  df -k "$1" > $t 2>/dev/null
  while read a b c d e; do case "$d" in ''|*[!0-9]*) ;; *) fk=$d ;; esac; done < $t
  if [ -z "$fk" ] && [ -f "$P/libcpprobe.so" ]; then
    CPM_DF="$1" LD_PRELOAD=$P/libcpprobe.so /bin/cat < /dev/null > $t 2>/dev/null
    while IFS= read -r l; do case "$l" in *"avail "*" KB"*) l=${l#*avail }; fk=${l%% KB*} ;; esac; done < $t
    case "$fk" in ''|*[!0-9]*) fk= ;; esac
  fi
  rm -f $t
}
# nbackups: the dated backup folders in $nb ("originals", the system files the first install kept, is never one of them)
nbackups() { nb=0; for b in "$BACKUPS"/2*; do [ -d "$b" ] && nb=$((nb + 1)); done; }
# prune_backups N [KEEPDIR]: only the newest N dated backups stay (the names start with the date: the last in name order is the
# newest), never KEEPDIR (the one "back" is about to use), never one whose rollback failed (its files may be the only copy)
prune_backups() {
  list=; for b in "$BACKUPS"/2*; do [ -d "$b" ] && list="$b $list"; done
  k=0; gone=0
  for b in $list; do
    k=$((k + 1))
    [ $k -le $1 ] && continue
    [ -n "$2" ] && [ "$b" = "$2" ] && continue
    [ -f "$b/ROLLBACK_FAILED" ] && continue
    rm -rf "$b" && gone=$((gone + 1))
  done
  [ $gone -gt 0 ] && log "old backups removed: $gone (the newest $1 kept)"
  return 0
}

case "$1" in usb|back|remove) ;; *) log "usage: update.sh usb|back|remove"; exit 1 ;; esac
ACTION=$1

# one at a time (a second press while one runs does nothing; a pid that has ended leaves a stale file: ignored)
old=$(cat $RUNNING 2>/dev/null)
if [ -n "$old" ] && [ "$old" != "$$" ] && kill -0 "$old" 2>/dev/null; then
  log "an update is already running (pid $old): this press does nothing"
  note "$TITLE|이미 진행 중입니다" 6
  exit 0
fi
echo $$ > $RUNNING
STAGE=
[ -d "$P" ] && [ -f "$P/CarPlayMenu.manifest" ] || fail "no plugin folder at $P"
cur=$(cat "$P/version" 2>/dev/null); [ -n "$cur" ] || cur='before G30-3.0'
log "$ACTION: running version $cur"

# ---- v1.5.1 beta: the whole patch off (as "carplay-advanced.sh uninstall", and the backups and logs too) ------------------------------------
# No system file was ever replaced but one line added to /bin/start_screen.sh, so: that file without our line is written beside it and
# checked, the plugin and settings folders are moved aside, the file is switched by one rename; anything failing puts all of it back.
# Then the path-manager links go, each system file is compared with the original the first install kept (the same: the backups are
# deleted; not: the originals stay, and the HUD says so), and the head unit restarts from a copy of restart.sh outside the plugin.
# No grep, sed or head here (this head unit has none for a ksh of the HMI): ksh's own read and print -r.
SS=/bin/start_screen.sh
SSNEW=/bin/.start_screen.sh.carplay-advanced
MARK='CarPlayMenu boot hook'
ORIG=$BACKUPS/originals
W=${BACKUPS%/*}/carplay-advanced-removing
KIT=/dev/shmem/carplaymenu-remove
bytes() { set -- $(ls -l "$1" 2>/dev/null); echo "${5:-0}"; }
moved=; hadD=; [ -d "$D" ] && hadD=1
putback() {
  [ -d "$W/plugin" ] && [ ! -d "$P" ] && mv "$W/plugin" "$P"
  [ -d "$W/settings" ] && [ ! -d "$D" ] && mv "$W/settings" "$D"
  if [ -n "$moved" ] && [ -f "$W/start_screen.sh" ] && ! diff "$W/start_screen.sh" "$SS" > /dev/null 2>&1; then
    cp "$W/start_screen.sh" "$SSNEW" && diff "$W/start_screen.sh" "$SSNEW" > /dev/null 2>&1 && chmod 755 "$SSNEW" && mv -f "$SSNEW" "$SS"
  fi
  rm -f "$SSNEW"
  if [ -d "$P" ] && { [ -d "$D" ] || [ -z "$hadD" ]; }; then rm -rf "$W"; log "nothing removed: everything put back"
  else log "NOT ALL PUT BACK: look in $W"; fi
}
remove_fail() { putback; fail "$@"; }
remove_all() {
  HUDWHY="다른 설치가 진행 중입니다"
  [ ! -d "${BACKUPS%/*}/carplay-advanced.lock" ] || fail "an installer run (or its stale lock) is there"
  HUDWHY="부팅 파일을 확인할 수 없음 (그대로 유지)"
  [ -f "$SS" ] && [ ! -L "$SS" ] || fail "$SS is not a plain file"
  [ ! -d "$W" ] || rm -rf "$W"
  mkdir -p "$W" || fail "cannot make $W"
  note "$TITLE|삭제 준비 중" 0
  cp "$SS" "$W/start_screen.sh" && diff "$SS" "$W/start_screen.sh" > /dev/null 2>&1 || remove_fail "cannot copy $SS"
  : > "$W/new"; : > "$W/hook"
  hooks=0
  while IFS= read -r l; do
    case "$l" in *"$MARK"*) hooks=$((hooks + 1)); print -r -- "$l" >> "$W/hook" ;; *) print -r -- "$l" >> "$W/new" ;; esac
  done < "$W/start_screen.sh"
  a=$(bytes "$W/start_screen.sh"); b=$(bytes "$W/new"); c=$(bytes "$W/hook")
  log "$SS: $a bytes, $hooks hook line(s) of $c bytes, $b bytes without"
  if [ $hooks -gt 0 ]; then
    [ $hooks -eq 1 ] && [ "$b" -gt 0 ] && [ $((b + c)) -eq "$a" ] || remove_fail "taking the hook line out would change more than that line"
    ksh -n "$W/new" > /dev/null 2>&1 || remove_fail "$SS without the hook line does not parse"
    if ! cp "$W/new" "$SSNEW" 2>/dev/null; then
      mount -o remount rw /fs/sda0 > /dev/null 2>&1   # as the installer (its FS_ROOT)
      cp "$W/new" "$SSNEW" 2>/dev/null || remove_fail "cannot write beside $SS (read-only)"
    fi
    diff "$W/new" "$SSNEW" > /dev/null 2>&1 || remove_fail "the copy of the new $SS differs"
    chmod 755 "$SSNEW" || remove_fail "cannot chmod $SSNEW"
  fi
  # the restart from outside the plugin folder: its script and libraries in /dev/shmem, tried once
  HUDWHY="재시작 준비 실패 (그대로 유지)"
  rm -rf "$KIT"; mkdir "$KIT" 2>/dev/null
  if [ ! -d "$KIT" ]; then KIT=/dev/shmem; fi        # /dev/shmem has no folders on QNX: the files right in it
  for f in restart.sh libcpprobe.so libcpreboot.so; do
    cp "$P/$f" "$KIT/cpmrm-$f" 2>/dev/null && diff "$P/$f" "$KIT/cpmrm-$f" > /dev/null 2>&1 || remove_fail "cannot copy $f for the restart"
  done
  chmod 755 "$KIT"/cpmrm-*
  # ---- the switch
  HUDWHY="삭제하지 못함 (그대로 유지)"
  mv "$P" "$W/plugin" || remove_fail "cannot move $P"
  if [ -d "$D" ]; then mv "$D" "$W/settings" || remove_fail "cannot move $D"; fi
  if [ $hooks -eq 1 ]; then
    moved=1
    mv -f "$SSNEW" "$SS" && diff "$W/new" "$SS" > /dev/null 2>&1 || remove_fail "cannot put the new $SS in place"
  fi
  log "off: the plugin, the settings, the boot line"
  for f in /opt/hmi/data/ro/mini/id5/widget/generated/Spec_State_Merged.pbw /opt/hmi/ID5/data/ro/mini/id5/widget/generated/Spec_State_Merged.pbw \
           /opt/hmi/data/ro/common/widget/generated/Spec_State_Merged.pbw /opt/hmi/ID5/data/ro/common/widget/generated/Spec_State_Merged.pbw \
           /opt/conn/data/carplay/carplay.ini /var/opt/conn/carplay/carplay.ini /opt/conn/bin/carplay/mm-ipod /opt/conn/bin/Connectivity; do
    if [ -L "$f" ]; then rm -f "$f" && log "link gone: $f"; fi   # only a link, never a file
  done
  keep=
  for q in "$ORIG"/*.path; do
    [ -f "$q" ] || continue
    f=; read -r f < "$q"
    if [ -f "$f" ] && [ ! -L "$f" ] && diff "$f" "${q%.path}" > /dev/null 2>&1; then log "as the original: $f"
    else keep=1; log "NOT as the original kept at the first install: $f"; fi
  done
  if [ -n "$keep" ]; then
    for b in "$BACKUPS"/*; do [ "$b" = "$ORIG" ] || rm -rf "$b"; done
    note "$TITLE|완료: 순정 원본 백업은 남김 · 재시작합니다" 0
    log "DONE: the originals stay in $ORIG"
  else
    rm -rf "$BACKUPS"
    note "$TITLE|완료 · 재시작합니다" 0
    log "DONE: backups deleted too"
  fi
  rm -rf "$W" "${BACKUPS%/*}/carplay-advanced-upload" /opt/carplay-advanced-upload
  rm -f /var/iap/rghook.log /var/iap/rghook.log.1 /fs/sda1/iap/rghook.log /fs/sda1/iap/rghook.log.1
  sleep 3   # the message can be read
  rm -f $RUNNING
  CPM_REMOVED="$P $D" CPM_KIT="$KIT/cpmrm-" exec ksh "$KIT/cpmrm-restart.sh"
}
[ "$ACTION" = remove ] && remove_all

# ---- the folder to put in place -----------------------------------------------------------------------------------------------
SRC=
if [ "$ACTION" = usb ]; then
  # v3.28: the sticks are looked at in the background with a 10 s limit (a stick gone stale after standby hangs every read of it:
  # the press did nothing until the stick was put in again), and again every 3 s for 30 s (pressed right after putting it in: the
  # system mounts it a few seconds later)
  SCAN=/dev/shmem/carplaymenu-update.scan
  scan() {
    for m in /mnt/* /fs/* /media/*; do
      case "$m" in /fs/sda*|/fs/mmc*|/fs/etfs*) continue ;; esac
      [ -d "$m" ] || continue
      for c in "$m"/nbtevo-carplay-advanced/plugin "$m"/*/nbtevo-carplay-advanced/plugin; do
        [ -f "$c/CarPlayMenu.manifest" ] && [ -f "$c/librghook-kombi.so" ] && echo "$c"
      done
    done > $SCAN.tmp 2>/dev/null
    mv -f $SCAN.tmp $SCAN
  }
  tries=0; found=
  while [ $tries -lt 11 ]; do
    rm -f $SCAN $SCAN.tmp
    scan &
    sp=$!
    ( sleep 10; kill -9 $sp 2>/dev/null ) > /dev/null 2>&1 &
    kp=$!
    wait $sp
    kill $kp 2>/dev/null
    [ -f $SCAN ] || log "looking at the sticks took over 10 s (a stale stick?): looked again"
    [ -s $SCAN ] && { found=1; break; }
    tries=$((tries + 1))
    [ $tries = 1 ] && { log "no patch on a stick yet: looking again every 3 s for 30 s"; note "$TITLE|USB를 기다리는 중 (30초)" 0; }
    sleep 3
  done
  n=0
  # the sticks: /mnt/umass* on hu-omap (where NBT-AAD USB Tools finds them on these units); G30-3.3: every folder of /mnt, /fs and
  # /media is looked at (the first real try will show where this unit puts them). The same patch seen twice (one stick under two
  # names) counts once.
  for c in $(cat $SCAN 2>/dev/null); do
    {
      if [ -n "$SRC" ] && diff "$c/librghook-kombi.so" "$SRC/librghook-kombi.so" > /dev/null 2>&1 \
         && diff "$c/libCarPlayMenu.so" "$SRC/libCarPlayMenu.so" > /dev/null 2>&1; then
        log "the same patch again at $c: counted once"
        continue
      fi
      n=$((n + 1)); SRC=$c; log "found on the USB stick: $c ($(cat "$c/version" 2>/dev/null))"
    }
  done
  rm -f $SCAN
  if [ "$n" -eq 0 ]; then
    for m in /mnt /fs /media; do log "$m: $(ls $m 2>/dev/null | tr '\n' ' ')"; done
    HUDWHY="USB에 패치 폴더가 없습니다"
    fail "no patch on a USB stick (unpack G30_HUD_Patch_*.zip onto the stick: nbtevo-carplay-advanced/plugin)"
  fi
  HUDWHY="USB에 서로 다른 패치 $n개"
  [ "$n" -eq 1 ] || fail "$n different patches on the USB stick: leave only the one to install"
  new=$(cat "$SRC/version" 2>/dev/null)
  HUDWHY="버전 파일이 없는 패치"
  case "$new" in G30-*) ;; *) fail "the patch on the stick has no G30 version file (version): not one of these G30 patches" ;; esac
  if [ -f "$P/hud_only" ]; then FILES=$FILES_HUD; else FILES=$FILES_FULL; fi
  HUDWHY="USB의 패치 파일이 빠짐 ($cur 유지)"
  for f in $FILES; do
    [ -s "$SRC/$f" ] || fail "$f missing or empty on the stick: the stick's copy is incomplete"
  done
  note "$TITLE|찾음: ${new#G30-NEXTHUD-} 복사 중" 0
else
  for b in $(ls -d "$BACKUPS"/*/plugin 2>/dev/null); do   # in name order: the date first, so the last is the newest
    b=${b%/plugin}
    [ -f "$b/COMMITTED" ] && [ -f "$b/plugin/CarPlayMenu.manifest" ] && [ -f "$b/plugin/libCarPlayMenu.so" ] \
      && [ -f "$b/plugin/librghook.so" ] && [ -f "$b/plugin/boot.sh" ] && SRC=$b/plugin
  done
  HUDWHY="이전 버전이 없습니다"
  [ -n "$SRC" ] || fail "no earlier version in $BACKUPS"
  new=$(cat "$SRC/version" 2>/dev/null); [ -n "$new" ] || new='before G30-3.0'
  log "the version before: $SRC ($new)"
  note "$TITLE|${new#G30-NEXTHUD-} 복사 중" 0
  FILES=
  for f in "$SRC"/*; do [ -f "$f" ] && [ ! -L "$f" ] && FILES="$FILES ${f##*/}"; done
fi

# ---- room for it (v1.3 beta) -----------------------------------------------------------------------------------------------------
# the new backup holds a copy of the plugin (~4 MB); the running folder is moved, not copied. Too little room: the oldest backups go
# first (the newest one stays, and the one "back" uses), then, still too little, nothing changes and the HUD says so.
NEED=8192
KEEPDIR=; [ "$ACTION" = back ] && KEEPDIR=${SRC%/plugin}
freekb "${BACKUPS%/*}"; nbackups
log "space on ${BACKUPS%/*}: ${fk:-unknown} KB free; backups: $nb"
if [ -n "$fk" ] && [ "$fk" -lt "$NEED" ]; then
  prune_backups 1 "$KEEPDIR"
  freekb "${BACKUPS%/*}"; nbackups
  log "space after removing old backups: ${fk:-unknown} KB free; backups: $nb"
  HUDWHY="저장 공간 부족 ($cur 유지)"
  [ -n "$fk" ] && [ "$fk" -lt "$NEED" ] && fail "not enough space on ${BACKUPS%/*}: $fk KB free, $NEED KB needed"
fi

# ---- staged and compared in a new backup folder -----------------------------------------------------------------------------
HUDWHY="복사 실패 ($cur 유지)"
mkdir -p "$BACKUPS" || fail "cannot make $BACKUPS"
stamp=$(date '+%Y%m%d-%H%M%S' 2>/dev/null); [ -n "$stamp" ] || stamp=00000000-000000
BACKUP=$BACKUPS/$stamp-$$-$ACTION
mkdir "$BACKUP" || fail "cannot make $BACKUP"
OPLOG=$BACKUP/operation.log
echo "$ACTION" > "$BACKUP/action"
log "backup folder $BACKUP; from $cur to $new"
STAGE=$BACKUP/staged-plugin
mkdir "$STAGE" || fail "cannot make $STAGE"
for f in $FILES; do
  cp "$SRC/$f" "$STAGE/$f" 2>/dev/null || fail "cannot copy $f"
  diff "$SRC/$f" "$STAGE/$f" > /dev/null 2>&1 || fail "the copy of $f differs"
done
if [ "$ACTION" = usb ]; then
  # as the installer: the route guidance for this car's cluster as librghook.so, the HUD-only menu under the plugin's names
  cl=$(cat "$D/cluster" 2>/dev/null)
  if [ -f "$P/hud_only" ]; then
    case "$cl" in most) RG=librghook-most.so ;; both) RG=librghook-both.so ;; *) RG=librghook-kombi.so ;; esac
  else
    case "$cl" in kombi|both) RG=librghook-kombi.so ;; *) RG=librghook.so ;; esac
  fi
  if [ "$RG" != librghook.so ]; then
    cp "$SRC/$RG" "$STAGE/librghook.so" 2>/dev/null && diff "$SRC/$RG" "$STAGE/librghook.so" > /dev/null 2>&1 || fail "cannot stage $RG"
  fi
  log "cluster ${cl:-most}: $RG as librghook.so"
  if [ -f "$P/hud_only" ]; then
    mv "$STAGE/libCarPlayMenu-hud.so" "$STAGE/libCarPlayMenu.so" && mv "$STAGE/CarPlayMenu-hud.xml" "$STAGE/CarPlayMenu.xml" \
      && echo 1 > "$STAGE/hud_only" || fail "cannot stage the HUD-only menu"
  fi
  [ -f "$P/build.tab" ] && { cp "$P/build.tab" "$STAGE/build.tab" || fail "cannot keep build.tab"; }
fi
ksh -n "$STAGE/boot.sh" > /dev/null 2>&1 || fail "the new boot.sh does not parse"
ksh -n "$STAGE/restart.sh" > /dev/null 2>&1 || fail "the new restart.sh does not parse"
chmod 755 "$STAGE"
for f in "$STAGE"/*.so "$STAGE"/*.sh; do [ -f "$f" ] && chmod 755 "$f"; done
nf=0; for f in $FILES; do nf=$((nf + 1)); done
log "staged and compared: $nf files"

# ---- the switch ------------------------------------------------------------------------------------------------------------------
mv "$P" "$BACKUP/plugin" || fail "cannot move the running folder to the backup"
if ! mv "$STAGE" "$P"; then
  mv "$BACKUP/plugin" "$P" && fail "cannot put the new folder in place: the running one put back"
  log "cannot put the new folder in place, nor the old one back: run G30 HUD Installer"
  rm -f $RUNNING
  exit 1
fi
STAGE=
echo 'File transaction completed.' > "$BACKUP/COMMITTED"
ksh "$P/boot.sh" > /dev/null 2>&1 || log "boot.sh failed: the links are made again at the next boot"
prune_backups 2  # v1.3 beta: the newest two backups stay (this one and the one before)
log "DONE: $new in place (the earlier one in $BACKUP/plugin); restarting the head unit"
note "$TITLE|완료: ${new#G30-NEXTHUD-} · 재시작합니다" 0
rm -f "$D/boot_pending"   # a restart asked for, not a failed boot (boot.sh's bootloop guard)
rm -f $RUNNING
exec ksh "$P/restart.sh"
