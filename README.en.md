# G30-NEXTHUD

[한국어](README.md) · **English**

A patch that draws iPhone CarPlay navigation as graphics on the factory HUD of the BMW G30 (NBT EVO, iDrive 6)

Current version: **v2.0.5 beta** · [Download](https://github.com/G30-ID6/NEXTHUD/releases/latest) · [Changelog (Korean)](CHANGELOG.md)

![Start screen, vehicles around, route guidance, turns, wide view, cruise aurora](docs/img/en/driveview.gif)

> **Warning**
>
> - Use it only in your own car and at your own risk (no warranty of any kind)
> - Do not operate it while driving; always follow the real road and road signs
> - v2.0.5 beta has been checked in a car only under limited conditions
> - It may conflict with Android Auto (NBT-AAD); turning off its auto start is recommended
> - **Issues about "Vehicles around" in the drive view are not accepted** ([read this first](#2-vehicles-around-read-this-first))

## 1. Features

- The screens below are the real program running in a HUD simulator (slightly brightened; routes, songs and vehicles are examples)

### A. Drive view (2.0)

- Route guidance on the road, seen from behind your car
- The way to go and the right lanes in blue, with a direction board before a fork
- Turn signals, hazard lights and brakes shown by the lamps of your car
- A night screen at night, a red road above the speed limit
- In a car park the lanes disappear, and bay lines are drawn between cars parked side by side (2.0.2)
- Wide view: a wider picture, with a mini map at the left on a route (2.0.3)
  - The mini map needs the map file ([how to install](#c-map-optional-korea-only))
- The next maneuver and the arrival time; a black car can be chosen (2.0.3)
- Cruise aurora: the road turns to aurora colours while cruise control holds the speed (2.0.3)
  - Works without a destination; back to the normal colour when cruise control is on standby or off
  - The red road of a speeding warning comes first
  - Shown only if the car sends the cruise signal (confirmed in one G30 only)

![Drive view](docs/img/en/drive.gif)

- The everyday scenes above have the wide view on (without it: only the road, no clock or music)
- New screens in 2.0.3:

![Wide view, cruise aurora, distance left in average speed check, black car](docs/img/en/new.gif)

### B. Road map (2.0, optional, Korea only)

- The ready-made map covers Korea. For another country you can [make one yourself](#d-map-for-another-country-experimental)
- With the map: real road shapes, number of lanes, junctions, roundabouts, tunnels, underpasses, overpasses and toll gates

![Roads](docs/img/en/road.gif)

- **The map is optional.** Without it the patch works as usual, including the drive view, route guidance and vehicles around
- Without it the road is drawn as a simple straight road, with no lane count, junctions or tunnels, and the wide view has no mini map
- Compare the two to decide (left: with the map, right: without)

![With and without the map](docs/img/en/map-compare.gif)

### C. Vehicles around (2.0, test feature)

- Shows vehicles ahead and beside you in the drive view
- Off by default; [read this first](#2-vehicles-around-read-this-first) before turning it on

### D. Start screens

- A different start screen for each theme, plus Christmas and New Year screens

![Start screens](docs/img/en/intro.gif)

### E. HUD themes

- Drive view, Basic, Close-up, M TrackView, M light, M line (2.0.1)
- Time, date, song, place, driving time and distance

![HUD themes](docs/img/en/themes.gif)

- **M line (2.0.1)**: a horizontal three-colour gauge that fills from the left with the engine speed
  - Three shapes: a curve, a thin line, M bars, aslant (HUD theme > M line shape)
  - Light blue, blue and red by day; amber, orange and red with the lights on
  - All red while braking

![M line by day and night](docs/img/en/mline.gif)

### F. Route guidance styles

- Drive view, Classic, Floating, Cards, M light

![Route guidance styles](docs/img/en/route.gif)

- Light blue turns to orange at night (can be turned off)

![Day and night colours](docs/img/en/night.gif)

- Lanes, U-turns, roundabouts and arrival

![Lanes, U-turn, roundabout, arrival](docs/img/en/situations.gif)

### G. Gauges and drive modes

- Engine speed, torque, power, gear, oil and coolant temperature, range
- Different colours and mood for each drive mode

![Gauges and drive modes](docs/img/en/gauge.gif)

### H. Warnings

- Speeding: the limit, the distance left, and the average speed and distance left in an average speed check (2.0.3)
- Side mirrors: a vehicle beside you (**an aid only**; a vehicle may be there even if nothing is shown)
- Parking sensors: distances when reversing and when driving forward slowly

![Warnings](docs/img/en/warning.gif)

### I. Others

- All settings are in the car's menu (Media/Radio > **CarPlay Advanced Settings**)
- HUD in English (2.0), US units, date and time (2.0.2)
- Text size, night colours
- Update from USB, go back to the previous version, complete removal

## 2. Vehicles around: read this first

> **⚠ A test feature. You alone are responsible for using it**
>
> - It uses data from the front camera, which is also used for emergency braking. **Whether emergency braking works as usual with this feature on has not been confirmed**
> - **It is not a safety system**: vehicles may appear late, not at all, or in the wrong place
> - It may change or be removed without notice; **issues about it are not accepted**
> - **Exception**: if a driver assistance warning appears or the brakes behave differently, stop in a safe place, turn it off at once and do not turn it on again. Only then, open an issue (car model, year and the text of the warning only)

- Where: HUD theme > Vehicles around (drive view)
- Works only at 80 km/h (50 mph) or less
- Up to 30 minutes of driving, 60 minutes including standing, each time the car is started
- Off again the next time the car is started

## 3. Supported cars

- BMW G30 (2019), NBT EVO iDrive 6, factory HUD
- Other models and software versions have not been checked
- Speed warnings, place names and the ready-made map are for Korea ([other countries](#d-map-for-another-country-experimental))

## 4. Installation

### A. First install

1) You need: SSH access to the head unit (ENET, `169.254.199.99`), working CarPlay, and apps (A4A) coded
2) Download `G30_NEXTHUD_v2.0.5beta_install.zip` from [Releases](https://github.com/G30-ID6/NEXTHUD/releases/latest)
3) Install it in one of these ways
   - Android: choose the zip in [`G30_HUD_Installer_1.1.apk`](https://github.com/G30-ID6/NEXTHUD/releases/download/v1.0-beta/G30_HUD_Installer_1.1.apk)
   - Mac, Linux: unzip it and run `sh carplay-advanced.sh install`

### B. Update

1) Unzip the file onto a USB stick and plug it into the car
2) **CarPlay Advanced Settings > Update and tools > Install from USB and restart**

### C. Map (optional, Korea only)

- The patch works without the map. Install it only for real road shapes, lanes and junctions (see **Road map** above)

1) Unzip [`G30_NEXTHUD_map_KR.zip`](https://github.com/G30-ID6/NEXTHUD/releases/download/G30-NEXTHUD-v2.0-beta/G30_NEXTHUD_map_KR.zip) onto a USB stick and plug it into the car
2) It is copied once by itself; do not remove the stick until the progress on the HUD has finished

### D. Map for another country (experimental)

The map is made from OpenStreetMap, so you can make one for your own country or region. It has been tried on a computer with real data of Helsinki, **not yet in a car outside Korea**

**What you get**

- Real road shapes, lanes, junctions, tunnels, bridges and the mini map, as far as they are in OpenStreetMap there
- Not included: average speed checks, speed cameras and place names (Korean data only)
- Turn arrows, distances and road names come from CarPlay and need no map

**Where it works**

| Place | v2.0.5 beta |
|---|---|
| East of Greenwich, north of the equator, driving on the right (Germany, Poland, Italy ...) | Yes, but only while the iPhone uses the car's GPS, as a rule while a navigation app is running. At other times the HUD may say "waiting for GPS" |
| Driving on the left (Japan, Thailand ...) | The map can be made, but lanes and centre lines are drawn for driving on the right |
| West of Greenwich or south of the equator (the Americas, Portugal, most of Spain and the UK, Australia ...) | Not yet: the patch itself has to be changed |

**How to make it** (Linux, Mac, or Windows with WSL)

1) Install Python 3, git and a C++ compiler (`g++`), then get the tools

```sh
git clone --depth 1 https://github.com/G30-ID6/NEXTHUD
python3 -m venv mapenv && . mapenv/bin/activate
pip install osmium
```

2) Download the `.osm.pbf` file of your country or region from [Geofabrik](https://download.geofabrik.de)
   - Start with a small region: a whole large country needs a lot of memory and time
3) Make the map. The number is the date and a counter (YYMMDDnn): `27010201` is the first map of 2 January 2027

```sh
python3 NEXTHUD/tools/osm_map.py bayern-latest.osm.pbf 27010201
```

   - Only a part of the file: add west,south,east,north in degrees

```sh
python3 NEXTHUD/tools/osm_map.py bayern-latest.osm.pbf 27010201 11.0,47.8,12.2,48.6
```

4) Copy `nexthud.map` and `nexthud.map.txt`, both of them, to the top level of a USB stick
5) Plug it into the car
   - No map installed yet: it is copied by itself
   - A map is already installed: **Update and tools > Map > Update the map from USB**. The new number must be higher than the installed one; if not, delete the old map first
6) Do not remove the stick until the progress on the HUD has finished

- Only one map can be installed at a time. The head unit needs the size of the map plus 100 MB free (Korea: about 62 MB)
- If you share a map you made: credit "© OpenStreetMap contributors" and keep it under the [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/)

### E. Going back and removing

- With the car parked: **Update and tools > Go back to the previous version**, or **Remove the patch completely** (this also deletes the map and the settings)
- If the menu is gone or the HUD stays empty: make a folder named `NEXTHUD_RESET` on a USB stick and plug it in (leaves the patch's safe mode and restarts by itself; from 2.0.4 on)
- To remove it without the menu: make a folder named `NEXTHUD_REMOVE` on a USB stick and plug it in (removed after 30 seconds)
- The original CarPlay Advanced uses the same folder and is removed with it

## 5. Reporting a problem

- Make a folder named `NEXTHUD_LOG` on a USB stick and plug it in: logs are written to it
- **The logs may contain your location and the CarPlay Wi-Fi password. Do not attach them to an issue as they are**

## 6. Credits

- [nbtevo-carplay-advanced](https://github.com/st1ng/nbtevo-carplay-advanced): the base of this project
- [NBT-AAD](https://github.com/Sq00ky/Supra-iDrive6-Android-Auto) (nanaisu): the plugin and how to talk to the HUD
- [NBT-AAD USB Tools](https://github.com/Yalozo/nbt-aad-usb-tools) (Yalozo): the checks before installing
- [bmw-evo-id6-carplay-no-destination-voice](https://github.com/PirouetteFlip/bmw-evo-id6-carplay-no-destination-voice) (PirouetteFlip): voice prompts without a destination
- [Mapbox Navigation SDK for iOS](https://github.com/mapbox/mapbox-navigation-ios) v0.40.0 (ISC): turn and lane pictures
- Map: © [OpenStreetMap](https://www.openstreetmap.org/copyright) contributors, [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/) (data from [Geofabrik](https://download.geofabrik.de); `nexthud.map` is under the same license)
- Speed cameras: the Korean National Police Agency's standard data of speed cameras (data.go.kr)
- District borders: [southkorea-maps](https://github.com/southkorea/southkorea-maps)
- Fonts: [Pretendard](https://github.com/orioncactus/pretendard), [Great Vibes](https://github.com/googlefonts/great-vibes), [Montserrat](https://github.com/JulietaUla/Montserrat), [Michroma](https://github.com/googlefonts/Michroma-font) (OFL 1.1), [Syncopate](https://fonts.google.com/specimen/Syncopate) (Apache 2.0)

## 7. License

- [PolyForm Noncommercial 1.0.0](LICENSE): personal, hobby, research and educational use only; no selling or commercial use
- Exceptions and notices: [NOTICE](NOTICE)
- Read [AGENTS.md](AGENTS.md) before changing or building the source

Required Notice: Copyright 2026 nbtevo-carplay-advanced contributors<br>
Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (<https://github.com/Sq00ky/Supra-iDrive6-Android-Auto>)<br>
Required Notice: Copyright 2026 CopyLeftS - NEXTHUD additions and changes (<https://github.com/G30-ID6/NEXTHUD>)

- Not affiliated with BMW, Apple, Harman or any other company; trademarks belong to their owners
