# nbtevo-carplay-advanced

Apple CarPlay add-ons for the BMW / MINI **NBT Evo** head unit (iDrive 5 and iDrive 6): a **CarPlay Advanced Settings** menu in
Media/Radio, and the iPhone's **turn-by-turn directions in the cluster and the head-up display**.

It is an HMI plugin plus a few small libraries that hook into the head unit's own processes at run time. Apart from one line added
to the boot script, no system file is replaced or patched on disk, and one installer script puts it on (and takes it off) over the car's ENET connection, with backups of everything
it touches.

> **Disclaimer.** This project is for **educational purposes only**. Run it only on a car you own, at your own risk: you alone are
> responsible for whatever it does to your head unit, your car and its warranty, and for using it in line with the law where you
> drive. Never operate it while driving. It comes with no warranty of any kind (see [LICENSE](LICENSE)).

## What it does

### On iDrive 5: the CarPlay Advanced Settings menu

iDrive 5 HMIs give CarPlay a slot next to a side panel and send it only the knob's rotation and press. The menu plugin adds what
iDrive 6 has natively, and a bit more:

- **Full-screen CarPlay**: CarPlay over the whole display, without the side panel. MINI: the iPhone renders 1184 x 480 on the
  8.8" (tested in a car). BMW, BMW i and Rolls-Royce: 1440 x 540 on the 10.25", 1280 x 480 on the 8.8". Full-screen CarPlay
  has also been tested on a BMW F30 (ID5 1803, Build 66); other BMW, BMW i and Rolls-Royce configurations remain untested.
- **iDrive control**
  - **Knob tilts**: up / down / left / right move the CarPlay focus; a held tilt repeats.
  - **Touchpad**: the iDrive controller's touch surface as CarPlay's own touchpad. One finger scrolls, a tap selects
    (*Tap touchpad as click*), sensitivity Low / Medium / High, and *Two fingers tap to back* (two-finger slides also move the
    focus).
  - **Rotation as zoom**: turning the knob zooms the map (Apple Maps; Google Maps ignores it).
- **CarPlay directions in HUD**, **HUD effects** and **Car and HUD type** (below).
- **Restart to apply**: most switches take effect after a restart of the head unit; this does it from the menu (since 1.6.0 with
  the head unit's own restart first, `OnOffDSICommander appreset`, and shorter waits). *Restart CarPlay* (1.4.3-1.5.10) is gone.
- A **safe mode**: after three failed boots in a row with the plugin, nothing is applied until you choose Restart to apply; three more
  disable the plugin.

The menu:

```
Media/Radio > CarPlay Advanced Settings
  Full-screen CarPlay
  CarPlay directions in HUD
  HUD effects >        Effect colour > (Orange, Grey, White) / Fill toward the turn / Blink near the turn
                       / Show the next turn / Large lane arrows / HUD debug log
  Car and HUD type >   Automatic / BMW 6WA cluster / BMW 6WB cluster / BMW 6WB cluster + HUD / BMW 6WB, HUD only
                       / MINI / MINI + HUD
  iDrive control >     Enable knob tilts
                       Touchpad >   Enable touchpad / Tap touchpad as click / Touchpad sensitivity > (Low, Medium, High)
                                    / Two fingers tap to back
                       Enable rotation as zoom
  Restart to apply
```

On iDrive 6 the HMI already does full screen, knob tilts and the touchpad (when the car is coded for it), so there the installer
puts on the turn-by-turn part by default (`--hud`), with a **HUD-only menu** in the same place in Media/Radio:

```
Media/Radio > CarPlay Advanced Settings
  CarPlay directions in HUD
  HUD effects >        Effect colour > (Orange, Grey, White) / Fill toward the turn / Blink near the turn
                       / Show the next turn / Large lane arrows / HUD debug log
  Car and HUD type >   Automatic / BMW 6WA cluster / BMW 6WB cluster / BMW 6WB cluster + HUD / BMW 6WB, HUD only
                       / MINI / MINI + HUD
  iDrive control >     Touchpad >   Enable touchpad / Touchpad sensitivity > (Low, Medium, High)      (iDrive 6)
  Restart to apply
```

It changes nothing in the HMI itself, and its HUD switches apply at the next CarPlay connection (unplug and reconnect the iPhone, or *Restart to apply*). The HMI shows
it only when the car is coded for apps (A4A); without that the directions still work, with their default settings. `--full` installs
the whole menu instead (not tried on iDrive 6 in a car).

**The touchpad on iDrive 6** (issue #29): the HMI passes the controller's touchpad to CarPlay itself, but on some software
Connectivity's `carplay.ini` has no touchpad section and no coding adds one, so the touchpad does nothing in CarPlay. *Enable
touchpad* in the HUD-only menu writes a copy of that file with the section, which the plugin's boot script puts in place of the
original at the next start; *Restart to apply* does that restart. Switching it off removes the copy again. The sensitivity is the
size the iPhone is told (Low 100 mm, Medium 175, High 250: the higher, the further a slide moves). On iDrive 5 the touchpad needs the
full install.

### On iDrive 5 and 6: CarPlay turn-by-turn in the cluster and the HUD

The plugin reads the guidance the iPhone sends to the car (the maneuver, the distance, the street, the lanes) and shows it where the
BMW navigation would. How it gets there depends on the car's cluster; the installer finds out which one the car has.

| | F-series (MOST cluster, e.g. MINI F54/F55/F56, BMW 6WA and 6WB clusters, analog clusters with a HUD) | G-series and J29 (Ethernet KOMBI) |
|---|---|---|
| Who draws | **We do.** The plugin draws every picture itself, polygon by polygon, on the cluster's `HUDTerminal` over MOST. | **The car does.** The plugin sends the route data to the KOMBI's own guidance service (SOME/IP), and the cluster and the HUD draw it with their own graphics. |
| Pictures | Mapbox's maneuver and lane drawings, turned into HUD polygons (previews below). | The car's own arrows, distance and lane row. |
| Status | **Tested in a car.** MINI F54 (HMI 1703): pictures, distance, street, HUD effects, lanes. BMW F30 (NBT Evo ID5 1803, Build 66): maneuver arrow, distance, street and day/night HUD effects; v1.3.0 automatic fitting to the 126×77 picture buffer was visually verified without `hud_box` or `hud_hide`, with no stray distance bar. | **Not tested in a car.** A port of NBT-AAD's car-verified KOMBI stack (see Credits), checked against a fake KOMBI only. |

**On the MOST cluster** the plugin takes the cluster's own handles from the BMW navigation's set-up at start (they differ between
clusters: an F25 X3 has its texts elsewhere than a MINI), asks the cluster how big its picture area is and fits the arrow into it,
and also draws on a second HUDTerminal (82/02) when the navigation uses one. Distances keep their decimal point ("1.5 km").
The picture size is read automatically with `ImageGetSize`, so different buffer sizes do not normally need a manual `hud_box`;
the distance bar identified from the navigation's set-up is hidden automatically too. Auto-setup has run on the MINI F54 and BMW F30
(the F30 reported 126×77). On 2026-11-21 the F30 was tested again after removing `hud_box` and `hud_hide` and restarting the head:
the automatically fitted arrow, distance and street displayed normally, with no stray distance bar. Earlier F30 and F25 tests used
manual settings. The files `hud_box`, `hud_hide`, `hud_inst` and
`hud_text_handles` (AGENTS.md) remain overrides for clusters whose set-up or size cannot be read, or for additional surfaces to hide;
`sh carplay-advanced.sh hud-probe` shows what the cluster has.

A turn-by-turn-only install (`--hud`) starts long after the BMW navigation's set-up, so there the plugin works out the rest itself:

- **6WA or 6WB**: a 6WB is found from its 221 x 158 picture plane (also when the 6WA's picture answers too, as on a BMW F10), from a
  kept set-up whose picture is the 6WB's, or from the navigation drawing on 6WB handles. On a 6WB the directions are also sent to
  the second terminal (82/02), which is the windscreen HUD there, in a box fitted to its size.
- **Where the texts are** (issue #28): a cluster that refuses the street and distance on the usual fields (a BMW F06 with an analog
  cluster and a HUD has them on 0x0c / 0x10 / 0x0d) gets them from the BMW navigation: drive a route with the BMW navigation once
  while CarPlay is connected, and the plugin takes the fields the navigation writes to and keeps them (`hud_texts_seen`).
- **Car and HUD type** in the menu says it instead of guessing: *BMW 6WA cluster* (also an analog cluster with a HUD), *BMW 6WB
  cluster* (no HUD), *BMW 6WB cluster + HUD* (both), *BMW 6WB, HUD only*, *MINI*, *MINI + HUD* (1.5.3, below).
  The switch files `hud_layout`, `hud_box` and `hud_inst` still decide over it.

Street names in other scripts: on a 6WB, a name that Latin-1 cannot hold (Chinese, Cyrillic, Korean) goes in UTF-16, then UTF-8 if
the cluster refuses that, then with the letters it cannot show left out (never "?"); a Korean name a cluster refuses is sent in Latin
letters. When the iPhone gives no road name (some apps, short test drives), the street line shows the maneuver's own description
(`hud_street road`: road names only). While another part of the car draws over the HUD (a speed camera warning), CarPlay waits and
draws its picture again once it is done; a short "no route" from the iPhone (after a reroute) no longer clears the picture.

**On the KOMBI** the street is fitted to the windscreen HUD's width (shortened with USPS abbreviations, `kombi_road_max` /
`kombi_road_ruler`), a highway exit shows its number ("Exit 23B I-95 N"; since 1.5.6
a place name that does not fit loses its first words: "Exit 104 Angeles"), the arrow and lanes stay up through short "no route"
gaps, and a maneuver without a distance shows "0 m".
Since 1.5.10 a name with several parts ("유덕IC / 나주,무안", "여성발전센터, 5.18 자유공원 방면") that does not fit keeps as many whole
parts as fit and never ends on a '/' or ',' ("유덕IC / 나주", "여성발전센터"). Korean names are wide (a Hangul syllable is almost
two digits): if your HUD shows more than the 14 digits assumed, measure it with `kombi_road_ruler` and set `kombi_road_max` (below).

**Clean outlines (1.5.0)**: the pictures are built from pieces laid over each other. Since 1.5.0 each group of pieces of one colour
becomes one outline drawn on a fine grid, straightened and only then rounded, with tiny gaps filled and teeth taken out, and the
points are cleaned again after scaling into the cluster's box (`hud_box_1`) and the HUD's (`hud_box_2`). So lane arrows (U-turn
combinations too) and the fork's branches show one clean outline each, without inner lines or bumps
([ghackt issue #16](https://github.com/ghackt/Carplay-advanced-installer/issues/16)). `hud_union` `0` draws as 1.4.7 did, for comparing.

**Not every 6WB is the same** (1.4.9, [ghackt issue #13](https://github.com/ghackt/Carplay-advanced-installer/issues/13): a 2018 F30
6WB with HUD, HUD-only, showed nothing). The cluster numbers its surfaces when the BMW navigation sets them up at HMI start. The HUD-only
menu now listens to that set-up (it sends nothing) and keeps it for mm-ipod, as the full install always did. So **after a HUD-only
install, restart the head unit once**. And when the 6WB layout was only assumed (the menu's car type or the built-in profile) but the
cluster has no 221 x 158 picture plane, the 6WA layout is used with the box fitted to the real picture, as on an F30 6WB that draws on
a 126 x 77 picture. `hud_learn` `0` turns the listener off. If a 6WB still shows nothing, send the installer's `hud-probe` output (with
CarPlay connected), `/var/iap/rghook.log` and the HMI version line in an issue.

**MINI with the digital cluster: nothing in the cluster** (1.5.2, [issue #41](https://github.com/st1ng/nbtevo-carplay-advanced/issues/41),
MINI F56, NBT Evo ID6, factory digital cluster, no windscreen HUD). That cluster refused every call the plugin sent with code 41
("not available"), and showed the directions once they went with another *transmission type* (a field of each MOST message: 4,
which the BMW navigation itself uses, instead of 0, which every car before took). The plugin now finds that out by itself: when the
cluster refuses with code 41 and takes nothing, it switches to 4, says so in the log (`HUD: transmission type 4 instead of 0 ...`) and
keeps it in `hud_tx_found` for the next start. A car that takes 0 (the MINI F54 and every BMW so far) is not changed. To fix it by
hand, install with `--hud-tx 4` (or `0`; `auto` goes back to automatic), or write `4` to
`/var/opt/hmi/data/rw/carplaymenu/hud_tx`; it applies when the HUD starts. `hud-probe` now asks the cluster with both types and
says which one it answers. Shown on that F56 with the reporter's build (a fixed 4); the automatic switch is not tried in a car yet,
nor the other MINIs said to share that cluster (F55, F57, F60).

**MINI with a factory HUD: nothing in the HUD** (1.5.3, [ghackt issue #45](https://github.com/ghackt/Carplay-advanced-installer/issues/45),
MINI F56 with the factory HUD, HMI `ID5_2103-520-2051A Build 37`, HUD-only from the phone app, *Car and HUD type* MINI, 1.5.2). The
report has the install log only, so the cause is not known yet; 1.5.3 covers the two likely ones:
- *Car and HUD type > MINI + HUD* (new): on a MINI the plugin draws on one HUDTerminal and, until 1.5.3, copied to the second one only
  after it had seen the BMW navigation set that one up. Which of the two is the HUD on this car is not known, so *MINI + HUD* sends the
  picture to both whenever the car has two (the MINI box and layout as *MINI*). Choose it, then *Restart to apply*.
- A HUD that answers nothing: 1.5.2 switches to transmission type 4 only when the cluster refuses with code 41. When it neither takes
  nor refuses a single call sent with 0 while those calls are seen going out on MOST, 1.5.3 tries 4 once, 3 s after the first
  picture of a route. A car that answers with 0 (the MINI F54, every BMW so far) is never changed; `hud_tx` / `--hud-tx` still fix it.

If the HUD stays dark: turn on *HUD effects > HUD debug log*, start a route in Apple Maps or Google Maps, and send
`/var/iap/rghook.log` (its `HUD:` lines say which HUDTerminals the car has, which one is drawn on, the transmission type, and how many
calls were taken, refused or seen going out), or the installer's `hud-probe` output with CarPlay connected.

**HUD effects** (MOST, menu *HUD effects*): the maneuver fills up with the effect colour toward the turn and / or blinks near it. The
start marker never fills or blinks.

**The menu on a G-series or J29 (Ethernet KOMBI)** (1.6.4). There the car draws the arrow, the distance and the lane row with its
own graphics, so the settings that change our MOST pictures have nothing to act on. What each one does on the KOMBI:

| Setting | On the KOMBI |
|---|---|
| *CarPlay directions in HUD* | Works: the directions on or off. |
| *Fill toward the turn* | New in 1.6.4: the KOMBI's own red distance bar fills over the last 300 m before the turn (or the whole step, if shorter). Applies from the next CarPlay route. **Not tried in a car**: if the KOMBI refuses the bar, it is off for the rest of the session (`the KOMBI refused its distance bar` in the log) and the arrow is unaffected. If the bar moves the wrong way or looks wrong, turn the setting off. |
| *HUD debug log* | 1.6.4: also turns on the detailed lines for the KOMBI in `/var/iap/rghook.log`, from the next route. |
| *Blink near the turn*, *Effect colour* | No effect: the KOMBI's guidance interface has no blink or colour. |
| *Show the next turn*, *Large lane arrows* | No effect: both change our MOST picture; the KOMBI draws its own street line and lane row. |
| *Car and HUD type* | No effect: it picks the MOST cluster's layout. The installer finds the KOMBI by itself. |

**Next turn, long street names, larger lanes** (MOST, 1.5.4, [ghackt issue #44](https://github.com/ghackt/Carplay-advanced-installer/issues/44)).
All off by default; each applies after a restart (with the HUD-only menu: at the next CarPlay connection, or *Restart to apply*).
- *HUD effects > Show the next turn* puts the turn after the current one in front of the street, with its distance from it:
  `↱ 2.0km 서하남IC`. If your cluster shows nothing (or boxes) for the arrows, write `ascii` into
  `/var/opt/hmi/data/rw/carplaymenu/hud_next` to get `> 2.0km ...` instead.
- *HUD effects > Large lane arrows* makes the lane row under the arrow about a third taller (the arrow above it gets smaller).
- Long street names: the cluster cuts the street at the edge of its field. To shorten them sensibly instead (brackets first, then
  the last items of "A/B/C", then the last words, then the end), measure the field: create the file `hud_street_ruler` in the same
  folder, connect CarPlay with a route, note the last digit of `1234567890...` you can see whole, delete `hud_street_ruler`, and write
  that number into `hud_street_max` (a Korean or Chinese character counts as two).

**Lanes that stay until the turn** (1.5.5, [ghackt issue #49](https://github.com/ghackt/Carplay-advanced-installer/issues/49)).
Some apps (Naver Map) send a junction's lanes once and then nothing, so the lane row went after a second. The last lanes shown now
stay until the turn is passed, another maneuver comes, the car drives away from it, or the route ends, on the KOMBI and the MOST
HUD alike. Lanes the app sends again always replace them. To get only the app's own lanes, create the file `lanes_no_hold` in
`/var/opt/hmi/data/rw/carplaymenu/`. **1.5.7:** the same turn under another name (Korean apps switch between the names on a
junction's sign), step length or number still counts as the same turn, so its lanes stay; only another kind of maneuver ends them.
On the KOMBI the car's position for the lane row now goes once a second while a row is shown, also when it hasn't moved
(1.6.4: only when it has moved again, below).
**1.6.1** ([bugfinderx issue #3](https://github.com/bugfinderx/Carplay-advanced-installer/issues/3), G-series HUD with TMAP: the
lane row kept going off and growing back in while driving, far from the turn). On the KOMBI the lane row now shows only within
800 m of the turn (and stays until 1000 m if the GPS jumps); further away, TMAP's lanes are those of the junctions on the way,
and each change made the KOMBI take the row away and draw it in again. A new row on the same turn goes out after 1.5 s the same and
at most every 5 s (was 1 s and 3 s), and the held lanes give way only when the distance grows 250 m (was 50 m). To show lanes
at any distance, as before, write `0` into `kombi_lanes_within` in `/var/opt/hmi/data/rw/carplaymenu/` (or another distance,
100 to 5000 m).

**Arrows on the KOMBI** (1.6.3, J29 / A90 Supra with Google Maps and Apple Maps: wrong arrows and constant flickering).
- Maneuver types newer than the plugin knows take their arrow from the exit angle, as the MOST HUD always has: straight, half,
  turn, tight or U-turn. (1.6.3 did this for *no turn*, *straight ahead* and *follow road* too; 1.6.4 shows those straight on again.)
- (1.6.3 kept the arrow shown for up to 8 s while the iPhone named the next maneuver before sending its data. 1.6.4 is back to a
  3 s wait, then straight on until the data comes.)
- A maneuver the iPhone sends again without its type (an update of some fields) keeps its type and street. Before, it became a
  straight arrow with no street until it came again whole. This applies on the MOST HUD too.
- On the maneuver already shown, another arrow or street is drawn only once it has been the same for 1 s. A new maneuver is
  drawn at once. An arrow or street going back and forth no longer redraws the cluster on every change.

**Lane guidance on the KOMBI** (1.6.4, J29 / A90 Supra: "lane guidance shows a left turn when CarPlay navigation says make a
right", "lane guidance does not stay filled and just flashes").
- *A left turn's lanes under a right turn* (an error in the plugin since 1.5.5). After a turn, the iPhone moves on to the next
  maneuver a moment before it changes the lanes it shows. The plugin took the lanes still shown as the next turn's own. When the
  iPhone had no lanes for that turn, the lane hold of 1.5.5 then kept them all the way to it; otherwise the KOMBI kept them for at
  least 5 s. Now lanes stay with the turn they came with. The next turn gets no lane row until the iPhone shows its own, except
  when it is the same kind of turn within 250 m (the same turn renumbered, which some apps do). This applies to the MOST HUD too.
- 1.6.3's 8 s hold of the previous arrow (above) is gone: it kept the turn just made, with its lane row, on the cluster while
  CarPlay already showed the next turn.
- *No turn*, *straight ahead* and *follow road* are straight on again, as until 1.6.2 and as car makers' own CarPlay guidance
  draws them. 1.6.3 drew them by an angle that some apps point elsewhere.
- A lane to take that leads several ways (left, straight on and right) gets the arrow nearest the turn when the app doesn't say
  which way to take. Before, it got the first one listed, which is left.
- Flashing: the KOMBI checks the lane row again each time it gets the car's position, and since 1.5.7 the plugin sent the position
  every second even when it hadn't moved. It now goes only when it has moved, as NBT-AAD's lane row (shown working on a J29) does.
  This is the likeliest cause the code shows, not a proven one. To send it every second as before, create the file
  `kombi_lane_feed_still` in `/var/opt/hmi/data/rw/carplaymenu/`. If the row still flashes, a short video and a *HUD debug log*
  `/var/iap/rghook.log` from the same drive would show what the KOMBI got at that moment.

**After the car's own speed camera warning on a G30** (1.6.5, [bugfinderx issue
#10](https://github.com/bugfinderx/Carplay-advanced-installer/issues/10), 2018 G30 530i, 6WA cluster and windscreen HUD, Naver
Map). The car's speed camera warning takes the HUD's guidance area, and when it ends the area stayed blank, with no CarPlay arrow
or distance, until the next maneuver. Distance updates don't bring it back; the maneuver block a new maneuver sends does.
- On a G30 the plugin now sends the maneuver shown again every 10 s when nothing else has redrawn it. After a warning, the arrow
  and distance are back within 10 s.
- The car is recognised by the model in Connectivity's `carplay.ini` (`Model=G30-...`, written from the coding). The log says
  what it found: `kombi: car G30-...: the maneuver sent again every 10 s ...`.
- It is **off on the J29 / A90 Supra** and every other car: there, redraws are what made the arrow flicker (1.6.3).
- `kombi_alert_restore` in `/var/opt/hmi/data/rw/carplaymenu/` turns it on for any car; a number in it sets the seconds (3 to
  60). `kombi_no_alert_restore` turns it off.
- While a warning is still counting down, a resend may show the arrow for a moment, until the warning's next step (about once a
  second) draws it again. Not tried in a car.
- With *HUD debug log* on, system log lines that mention a camera now go into `/var/iap/rghook.log`. If the warning shows up
  there, a later version can bring the arrow back exactly when it ends.

**Speed limit sign on a US J29 / A90 Supra** (1.6.3: "randomly changes to the European sign on the cluster and the HUD, then back
to the US one"). No cause was found in the plugin. It never sends a speed limit or a sign style. The KOMBI frames it sends are a
US car's own route start (miles and feet), with only the arrow, distance, street and lanes changed. The photos show the sign
parked with no CarPlay arrow up, once in a garage. That matches a documented cause in other makes: the sign style comes from the
navigation's country, which isn't known before a GPS fix. One thing is open: whether the KOMBI's sign follows the guidance state,
which every CarPlay route start and clear changes like a BMW route. To check:
1. Note the time when the sign changes.
2. Send `/var/iap/rghook.log`. Its KOMBI lines now carry the time of day in UTC, and every route start
   (`KOMBI: route start (the whole graph)`) and clear (`KOMBI: cleared`) is logged without the debug log.

If the changes line up with those lines, the replay is involved. If they come with no CarPlay route, it is the car.

**Gentler on the cluster** (MOST, 1.5.9, [st1ng issue #46](https://github.com/st1ng/nbtevo-carplay-advanced/issues/46): a MINI F56's
6WB cluster went blank for about 1.6 s a few times on a bench that sent a new picture every 100 ms; the cause is not known). Each
drawing call now waits for the cluster's answer (at most 150 ms) instead of going 20 ms after the last regardless; a cluster that
answers quickly, or never answers, sees no change. Another street name changes only the street line, no longer the whole picture.
After a picture the plugin waits as long as it took (at most 2 s) before drawing the next; the distance keeps counting meanwhile.
With *HUD debug log* on, each picture logs its polygons, calls, bytes and time. To go back to fixed 20 ms steps, create the file
`hud_ack_wait` containing `0` in `/var/opt/hmi/data/rw/carplaymenu/`.
**1.6.2:** the cause was a picture, not the traffic: the same cluster restarted on the bench's first lane picture even with 5 s
between pictures. In the MINI's small picture box, and with the 6WB's stretch, lane arrows are a few pixels, and rounding them left
outlines that cross themselves, have no area, or pinch at one pixel. Those now go as valid polygons (cleaned, split at a pinch, or
as their outline's hull if they still cross); a slip of a pixel or two in a lane arrow is the only visible difference. Pictures at
the 6WA box's full size are sent as before.
**1.6.3** (the v1.6.2 bench report from the same F56: no freeze in 1527 states, but the wait switched off and on again in 467 of
480 pictures). That cluster answers most calls at once but about three calls of every picture not within 150 ms, and each picture
lost about 450 ms waiting for them. Answers are now matched to the call's own function: a call waits only for an answer to its
function, and a function the cluster does not answer within 150 ms three times in a row is no longer waited for, while the others
still are. The log names that function once (`function 210 not answered within 150 ms 3 times in a row ...`). A cluster that stops
answering altogether costs six waits, then none until it answers again. In the host tests' model of such a cluster (one function
never answered), every picture after the first takes about 360 ms instead of 810 ms.

Speed camera warnings: CarPlay's route guidance carries no speed camera or speed limit data, so the camera warnings of a phone app
cannot be shown on the HUD. Camera icons on the HUD are the BMW navigation's own warning; turn that warning off in the BMW navigation
to keep the HUD to CarPlay's directions. If the BMW warning and the CarPlay arrow flip back and forth, a HUD debug log taken during
a warning (menu *HUD debug log*, then `/var/iap/rghook.log`) helps to fix it.

**Car and HUD type** (MOST, main menu *Car and HUD type*, since 1.4.0; under HUD effects in 1.4.0 and 1.4.1): tells the plugin which cluster and HUD the car has
instead of letting it guess. *Automatic* (the default) keeps the detection. *BMW 6WA cluster* (also an analog cluster with a windscreen
HUD) uses the BMW picture box and the 6WA layout; *BMW 6WB cluster* the 6WB layout with no copies to a windscreen HUD; *BMW 6WB
cluster + HUD* the 6WB layout, drawn on the cluster (82/00) and copied to the windscreen HUD (82/02); *MINI* the MINI picture box;
*MINI + HUD* (1.5.3) the MINI picture box, drawn on 82/00 and copied to 82/02 whenever the car has both (or drawn on 82/02 alone).
It applies after a restart with the full menu, at the next CarPlay connection with the HUD-only menu. The switch files `hud_layout`,
`hud_box` and `hud_inst` still decide over it. It has no effect on an Ethernet KOMBI (G-series, J29), which the installer sets up.
*Restart to apply* (both menus) restarts the head unit. Since 1.6.0 it starts at once, flushes the files, and asks the head unit
for its own restart (`OnOffDSICommander appreset`, as the installer does; on hu-jacinto with `on -f` where hu-omap has none). If
the unit is still running 5 s later, or has no OnOffDSICommander, the diagnostic ECU reset follows (1.4.2, what the phone app
CarPlay Advanced Installer 1.6.7 sends) with shorter timeouts, then the system's reboot call. Pressing it again while it works does
nothing. Each step is in `/dev/shmem/carplaymenu.log` with the time (`restart.sh: 12:34:56 ...`). *Restart CarPlay* (1.4.3-1.5.10,
which ended the CarPlay session) was removed in 1.6.0: unplug and reconnect the iPhone instead.

The pictures as the plugin draws them (white = the way to go, grey = context). They are built by the plugin's own code from
[Mapbox's drawings](https://github.com/mapbox/mapbox-navigation-ios/tree/v0.40.0/MapboxNavigation) (ISC licence, see NOTICE):

![Maneuver pictures](docs/hud-maneuvers.svg)

![Lane strips](docs/hud-lanes.svg)

**Clusters that refuse the texts or show the arrow off-centre** (1.2.1, [issue #9](https://github.com/st1ng/nbtevo-carplay-advanced/issues/9),
BMW F25 X3): if the cluster refuses the street / distance texts, the plugin tries the other text encodings by itself (UTF-16,
ISO-8859-15, UTF-8) and stops sending texts if none is taken. Files in `/var/opt/hmi/data/rw/carplaymenu/` adjust a cluster by hand:
`hud_box` (`mini`, `6wa`, or `<x> <y> <size>`: where the arrow is drawn), `hud_text` (`utf16` / `iso` / `utf8` / `off`) and
`hud_text_handles` (`<street> <distance> <unit>`). `tools/hud_probe.sh` (run on the head unit) finds the values; since 1.2.1 it also
works in a HUD-only install, with CarPlay connected and no route. After a reroute the HUD now shows the first turn instead of the
route's start marker. Since 1.2.7 the F25 X3's cluster needs none of these files (tested in that car with 1.2.4 and the settings
`hud_box mini`, `hud_text_handles 0x0c 0x12 0x0f`, which 1.2.7 now picks by itself): it answers the picture-size question with
0 x 0, which now means the smaller box, and when every text form is refused on the usual fields, the plugin tries the F25's fields.
On that cluster the street field only appears while a route is guiding. A second `install --hud` on top of an earlier one no longer
stops with "mm-ipod is missing or already a link".

**Arrow cut off at the edge, or "1 5 km" instead of "1,5 km"** (1.2.3, [issue #12](https://github.com/st1ng/nbtevo-carplay-advanced/issues/12),
BMW F31): the plugin now asks the cluster how big its picture area is and, when the standard box does not fit, draws the arrow
inside it (the MINI F54, whose area is 120 x 72, gets exactly the box it had before). If your cluster does not answer, or the
arrow still looks off, `ksh hud_probe.sh box <x> <y> <size>` draws a test frame on the HUD, and `... box <x> <y> <size> save`
keeps it. Distances with a decimal comma ("1,5 km" on a Dutch, German or French iPhone) are now shown with a point ("1.5 km")
instead of a gap; the file `hud_comma` sends the comma itself, for a cluster whose font has one.

**Directions in the cluster but not on the windscreen HUD (BMW 6WB cars)** (1.2.6, [issue #1](https://github.com/st1ng/nbtevo-carplay-advanced/issues/1),
BMW F06): the plugin draws on the cluster's guidance terminal (82/00). A 6WB cluster also has a second terminal, 82/02, which is
probably the windscreen HUD. To also send the directions there, write `0 2` to `/var/opt/hmi/data/rw/carplaymenu/hud_inst` and
restart the head unit; `2` sends them to 82/02 only. `/dev/shmem/carplaymenu.log` then says whether 82/02 takes them (`mirror
82/02: ... taken, ... refused`). Not tried in a car yet.

**On a 6WB, do not use the F25 X3's settings** (1.2.11, [issue #10](https://github.com/st1ng/nbtevo-carplay-advanced/issues/10),
BMW F36): `hud_box mini` and `hud_text_handles 0x0c 0x12 0x0f` from issue #9 are for that car's **6WA** cluster. On a 6WB the
second one moved the street, distance and unit onto places the 6WB does not have. Since 1.2.11 the plugin ignores 6WA text places on
a 6WB and says so in the log (`hud_text_handles ... ignored`); `hud_box` was never used there. Delete both files
(`rm /var/opt/hmi/data/rw/carplaymenu/hud_box /var/opt/hmi/data/rw/carplaymenu/hud_text_handles`), restart, and if the directions
still do not show, post the `HUD:` lines of the log (`cluster profile 6WB ...` first).

**Long streets, and "Exit 104 ..." lines, cut off at the right edge of the windscreen HUD** (1.3.5, ghackt, Toyota GR Supra J29 /
A90: KOMBI with HUD). The KOMBI draws the street in its own font in the cluster and in the HUD, from one text: the plugin can neither
choose a smaller font nor send the HUD a shorter text, and the HUD's text field is the narrower one (its width is not published;
BMW only says its HUDs "can only show a certain number of text characters"). Up to 1.3.3 the street was cut to 22 characters, and
with capitals and digits that was still too wide ("Exit 104  Main Street" is 16.7 digits wide). Now the street is fitted by its
width, not by how many letters it has (an "i" is a quarter as wide as a "W"), into 14 digits' width:
- A street that fits is sent as the iPhone wrote it.
- A wider one is shortened the way USPS writes addresses (Publication 28): first the street suffix, with USPS's forms (Avenue AVE,
  Boulevard BLVD, Highway HWY, Parkway PKWY, Crossing XING, Turnpike TPKE, ...) and the directions (North N, Westbound WB): "US
  HIGHWAY 101 NORTH" becomes "US HWY 101 N"; then Mount MT, Fort FT, Point PT and Saint St; then words at the end are left out;
  a single word still too wide is cut after its last letter that fits. A USPS form that is no narrower than the word in the HUD's
  font (PRT, CRST, INLT, TRCE, HOLW; WAY, PARK and the like are the word itself) leaves the word as it is.
- An exit keeps its number first and whole, and the road gets the width that is left:
  "Exit 23B I-95 North" becomes "Exit 23B I-95 N". Besides off ramps, this now also covers a keep left /
  right, slight left / right or highway change that the iPhone gives an exit number.
- **1.5.6:** on an exit's line a place name is never left as a fragment. The route number and its direction stay ("I-95 N"); a
  name that does not fit loses its first words, so "Exit 104 Port Angeles" becomes "Exit 104 Angeles" (it used to show
  "Exit 104  Port"), and a name of which not even the last word fits is left out ("Exit 23B I-95 N"). A word is never cut in
  half on an exit's line. One space now follows the exit number (two until 1.5.5), which leaves the name a little more room.

The cluster shows the same shorter text. **To fit your HUD exactly** (14 digits is a cautious guess): create the file
`/var/opt/hmi/data/rw/carplaymenu/kombi_road_ruler` (`touch` it), restart the head unit and start a route with Apple Maps. Instead
of the street, the cluster and the HUD show the digits 1234567890 1234567890 ... (without the spaces). Count the digits the HUD shows
whole (each 0 ends another ten), write that number into `kombi_road_max` (`echo 16 > /var/opt/hmi/data/rw/carplaymenu/kombi_road_max`),
delete `kombi_road_ruler` and restart. `/var/iap/rghook.log` then says `kombi: street at most 16 digits wide`. A turn-by-turn update
keeps both files.

**The phone app stops after the install with "Backup read failed: .../settings/hud_guidance"** (1.3.3, ghackt's CarPlay
Advanced Installer app 1.6.4, a turn-by-turn update over 1.3.1). The install itself had completed: the head unit was fine, only the
copy of its backup to the phone stopped. The installer up to 1.3.2 wrote the "CarPlay directions in HUD" switch as an empty file.
A turn-by-turn update moves the previous settings folder into the backup, and the app cannot copy an empty file. The switch is now
written as "1", as the menu writes its switches, and an empty one from an earlier install is filled before the backup. Its meaning
does not change (only whether the file is there counts). A turn-by-turn update now also keeps the menu's HUD settings (effects,
colour, debug log, HUD tuning); until 1.3.3 they were reset at every update.

**Nothing in the cluster or the HUD on a BMW 6WB** (1.3.2, [ghackt/Carplay-advanced-installer issue #2](https://github.com/ghackt/Carplay-advanced-installer/issues/2),
BMW F11 retrofit, 6WB with HUD, HMI `ID5_1807-490-1809H Build 29`, turn-by-turn-only install). That report's log covers the install
only, so the cause is not known yet. These changes, compared with nbt-android-auto's 6WB sender (tested in a car), make the
likely causes go away, and the log now says which step stops:
- **The plugin waited for the BMW navigation that was not guiding.** One drawing call by any other client on the cluster's guidance
  terminal counted as the BMW navigation guiding, and the CarPlay picture waited. On a 6WB, single calls like that arrive now and
  then, and nbt-android-auto saw its own sender wait wrongly because of them. Now only a burst (4 picture calls within 3 s) counts,
  as there. Each wait and its end are in the log.
- **The 6WB was taken for a 6WA.** When the cluster answers no size question, the plugin drew on the 6WA's surfaces, which a 6WB
  does not have, and the cluster stayed dark. The size question now also goes the way nbt-android-auto asked a 6WB, it is asked
  again for a minute, and if the cluster refuses the 6WA surfaces the plugin switches to the 6WB layout by itself.
- **On a 6WB the picture is made visible directly**, as nbt-android-auto does, not only by swapping its two picture buffers.
- **The plugin's own calls are recognised among the last 256**, not 32. A 6WB picture sends every shape twice (filled and outline)
  and could exceed 32 calls, so its own calls could look like another client's.

If it still shows nothing: turn on *HUD effects > HUD debug log*, drive a short route with Apple Maps, and post
`/var/iap/rghook.log` (turn-by-turn-only install; the full plugin logs to `/dev/shmem/carplaymenu.log`). It says whether the
iPhone sends directions (`RG route_state`), whether the plugin reached the cluster (`MOST client`, `registry: HUDTerminal`), which
layout it drew (`cluster layout`), and how the cluster answered the first picture (`first picture ... taken ... refused`).

"ID5" in the software name is normal on a unit coded for iDrive 6: the HMI package is the same, and the installer decides iDrive 5
or 6 from the HMI itself. On iDrive 6 the HMI already does full screen, tilts and the touchpad, so the turn-by-turn-only install
is all the plugin adds there.

**HUD arrow small and in the corner on a BMW** (1.2.12, BMW F20): the plugin chose the MINI picture box whenever the MINI layout
was on the head unit, and many BMW head units carry it too. It now goes by the car's coded brand first (`HMI_BRAND`, as the menu does
for its layout): only a MINI gets the MINI box. The log says which (`HUD: HMI_BRAND=00 (not MINI): the 6WA picture box`).
`hud_box 6wa` was the workaround and still works.

**On the MOST cluster** the plugin takes the cluster's own handles from the BMW navigation's set-up at start (they differ between
clusters: an F25 X3 has its texts elsewhere than a MINI), asks the cluster how big its picture area is and fits the arrow into it,
and also draws on a second HUDTerminal (82/02) when the navigation uses one. Distances keep their decimal point ("1.5 km"). Seen in
a car so far only on the MINI F54 (the F30/F31 and F25 worked with the same settings made by hand); for other clusters the settings files `hud_box`, `hud_hide`, `hud_inst` and `hud_text_handles`
(AGENTS.md) set things by hand, and `sh carplay-advanced.sh hud-probe` shows what the cluster has.

**On the KOMBI** the street is fitted to the windscreen HUD's width with USPS short forms (1.3.5, above; `kombi_road_max` sets the
width), an exit shows its number first ("Exit 23B  I-95 N"), and a maneuver without a distance shows "0 m".

**Lane row going on and off on the KOMBI, music stopping and starting on a wireless connection** (1.3.1, G-series / J29). Four
causes in the plugin's own code, all fixed; none of the fixes has been tried in a car yet:
- The iPhone sends the lane sets and maneuvers of the whole route once, when the route starts. The plugin kept them in 8 (lanes) and
  32 (maneuvers) slots by number, so on a longer route a later lane set took the current one's slot, and the lane row came and went
  whenever one of them was sent again; past 32 maneuvers the arrow could come from another maneuver. They are now kept by their
  number (48 lane sets, 128 maneuvers).
- iOS reports "no route" for a moment after a reroute, and now and then during a route. Each time, the KOMBI was cleared and the
  whole route drawn again. The arrow and lane row now stay through such a gap for up to 8 s (as NBT-AAD does); "Arrived" still
  clears at once.
- A lane row that drops out for a moment stays 2.5 s, and a new one is sent once it has been the same for half a second.
- When the iAP2 stack reads the iPhone's data in pieces smaller than a route-guidance message (as a wireless connection is
  likely to), the plugin passed the bytes after that message to the stack first, out of order. A message the stack wrote in pieces,
  or that the connection took only part of, could leave with a wrong sequence number or cut short. Either one makes the phone and
  the head unit resend or reset the connection, which would explain music that stops and starts with full bars. Both directions now
  keep the stream intact.

**HUD debug log** (menu *HUD effects*, 1.3.0) logs every `HUDTerminal` call and answer, its terminals and its handles, in the
plugin log (in a HUD-only install `/var/iap/rghook.log`), within 5 s and without a restart: for an issue when the HUD shows
nothing. Switch it off again afterwards.

The BMW navigation always wins: while it guides, the CarPlay directions step aside.

## Supported software

Car-tested configurations:

| Model | HMI build | Verified |
|---|---|---|
| MINI F54, 8.8" | `ID5_1703-490-1650ZD Build 139` | Full-screen CarPlay, iDrive controls, MOST HUD guidance and effects, lanes |
| BMW F30 | `ID5_1803-510-1749I Build 66` | v1.3.0 full install with scanned HMI addresses: full-screen CarPlay, knob tilts, rotation and touchpad; MOST HUD guidance and day/night effects; automatic fitting to a 126×77 buffer, visually verified without `hud_box` / `hud_hide` |

Since 1.5.0 Build 66 is in the built-in table below, with exactly the addresses that scan found.

The menu plugin patches the HMI's code in memory at fixed addresses, so it supports exact software builds, recognised by file
hashes:

| HMI | Build | |
|---|---|---|
| 006_006_006 | ID5_1703-490-1650ZD Build 139 (MINI F54, 8.8") | tested in a car |
| 006_017_006 | ID5_1803-510-1749MA Build 71 | not tried in a car yet |
| NBTevo_ID5_1607_Release | ID5_1607-490-1610T Build 153 (BMW F20) | mapped by a contributor from a car's HMI; full-screen CarPlay on the BMW common layout (the 900 px slot widened to the 1440 design screen, side panel moved off), **tested in a car**; the MINI layout of that build has no CarPlay state to widen |
| NBTevo_ID5_1811_Release | ID5_1811-490-1827D Build 34 (BMW F32) | mapped by a contributor from a car's HMI; HUD directions and knob tilts **tested in a car**, Full-screen CarPlay not tried yet |
| NBTevo_ID5_1803_Release | ID5_1803-510-1749I Build 66 (BMW F30) | the installer's scan of a car's HMI, with which the full install ran in that car (above) |
| NBTevo_ID5_1903_Release | ID5_1903-490-1837J Build 41 (BMW F25, F36) | mapped from a car's HMI (HmiMain3D `027cf939...`); full mode not tried in a car yet. Another HmiMain3D of the same build name exists (`233ac909...`, issue #27): it goes through the scan |
| NBTevo_ID5_1807_Release | ID5_1807-490-1809H Build 29 (BMW F10/F11 retrofit) | mapped from a car's HMI (006_017_006's code moved); full mode not tried in a car yet |

Before it changes anything, the installer reads the head unit's HMI and CarPlay library and compares their hashes with the list
above. On other iDrive 5 software it **searches the HMI for the places the plugin uses** (about 20 s on your computer). If it finds
all of them, it says that this HMI is not supported yet and asks whether to install with the addresses it found (untested on that
build; the plugin still checks every word before it changes it, so a wrong address changes nothing). Either way it prints a link
that opens a GitHub issue with the hashes and the addresses it found: that is all that is needed to add the build to the list. If
the search does not find everything, it stops with nothing changed. The turn-by-turn-only install (`--hud`) patches no HMI code
and does not need a known build (reported drawing the arrow with `ID5_1903-490-1837J Build 41` on a BMW F25 X3, issue #9; installed
on `ID5_2211-490-2222A Build 13`, an iDrive 6 software, on a BMW F30, issue #11; arrow, street and distance drawn with
`ID5_2403-525-2403A Build 1` on a BMW F31, issue #12; installed on `ID5_2103-520-2051A Build 37` on a MINI F56 with the factory HUD,
ghackt/Carplay-advanced-installer issue #45, HUD still dark with 1.5.2 (1.5.3 adds *MINI + HUD*); installed on `ID5_1807-490-1809H Build 29` on a BMW F11 with a 6WB,
ghackt/Carplay-advanced-installer issue #2; the cluster arrow shows there with the 6WB layout, found by itself since 1.3.8, and since 1.3.8 a 6WB also gets copies on HUDTerminal 82/02 for the windscreen HUD; since 1.3.9 the HUD copy is drawn in a box that fits the HUD (switch `hud_box_2`), since 1.4.7 with its outlines scaled to that box (switches `hud_linewidth`, `hud_linewidth_2`, and `hud_box_1` for the cluster's own picture), since 1.4.8 with each lane arrow drawn as one outline instead of overlapping boxes (issue #12; switch `hud_union` `0` for the old drawing), and on a 6WB street names in Chinese and other non-Latin scripts go as UTF-16 instead of question marks (switch `hud_text_enc`, issue #26); a supported build for the full install since 1.3.7). On a build nobody has reported yet, the
turn-by-turn install still goes ahead and prints a link that opens an issue with the build and its hashes, so you can say how it went. The installer also checks `mm-ipod` (the iPhone driver the directions hook into) by hash in every
mode: an unknown one only gets a note, since the hook works on the iPhone's messages rather than on addresses in it.

**Is full-screen CarPlay possible on my software?** Run `sh carplay-advanced.sh check` (since 1.2.0;
[issue #7](https://github.com/st1ng/nbtevo-carplay-advanced/issues/7)). It is **read only**: it reads the HMI, the CarPlay library,
`mm-ipod` and the layouts over SSH and works everything out on your computer, and nothing is uploaded, written or restarted on the
head unit. It reports:

- the generation (iDrive 5 or 6), the HMI version line and the files' hashes, and whether the build is a known one;
- the HMI search on **either generation**: whether this build has the `CARPLAY_FULLSCREEN` flag code (variant 0x9c71) the plugin
  forces on in memory, and the knob-tilt code;
- whether the HMI's layouts (MINI's, and the common one BMW uses) place CarPlay by the `IsCarPlayFullscreen` flag (then full screen is
  a state of that flag, drawn by the HMI) or at a fixed width (then only a layout change widens it);
- what that means: the plugin's option (known build), an install with the found addresses (iDrive 5, untested on that build), or, on
  **iDrive 6**, the coding of variant 0x9c71 (the plugin does not patch iDrive 6 HMIs);
- how it is undone: the plugin's patches are made in memory at every start and its layout and `carplay.ini` copies are path-manager
  links the head unit forgets at every reboot, so switching the option off (or `uninstall`) and a restart gives the stock state.

It writes `CHECK-<time>.txt` next to the installer (versions, hashes and the search result only: no VIN, coding values, logs or
captures) and prints a link that opens an issue with the same lines. A build is added to the supported list from exactly this: the
hashes of the real files and the addresses the search found, confirmed in a car.

**`ID5_1903-490-1837J Build 41`** (BMW F25 X3, [issue #9](https://github.com/st1ng/nbtevo-carplay-advanced/issues/9); BMW F36,
[issue #10](https://github.com/st1ng/nbtevo-carplay-advanced/issues/10)): a supported build since 1.2.11, so `install --full` no
longer asks. Up to 1.2.9 the search stopped at `not found: ctl` (this HMI keeps the controller's "pressed" value in r7 instead of r8);
1.2.10 installed it with the found addresses, but Full-screen CarPlay did nothing there: the search missed this HMI's
`CARPLAY_FULLSCREEN` flag code (one of its seven places uses another register), and its BMW layout, which already widens CarPlay when
that flag is on, was not one the plugin recognised. 1.2.11 has the build's own table, made from the car's HmiMain3D and layout
attached to issue #10: the flag is forced on in memory as on 006_017_006, and nothing is written into the layout or `carplay.ini`
(this car's is already full width). The turn-by-turn install (`--hud`) was already working on the F25 X3. Full mode has not been
tried in a car yet: please report how it goes.

**When the search finds nothing** (`not found: touch tdfirst tdend ctl play`, as on 1607): the HMI's code around those places
differs too much from the builds the search was made from. Such a build is added by hand, from the HMI file itself (1607 in 1.2.4,
issue #8). The installer then says the build was mapped by hand instead of asking for a report.

> **NBT-AAD.** This plugin has **not been tested together with [NBT-AAD](https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)**
> (Android Auto for the NBT Evo). Both are HMI plugins that use the same cluster channels (the MOST `HUDTerminal`, the KOMBI guidance
> service) and similar hooks, so they may conflict. If you run both, please let me know how it goes:
> [open an issue](https://github.com/st1ng/nbtevo-carplay-advanced/issues/new).

## Prerequisites

- **SSH access on the head unit.** The NBT Evo's SSH server (root login over ENET, `169.254.199.99`) must be enabled; on most units
  it is not by default. The installer does everything over that connection.
- **For the menu: the car coded with A4A** (apps), so the HMI loads app plugins such as this menu. CarPlay itself activated and
  working.
- A **Mac or Linux computer** with `ssh` (OpenSSH), an **ENET cable** (OBD to Ethernet), and the ignition on (the head unit
  running). macOS gives the cable a link-local `169.254.x.x` address by itself; on Linux set that wired connection's IPv4 method
  to "Link-Local Only" (`nmcli connection modify <name> ipv4.method link-local`).

## Install

From this folder (the installer uploads `plugin/` next to it), the installer logs in over SSH, checks the head unit, shows what it
will do and asks before changing anything:

```bash
sh carplay-advanced.sh install
```

It then:

1. checks the plugin files, and that the head unit answers;
2. reads the HMI; for the full plugin on iDrive 5 it identifies the software by hash and searches it for the places the plugin uses
   (an unknown build where the search finds everything asks first; otherwise it stops here, with nothing changed);
3. asks **Proceed?**, copies every file it may replace to `BACKUP/` on your computer *before* it uploads anything, then uploads the
   plugin and backs those files up on the head unit too (copied to `BACKUP/` as well afterwards);
4. installs, prints a summary of what is on the head unit now, and offers to **restart** it. (Before 1.2.5 this restart could end
   with "The head unit did not confirm the restart in 40 s" and no reboot
   ([issue #12](https://github.com/st1ng/nbtevo-carplay-advanced/issues/12)); `sh carplay-advanced.sh restart` was not affected.)

After the restart: **Media/Radio > CarPlay Advanced Settings**. On a first install all options are off; a reinstall keeps them.

Other commands:

```bash
sh carplay-advanced.sh install --dry-run      # every check and the plan, nothing changed
sh carplay-advanced.sh status                 # what is installed, the links, the backups
sh carplay-advanced.sh check                  # read only: what decides full-screen CarPlay on this head unit, as a report
sh carplay-advanced.sh uninstall              # back to the original state (--keep-config keeps your switches)
sh carplay-advanced.sh restart                # restart the head unit
sh carplay-advanced.sh check                  # what decides Full-screen CarPlay on this head unit (hashes, the HMI scan, the
                                              # layouts), read only; writes CHECK-<time>.txt and a pre-filled issue link
sh carplay-advanced.sh hud-probe              # HUD shows nothing? asks the cluster and the HUD what they have (~40 s, changes
                                              # nothing; needs "CarPlay directions in HUD" on), then shows five test pictures
                                              # and asks which ones you see; saved in BACKUP/ for an issue
```

Options: `--hud` / `--full` (turn-by-turn only, or everything), `--cluster most|kombi|both` (where the directions go, instead of
what the installer detects), `--yes` (no questions), `--host user@address`, `--help`.

What changes on the head unit: the plugin folder, the settings folder, and **one line** in the boot script (removed again by
uninstall). Everything else happens at run time and is gone after a restart once the plugin is removed.

## How it works

The short version. [AGENTS.md](AGENTS.md) has everything: every hook, address, file format and finding from the car.

- **The menu** is an HMI plugin (`libCarPlayMenu.so`), the same kind the HMI uses for its own apps. When the HMI starts, the plugin
  patches the HMI's code in memory (every word is checked first), shadows a few system files with path-manager links (a reboot
  forgets them), and hooks the controller and touchpad input.
- **Full-screen CarPlay** widens the CarPlay slot in the HMI's layout (MINI's own layout, or the common one BMW uses; on
  006_017_006 BMW the HMI's own full-screen layout is switched on) and tells the iPhone the larger screen size.
- **Knob and touchpad** reach CarPlay as real CarPlay input devices: `libcppinch.so`, preloaded into the head unit's Connectivity
  process, adds directions to the knob and turns rotation into a pinch on a hidden touchscreen.
- **Directions**: `librghook.so`, preloaded into the iPod/CarPlay process, decodes the iPhone's iAP2 route guidance. The plugin draws
  it on the MOST `HUDTerminal`, or `librghook-kombi.so` sends it to the Ethernet KOMBI.

## Build and test

```bash
./build.sh                                    # plugin/: the ARMv7 QNX libraries and the menu texts
python3 -m unittest discover -s tests         # the tests (macOS / Linux, needs clang)
python3 tools/hud_previews.py                 # docs/hud-*.svg, after a change to the pictures
```

Building needs only `clang` and `ld.lld`, and no BMW files: the libraries link against empty stand-ins that carry only the names of
the head unit's libraries. `plugin/` is committed prebuilt, so installing needs no build.

The tests run the real code on the computer: the menu's file patches, the HUD pictures, the iAP2 decoder, the KOMBI client against a
fake KOMBI, and the installer against a simulated head unit (its shell, file system and tools).

| Folder | What |
|---|---|
| `src/` | The plugin and its libraries (C / freestanding C++) |
| `plugin/` | The built plugin: what the installer uploads |
| `tests/` | Unit tests |
| `tools/` | The HUD picture generator (from Mapbox's drawings), the previews, and two scripts for the head unit: `hud_probe.sh` (probes the cluster's HUD) and `hud_sim.sh` (a pretend route, to see the HUD effects without driving) |
| `docs/` | The HUD previews |
| `.claude/skills/` | Skills for AI coding agents (below) |

### Skills for AI agents

Much of this project was built with an AI coding agent ([Claude Code](https://claude.com/claude-code)). `AGENTS.md` is written for
such agents as much as for people, and `.claude/skills/` holds two task guides that an agent loads when the task comes up:

- **`hmi-menu`**: adding, moving or removing menu rows. The menu lives in three files that must agree (the XML, the texts and the
  handlers); its `check_menu.py` checks that they do.
- **`hud-glyphs`**: the HUD pictures: regenerating them from Mapbox's drawings, changing the procedural ones (roundabouts, lanes,
  digits), the piece budget, and `preview.py`, which renders any picture to SVG exactly as the head unit builds it.

## Credits

- **[NBT-AAD](https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)** by nanaisu: Android Auto for the NBT Evo. This project stands on
  their reverse engineering: the HMI plugin interface, the MOST/DSI client and the HUD terminal layout, and the Ethernet KOMBI
  route-guidance stack, which `src/kombi.h` ports (with their captured route graph, `src/kombitemplate.h`, unchanged). Thank you.
- **[NBT-AAD USB Tools](https://github.com/Yalozo/nbt-aad-usb-tools)** by Yalozo: the installer's pre-installation checks follow
  theirs.
- **[Mapbox Navigation SDK for iOS](https://github.com/mapbox/mapbox-navigation-ios)** v0.40.0: the maneuver and lane drawings
  (ISC licence), turned into HUD polygons by `tools/hud_glyphs.py`.
- [ftojke/BMW-iDrive6-CarPlay-HUD](https://github.com/ftojke/BMW-iDrive6-CarPlay-HUD),
  [JayJay3071/nbt-android-auto](https://github.com/JayJay3071/nbt-android-auto),
  [luka-dev/mib2q-carplay-rgi](https://github.com/luka-dev/mib2q-carplay-rgi) and [f-io/LIVI](https://github.com/f-io/LIVI):
  findings and formats that helped (AGENTS.md, References). The BMW 6WB cluster's `HUDTerminal` layout and call forms come from
  nbt-android-auto's car-verified work.
- **Contributors**: [ghackt](https://github.com/ghackt) (the 1.2.x fixes, ported into 1.3.0, and 1.3.1-1.4.6, ported into 1.5.0:
  the iAP2 link fixes, the 6WB detection and windscreen-HUD copies, Car and HUD type, Restart CarPlay, the text encodings, the street
  fallback, the 1903 and 1807 builds, the `check` action and much more; and 1.4.7-1.5.7 of its own line, merged with upstream 1.5.0 into 1.5.8:
  the clean lane outlines, the MINI digital cluster and MINI + HUD, the next turn and large lanes on the HUD, the KOMBI lane hold
  and exit lines), [FreZZZeR](https://github.com/FreZZZeR) (`hud_box` /
  `hud_hide`, PR #13; the F30 Build 66 scan and its docs, PR #20), [Barlows](https://github.com/Barlows) (Full-screen CarPlay on 1607,
  PR #18), [michalkulesza](https://github.com/michalkulesza) (the 1811 build, PR #16), tangshijiao (the 6WB in Chinese: UTF-16
  texts, the menu in Chinese, the 6WB from the set-up), drk9106 (the F06's text fields and the iDrive 6 touchpad, issues #28 / #29),
  nedelcovicileo-gif (the F10 6WB, issue #25), and the owners who tested in their cars and sent logs, handle maps and files:
  cfrogjump (F25), mrmilankd (F31), judirado-byte and jdog-35 (F32), Barlows (F20), itstheodor (F36), Sir-Gordon (F06), orionroad,
  F31-6MT, Zhilongluo, jskmsn-sketch, ONSS12.

## Feedback

Tried it on another car or another software build, found a bug, or run it next to NBT-AAD? Please
[open an issue](https://github.com/st1ng/nbtevo-carplay-advanced/issues/new).

## License

[PolyForm Noncommercial 1.0.0](LICENSE), the installer included: free for personal, hobby, research and educational use, not for
commercial use. The exceptions are Mapbox's drawings (`src/hudglyphs.h` and the previews in `docs/`, ISC) and the files from NBT-AAD
(PolyForm Noncommercial, with their notice). Details in [NOTICE](NOTICE).

Not affiliated with BMW, MINI, Apple or Harman. BMW, MINI, iDrive and CarPlay are trademarks of their owners. For educational
purposes only, on your own car and at your own risk (see the disclaimer at the top): it changes how your head unit runs, though
everything it changes can be undone with `uninstall`.
