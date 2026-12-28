# G30-NEXTHUD

BMW G30(NBT EVO, iDrive 6)의 순정 HUD에 iPhone CarPlay 길안내를 그림으로 띄우는 패치다. 순정 HUD의 화살표와 글자 대신 NEXTHUD가 직접 그린 경로, 차 그림, 차로, 과속 경고, 시계·노래 정보를 보여 준다.

[nbtevo-carplay-advanced](https://github.com/st1ng/nbtevo-carplay-advanced)를 바탕으로 만들었으며, 원본의 HMI 플러그인 구조와 CarPlay 길안내 해석(iAP2) 위에 G30 HUD용 그림 표시를 새로 얹었다.

> **주의.** 이 프로젝트는 개인 학습·취미용이다. 본인 소유 차량에서만, 본인 책임으로 사용해야 한다. 헤드유닛, 차량, 보증에 생기는 일과 각 지역 법규를 지키는 책임은 모두 사용자에게 있다. 운전 중에는 절대 조작하지 않는다. 어떤 보증도 하지 않는다([LICENSE](LICENSE) 참고).

현재 버전: **G30-NEXTHUD v1.7.8 beta**

> **v1.7.8 beta:** 두 번째 과속 경고부터 거리가 나오지 않던 문제를 고치고, M 트랙뷰에 토크·출력·온도·주행가능거리를 넣었다. 자세한 내용은 [CHANGELOG.md](CHANGELOG.md)에 있다.
>
> **Android Auto(NBT-AAD)가 실행되면 충돌할 수 있음 (자동 실행 끄기 권장)**

## 1. 작동 모습

실제 프로그램 코드를 HUD 시뮬레이터에서 돌려 만든 화면이다. 도로 이름과 노래는 예시이다.

### 가. 테마별 시작 화면

CarPlay를 연결하면 테마마다 다른 NEXTHUD 시작 화면이 나온다.

![테마별 시작 화면](docs/img/intro.gif)

### 나. HUD 테마

평상시 화면이다. 깜빡이, 회전수, 기어, 시계·날짜, 노래를 보여 준다.

![HUD 테마](docs/img/themes.gif)

### 다. 길안내 방식

네 가지 가운데 고른다. 300 m 안에 들어오면 회전 화살표로 바뀐다(거리는 바꿀 수 있다).

![길안내 방식](docs/img/route.gif)

### 라. 차로·유턴·회전교차로·도착

가야 할 차로를 색으로 표시하고, 도착할 때는 차가 목적지로 다가간다.

![차로·유턴·회전교차로·도착](docs/img/situations.gif)

### 마. 길안내 중 게이지

길안내 아랫줄에 스포츠 게이지, 회전수 막대, M TrackView를 넣을 수 있다.

![길안내 중 게이지](docs/img/gauge.gif)

### 바. 사이드미러 경고

모양을 세 가지 가운데 고른다. 그쪽으로 깜빡이를 켜면 깜빡인다. **보조 표시로만** 쓴다.

![사이드미러 경고](docs/img/blindspot.gif)

### 사. 후진 화면

뒤쪽에만 물체가 있으면 크게 확대한다.

![후진 화면](docs/img/reverse.gif)

### 아. 과속 경고

평상시와 길안내 중에 제한속도와 남은 거리를 알린다. 제한속도를 넘으면 빨간색이다.

![과속 경고](docs/img/warning.gif)

### 자. 스포츠 게이지

스포츠 모드이거나 메뉴에서 켜면 토크, 회전수, 기어를 보여 준다.

![스포츠 게이지](docs/img/sport.gif)

### 차. 기념일 화면

크리스마스와 새해에 시작 화면 대신, 또는 먼저 나온다.

![기념일 화면](docs/img/season.gif)

## 2. 무엇을 하는가

### 가. HUD 그림 표시

1) **경로 안내**: TMAP 등 CarPlay 내비가 보내는 회전 정보를 고른 길안내 방식의 화살표로 그린다. 300 m 안에서만 좌우 회전 화살표를, 그보다 멀면 직진과 다음 회전의 모양·거리를 보여 준다. 회전 화살표가 나오기 시작하는 거리(300 m·500 m·1 km·항상)는 **길안내 방식**에서, 거리·교차로 이름·정보 글자의 크기는 **글자 크기 및 야간 색**에서 고른다. 도로 이름과 차로 표시를 함께 띄우고, 목적지까지 남은 거리는 아래쪽 막대로 보여 준다.
2) **HUD 테마**: 기본·클로즈업·**M 트랙뷰(M TrackView)**·**M 라이트**. M 라이트는 M 삼색 빛 세 줄이 엔진 회전수에 따라 차오르며, 선 굵기를 고를 수 있다. M TrackView는 평소에 회전계 막대와 기어를, 시작할 때 삼색 줄 인트로를 보여 주고(게이지 위치는 **게이지 · 기어 > M 트랙뷰 게이지 위치**에서 위·아래로 고른다), 게이지 색은 드라이브 모드마다 다르다. **게이지 · 기어 > M 트랙뷰: 토크 · 온도 · 주행가능**을 켜면 날짜와 음악 줄 대신 토크, 출력, 오일·냉각수 온도, 주행가능거리를 보여 준다. 길안내는 고른 길안내 방식을 따른다. 길안내 모양은 **길안내 방식**에서 따로 고르며, **표시 안 함**을 고르면 길안내 중에도 평소 화면이 그대로 나온다.
3) **차 그림**: 테마에 따라 정면 또는 클로즈업. CarPlay 연결 때 NEXTHUD 글자가 나와 테마 화면으로 이어지는 장면(테마마다 다름, 12월 20~25일은 Merry Christmas 화면, 12월 26일~1월 5일은 Happy New Year 5초 뒤에 이어짐), 도착 때 목적지 핀으로 다가가는 장면을 보여 준다. 깜빡이를 켜면 뒷모습으로 바꿔 표시할 수 있다.
4) **과속 경고**: 순정 내비 경고, 경찰청 단속카메라 데이터, 또는 둘 다(순정 우선) 중에서 고른다. 문구는 제한속도를 앞에 둔 한 가지 꼴("80km/h 구간", "80km/h · 250m", "30km/h 보호구역")이며, 줄이 좁으면 짧게 줄인다. 글자 크기는 **글자 크기 및 야간 색 > 과속 경고 크기**에서 고른다. 순정 경고가 거리를 보내 주면 남은 거리도 함께 보여 준다("80km/h 구간 400m", 길안내 중에는 "80km/h 400m"). 구간단속은 끝 카메라를 지나거나 다른 길로 빠지면 끝난다. 시작과 끝이 확실한 구간에서는 경고 설정과 관계없이 평균 속도를 보여 준다.
5) **거리 경고**: 주차 센서로 가까운 물체를 보여 주는 화면. 자동, R 기어에서만, 끄기 중에서 고른다. 자동은 천천히 전진할 때(시속 1~15 km) 앞쪽 가운데 센서 60 cm, 모서리 쪽 센서 100 cm 안에서 켜지고, 길안내 중에는 길 옆에 작은 차 그림과 거리를 보여 준다.
6) **평상시 정보**: 경로가 없을 때 시간, 날짜, 노래·가수, 지역(시군구), 주행시간, 주행거리 중 원하는 항목을 윗줄·아랫줄에 따로 골라 번갈아 또는 이어서 보여 준다. CarPlay 음악이 없을 때는 차의 라디오 방송국이나 USB 곡 제목을 보여 준다(시험 중, 차가 값을 보내 줄 때만).
7) **사각지대 경고**: 사이드미러의 경고등이 켜지면 HUD의 그쪽에 경고 그림이 나오고, 그쪽으로 깜빡이를 켜면 깜빡인다(사각지대 경고가 있는 차). 모양은 자동차(기본)·삼각형·가장자리의 주황색 빛 중에서 고른다. 미러보다 조금 늦고 차가 값을 주지 않으면 꺼지므로 **보조 표시로만** 쓴다. 표시가 없다고 옆이 비었다는 뜻이 아니다.
8) **기어·드라이브 모드**: 기어(P·R·N·D·S·M)와 드라이브 모드 이름을 HUD에 표시한다. 기어는 왼쪽에 세로로(**기어 표시**), 또는 아랫줄에(**평상시 아랫줄**의 "기어만 표시", **게이지 · 기어 > 길안내 중 게이지**의 "기어만") 보여 준다. 스포츠 모드(또는 **모든 모드에서 스포츠 게이지**를 켠 경우)에서는 아래쪽에 토크·회전수·기어 계기를 보여 준다. 디젤차는 **엔진 종류**에서 디젤을 고른다. 길안내 중에는 **게이지 · 기어 > 길안내 중 게이지**에서 스포츠 게이지, 회전수 막대, M TrackView 중 하나를 아랫줄에 넣을 수 있다(카드형 제외).
9) **야간 색**: 라이트를 켜면 COMFORT 모드의 하늘색이 순정 HUD 같은 주황색으로 바뀐다. **글자 크기 및 야간 색**에서 자동(밤낮 연동)·끄기를 고른다.

### 나. 차량 메뉴(한국어)

Media/Radio > **CarPlay 고급 설정**에서 모든 기능을 켜고 끈다. 설정 파일을 직접 만들 필요가 없다.

1) **NEXTHUD**: HUD 테마, 길안내 방식, 게이지 · 기어(게이지 위치, 기어 표시, 엔진 종류 등), 화면 정보, 글자 크기 및 야간 색, 경고(과속, 거리, 사이드미러 경고 모양), 인트로 보여주기
2) **업데이트 · 관리**: USB로 새 버전 설치, 이전 버전으로 되돌리기, HUD 디버그 로그, 차량 데이터 받기, 안심주행 적용(테스트중), 패치 완전 삭제
3) 메뉴에서 현재 버전을 확인할 수 있다.

### 다. USB 업데이트와 로그

1) 차량 메뉴의 **USB에서 설치 후 재시작**으로, PC나 인스톨러 없이 USB 메모리만으로 새 버전을 설치한다.
2) USB 메모리 맨 위에 `NEXTHUD_LOG` 폴더를 만들어 꽂아 두면, 주행 로그를 그 폴더에 계속 기록한다(v1.1 beta부터 프로세스 메모리 `mem.txt`와 헤드유닛의 충돌 기록 `dumps/`도). 문제를 알릴 때 이 로그가 필요하다. 로그의 `sloginfo`에는 CarPlay Wi-Fi 비밀번호가 들어 있으니 공개된 곳에 그대로 올리지 말 것.

## 3. 지원 차량

| 차량 | 헤드유닛 | 상태 |
|---|---|---|
| BMW G30 (2019년식) | NBT EVO, iDrive 6, 순정 HUD | 실차에서 확인함 |

다른 차종이나 소프트웨어에서는 확인하지 않았다. 원본이 지원하는 차종과 빌드는 [원본 저장소](https://github.com/st1ng/nbtevo-carplay-advanced)를 참고한다.

## 4. 설치

### 가. 준비물

1) 헤드유닛 SSH 접속이 켜져 있어야 한다(ENET, `169.254.199.99`).
2) CarPlay가 활성화되어 있고 동작해야 한다.
3) 차량 메뉴를 쓰려면 차량이 앱(A4A)용으로 코딩되어 있어야 한다.
4) 처음 설치할 때는 아래 둘 중 하나가 필요하다.\
   가) Android 태블릿·휴대폰 + ENET 케이블: [`G30_HUD_Installer_1.1.apk`](https://github.com/G30-ID6/NEXTHUD/releases/download/v1.0-beta/G30_HUD_Installer_1.1.apk)\
   나) Mac 또는 Linux 컴퓨터 + ENET 케이블: `carplay-advanced.sh`

### 나. 처음 설치

1) [Releases](https://github.com/G30-ID6/NEXTHUD/releases/latest)에서 `G30_NEXTHUD_v1.7.8beta_install.zip`을 받는다.
2) G30 HUD Installer 앱에서 이 zip을 골라 설치하거나, 컴퓨터에서 zip을 풀고 그 폴더에서 아래를 실행한다.

```bash
sh carplay-advanced.sh install
```

iDrive 6에서는 길안내(HUD) 설치가 기본값이다.

3) 설치가 끝나면 헤드유닛이 재시작된다. Media/Radio > **CarPlay 고급 설정**에서 **NEXTHUD 켜기**가 켜져 있는지 확인한다.

설치 프로그램은 바꾸기 전에 모든 파일을 백업하며, `sh carplay-advanced.sh uninstall`로 원래 상태로 되돌릴 수 있다.

### 다. 업데이트(USB)

1) 새 버전 zip을 USB 메모리에 그대로 푼다. USB 맨 위(또는 한 단계 아래 폴더)에 `nbtevo-carplay-advanced/plugin` 폴더가 있어야 한다.
2) USB를 차에 꽂고 **CarPlay 고급 설정 > 업데이트 · 관리 > USB에서 설치 후 재시작**을 누른다.
3) 진행 상황은 HUD에 표시된다. 문제가 있으면 **이전 버전으로 되돌리기**로 바로 전 버전으로 돌아간다.

### 라. 삭제

1) 정차한 상태에서 **CarPlay 고급 설정 > 업데이트 · 관리 > 패치 완전 삭제**를 누르고 두 번 확인한다. 패치, 설정, 로그, 백업을 지우고 헤드유닛을 재시작하며, 재시작하면 메뉴도 사라진다.
2) 메뉴가 나오지 않으면 USB 메모리 맨 위에 `NEXTHUD_REMOVE` 폴더를 만들어 꽂는다. 30초 뒤 삭제하며, 그 전에 USB를 빼면 취소된다. 부팅 때 패치가 실행되는 차에서만 된다.
3) 둘 다 되지 않으면 컴퓨터에서 `sh carplay-advanced.sh uninstall`을 실행한다.
4) 같은 폴더를 쓰는 원본 CarPlay Advanced도 함께 지워진다. 순정 파일이 처음 설치할 때의 원본과 다르면 원본 백업은 지우지 않는다.
5) 삭제한 뒤 다시 쓰려면 처음 설치부터 해야 한다.

## 5. 빌드

> **고치기 전에 [AGENTS.md](AGENTS.md) 맨 위의 8바이트 정렬 규칙을 꼭 읽을 것.** 이 규칙을 어기면 헤드유닛이 초기화될 수 있다.

```bash
./build.sh                                    # plugin/: ARMv7 QNX 라이브러리와 메뉴 문구
python3 -m unittest discover -s tests         # 테스트 (macOS / Linux, clang 필요)
```

`plugin/`에는 빌드된 파일이 들어 있으므로 설치만 할 때는 빌드할 필요가 없다.

| 폴더 | 내용 |
|---|---|
| `src/` | 플러그인과 라이브러리 소스(NEXTHUD는 `nexthud*.h`, `rgkombi.cpp`) |
| `plugin/` | 빌드된 플러그인(설치되는 파일) |
| `tools/` | 그림·글꼴·카메라·지역 데이터를 소스로 바꾸는 도구, HUD 시뮬레이터 |
| `tests/` | 테스트 |

변경 내역은 [CHANGELOG.md](CHANGELOG.md), 내부 동작은 [AGENTS.md](AGENTS.md)에 있다.

## 6. 출처와 감사

1) **[nbtevo-carplay-advanced](https://github.com/st1ng/nbtevo-carplay-advanced)**: 이 프로젝트의 바탕. HMI 플러그인, CarPlay 길안내 해석, 설치 프로그램, 메뉴 구조를 그대로 이어받았다. 원본 기여자들에게 감사한다.
2) **[NBT-AAD](https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)** (nanaisu): HMI 플러그인 인터페이스, MOST/DSI, Ethernet KOMBI 길안내 구조(`src/kombi.h`, `src/kombitemplate.h`), 재부팅 원인 분석(PR #370)
3) **[NBT-AAD USB Tools](https://github.com/Yalozo/nbt-aad-usb-tools)** (Yalozo): 설치 전 점검 방식
4) **[Mapbox Navigation SDK for iOS](https://github.com/mapbox/mapbox-navigation-ios)** v0.40.0: 회전·차로 그림(ISC)
5) **경찰청 전국무인교통단속카메라표준데이터** (공공데이터포털 15028200): 과속 경고
6) **[southkorea-maps](https://github.com/southkorea/southkorea-maps)** (KOSTAT 2018 시군구 경계): 지역 표시
7) **[bmw-evo-id6-carplay-no-destination-voice](https://github.com/PirouetteFlip/bmw-evo-id6-carplay-no-destination-voice)** (PirouetteFlip): 안심주행 안내음 방법
8) **[Pretendard](https://github.com/orioncactus/pretendard)** (SIL OFL 1.1): HUD 글꼴
   - 시작 화면 글꼴: **[Great Vibes](https://github.com/googlefonts/great-vibes)**, **[Montserrat](https://github.com/JulietaUla/Montserrat)**, **[Michroma](https://github.com/googlefonts/Michroma-font)** (SIL OFL 1.1), **[Syncopate](https://fonts.google.com/specimen/Syncopate)** (Apache 2.0)

## 7. 라이선스

[PolyForm Noncommercial 1.0.0](LICENSE). 개인·취미·연구·교육 목적으로는 자유롭게 쓸 수 있으나, 판매하거나 상업 제품·서비스에 쓸 수 없다. 예외(Mapbox 그림, NBT-AAD 파일 등)와 필수 고지는 [NOTICE](NOTICE)에 있다.

Required Notice: Copyright 2026 nbtevo-carplay-advanced contributors\
Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)

BMW, MINI, Apple, Harman 등 어떤 회사와도 관련이 없으며, 이들의 후원이나 승인을 받지 않았다. BMW, iDrive, CarPlay는 각 소유자의 상표이며 이 패치가 어떤 시스템용인지 밝히는 데만 쓴다.
