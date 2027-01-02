# G30-NEXTHUD

**한국어** · [English](README.en.md)

BMW G30(NBT EVO, iDrive 6) 순정 HUD에 iPhone CarPlay 길안내를 그림으로 표시하는 패치

현재 버전: **v2.0.5 beta** · [내려받기](https://github.com/G30-ID6/NEXTHUD/releases/latest) · [변경 내역](CHANGELOG.md)

![시작 화면, 주변 차량, 길안내, 회전, 와이드뷰, 크루즈 오로라](docs/img/driveview-4.gif)

> **주의**
>
> - 본인 차량에서만, 본인 책임으로 사용 (어떤 보증도 하지 않음)
> - 운전 중 조작 금지, 항상 실제 도로와 표지판을 따를 것
> - v2.0.5 beta는 제한된 환경에서만 실차 확인
> - Android Auto(NBT-AAD)와 충돌 가능, 자동 실행 끄기 권장
> - **드라이브 뷰의 주변 차량 보기와 관련된 이슈는 받지 않음** ([안내](#2-주변-차량-보기-안내))

## 1. 기능

- 아래 화면은 실제 프로그램을 HUD 시뮬레이터에서 돌린 것 (밝기를 조금 올림, 길안내·노래·차량은 예시)

### 가. 드라이브 뷰 (2.0)

- 내 차 뒤에서 본 도로 위에 길안내 표시
- 갈 길과 가야 할 차로를 파란 길로, 갈림길 앞에는 이정표
- 깜빡이, 비상등, 브레이크를 내 차의 램프로 표시
- 밤에는 밤 화면, 제한속도를 넘으면 빨간 길
- 주차장에서는 차로를 지우고, 나란히 선 차 사이에 주차 칸 선 표시 (2.0.2)
- 와이드뷰: 넓게 보고, 길안내 때 왼쪽에 미니맵 표시 (2.0.3)
  - 미니맵은 지도 파일을 설치해야 나옴 ([설치 방법](#다-지도-선택))
- 다음 안내와 도착 시각, 검은색 차 선택 (2.0.3)
- 크루즈 오로라: 크루즈 컨트롤이 속도를 유지하는 동안 길이 오로라 색으로 (2.0.3)
  - 목적지가 없어도 나옴, 크루즈가 대기 중이거나 꺼지면 원래 색으로
  - 과속 경고 때는 빨간 길이 우선
  - 차가 크루즈 신호를 보낼 때만 나옴 (G30 한 대에서만 확인)

![드라이브 뷰](docs/img/drive-4.gif)

- 위의 평상시 장면은 와이드뷰를 켠 화면 (끄면 시계와 음악 없이 도로만)
- 2.0.3에서 새로 들어온 화면

![와이드뷰, 크루즈 오로라, 구간단속 남은 거리, 검은색 차](docs/img/new-203b.gif)

### 나. 전국 도로 지도 (2.0, 선택)

- 지도를 넣으면 실제 도로 모양, 차로 수, 교차로, 회전교차로, 터널·지하차도·고가도로·요금소를 표시
- 터널, 지하차도, 고가도로, 요금소 표시

![도로 표시](docs/img/road-3.gif)

- **지도는 선택 사항입니다.** 넣지 않아도 패치는 그대로 작동하고, 드라이브 뷰·길안내·주변 차량 보기도 모두 나옵니다.
- 넣지 않으면 길이 단순한 곧은 길로 그려지고, 차로 수·교차로·터널 표시가 빠집니다. 와이드뷰의 미니맵도 나오지 않습니다.
- 아래 두 화면을 비교해 설치할지 고르세요 (왼쪽: 지도 있을 때 / 오른쪽: 없을 때).

![지도 있을 때와 없을 때](docs/img/map-compare.gif)

### 다. 주변 차량 보기 (2.0, 테스트용)

- 앞쪽과 옆쪽 차량을 드라이브 뷰에 표시
- 기본 꺼짐, 켜기 전에 [안내](#2-주변-차량-보기-안내)를 반드시 읽을 것

### 라. 시작 화면

- 테마마다 다른 시작 화면, 크리스마스와 새해 화면

![시작 화면](docs/img/intro.gif)

### 마. HUD 테마

- 드라이브 뷰, 기본, 클로즈업, M TrackView, M 라이트, M 라인 (2.0.1)
- 시간, 날짜, 노래, 지역, 주행시간, 주행거리 표시

![HUD 테마](docs/img/themes-3.gif)

- **M 라인 (2.0.1)**: 엔진 회전수에 따라 왼쪽부터 차오르는 가로 삼색 게이지
  - 모양 3가지: 곡선, 가는 선, M 사선 (HUD 테마 > M 라인 모양)
  - 낮에는 하늘색·파랑·빨강, 라이트를 켜면 호박색·주황·빨강
  - 브레이크를 밟으면 전체가 빨강

![M 라인의 낮과 밤](docs/img/mline.gif)

### 바. 길안내 방식

- 드라이브 뷰, 기본, 플로팅, 카드형, M 라이트

![길안내 방식](docs/img/route-2.gif)

- 밤에는 하늘색이 주황색으로 바뀜 (끌 수 있음)

![낮과 밤의 색](docs/img/night-2.gif)

- 차로, 유턴, 회전교차로, 도착 표시

![차로, 유턴, 회전교차로, 도착](docs/img/situations-2.gif)

### 사. 게이지와 드라이브 모드

- 회전수, 토크, 출력, 기어, 오일·냉각수 온도, 주행가능거리
- 드라이브 모드마다 다른 색과 분위기

![게이지와 드라이브 모드](docs/img/gauge-3.gif)

### 아. 경고

- 과속: 제한속도, 남은 거리, 구간단속 평균 속도와 남은 거리 (2.0.3)
- 사이드미러: 옆 차 경고 (**보조 표시용**, 표시가 없어도 차가 있을 수 있음)
- 주차 센서: 후진과 저속 전진 때 거리 표시

![경고](docs/img/warning-3.gif)

### 자. 그 밖에

- 차량 메뉴에서 모든 설정 (Media/Radio > **CarPlay 고급 설정**)
- HUD 영어 표시 (2.0), 미국식 단위와 날짜 · 시각 (2.0.2)
- 글자 크기 조절, 야간 색
- USB 업데이트, 이전 버전으로 되돌리기, 완전 삭제

## 2. 주변 차량 보기 안내

> **⚠ 테스트용 기능, 모든 책임은 사용자 본인에게 있음**
>
> - 긴급제동에도 쓰이는 전방 카메라의 데이터를 사용, **켰을 때 긴급제동이 평소처럼 작동하는지 확인하지 못함**
> - **안전장치가 아님**: 늦게 나오거나, 나오지 않거나, 다른 자리에 나올 수 있음
> - 예고 없이 바뀌거나 없어질 수 있음, **드라이브 뷰의 주변 차량 보기와 관련된 이슈는 받지 않음**
> - **예외**: 운전자 보조 경고가 뜨거나 제동이 평소와 다르면 안전한 곳에 세워 바로 끄고 다시 켜지 말 것, 이때만 이슈로 알릴 것 (차종, 연식, 경고 문구만)

- 켜는 곳: HUD 테마 > 주변 차량 보기 (드라이브 뷰)
- 80 km/h 이하에서만 작동
- 시동 한 번에 주행 중 30분, 정차 포함 60분까지
- 시동을 다시 걸면 꺼짐

## 3. 지원 차량

- BMW G30 (2019년식), NBT EVO iDrive 6, 순정 HUD
- 다른 차종과 소프트웨어는 확인하지 않음
- 과속 경고, 지역 이름, 지도는 한국용

## 4. 설치

### 가. 처음 설치

1) 준비: 헤드유닛 SSH 접속(ENET, `169.254.199.99`), CarPlay 정상 동작, 앱(A4A) 코딩
2) [Release](https://github.com/G30-ID6/NEXTHUD/releases/latest)에서 `G30_NEXTHUD_v2.0.5beta_install.zip` 받기
3) 아래 둘 중 하나로 설치
   - Android: [`G30_HUD_Installer_1.1.apk`](https://github.com/G30-ID6/NEXTHUD/releases/download/v1.0-beta/G30_HUD_Installer_1.1.apk)에서 zip 선택
   - Mac, Linux: zip을 풀고 `sh carplay-advanced.sh install`

### 나. 업데이트

1) zip을 USB 메모리에 풀어 차에 꽂기
2) **CarPlay 고급 설정 > 업데이트 · 관리 > USB에서 설치 후 재시작**

### 다. 지도 (선택)

- 지도 없이도 패치는 작동합니다. 실제 도로 모양·차로·교차로까지 보고 싶을 때만 넣으세요 (위 **전국 도로 지도** 참고).

1) [`G30_NEXTHUD_map_KR.zip`](https://github.com/G30-ID6/NEXTHUD/releases/download/G30-NEXTHUD-v2.0-beta/G30_NEXTHUD_map_KR.zip)을 USB 메모리에 풀어 차에 꽂기
2) 처음 한 번 자동 복사, HUD의 진행 표시가 끝날 때까지 USB를 빼지 말 것

### 라. 되돌리기와 삭제

- 정차 상태에서 **업데이트 · 관리 > 이전 버전으로 되돌리기** 또는 **패치 완전 삭제** (지도와 설정도 삭제)
- 메뉴가 사라졌거나 HUD가 나오지 않으면 USB 메모리에 `NEXTHUD_RESET` 폴더를 만들어 꽂기 (안전 모드를 풀고 자동 재부팅, 2.0.4부터)
- 메뉴 없이 삭제하려면 USB 메모리에 `NEXTHUD_REMOVE` 폴더를 만들어 꽂기 (30초 뒤 삭제)
- 같은 폴더를 쓰는 원본 CarPlay Advanced도 함께 삭제됨

## 5. 문제 알리기

- USB 메모리에 `NEXTHUD_LOG` 폴더를 만들어 꽂으면 로그 기록
- **로그에 위치와 CarPlay Wi-Fi 비밀번호가 있을 수 있음, 이슈에 그대로 올리지 말 것**

## 6. 출처

- [nbtevo-carplay-advanced](https://github.com/st1ng/nbtevo-carplay-advanced): 이 프로젝트의 바탕
- [NBT-AAD](https://github.com/Sq00ky/Supra-iDrive6-Android-Auto) (nanaisu): 플러그인과 HUD 통신 구조
- [NBT-AAD USB Tools](https://github.com/Yalozo/nbt-aad-usb-tools) (Yalozo): 설치 전 점검 방식
- [bmw-evo-id6-carplay-no-destination-voice](https://github.com/PirouetteFlip/bmw-evo-id6-carplay-no-destination-voice) (PirouetteFlip): 안심주행 안내음
- [Mapbox Navigation SDK for iOS](https://github.com/mapbox/mapbox-navigation-ios) v0.40.0 (ISC): 회전·차로 그림
- 지도: © [OpenStreetMap](https://www.openstreetmap.org/copyright) contributors, [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/) ([Geofabrik](https://download.geofabrik.de) 자료, `nexthud.map`도 같은 라이선스)
- 단속카메라: 경찰청 전국무인교통단속카메라표준데이터 (공공데이터포털)
- 지역 경계: [southkorea-maps](https://github.com/southkorea/southkorea-maps)
- 글꼴: [Pretendard](https://github.com/orioncactus/pretendard), [Great Vibes](https://github.com/googlefonts/great-vibes), [Montserrat](https://github.com/JulietaUla/Montserrat), [Michroma](https://github.com/googlefonts/Michroma-font) (OFL 1.1), [Syncopate](https://fonts.google.com/specimen/Syncopate) (Apache 2.0)

## 7. 라이선스

- [PolyForm Noncommercial 1.0.0](LICENSE): 개인·취미·연구·교육 목적만 가능, 판매와 상업적 사용 불가
- 예외와 고지: [NOTICE](NOTICE)
- 소스를 고치거나 빌드하기 전에 [AGENTS.md](AGENTS.md)를 반드시 읽을 것

Required Notice: Copyright 2026 nbtevo-carplay-advanced contributors<br>
Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (<https://github.com/Sq00ky/Supra-iDrive6-Android-Auto>)<br>
Required Notice: Copyright 2026 CopyLeftS - NEXTHUD additions and changes (<https://github.com/G30-ID6/NEXTHUD>)

- BMW, Apple, Harman 등 어떤 회사와도 관련 없음, 상표는 각 소유자의 것
