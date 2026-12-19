# G30-NEXTHUD

BMW G30(NBT EVO, iDrive 6)의 순정 HUD에 iPhone CarPlay 길안내를 그림으로 띄우는 패치다. 순정 HUD의 화살표와 글자 대신 NEXTHUD가 직접 그린 경로, 차 그림, 차로, 과속 경고, 시계·노래 정보를 보여 준다.

[nbtevo-carplay-advanced](https://github.com/st1ng/nbtevo-carplay-advanced)를 바탕으로 만들었으며, 원본의 HMI 플러그인 구조와 CarPlay 길안내 해석(iAP2) 위에 G30 HUD용 그림 표시를 새로 얹었다.

> **주의.** 이 프로젝트는 개인 학습·취미용이다. 본인 소유 차량에서만, 본인 책임으로 사용해야 한다. 헤드유닛, 차량, 보증에 생기는 일과 각 지역 법규를 지키는 책임은 모두 사용자에게 있다. 운전 중에는 절대 조작하지 않는다. 어떤 보증도 하지 않는다([LICENSE](LICENSE) 참고).
>
> 현재 버전: **G30-NEXTHUD v1.0 beta**
>
> ## 1. 무엇을 하는가
>
> ### 가. HUD 그림 표시
>
> 1) **경로 안내**: TMAP 등 CarPlay 내비가 보내는 회전 정보를 HUD 테마에 맞는 화살표로 그린다. 300 m 안에서만 좌우 회전 화살표를, 그보다 멀면 직진을 보여 주어 안내가 겹치지 않게 했다. 남은 거리, 도로 이름, 차로 표시를 함께 띄운다.
> 2) 2) **HUD 테마**: 기본(카펫)·네온·카드형·AR 등. 테마가 경로 안내 모양까지 정한다. AR 테마는 드라이브 모드(COMFORT·SPORT·ECO PRO)에 따라 색이 바뀐다.
>    3) 3) **차 그림**: 정면, 옆모습 + 바퀴 돌기, 뒷모습, 클로즈업 등. CarPlay 연결 때 시작 인사와 함께 차가 들어오는 장면, 도착 때 목적지 핀으로 다가가는 장면을 보여 준다. 깜빡이를 켜면 뒷모습으로 바꿔 표시할 수 있다.
>       4) 4) **과속 경고**: 순정 내비 경고, 경찰청 단속카메라 데이터, 또는 둘 다(순정 우선) 중에서 고른다. 경고 때는 NEXTHUD 경고 그림으로 바뀐다.
>          5) 5) **평상시 정보**: 경로가 없을 때 시간, 날짜, 노래·가수, 지역(시군구), 주행시간, 주행거리 중 원하는 항목을 윗줄·아랫줄에 따로 골라 번갈아 또는 이어서 보여 준다.
>             6) 6) **기어·드라이브 모드**: 기어(P·R·N·D·M)와 드라이브 모드 이름을 HUD에 표시한다.
>               
>                7) ### 나. 차량 메뉴(한국어)
>               
>             7) Media/Radio > **CarPlay 고급 설정**에서 모든 기능을 켜고 끈다. 설정 파일을 직접 만들 필요가 없다.
>          6) 1) **NEXTHUD**: 테마, 차 그림, 화면 정보, 길안내 방식, 과속 경고, 기어 표시, 시작 인사
>             2) 2) **업데이트 · 관리**: USB로 새 버전 설치, 이전 버전으로 되돌리기, HUD 디버그 로그
>                3) 3) 메뉴에서 현재 버전을 확인할 수 있다.
>                  
>                   4) ### 다. USB 업데이트와 로그
>                  
>                4) 1) 차량 메뉴의 **USB에서 설치 후 재시작**으로, PC나 인스톨러 없이 USB 메모리만으로 새 버전을 설치한다.
>                   2) 2) USB 메모리 맨 위에 `NEXTHUD_LOG` 폴더를 만들어 꽂아 두면, 주행 로그를 그 폴더에 계속 기록한다. 문제를 알릴 때 이 로그가 필요하다.
>                     
>                      3) ## 2. 지원 차량
>                     
>                   3) | 차량 | 헤드유닛 | 상태 |
>                   4) |---|---|---|
>                   5) | BMW G30 (2019년식) | NBT EVO, iDrive 6, 순정 HUD | 실차에서 확인함 |
>
> 다른 차종이나 소프트웨어에서는 확인하지 않았다. 원본이 지원하는 차종과 빌드는 [원본 저장소](https://github.com/st1ng/nbtevo-carplay-advanced)를 참고한다.
>
> ## 3. 설치
>
> ### 가. 준비물
>
> 1) 헤드유닛 SSH 접속이 켜져 있어야 한다(ENET, `169.254.199.99`).
> 2) 2) CarPlay가 활성화되어 있고 동작해야 한다.
>    3) 3) 차량 메뉴를 쓰려면 차량이 앱(A4A)용으로 코딩되어 있어야 한다.
>       4) 4) 처음 설치할 때는 아래 둘 중 하나가 필요하다.
>          5)    가) Android 태블릿·휴대폰 + ENET 케이블: [`release/G30_HUD_Installer_1.1.apk`](release/)
>          6)   나) Mac 또는 Linux 컴퓨터 + ENET 케이블: `carplay-advanced.sh`
>       5) ### 나. 처음 설치
>    4) 1) [`release/G30_NEXTHUD_v1.0beta_install.zip`](release/)을 받는다.
>       2) 2) G30 HUD Installer 앱에서 이 zip을 골라 설치하거나, 컴퓨터에서 zip을 풀고 그 폴더에서 아래를 실행한다.
>         
>          3) ```bash
sh carplay-advanced.sh install
```

iDrive 6에서는 길안내(HUD) 설치가 기본값이다.

3) 설치가 끝나면 헤드유닛이 재시작된다. Media/Radio > **CarPlay 고급 설정**에서 **HUD에 CarPlay 길안내**와 **NEXTHUD 켜기**를 켠다.

설치 프로그램은 바꾸기 전에 모든 파일을 백업하며, `sh carplay-advanced.sh uninstall`로 원래 상태로 되돌릴 수 있다.

### 다. 업데이트(USB)

1) 새 버전 zip을 USB 메모리에 그대로 푼다. USB 맨 위(또는 한 단계 아래 폴더)에 `nbtevo-carplay-advanced/plugin` 폴더가 있어야 한다.
2) USB를 차에 꽂고 **CarPlay 고급 설정 > 업데이트 · 관리 > USB에서 설치 후 재시작**을 누른다.
3) 진행 상황은 HUD에 표시된다. 문제가 있으면 **이전 버전으로 되돌리기**로 바로 전 버전으로 돌아간다.

## 4. 빌드

```bash
./build.sh                                    # plugin/: ARMv7 QNX 라이브러리와 메뉴 문구
python3 -m unittest discover -s tests         # 테스트 (macOS / Linux, clang 필요)
```

`plugin/`에는 빌드된 파일이 들어 있으므로 설치만 할 때는 빌드할 필요가 없다.

| 폴더 | 내용 |
|---|---|
| `src/` | 플러그인과 라이브러리 소스(NEXTHUD는 `nexthud*.h`, `rgkombi.cpp`) |
| `plugin/` | 빌드된 플러그인(설치되는 파일) |
| `release/` | 설치용 zip과 인스톨러 APK |
| `tools/` | 그림·글꼴·카메라·지역 데이터를 소스로 바꾸는 도구, HUD 시뮬레이터 |
| `tests/` | 테스트 |

변경 내역은 [CHANGELOG.md](CHANGELOG.md), 내부 동작은 [AGENTS.md](AGENTS.md)에 있다.

## 5. 출처와 감사

1) **[nbtevo-carplay-advanced](https://github.com/st1ng/nbtevo-carplay-advanced)**: 이 프로젝트의 바탕. HMI 플러그인, CarPlay 길안내 해석, 설치 프로그램, 메뉴 구조를 그대로 이어받았다. 원본 기여자들에게 감사한다.
2) 2) **[NBT-AAD](https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)** (nanaisu): HMI 플러그인 인터페이스, MOST/DSI, Ethernet KOMBI 길안내 구조(`src/kombi.h`, `src/kombitemplate.h`)
   3) 3) **[NBT-AAD USB Tools](https://github.com/Yalozo/nbt-aad-usb-tools)** (Yalozo): 설치 전 점검 방식
      4) 4) **[Mapbox Navigation SDK for iOS](https://github.com/mapbox/mapbox-navigation-ios)** v0.40.0: 회전·차로 그림(ISC)
         5) 5) **경찰청 전국무인교통단속카메라표준데이터** (공공데이터포털 15028200): 과속 경고
            6) 6) **[southkorea-maps](https://github.com/southkorea/southkorea-maps)** (KOSTAT 2018 시군구 경계): 지역 표시
               7) 7) **[Pretendard](https://github.com/orioncactus/pretendard)** (SIL OFL 1.1): HUD 글꼴
                 
                  8) ## 6. 라이선스
                 
               8) [PolyForm Noncommercial 1.0.0](LICENSE). 개인·취미·연구·교육 목적으로는 자유롭게 쓸 수 있으나, 판매하거나 상업 제품·서비스에 쓸 수 없다. 예외(Mapbox 그림, NBT-AAD 파일 등)와 필수 고지는 [NOTICE](NOTICE)에 있다.
            7) Required Notice: Copyright 2026 nbtevo-carplay-advanced contributors
            8) Required Notice: Copyright (c) 2026 nanaisu - NBT-AAD (https://github.com/Sq00ky/Supra-iDrive6-Android-Auto)
         6) BMW, MINI, Apple, Harman 등 어떤 회사와도 관련이 없으며, 이들의 후원이나 승인을 받지 않았다. BMW, iDrive, CarPlay는 각 소유자의 상표이며 이 패치가 어떤 시스템용인지 밝히는 데만 쓴다.
         7) 
