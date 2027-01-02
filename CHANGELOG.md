# Changelog

## G30-NEXTHUD v2.0.5 beta

> **드라이브 뷰의 주변 차량 보기와 관련된 이슈는 받지 않습니다.** 테스트용 기능이며, 켜기 전에 [안내](https://github.com/G30-ID6/NEXTHUD#2-주변-차량-보기-안내)를 반드시 읽을 것

- **고침 (실차 확인 전)**
  - 긴 구간단속에서 NEXTHUD 화면과 순정 화살표가 번갈아 깜빡이던 문제 (#37, #48)
    - 구간이 약 5 km 넘게 남았을 때 나타나던 증상, 이제 30 km까지 NEXTHUD 화면을 유지
- 그 밖의 기능과 메뉴는 2.0.4와 같음
- **지도**: 바뀌지 않음, 이미 설치했으면 그대로 사용 (처음이면 아래 '지도 설치')

### 설치

- `G30_NEXTHUD_v2.0.5beta_install.zip`을 USB에 풀어 차에 꽂고, CarPlay 고급 설정 > 업데이트 · 관리 > **USB에서 설치** 후 재시작
- 처음 설치는 [설치 안내](https://github.com/G30-ID6/NEXTHUD#4-설치) 참고

### 메뉴가 사라졌거나 HUD가 나오지 않을 때

재시작에 여러 번 실패하면 패치가 스스로 꺼지는 **안전 모드**가 됨 (BMW의 안전 모드가 아님)

1) USB 맨 위에 `NEXTHUD_RESET` 폴더를 만들기
2) 정차 상태에서 USB를 꽂으면 안전 모드를 풀고 자동으로 재부팅

- 2.0.4 이상이 설치된 차에서만 작동, 그 전 버전은 다시 설치

### 지도 설치 (선택)

지도 없이도 작동함. 실제 도로 모양, 차로, 교차로, 터널까지 보고 싶을 때만 설치

1) 패치를 먼저 설치
2) [`G30_NEXTHUD_map_KR.zip`](https://github.com/G30-ID6/NEXTHUD/releases/download/G30-NEXTHUD-v2.0-beta/G30_NEXTHUD_map_KR.zip)(약 50 MB)을 받아 USB에 풀기
3) USB를 차에 꽂으면 자동으로 복사, HUD에 '지도 복사 중 %' 표시
4) **'지도 복사 완료'가 나올 때까지 USB를 빼지 말 것**

- 한 번만 하면 됨, 패치를 업데이트해도 지도는 그대로 남음

> 긴 구간단속 수정은 제보 로그와 영상으로 원인을 확인하고 모의 시험만 마친 상태. 같은 증상이 또 나오면 USB 로그를 보내 주세요
> Android Auto(NBT-AAD) 실행 시 충돌 가능 (자동 실행 끄기 권장)

## G30-NEXTHUD v2.0.4 beta

> **드라이브 뷰의 주변 차량 보기와 관련된 이슈는 받지 않습니다.** 테스트용 기능이며, 켜기 전에 [안내](https://github.com/G30-ID6/NEXTHUD#2-주변-차량-보기-안내)를 반드시 읽을 것

- **고침**
  - 드라이브 뷰에서 제스처로 볼륨을 조절하면 혼자 계속 올라가거나 내려가던 문제 (#45)
  - 과속방지턱 경고가 '과속주의'로 나오던 문제: 방지턱 그림과 글자로 표시 (#44)
  - 라디오를 틀지 않았거나 음소거했는데 주파수가 나오던 문제
  - CarPlay를 듣다가 USB나 음악 컬렉션으로 바꾸면 곡 제목이 나오지 않던 문제
- **고침 (실차 확인 전)**
  - 순정 경고가 뜨고 사라질 때 HUD가 비었다가 다시 나오던 문제
  - 드라이브 뷰에서 깜빡이를 켜면 길이 옆길로 꺾이던 문제
- **새 기능**
  - **순정 차로 안내**: NEXTHUD 화면 아래에 순정 차로 안내를 함께 표시 (길안내 방식 메뉴, 기본 꺼짐)
  - **미끄럼주의 표지**: 순정 미끄럼 경고를 그림과 글자로 표시
  - **안전 모드 안내**: 패치가 안전 모드일 때 메뉴 맨 위에 알림, 누르면 해제하고 재부팅
- **달라진 점**
  - 드라이브 뷰에서 차선이 없는 곳의 바닥 빛을 밝게 변경
  - 와이드뷰의 노래 제목을 시계 크기로 키우고 가수는 숨김
  - 와이드뷰의 라디오를 FM과 주파수 두 줄로 나눠 표시
- **지도**: 바뀌지 않음, 이미 설치했으면 그대로 사용 (처음이면 아래 '지도 설치')

### 설치

- `G30_NEXTHUD_v2.0.4beta_install.zip`을 USB에 풀어 차에 꽂고, CarPlay 고급 설정 > 업데이트 · 관리 > **USB에서 설치** 후 재시작
- 처음 설치는 [설치 안내](https://github.com/G30-ID6/NEXTHUD#4-설치) 참고

### 메뉴가 사라졌거나 HUD가 나오지 않을 때

재시작에 여러 번 실패하면 패치가 스스로 꺼지는 **안전 모드**가 됨 (BMW의 안전 모드가 아님)

1) USB 맨 위에 `NEXTHUD_RESET` 폴더를 만들기
2) 정차 상태에서 USB를 꽂으면 안전 모드를 풀고 자동으로 재부팅

- 2.0.4 이상이 설치된 차에서만 작동, 그 전 버전은 다시 설치

### 지도 설치 (선택)

지도 없이도 작동함. 실제 도로 모양, 차로, 교차로, 터널까지 보고 싶을 때만 설치

1) 패치를 먼저 설치
2) [`G30_NEXTHUD_map_KR.zip`](https://github.com/G30-ID6/NEXTHUD/releases/download/G30-NEXTHUD-v2.0-beta/G30_NEXTHUD_map_KR.zip)(약 50 MB)을 받아 USB에 풀기
3) USB를 차에 꽂으면 자동으로 복사, HUD에 '지도 복사 중 %' 표시
4) **'지도 복사 완료'가 나올 때까지 USB를 빼지 말 것**

- 한 번만 하면 됨, 패치를 업데이트해도 지도는 그대로 남음

> 제스처 볼륨 수정은 G30 한 대의 통신 기록으로 확인. 드라이브 뷰를 켜고 1분쯤 지난 뒤에도 볼륨이 혼자 움직이면 USB 로그를 보내 주세요
> 이 수정으로 차에 따라 크루즈 오로라나 주변 차량이 나오지 않을 수 있음
> 방지턱 · 미끄럼주의 표지와 안전 모드 해제는 실차 확인 전
> Android Auto(NBT-AAD) 실행 시 충돌 가능 (자동 실행 끄기 권장)

## G30-NEXTHUD v2.0.3 beta

> **드라이브 뷰의 주변 차량 보기와 관련된 이슈는 받지 않습니다.** 테스트용 기능이며, 켜기 전에 [안내](https://github.com/G30-ID6/NEXTHUD#2-주변-차량-보기-안내)를 반드시 읽을 것

- **새 기능**
  - **와이드뷰**: 드라이브 뷰를 넓게 보고, 길안내 때 옆에 지도 표시 (메뉴에서 선택)
  - **크루즈 오로라**: 드라이브 뷰에서 크루즈 컨트롤이 속도를 유지하는 동안 길이 오로라 색으로 바뀜
    - 목적지가 없어도 나옴, 크루즈가 대기 중이거나 꺼지면 원래 색으로
    - 과속 경고 때는 빨간 길이 우선
    - 차가 크루즈 신호를 보낼 때만 나옴 (G30 한 대에서만 확인)
  - **구간단속 남은 거리**: 모든 테마와 길안내 방식에서 막대로 표시
  - **다음 안내 미리 보기**: 드라이브 뷰에서 이번 안내 다음의 방향과 도착 시각 표시 (#40)
  - **드라이브 뷰 게이지**: 스포츠 게이지의 토크 · RPM을 새 모양으로 표시 (#41)
  - **검은색 차**: 드라이브 뷰의 내 차 색 선택 (메뉴)
  - **지역 이름**: 읍 · 면 · 동까지 표시 (#35)
- **달라진 점**
  - 드라이브 뷰의 글자와 기어를 메탈 느낌으로, 야간 길 색은 짙은 앰버로 변경
  - M TrackView의 정보와 음악 글자색이 주행 모드에 맞게 바뀜 (#38)
  - 미국식 단위에 lb-ft와 hp 추가, 시각은 차의 시계에 맞춤 (#36)
  - 회전 안내를 조금 더 일찍 표시
- **주변 차량 보기**
  - 가드레일과 담장을 차로 표시하던 것을 줄임
  - 앞차가 좌우로 흔들리거나 다른 차가 옆으로 미끄러지던 움직임 개선
  - 뒤에서 오는 차가 멈췄다 튀어나가지 않고 이어서 움직임
  - 카메라가 정상인데도 꺼지던 안전장치 수정
  - 시동 한 번에 주행 중 30분, 정차 포함 60분까지 (이전 10분, 20분). 80 km/h 이하는 그대로
- **고침**
  - 주행 중 HUD만 꺼지던 문제: 계기판이 화면을 새로 시작하면 자동으로 다시 표시
  - NEXTHUD를 메뉴에서 빠르게 껐다 켜면 다시 열리지 않던 문제
  - 순정 카메라 경고가 끝난 뒤 길안내가 잠깐 끊기던 문제
  - 후측방 경고 때 시계와 음악이 사라지던 문제
  - 후진할 때 거리 숫자와 단위가 가려지던 문제
  - 드라이브 뷰에서 라디오와 곡명 왼쪽이 흐려지던 문제
  - 그리기 계산을 가볍게 함
- **지도**: 바뀌지 않음, 이미 설치했으면 그대로 사용 (처음이면 아래 '지도 설치')

### 설치

- `G30_NEXTHUD_v2.0.3beta_install.zip`을 USB에 풀어 차에 꽂고, CarPlay 고급 설정 > 업데이트 · 관리 > **USB에서 설치** 후 재시작
- 처음 설치는 [설치 안내](https://github.com/G30-ID6/NEXTHUD#4-설치) 참고

### 지도 설치 (선택)

지도 없이도 작동함. 실제 도로 모양, 차로, 교차로, 터널까지 보고 싶을 때만 설치

1) 패치를 먼저 설치
2) [`G30_NEXTHUD_map_KR.zip`](https://github.com/G30-ID6/NEXTHUD/releases/download/G30-NEXTHUD-v2.0-beta/G30_NEXTHUD_map_KR.zip)(약 50 MB)을 받아 USB에 풀기
3) USB를 차에 꽂으면 자동으로 복사, HUD에 '지도 복사 중 %' 표시
4) **'지도 복사 완료'가 나올 때까지 USB를 빼지 말 것**

- 한 번만 하면 됨, 패치를 업데이트해도 지도는 그대로 남음

> HUD가 자동으로 다시 나오는 기능은 사용자의 통신 기록으로 원인을 찾아 고친 것으로, 실차 확인 전. 그래도 꺼지면 메뉴에서 NEXTHUD를 껐다 켜고 USB 로그를 보내 주세요
> 회전 안내 시점과 카메라 경고가 끝난 뒤의 표시는 시뮬레이터와 주행 기록으로 확인, 실차 확인 전
> 크루즈 오로라의 신호는 G30 한 대에서만 확인, 차에 따라 나오지 않을 수 있음
> Android Auto(NBT-AAD) 실행 시 충돌 가능 (자동 실행 끄기 권장)

## G30-NEXTHUD v2.0.2 beta

- **주차장 인식 (드라이브 뷰)**: 야외 주차장도 알아보고 차로를 지움. 지금까지는 GPS가 끊겼을 때만 판단
  - 나란히 붙어 선 차가 보일 때 (주변 차량 보기를 켰을 때만), 그 사이에 주차 칸 선 표시
  - 전에 주차했던 자리에 왔을 때
  - 차선 없는 곳에서 천천히, 핸들을 크게 돌릴 때
- **지역 이름**: CarPlay 지도 앱을 켜지 않아도 차의 위치로 표시 (#35, CarPlay는 연결되어 있어야 함)
- **M 라이트 · M 라인 게이지 구간**: 메뉴에서 기본, 여유, 스포츠 중 선택 (#35, 게이지 · 기어 메뉴)
  - 여유: 공회전 때 첫 칸이 조금만 참
  - 스포츠: 회전수를 높여야 빨강까지 참
- **단위 · 날짜**: 메뉴에서 미터법 또는 미국식(mph, ft, mi, °F, in), 날짜 · 시각은 기본(24시간제) 또는 미국식(12/30/2026, 9:23 AM) 선택 (#36, HUD 언어 · 단위 · 날짜 메뉴)
  - HUD의 큰 현재 속도 숫자는 차가 그리므로 차량 설정에서 변경
- **고침**
  - 순정 과속 경고가 화면을 새로 그릴 때 우회전 화살표와 HUD 화면이 번갈아 나오던 문제 (#37)
  - 낮인데도 전조등이 켜져 있으면 야간 색으로 나오던 문제: 차의 낮/밤 신호를 따름
  - 주변 차량 보기에서 뒷모습이 보이는 앞차가 우리를 마주 보는 모습으로 나오던 문제
  - 도로를 달리다 지하주차장에 들어가면 주차장으로 바뀌지 않던 문제
  - 출발할 때 GPS가 늦게 잡히면 도로에서도 주차장으로 남아 있던 문제 (25 km/h를 넘으면 도로로)
  - 라디오 주파수가 두 번 나오던 문제 (FM 99.3 · 99.3 MHz → FM 99.3)
- **주차 위치 저장**: 드라이브 뷰를 쓸 때 주차한 자리를 최대 24곳까지 **차 안에만** 저장. 밖으로 보내지 않고 USB 로그에도 넣지 않으며, 패치를 삭제하면 함께 지워짐
- **지도**: 바뀌지 않음, 이미 설치했으면 그대로 사용 (처음이면 아래 '지도 설치')

### 설치

- `G30_NEXTHUD_v2.0.2beta_install.zip`을 USB에 풀어 차에 꽂고, CarPlay 고급 설정 > 업데이트 · 관리 > **USB에서 설치** 후 재시작
- 처음 설치는 [설치 안내](https://github.com/G30-ID6/NEXTHUD#4-설치) 참고

### 지도 설치 (선택)

지도 없이도 작동함. 실제 도로 모양, 차로, 교차로, 터널까지 보고 싶을 때만 설치

1) 패치를 먼저 설치
2) [`G30_NEXTHUD_map_KR.zip`](https://github.com/G30-ID6/NEXTHUD/releases/download/G30-NEXTHUD-v2.0-beta/G30_NEXTHUD_map_KR.zip)(약 50 MB)을 받아 USB에 풀기
3) USB를 차에 꽂으면 자동으로 복사, HUD에 '지도 복사 중 %' 표시
4) **'지도 복사 완료'가 나올 때까지 USB를 빼지 말 것**

- 한 번만 하면 됨, 패치를 업데이트해도 지도는 그대로 남음

> 주차장 인식은 실제 주행 기록과 시뮬레이터로만 확인, 실차 확인 전
> 우회전 화살표 문제(#37)는 통신 기록으로 원인을 찾아 고친 것으로, 실차 확인 전. 그래도 나오면 USB 로그를 보내 주세요
> 가게 앞에 차들이 나란히 주차된 좁은 길을 천천히 지나면 주차장으로 볼 수 있음
> Android Auto(NBT-AAD) 실행 시 충돌 가능 (자동 실행 끄기 권장)

## G30-NEXTHUD v2.0.1 beta

- **HUD 테마 'M 라인'**: 정보 줄 위의 가로 삼색 게이지 (#31)
  - 모양 3가지: 곡선, 가는 선, M 사선
  - 브레이크 때 전체 빨강, 과속은 경고 글자로만
  - 야간 색: 호박 → 주황 → 빨강
- **고침**: 드라이브 뷰 길안내 중 과속 경고가 뜨면, 사이드미러 경고가 다른 테마의 주황색 그림으로 나오던 문제
- **지도 (선택)**: 넣지 않아도 패치는 그대로 작동함. 바뀌지 않았으니 이미 설치했으면 그대로 사용 (처음 넣으려면 [v2.0 beta의 지도](https://github.com/G30-ID6/NEXTHUD/releases/download/G30-NEXTHUD-v2.0-beta/G30_NEXTHUD_map_KR.zip))

> M 라인은 시뮬레이터로만 확인, 실차 확인 전
> Android Auto(NBT-AAD) 실행 시 충돌 가능 (자동 실행 끄기 권장)

## G30-NEXTHUD v2.0 beta

**드라이브 뷰, 전국 도로 지도, 주변 차량 보기**

> 제한된 환경에서만 실차 확인, 처음에는 정차 상태에서 확인 권장
> Android Auto(NBT-AAD) 실행 시 충돌 가능 (자동 실행 끄기 권장)

### 1. 새 기능

- **드라이브 뷰**: 내 차 뒤에서 본 도로 위에 길안내 표시 (#18)
  - 가야 할 차로는 파란 길로, 갈림길 앞에는 이정표
  - 밤 화면, 과속 때 빨간 길
- **전국 도로 지도**: 차로, 교차로, 터널, 지하차도, 고가도로, 요금소 표시
- **주변 차량 보기 (테스트용)**: 앞쪽과 옆쪽 차량 표시, 기본 꺼짐
- **HUD 영어 표시** (#29)
- **차 그림**: 선 그림에서 실사 그림으로 변경

### 2. 고친 것

- CarPlay를 늦게 연결하면 HUD가 켜지지 않을 수 있던 문제 수정 (순정 내비가 먼저 HUD를 쓰던 경우)
- M TrackView에서 회전수 숫자와 토크 글자가 겹치던 문제 수정
- 깜빡이 표시의 끝이 HUD에서 잘리던 문제 수정

### 3. ⚠ 주변 차량 보기를 켜기 전에

- **테스트용 기능**, 예고 없이 바뀌거나 없어질 수 있음
- **모든 책임은 사용자 본인에게 있음**, 이 기능의 이슈는 받지 않음
- 긴급제동에도 쓰이는 전방 카메라의 데이터를 사용, **켰을 때 긴급제동이 평소처럼 작동하는지 확인하지 못함**
- 안전장치가 아니며, 표시가 없어도 차가 있을 수 있음
- 80 km/h 이하에서만, 시동 한 번에 주행 중 10분, 정차 포함 20분까지 작동
- **예외**: 운전자 보조 경고가 뜨거나 제동이 평소와 다르면 안전한 곳에 세워 바로 끄고 다시 켜지 말 것, 이때만 이슈로 알릴 것 (차종, 연식, 경고 문구만)

### 4. 설치

- 패치: `G30_NEXTHUD_v2.0beta_install.zip`, 이전 버전과 같은 방법
- 지도 (선택): `G30_NEXTHUD_map_KR.zip`을 USB에 풀어 꽂으면 처음 한 번 자동 복사 (약 60 MB). 넣지 않아도 되며, 없으면 단순한 도로로 표시
- 문제가 있으면 **업데이트 · 관리 > 이전 버전으로 되돌리기**

### 5. 참고

- 차로와 위치는 추정값이라 실제와 다를 수 있음, 3차로 이상인 도로는 확인이 부족함
- 로그에 위치와 CarPlay Wi-Fi 비밀번호가 있을 수 있음, 이슈에 그대로 올리지 말 것
- 지도 데이터: © OpenStreetMap contributors (ODbL 1.0)

## G30-NEXTHUD v1.7.8 beta

**과속 경고 거리 수정, M 트랙뷰 토크·온도 표시**

> Android Auto(NBT-AAD) 실행 시 충돌 가능 (자동 실행 끄기 권장)
> 실차 확인 전 버전, 처음에는 정차 상태에서 확인 권장

### 1. 고친 것

- **과속 경고 거리**: 시동 후 두 번째 경고부터 남은 거리가 나오지 않던 문제 수정 (#28)
- **라디오 표시**: 라디오에서 USB로 갔다가 돌아오면 방송국 이름이 나오지 않던 문제 수정
- **깜빡이 겹침**: 거리 크기를 크게 했을 때 깜빡이가 숫자와 겹치던 문제 수정
- **과속 경고 겹침, 잘림**: 길안내 중 남은 거리가 오른쪽 깜빡이와 겹치거나 좁은 자리에서 글자가 잘리던 문제 수정

### 2. 새 기능

- **M 트랙뷰 차량 정보**: 토크, 출력, 오일 온도, 냉각수 온도, 주행가능거리 표시 (#27)
  - 켜는 곳: 게이지 · 기어 > M 트랙뷰: 토크 · 온도 · 주행가능 (기본 꺼짐)
  - 켜면 날짜와 음악 줄 대신 표시, 게이지가 위면 아래에, 아래면 위에 배치
  - 길안내 중에는 표시하지 않음
- **과속 경고 크기**: 보통, 크게 선택 (글자 크기 및 야간 색) (#24)

### 3. 참고

- 토크 눈금의 끝은 200Nm에서 시작해 그 차에서 나온 최대 토크에 맞춰 늘어남
- 출력(kW)은 토크와 회전수로 계산한 값
- 차량에 따라 온도나 주행가능거리가 나오지 않을 수 있음 (-- 표시)
- 문제 발생 시: 업데이트 · 관리 > 이전 버전으로 되돌리기

## G30-NEXTHUD v1.7.7 beta

**차량 정보 끊김 대응, 라디오·USB 음악 표시, 메뉴 정리**

> Android Auto(NBT-AAD) 실행 시 충돌 가능 (자동 실행 끄기 권장)

### 1. 고친 것

- **차량 정보 끊김 대응**: 기어, 깜빡이, 센서 값이 오지 않으면 다시 요청 (#26)
  - 원인 확인용 기록을 헤드유닛에 저장 (nexthud_car.log, USB 로그에 포함)
- **길안내 중 화면 깜빡임**: 길 정보가 잠깐 끊겨도 길 화면 유지
- **날짜 잘림**: 모든 테마에서 양 끝이 잘리지 않게 수정
- **드라이브 모드 이름**: ADAPTIVE가 표시되지 않던 문제 수정

### 2. 새 기능

- **라디오·USB 음악**: CarPlay 음악이 없을 때 방송국 이름이나 곡 제목 표시 (시험 중)
- **드라이브 모드별 M 트랙뷰**: COMFORT, SPORT, ECO PRO, ADAPTIVE마다 게이지 색과 분위기가 다름
- **야간 색**: 라이트를 켜면 순정 HUD 색감으로 (COMFORT, 메뉴에서 끌 수 있음) (#23)
- **전진 중 거리 표시**: 좁은 길에서 앞쪽 센서 거리 표시, 가운데 60cm, 모서리 100cm (#23)

### 3. 화면

- **과속 경고**: 카메라 아이콘 추가, 과속 중에는 글자만 깜빡임 (#24)
- **M 트랙뷰**: 과속해도 게이지 색 유지, 색이 바뀌는 회전수를 낮추고 평소와 길안내를 통일 (#24, #25)
- **비상등**: 거리 표시 중에는 차 그림의 램프로 표시

### 4. 메뉴

- **게이지 · 기어**, **글자 크기 및 야간 색**으로 묶어 정리, 고른 설정은 그대로 유지
- 기타는 **KOMBI 차로 설정**으로 이름을 바꿔 길안내 방식으로 이동

### 5. 참고

- 실차 확인 전 버전, 처음에는 정차 상태에서 확인 권장
- 문제가 있으면 업데이트 · 관리 > 이전 버전으로 되돌리기
- 라디오·USB 음악은 차량에 따라 나오지 않을 수 있음
- 차량 정보가 계속 나오지 않으면 재부팅 전에 USB 로그 수집 권장

## G30-NEXTHUD v1.7.6 beta

**M TrackView 회전수 숫자 강조, 길안내 차선 정리, 메뉴 아이콘 추가**

> Android Auto(NBT-AAD) 실행 시 충돌 가능 (자동 실행 끄기 권장)

### 1. 새 기능

- **M TrackView 회전수 숫자**: 1,000rpm마다 표시, 현재 회전수에 가까운 숫자일수록 크게 (#21)
  - 평상시와 길안내 게이지 모두 적용, 가솔린 / 디젤에 맞춤
- **메뉴 아이콘**: CarPlay 고급 설정 앞에 HUD 아이콘 (#22)
- **드라이브 모드 이름**: ADAPTIVE, COMFORT+, SPORT+를 제 이름으로 표시
  - ADAPTIVE: 색이 천천히 흐르는 효과

### 2. 길안내

- 기본·M 라이트: 차선을 조금 좁게, 차로 화살표를 차로와 같은 기울기로 표시
- 깜빡이가 교차로 선이나 게이지와 겹치지 않게 위치 조정
- 사이드미러 경고 그림이 HUD 가장자리에서 가려지지 않게 안쪽으로 이동 (평상시 포함)

### 3. 메뉴

- **CarPlay 전체 화면** 삭제 (iDrive 6에서 쓰지 않음, 켜 두었으면 자동으로 꺼짐)
- **HUD에 CarPlay 길안내** 삭제, 항상 켜짐으로 고정
  - 꺼 두었던 경우 업데이트 후 다시 켜짐
  - HUD 표시를 끄려면 NEXTHUD > NEXTHUD 켜기 해제

### 4. 참고

- ADAPTIVE, COMFORT+, SPORT+의 구분 값은 추정이라 해당 모드가 있는 차에서 확인 필요
- 실차 확인 완료

## G30-NEXTHUD v1.7.5 beta

**길안내 중 과속 경고에 남은 거리 표시**

> Android Auto(NBT-AAD) 실행 시 충돌 가능 (자동 실행 끄기 권장)

### 1. 바뀐 것

- **길안내 중 과속 경고**: 단속 지점까지 남은 거리 표시 (#17)
  - 제한속도를 알 때: 80km/h 400m
  - 과속 중: 과속주의 350m
- 평상시 화면은 기존과 같음 (80km/h 구간 400m)

### 2. 참고

- 순정 내비 경고가 거리를 보내 줄 때만 표시, 단속 구간 안에서는 표시되지 않음
- 카드형은 회전 지점 가까이에서 자리가 좁으면 거리 생략
- 시뮬레이터에서 확인, 실차 미확인

## G30-NEXTHUD v1.7.4 beta

**길안내 중 아랫줄에 게이지 추가. 선택적 업데이트**

> Android Auto(NBT-AAD) 실행 시 충돌 가능 (자동 실행 끄기 권장)

### 1. 새 기능

- **길안내 게이지** (NEXTHUD > 화면 정보 > 길안내 아랫줄 > 게이지)
  - 끔(기본)
  - 기어만 (기존 "기어만 표시", 설정 자동 이동)
  - 스포츠 게이지: 토크, 회전수, 기어
  - 회전수 막대 + 정보: 막대 아래에 노래 등 고른 정보 표시
  - M TrackView: 작은 회전계와 기어
- 회전수에 따라 색 변화, **엔진 종류**(가솔린 / 디젤)에 맞춤
- 게이지를 켜도 사이드미러 경고는 겹치지 않는 자리에 표시

### 2. 고친 문제

- 평상시 스포츠 게이지에서 세 자리 토크 숫자가 원과 겹치던 문제 수정

### 3. 참고

- **카드형**은 자리가 없어 적용되지 않음
- 스포츠 게이지·M TrackView를 고르면 노래 등 아랫줄 정보와 남은 거리 막대는 표시되지 않음
- **차량 데이터 받기**가 켜져 있어야 함
- 시뮬레이터에서 확인, 실차 미확인

## G30-NEXTHUD v1.7.3 beta

**테마별 시작 화면, 사이드미러 경고 모양 선택, 글자 크기 메뉴 추가**

> Android Auto(NBT-AAD) 실행 시 충돌 가능 (자동 실행 끄기 권장)

### 1. 새 기능

- **시작 화면**: 테마마다 다른 NEXTHUD 시작 화면, 테마를 바꿀 때도 표시
  - 12월 26일~1월 5일: Happy New Year 5초 뒤 시작 화면
- **사이드미러 경고 모양** (NEXTHUD > 경고): 자동차(기본) / 삼각형 / 주황색 빛(이전 모양) (#15)
- **글자 크기** (NEXTHUD > 글자 크기) (#16)
  - 거리 크기: 보통 / 크게
  - 교차로·현재 위치 크기: 거리와 같이(기본) / 보통 / 크게
  - 정보글자 크기: 보통 / 크게

### 2. 길안내

- 기본·M 라이트: 차로 정보가 없을 때 차선을 길 바로 옆에 가늘게 표시
- 카드형: "다음 회전" 글자 대신 회전 화살표 표시
- 회전 화살표 시작 거리를 바꾸면 거리 글자 크기도 바뀌던 문제 수정
- "보통"일 때 300 m 안의 거리 글자가 이전보다 조금 작음 (이전 크기: "크게")

### 3. 후진 화면

- 뒤쪽에만 물체가 있으면 확대 표시
- 깜빡이를 실제 램프 모양으로 변경

### 4. 메뉴

- **기어 표시**: 끔 / 왼쪽 세로만 남김
- **평상시 아랫줄·길안내 아랫줄**에 "기어만 표시" 추가 (윗줄·아랫줄 기어를 쓰던 차는 자동으로 옮겨짐)
- 차로 표시 시작 거리, 경고창 아래 차로 표시를 **기타** 메뉴로 이동
- **재시작해서 적용**을 맨 아래로 이동

### 5. 확인 상태

- 실차 주행 로그 확인 완료, 새 오류·재부팅 기록 없음

## G30-NEXTHUD v1.7.2 beta

**사이드미러 경고가 나오지 않던 문제 수정. 업데이트 권장**

> Android Auto(NBT-AAD) 실행 시 충돌 가능 (자동 실행 끄기 권장)

### 1. 고친 문제

- **사이드미러 경고**가 나오지 않던 문제 수정
- 기어 레버의 **D / S / M 구분**이 되지 않던 문제 수정
  - 대상: v1.7~v1.7.1 beta, HUD만 설치한 차(iDrive 6 기본)
- "HUD에 CarPlay 길안내"를 끄면 사이드미러 경고도 꺼지던 문제 수정

### 2. 설치 방식 통합

- HUD만 설치 / 전체 설치 구분 삭제, 모든 차에 같은 프로그램과 메뉴 설치
- 이미 설치한 차: 평소처럼 업데이트하면 자동 적용, 설정 유지
- HUD만 설치했던 차에 추가로 보이는 메뉴
  - **차로 표시 시작 거리**: "항상, 모든 교차로 (TMAP처럼)" 선택 가능
  - **CarPlay 전체 화면**: 기본 꺼짐, 지원하지 않는 헤드유닛 버전에서는 변화 없음
  - **경고창 아래 차로 표시 (시험)**

### 3. 확인 상태

- 설치·업데이트 과정 모의 시험 완료, HUD만 설치했던 실차 미확인
- 사이드미러 경고는 사각지대 경고 기능이 있는 차에서만 표시

## G30-NEXTHUD v1.7.1 beta

들어갈 수 없던 메뉴 세 개를 고치고, 길안내를 더 잘 보이게 했다. **업데이트를 권한다.**

> Android Auto(NBT-AAD)가 실행되면 충돌할 수 있음 (자동 실행 끄기 권장)

### 고친 문제

- **엔진 종류, 경고, M 라이트 굵기** 메뉴에 들어갈 수 없던 문제를 고쳤다. v1.6.1 beta부터 HUD 전용 설치(iDrive 6 기본)에서 생긴 문제다. (#13)
- 후진 중 비상등이나 깜빡이가 거리 숫자와 겹치던 문제를 고쳤다. 이제 차 그림의 모서리가 깜빡인다. (#12)
- 후진 중 앞뒤 물체의 거리가 비슷하면 거리 숫자가 위아래로 튀던 문제를 고쳤다. (#12)

### 길안내

- 차선을 흰색으로 바꾸고 조금 굵게 했다. 길 색과 글자 색도 더 진하다. 길과 차선은 멀어질수록 흐려진다. (#12)
- **다음 회전 크기**를 작게·보통·크게 중에서 고른다. 기본은 이전과 같은 작게이며, 보통은 약 1.5배, 크게는 약 2배다. (#12)
- **회전 화살표 시작 거리**를 300 m·500 m·1 km·항상 중에서 고른다. 기본은 이전과 같은 300 m다. '항상'은 거리와 관계없이 처음부터 회전 화살표를 보여 준다. (#12)
- 두 메뉴는 **NEXTHUD > 길안내 방식**에 있다.
- 플로팅의 깜빡이를 다른 방식과 같은 높이로 올렸다.

### 그 밖에

- M 라이트의 빛이 차오르는 회전수를 낮췄다. 가솔린 1000 / 2000 / 4000, 디젤 750 / 1500 / 3000 rpm.
- 드라이브 모드 값 1은 SPORT, 7·8은 ECO PRO로 보여 준다. **추측한 값이므로** 다르게 나오면 알려 주기 바란다.
- 기어를 왼쪽에 세로로 표시할 때 COMFORT 글자가 기어를 덮지 않는다.

이 버전의 변경은 시뮬레이터에서 확인했고, 실차에서는 아직 확인하지 못했다.

## G30-NEXTHUD v1.7 beta

사이드미러 사각지대 경고가 HUD에 나오고, 기어를 D·S·M으로 구분하며, 크리스마스·새해 시작 화면이 생겼다. **업데이트를 권한다.**

> Android Auto(NBT-AAD)가 실행되면 충돌할 수 있음 (자동 실행 끄기 권장)

### 사각지대 경고

- 사이드미러의 경고등이 켜지면 HUD의 그쪽 가장자리가 주황색으로 빛난다. 그쪽으로 깜빡이를 켜면 빠르게 깜빡인다. 후진 화면에는 나오지 않는다.
- 사각지대 경고가 있는 차에서만 나온다. 차에는 읽기만 한다.
- **보조 표시다.** 미러보다 조금 늦고, 차가 값을 주지 않으면 꺼진다. 빛이 없어도 옆이 비었다는 뜻이 아니므로 미러를 직접 본다.

### 기어 표시

- 레버 위치를 직접 읽어 D·S·M을 구분한다. M/S로 옮기면 S, +/-를 쓰면 M이다.

### 시즌 시작 화면

- 12월 20~25일은 Merry Christmas, 12월 26일~1월 15일은 Happy New Year가 인트로 대신 10초 동안 나온다. 후진하거나 출발하거나 경고가 뜨면 바로 끝난다.
- 시작 인사말은 없앴다. **인트로 보여주기**는 NEXTHUD 메뉴로 옮겼다.

### 안심주행 적용 (테스트중)

- 목적지 없이 달릴 때도 CarPlay 안내음(단속 카메라 등)이 나오게 한다. **업데이트 · 관리 > 안심주행 적용(테스트중)**, 기본은 꺼짐이며 재시작하면 적용된다.
- 순정 파일은 고치지 않는다. 한 곳만 바꾼 복사본을 켤 때마다 대신 쓴다. 바꿀 위치를 찾지 못하는 차에서는 아무것도 바꾸지 않는다.
- CarPlay 프로그램이 시작한 뒤 2분을 버티지 못하는 일이 세 번 이어지면 스스로 순정으로 돌아간다.

### 그 밖에

- M TrackView 게이지가 엔진 종류를 디젤로 고르면 6까지만 나온다.

### 고친 문제

- 순정 경고가 아주 짧게 떴다 사라지면 다음 경고까지 HUD 그림이 나오지 않던 문제를 고쳤다.
- D로 돌아와도 M이 남던 문제를 고쳤다.
- 유턴과 좌회전(우회전)을 함께 할 수 있는 차로의 화살표가 겹치지 않는다. 한 기둥에서 위아래로 갈라진다.

G30 한 대로 실차에서 확인했다. 안심주행 적용은 실차에서 켜고 끄는 것을 아직 확인하지 못했다.

## G30-NEXTHUD v1.6.1 beta

**선택 업데이트다.** v1.5.1 beta 이하를 쓰고 있으면 차로 화살표 오류 수정(v1.6 beta)이 들어 있으므로 권한다.

> Android Auto(NBT-AAD)가 실행되면 충돌할 수 있음 (자동 실행 끄기 권장)

### 새 테마: M 라이트

- M 삼색 빛 세 줄이 엔진 회전수에 따라 하늘 → 파랑 → 빨강 순서로 차오른다.
- 과속하면 세 줄이 모두 빨간색이 되고, 브레이크를 밟으면 아래에 빨간 줄이 켜진다.
- 깜빡이도 M 삼색 `<<<` `>>>`로 나온다.
- 굵기 4가지: 얇은 선(기본), 굵은 선, M 줄무늬 (띄움), M 줄무늬 (붙임)

### 길안내

- 길안내 방식에 **M 라이트**를 추가했다. 기본(카펫)과 같은 모양에 색만 M 색이다.
- 300 m보다 멀 때 다음 회전을 글자 대신 화살표 모양과 거리로 보여 준다(기본·M 라이트·플로팅).
- 차로 바닥 화살표가 차선을 따라 더 기울어진다. 길안내 중 깜빡이는 거리 숫자와 떨어지게 조금 내렸다.

### 스포츠 게이지

- M 라이트 테마에서는 스포츠 모드의 아래 계기가 M 색의 얇은 고리 모양으로 나온다.
- **화면 정보 > 스포츠 게이지**를 켜면 다른 드라이브 모드에서도 아래 계기가 나온다(모든 테마).
- **화면 정보 > 엔진 종류**에서 가솔린(기본)·디젤을 고른다. 디젤은 계기의 회전수 범위가 낮아진다. 디젤차는 직접 골라야 한다.

### 그 밖에

- 메뉴를 정리했다. 과속 경고와 거리 경고를 **경고** 하나로 묶고, 기어 표시를 **화면 정보**로 옮겼다.
- USB 업데이트 줄에 버전 숫자가 빠지고 `[beta]`로만 나오던 것을 고쳤다.
- 카메라 앞에서 제한속도를 지킬 때 켜지는 헤드라이트를 녹색에서 연한 하늘색으로 바꿨다.

모의 주행과 정차한 실차에서 확인했다. 새 길안내 화면은 실차 주행으로는 아직 확인하지 못했다.

## G30-NEXTHUD v1.6 beta

**업데이트를 권한다.** v1.5.1 beta 이하에는 차로 화살표가 가면 안 되는 방향만 보여 줄 수 있는 오류가 있다.

> Android Auto(NBT-AAD)가 실행되면 충돌할 수 있음 (자동 실행 끄기 권장)

### 길안내

- 차로 화살표에서 가야 할 방향이 빠지던 오류를 고쳤다. 내비가 보낸 방향을 모두 그리고, 갈 방향은 청록색으로 표시한다.
- 내비가 다음 안내로 먼저 넘어가도, 회전할 때까지 지금 회전을 유지한다(유턴·회전교차로 포함, KOMBI 방식 제외).
- 다음 회전의 차로를 놓치거나, 지나간 교차로의 차로가 남던 문제를 고쳤다.
- 9차로 이상에서도 갈 차로가 나온다. 목적지 직전의 회전을 먼저 안내한다.

### 길안내 화면

- 플로팅: 왼쪽 화살표가 오른쪽처럼 보이던 모양과 겹침을 고쳤다.
- 기본(카펫): 차로 화살표가 차로를 따라 기울어진다.
- 카드형: 도로를 새로 그려 길이 차로를 따라가고 거리감이 생겼다. 깜빡이는 `<<<` `>>>`로 바꿨다.

### 구간단속 평균 속도 (새 기능)

- 구간단속 안에서 평균 속도를 보여 준다. 평균이 제한속도를 넘으면 빨간색이다.
- 경찰청 자료에서 시작과 끝이 확실한 261개 구간에서 나온다. 참고용이며 실제 단속 값과 다를 수 있다.

### 그 밖에

- 기어를 왼쪽에 두었을 때 차 그림과 아래 글자의 가운데를 맞췄다.
- 클로즈업에서 헤드라이트가 번쩍일 때 나오던 흰 줄을 없앴다.
- 앞이 가까운 채 P에 놓으면 후진 화면과 'R'이 남던 문제를 고쳤다.

모의 주행으로 확인했고, 실차에서는 일부만 확인했다.

## G30-NEXTHUD v1.5.1 beta

**선택 업데이트다. v1.5 beta처럼 꼭 올려야 하는 버전은 아니다.** v1.4 beta 이하를 쓰고 있으면 재부팅 방지(v1.5 beta)가 들어 있으므로 권한다.

### 플로팅 길안내

- 깜빡이를 세로 막대에서 `<<<` `>>>` 시퀀셜로 되돌리고, 도로 양옆에 두어 플로팅 화살표와 겹치지 않게 했다.
- 도로를 좁히고 항상 가운데에 둔다(화면 끝까지 퍼지고 회전 방향에 따라 옆으로 밀렸다). 플로팅 화살표가 가장 커졌을 때도 차선과 겹치지 않는다.
- 차로 바닥 화살표를 짧게 하고, 자기 차로와 같은 기울기로 차선 안에만 그린다.

### 패치 완전 삭제

- 업데이트 · 관리 > **패치 완전 삭제**: 두 번 확인한 뒤 패치, 메뉴, 설정, 로그, 백업을 지우고 재시작한다.
- 메뉴가 나오지 않는 차: USB 맨 위에 `NEXTHUD_REMOVE` 폴더를 두면 30초 뒤 삭제한다(USB를 빼면 취소).
- 바꾸는 도중 실패하면 전부 되돌린다. 순정 파일이 원본과 다르면 원본 백업은 남긴다.
- 모의시험만 했고 실차에서는 아직 확인하지 못했다.

## G30-NEXTHUD v1.5 beta

**재부팅 방지가 핵심인 버전이다. 주행 중 헤드유닛이 저절로 재부팅된 적이 있으면 꼭 올릴 것.**

### 재부팅 방지

- **원인(가장 유력).** 헤드유닛 화면(HMI)의 모든 플러그인은 일꾼 스레드 4개(`Looper`)를 함께 쓴다. 순정 코드의 결함으로 이 가운데
  하나가 깨우는 신호를 놓치면, 나머지가 쉬지 않고 헛돌며 화면 쪽 CPU를 다 써 버린다. 화면이 멈추고, 감시 장치(watchdog)가 헤드유닛을
  재부팅한다. 두 시간 주행 중 재부팅된 차의 기록이 이 상태와 맞았고, 다른 프로젝트(NBT-AAD PR #370)도 같은 원인을 찾았다.
- **깨우기.** 2초마다 빈 일을 하나 보내, 신호를 놓친 스레드가 있어도 바로 깨어나게 한다. 대답이 없으면 0.3초마다 다시 보낸다.
- **막히면 풀어 주기.** 3초 넘게 막히면 헛도는 스레드의 우선순위를 화면보다 낮춰 화면이 멈추지 않게 하고, 풀리면 10초 뒤 되돌린다.
- **짐 덜기.** 차량 데이터(기어, 깜빡이, 센서)가 올 때 공용 스레드에서는 값만 받아 두고, 파일 쓰기와 기록은 NEXTHUD의 전용 스레드가 한다.
  쓰지 않던 차량 데이터 20가지는 더 받지 않는다.
- **USB 로그의 부담 줄이기.** 수집기가 여러 개 겹쳐 돌지 않는다. 3 MB가 넘는 충돌 기록은 복사하지 않고, 같은 기록을 두 번 복사하지 않는다.
- 막힌 적이 있으면 `nexthud_looper.log`에 남는다. 그래도 재부팅되면 업데이트 · 관리 > **차량 데이터 받기**를 끄고 비교해 볼 수 있다.
- **확인된 범위.** 실차에서 17분 주차 시험: 깨우기가 계속 돌았고(대답 0.05초, 최대 0.1초) 막힘도 재부팅도 없었다. 재부팅을 겪은 차의 장시간
  주행은 아직 확인하지 못했다. 재부팅이 다시 생기면 `NEXTHUD_LOG` 기록과 함께 Issue로 알려 줄 것.

### 고친 것

- 메뉴에서 NEXTHUD를 껐다 켜면 재부팅할 때까지 HUD가 나오지 않던 문제. 켜면 바로 다시 열고, 열지 못하면 이유를 기록하며 계속 다시 시도한다.
- 과속 경고: 경로가 없을 때도 경고 글자를 윗줄에 보여 준다. 숫자 없는 "과속주의"도 빨간색으로 표시하고, 순정 내비가 알려 주는 남은 거리를 쓴다.
- 긴 노래 제목의 양 끝이 잘려 보이지 않게 부드럽게 사라진다.
- 길안내 중 왼쪽 기어 글자를 조금 올리고 화살표에서 떨어뜨렸다.
- 카드형·플로팅 길안내의 그리기를 가볍게 했다.

### 바뀐 것

- **HUD 테마와 길안내 방식을 따로 설정한다.** 테마를 바꿔도 고른 길안내 방식이 그대로 남는다.
- 네온 테마를 없앴다. 네온을 쓰던 차는 기본 테마로 열린다.
- 쓰지 않는 메뉴와 코드, 그림을 정리했다.

## G30-NEXTHUD v1.4 beta

- The HUD no longer goes off and comes back (about 0.9 s) while CarPlay runs: a state written between NEXTHUD's clock and its read
  had a time a few ms ahead, the unsigned age went round to 4 billion and read as "CarPlay gone (no state for 15 s)". A time ahead
  of ours is fresh now; the state's age is logged at every close.
- M TrackView: over the limit of a warning the lit part of the rev band turns red, its brightness breathing; back under the limit
  its own colours again.
- A warning with no limit in it ("과속주의"), or with the car's speed not known: no red any more (the headlights of the car
  pictures and the M TrackView band stay as they are). With a limit as before: the headlights green under it, red over it.

## G30-NEXTHUD v1.3 beta

- No stray green or white line on the HUD after an install or a menu restart: NEXTHUD clears the HUD (the guidance cancelled, so
  the cluster, which stays on through a head unit restart, drops the picture) before restart.sh restarts the head unit (it waits
  up to 5 s for the answer; no restart within 60 s: NEXTHUD opens again).
- Old backups cleaned up: after an install (USB or G30 HUD Installer) only the newest 2 dated backups in
  /var/opt/carplay-advanced-backups stay ("originals", the system files the first install kept, and a failed rollback's are never
  removed). Before a USB install the free space is checked and logged: too little, the oldest backups go first, still too little,
  "저장 공간 부족" on the HUD and nothing changes. At a boot with less than 40 MB free, rghook.log.1 goes and rghook.log over 1 MB is
  started again (else over 6 MB).
- Menu: HUD 테마 > M TrackView 게이지 위치: 위 (the info lines below, as before) or 아래 (the info lines at the top, the gauge at the
  bottom ending above row ~140, the gear small under its right end, the turn signal at the top corners).
- With the gear column at the side (기어 표시: 왼쪽), the car moves right beside it (12 px; the close-up 24 px), with its lamps, turn
  signals, floor light, the turn to its rear and the rear view: the column no longer covers it.

## G30-NEXTHUD v1.2 beta

- M TrackView: the info lines (song, artist, time, place ...) under the rev band (they were not shown in this theme); the top one
  to the right edge under the gear, the bottom one inside the turn signal's arrows; both fade out at their sides.
- M TrackView: the band's light coloured by its place: light blue, white, yellow, orange, red towards the red zone.
- M TrackView: the gear 24 px higher, under the band's 8 (D3 and the like met the top line).
- M TrackView: the turn signal small at the bottom corners (it was over the band).

## G30-NEXTHUD v1.1 beta

- The car's pictures redrawn (the driver's chosen drawings, tools/nexthud): the greeting from intro_sheet9.png (90 .. 15 degrees,
  the front wheels steered towards the driver), all 89 px high, one drawing a frame (no blending), its last the front car itself, on
  a path from tables (slowing down, turning over the last 65 %); the side view's wheels turn.
- The front car's tyres with their tread (car_off.png, car_on.png: every front picture).
- The turn to the rear: its first half with straight wheels (rot_sheet6.png), its second from rear_sheet2.png, the rear car its
  180-degree cell; no change of size; the tail lights lit with the headlights during the turn.
- The reverse view's turn up (top_sheet2.png): the lower right, the camera and the third brake light drawn whole, the lines as wide
  as the front car's at every step.
- Lamps where the car has them (the driver's photos): front, the headlight's outer lower edge and the mirror's strip, with the
  driver's rays; rear, the turn signal the top bar (a thin strip on the inner lamp, the top wedge of the outer one) and the mirror's
  lamp, the tail and brake lights the lower bars; solid shapes. The turn signal lights all at once, 350 ms on, 350 off (no sweep).
- The close-up's way in drawn at 15 sizes between the front car and the close-up, each inked at its own size (the lines 1.0 ..
  1.3 x the front car's), packed as runs of black and literal pixels (89 KB, 175 KB unpacked) and unpacked when drawn: no jump in
  the lines as it starts to come near, no blur on the way.
- New theme **M TrackView** (HUD 테마): idle, the driver's rev band lit up to the engine speed with the gear under its 8 (D or, in
  manual, a light-blue M, and the gear number as large); the intro: the three stripes fly in one by one, a light sweeps over them,
  they leave to the right (red first), the band sweeps 0 -> 8 -> the engine speed. Its route guidance is the chosen 길안내 방식
  (기본 by default; its own ground road and its pictures went).
- Route: what is left of the route is a thin bar at the bottom (no more "남은 거리" text beside the junction's distance): it fills
  as the car drives (its whole the most seen on this route, raised on a reroute), a light head, the destination a fine ring with a
  red dot, the distance small (14 px) beside it; within 60 m the arrival screen instead. Shown where 남은 거리 is set to show.
- Floating: the lanes and the road's edges under the darts, below them (no overlap: the darts kept above the road); the darts' row
  0.8 as wide; the turn signal as the edge bars (it met the darts).
- A change in the menu (길안내 방식 and the other NEXTHUD settings) applies at once, also during a route (was within 2 s); the
  route style's "표시 안 함" tick now shows in the menu.
- Menu: the cards theme is gone from HUD 테마 (a kept one draws the basic theme); 길안내 방식 has "표시 안 함 (평소 화면)": the usual
  screen stays during a route; "시작 인사 켜기" is now "인트로 보여주기" (off: no intro at start or after a theme change); a new page
  거리 경고 (자동 / R 기어에서만 / 끄기); the gear lever test is gone.
- Speed warnings (a user: cut off on the right beside a long turn distance): one form with the limit first, "80km/h 구간",
  "80km/h · 250m", "30km/h 보호구역", "80km/h 단속", the car's own warning text too when its limit can be read; a shorter form
  ("80km/h 단속", "30km/h 보호") where the line is narrow. Red only over the limit, as before.
- Section checks (a user: the warning stayed when the end camera was not passed): paired with the nearest end camera ahead when the
  section starts; it ends there, or 1 km farther from it than the car has been (another road), or after 15 minutes when no end camera
  was found (40 minutes otherwise).
- Distance screen (a user: bollards at a traffic light switched to it): automatic now means no route on show and only the front middle
  sensors; or in R only, or off (R still shows the reverse view).
- Reverse: the distance alone, without its box.
- USB log: every minute the memory of mm-ipod, HmiMain3D, Connectivity and our helper (mem.txt), and every crash dump or watchdog
  report of the unit copied once (dumps/), to find the cause of a user's three resets.
- Releases: a version tag (G30-NEXTHUD-v...) builds, checks the 8-byte alignment and puts the install zip on its GitHub Release
  (.github/workflows/release.yml).

## G30-NEXTHUD v1.0 beta

The versions start again from v1.0 beta (the line before it ended at v3.81).

- The drive mode's name as the driver's own pictures over the car, 2.6 s, no box: SPORT in red neon shoots in from the left with a
  motion trail, a light sweeps across it, it speeds off to the right; COMFORT (thin white) and ECO PRO (blue, with COMFORT's light
  haze behind it) rise softly from below, a slow light sweep, fade away. The car's lines behind the letters are made fainter.
- Gear M: shown only for an upshift while the car stands (the car's own speed, CDS driving.speedActual, 0 for at least 1 s); M ends
  in 1st at a standstill for 3 s. (v3.81 showed M in D: the gearbox shifted 1 -> 2 while starting off.)
- The USB logger no longer copies the head unit's car pictures (vehicle_img, vehicle_G30).

## G30-NEXTHUD v3.81

- The G30's own pictures (read from the head unit, tools/nexthud/g30), drawn as light over the screens, nothing else changed:
  A the car's floor shadow from above as a soft light in the car's shape under the reverse view's top car; B the welcome light
  carpet on the floor under the car with the headlights' flash (intro, close-up), above the line of text; C the lens flare on each
  headlight with the flash.
- Reverse: the R alone (no box, no plate).

## G30-NEXTHUD v3.80

- The drive mode's name: the letters alone over the car, fading in and out (no box, no streaks): SPORT large in red, COMFORT /
  ECO PRO small in their colour.
- The intro in the drive mode's colour from its first frame: the car's values (they come ~0.3 s after the HUD opens) waited for up to
  2 s, else the last drive's mode (kept in nexthud_last_mode); the tint set at once when the mode first becomes known (it swept in
  from white only as the car came near).
- Floating darts: left / right turns as five darts (three for a slight turn), the usual shape (v3.79 drew them long), fading out to
  both ends of the row.

## G30-NEXTHUD v3.79

- Lane marks: one size (22 px tall) in every lane count, finer paint (1.5 units, was 2: at the bottom they blurred into blobs on the
  HUD), a soft glow round the lanes to take.
- Floating darts: left / right turns (60 degrees and more) drawn long (1.6 x the half height) and spread; up to 32 px half height at
  the turn (22 for the long ones, within the HUD's width).
- The drive mode's name 2.5 s when it changes: SPORT large in red with speed streaks and a flash; COMFORT / ECO PRO a plain pill.
- Gear: M in D's place when manual is known (a gear change at a standstill) until P / R / N or 1st at a standstill for 3 s; S is
  never shown (the car's values do not tell it).
- USB logger: the G30 vehicle folder copied even without du (2026-12-19: "? kB", nothing copied); copied again where it was missing.

## G30-NEXTHUD v3.78

- Intro: the side car (the drive-in and the turn to the front) drawn with the same lines as the front car (v3.65's ink: one width,
  area-averaged); they were thickened by a 5 / 7 px filter and shrunk with Lanczos. The rear turn frames too.
- Floating route style, straight on: the darts' stream starts above the lane marks (6 px clear), upright straight above their
  lane's mark (it ran up the lane through the marks, leaning).

## G30-NEXTHUD v3.77

- USB logger: a beat after every file it copies (the first copy, rghook.log.1 included, took minutes without one: the keeper saw no
  beat for 90 s and started another logger, again and again, 2026-12-19 14:40 .. 14:47, so the 3-minute steps never came).
- The car's own pictures (vehicle_G30) copied first, 1 minute after the stick is found (was 3, never reached), at most 10 minutes;
  the HUD notes "차량 그림 | USB로 복사 중" and "복사 완료"; the full vehicle search once per stick.

## G30-NEXTHUD v3.76

- The passed-turn hold measured from the course on the approach (more than 70 m before the turn): when TMAP's 0 m comes after the
  turn is already made (2026-12-19 14:43: the course already north) nothing is held; otherwise it lets go at 70 % of the turn, or
  after 60 m / 15 s at most (v3.73 kept a made turn 150 m, 19 s: "after the first right turn no route").
- Floating darts: 5 px at 300 m .. 26 px at the turn, growing faster near it, the row coming down the road as it nears (row 50 .. 76);
  each floats up and down 3 px in a slow wave; they point at most 90 degrees to the side (a sharp turn pointed down and back).

## G30-NEXTHUD v3.75

- Floating route style: the lane marks stay at the bottom (they rose with the distance into the darts' row); the darts' row is level
  and fitted between the distance's line and the marks (4 px clear), smaller only if it must be. Nothing overlaps.

## G30-NEXTHUD v3.74

- Lane marks: each upright, narrowing to its own middle (they leaned to the road's vanishing point: an outer lane's straight arrow
  read as a diagonal); diagonal ways (20 .. 70 degrees) as a stem going on at 45 degrees with the head that way (were drawn as
  right-angle turns).

## G30-NEXTHUD v3.73

- Floating route style: the turn as three darts in a row pointing its way (30 .. 150 degrees), no bending path; their size by the
  distance (half height 9 px at 300 m .. 22 px at the turn), a light running through them in the turn's way.
- The passed turn held until the GPS course has turned 80 % of it (was 60 %); with the course known only that (or 150 m, 25 s) lets
  it go, without it 70 m or 15 s; also held when the distance jumps up from near the turn (the next maneuver of the same type).
- Lane marks on the road redrawn as Korean road paint: straight + turn as one stem with the turn branching off low and a smaller
  head, clear of the straight head (it ran into it); the marks 0.56 as tall as wide on the road (0.375 squeezed them together).
- Arrival from the side: the wheels roll forward (their step was by the distance left: backwards).

## G30-NEXTHUD v3.72

- The HUD no longer goes off and on when the state stops for a few seconds (2026-12-19 14:21: 5 s, closed and opened 1 s later):
  an open HUD stays through a gap of up to 15 s (no route or warning meanwhile); the gap's length is logged.
- Gear lever test: S and M only (D S D M M+ M- D, seven steps, 115 s); the rest is known (P 3, N 1, R 2, D 5..12).
- USB log: the G30's own vehicle assets (widgetasset/vehicles/G30 and G31: the iDrive's PDC car model and textures, and its car
  previews) copied once per stick to NEXTHUD_LOG/vehicle_G30, read only, at most 200 MB each.

## G30-NEXTHUD v3.71

- Turn signal: the 700 ms cycle counted from the signal's start (it was the clock's: the first blink began in its middle, lit at once,
  the sequence only from the second or third); the loop wakes at each lamp change while a signal is on (it slept 250 ms between:
  each blink a different length, worst in the close-up theme), so every blink is 350 ms lit, 350 ms dark, on both sides alike.
- Gear test's log copy: the USB logger answers the request inside the interfaces' sample too (the 2026-12-19 14:14 test ended during
  it: no copy for minutes); with no USB logger (no NEXTHUD_LOG folder) the HUD says "USB 로그 없음" at once instead of waiting.

## G30-NEXTHUD v3.70

- Gear lever test (2026-12-19: the logs on the stick stopped at step 4 twice, a minute or more before the test's end): at the end
  NEXTHUD asks the USB logger for a copy at once (nexthud.logwant) and shows "로그 저장 중 · USB 빼지 마세요" until it is done, then
  "저장됨 · USB 빼도 됩니다" (6 s).
- USB logger: the minute in 5 s steps (the request above copied at once); the small logs (carplaymenu.log, nexthud.log, ...) copied
  and put in place first, then rghook.log; rghook.log.1 (3 MB) only when it changed (its copy took so long that pulling the stick
  lost every new copy).

## G30-NEXTHUD v3.69

- Turn signal (the driver's video: front, rear, front within 3 s): the rear view after the signal has been on 4 s (was 2.8 s: a
  signal of about 3 s turned just as it ended and came straight back); once at the rear it stays at least 1.5 s. Each turn of the
  view is logged ("turn view: ...") with how long the signal was on.

## G30-NEXTHUD v3.68

- Route: TMAP gives the next maneuver at 0 m, at the junction's entry (the 2026-12-19 log), before the turn is made: a turn passed
  within 40 m stays on the screen at 0 m until the car's GPS course has turned 60 % of it, 60 m are driven, or 12 s (logged).
- Turn signal: the plain screen no longer swings front / rear / front while a signal is on (the rear view's own animation looked like
  the signal going off: the hold restarted). The start counts from the signal coming on.
- Speed warning: no turn to the rear; the front car blinks amber, the warning's red headlight off on the signal's side while lit.
- Hazards: the CDS value flickered 3 0 3 0 3 0 at the first press and then stayed 0 while the lamps blinked; such a flicker now
  holds the hazards on (CarPlayMenu) until a steady 3 ends, a left / right signal, another flicker or 90 s (logged).
- Floating route style: the darts alone (no road, no junction lines, no glowing strip over the lanes); the lanes to take by their
  marks' colour.
- The left edge chevrons: placed inward of the tip (the inner one was off the screen), lit from the middle out like the right.

## G30-NEXTHUD v3.67

- tools/sim: the NEXTHUD browser simulator. The same NEXTHUD source built for WebAssembly (build_sim.sh: clang wasm32, binaryen
  Asyncify) with a small libc that keeps the state, car and menu files in memory; page/index.html drives them (route, lanes, turn
  signal, brake, gear, PDC, warnings, menu settings), replays nexthud.log / carplaymenu.log and flags pixels outside the HUD, route
  restarts and gaps. Not part of the car's files.
- src/nexthud.h, src/pipscreen.h: NEXTHUD_SIM guards for the simulator only (the car's build is unchanged byte for byte).

## G30-NEXTHUD v3.66

- CarPlayMenu subscribes driving.steeringWheel and logs it (once a second, with its count): whether it comes and how, before the
  floating arrows follow the car's turning (read only).
- The close-up's front turn signal keeps its mirror's lamp (small pieces were dropped as rays; the front's mask already removes them).

## G30-NEXTHUD v3.65

- The car pictures' lines clean (the front, its turn-signal and close-up pictures, the rear): each drawing's lines thinned to their
  middle line and drawn again at one width (1.3 px at the picture's size) with a soft edge, then area-averaged (was: the lines
  thickened by a 5 px filter and shrunk with Lanczos: uneven weights, ringing). The lamps keep the drawings' own shapes, so the turn
  signal and the brake light up where the drawing has them.

## G30-NEXTHUD v3.64

- The brake lights as before v3.63 (any brakeContact value, Auto Hold included: the driver keeps it).
- The warning's red no longer on the tail lights: during a speed warning they blinked red while driving, as the brake would (the
  headlights alone show the warning).

## G30-NEXTHUD v3.63

- The brake lights by the pedal's bits of brakeContact only (1, 2, 4: 3 its first touch, 7 pressed); 8 and 16 are a hold (24: Auto
  Hold at a standstill, lit 27 s in the 2026-12-19 log with no foot on the pedal).

## G30-NEXTHUD v3.62

- Turn signals amber everywhere, as the car's own: the car pictures' lamps, the route's edge chevrons, the cards' bars (the cards'
  route screen's own bottom arrows gone: the bars show it).
- The rear car clean: drawn unlit, its lamps over it as shapes (a bright rim, a faint glass inside, a soft glow outside): the tail
  lights at 55 % with the headlights, the brake full, the turn signal amber swept out; the drawings' rays round the lamps left out
  (pieces under 24 px, the close-up's under 80); the close-up rear the same.

## G30-NEXTHUD v3.61

- Turn signal: held 250 ms after the CDS value goes to 0 (was 900: the value is the stalk's, steady while on), the rear view back
  0.3 s after it ends (was 1.5 s); a light touch (three blinks, ~2 s in the log) blinks on the car as it is: the rear only once the
  signal has been on 2.8 s.
- Turn lamp full white, on or off (no fade: a dim white showed warm, orange, on the HUD); lamp pixels only on the car's own lines.
- The edge arrows crisp line chevrons (two strokes, a bright core, a faint glow) instead of filled wedges.
- No streak across the lamps in the headlight flash (the white line at the start).
- At a warning the lamps blink (0.35 s of 0.6 s): green under the limit, red over it or with no limit known.
- The route start under a warning (it blanks the HUD a moment): once when it comes, a change of its text at most every 15 s (the text
  flips several times a warning).

## G30-NEXTHUD v3.60

- Turn signal over the red tail light: its pixels cleared first and its halo only over dark pixels (white over red, fading, showed
  orange): white, grey, off.
- At a warning (the car's or a camera's) the lamps red, pulsing once a second: the headlights' LED lines (lit even by day) and the
  tail lights.
- Route turn signals: three chevrons lit one after the other from the inside out (90 ms apart), fading together; the tip 17 px in
  (was 11: the left one outside the HUD's sight), the low row 4 px lower; the cards' screen: three bar segments at x 12 lit top down
  (was one bar at x 7), its left text at x 20.
- 플로팅 turns: the darts along a path, straight up the road, a smooth bend (radius 30 px) into the turn's heading (30 .. 120 degrees),
  then on that way, each turned along it and smaller farther up (was a diagonal row); half height 13 .. 20 px.

## G30-NEXTHUD v3.59

- Error check: the car file (CarPlayMenu -> NEXTHUD) 1280 bytes (NEXTHUD reads 1300), and a record cut at its longest still ends with
  its "end" line (at their longest the raw values could have filled 1152: NEXTHUD would have taken no record at all).

## G30-NEXTHUD v3.58

- 카드형 route screen: the turn signal a green light bar down the edge (v3.57 moved its arrow beside the way: it still met it).

## G30-NEXTHUD v3.57

- Reverse: each zone with an object a field of light from the bumper out to its arc (brighter towards it), a bright rim with a white
  core and a glow; its colour going smoothly green -> amber -> red with the distance; under 30 cm a soft pulse (was a blink); a zone
  with nothing a fine faint line; a cool floor light under the car and a faint scan running out from the rear bumper; the distance in
  a dark glass pill with a rim in its colour, at the screen's side of its zone with a leader line (it lay over the car and the arcs);
  "센서 대기 중" / "물체 없음" one short line at the bottom left (it ran over the rings); the R box with a soft rim.
- Overlaps: the cards' route screen draws no gear column (it ran over the street, the turn's name and what is left; the gear at the
  bottom left instead), and its turn signal a slim green light bar down the screen's edge on its side (the arrows ran over the street's name, then the
  way's picture).

## G30-NEXTHUD v3.56

- The lamps eased instead of switched, and the lit pictures' filled blobs and drawn rays no longer drawn (the unlit car, its lamps over
  it; lamp pixels only on the car's lines):
  - headlights: the LED lines lit white-blue with a faint haze, fading up / down over 400 ms (front, close-up, warning car);
  - turn signal: on in 50 ms, swept out from the car's middle over 150 ms, out over 150 ms, a soft halo; that side's headlight dimmed
    while it is lit (white on the blue LED reads); the edge arrows two slim chevrons with a glow, lit inside first;
  - brake: on in 80 ms with a red halo, out over 250 ms, over the tail lights (rear, close-up rear).

## G30-NEXTHUD v3.55

- The headlights' flash (the intro's, the close-up's): eased in time (each pulse on in 60 ms, held 120 ms, dying away over 300 ms; a
  faint afterglow to 1.6 s; the intro at 40 ms frames, was 120 ms steps); the unlit picture's LED lines lit white-blue (no filled
  blobs or drawn rays), a cool haze round each lamp, an outboard hot spot and a fine anamorphic streak (none over the grille).

## G30-NEXTHUD v3.54

- Carpet: a turn's head smaller (1.7 x 1.1 of the width; straight on as before), its tip 14 px in from the sides (it lay long and flat
  out to the edge).
- Neon: no hollow in the head on a slanting turn (it sat askew).
- The flat pictures (U-turn, roundabouts and the rest) as glass: a translucent body, a bright rim, a soft glow.
- Scrolling lines (the greeting, the warning, the song): their ends faded over 12 px; moving at 40 .. 80 ms a frame (was 250 ms).
- Sport: no torque ring without the torque.

## G30-NEXTHUD v3.53

- 카드형: no solid head at the way's end; the way runs on 12 px, narrowing to a point and fading out.

## G30-NEXTHUD v3.52

- Far off (over 300 m) a turn or U-turn named "다음 회전"; anything else still "다음 안내".
- Every text in Pretendard SemiBold (SIL OFL 1.1, tools/nexthud/fonts), set on Noto Sans CJK KR Bold's baseline and line height
  (the layout unchanged).
- Smoother moving arrows: their frames by the drawing's cost on the head unit, every 40 ms (under 12 ms a frame on average), 60 ms
  (under 20 ms) or 80 ms as before; the average and the longest logged once a minute while they move.

## G30-NEXTHUD v3.51

- 플로팅 straight on: each dart no wider than its lane at its row (7/8 of it), so the leaning darts of a side lane stay in their lane
  and two or three lanes' streams no longer overlap.

## G30-NEXTHUD v3.50

- Gear lever test (menu 업데이트 · 관리 > 기어 변속 시험 시작): the HUD shows the steps (5 s to get ready, then P D S M M+ D S D P,
  15 s each, the seconds left); CarPlayMenu logs every change of the gear values with the time and, at the end, each candidate's
  count and last value. Read only: nothing goes to the car.
- 20 CDS candidates for the lever's D / S / M subscribed and logged only (start-stop, cruise, DSC, key, parking brake, FDR,
  eco, engine info / status, PWF, FAS, pedal, speed, acceleration: the last three once a second); never in the car file.
- 플로팅: the turn's darts at half strength from 300 m, full at 260 m (they faded in from nothing over 300 .. 220 m, after the
  straight darts were gone at 300 m: about 80 m with next to nothing).
- CDS log lines with the time; the rpm with the gear and the shift indicator once a second the whole drive.

## G30-NEXTHUD v3.49

- Reverse: the rear middle's distance beside the rear bumper (on its zone's side), and no label lower than row 104 (under the
  bumper it went below the HUD's sight).

## G30-NEXTHUD v3.48

- A turn from several lanes to take: one bend (from the lane nearest the turn's side), the other lanes to take glowing (v3.43's
  bends side by side overlapped); straight on still a carpet up each.
- 플로팅 straight on: each dart points up its lane towards the vanishing point, leaning as the lane's lines do.
- Just driving (no route): no warning picture (the car shows its own limit sign); during a route the warning stays as it was.
- The car's warning: our route start only when it comes (or its text changes), not at each of the BMW navigation's rewrites under
  it (every 4 .. 5 s: the HUD blanked each time); our picture back when it ends.

## G30-NEXTHUD v3.47

- USB log: v3.46's CarPlay list-limit collection taken out again (YouTube Music gives CarPlay no queue at all: nothing for the car
  to unlock).
- Sport's red softer (236, 96, 112; its floor light 196, 70, 88), the basic and the close-up theme.
- Eco pro sky blue (120, 198, 255; was a deep blue) in the close-up, and now in the basic theme too (its car and floor light).

## G30-NEXTHUD v3.46

- Sport: the rpm in a middle-size font (kMid, 0.7 of the big one; tools/nexthud_assets.py).
- USB log: the CarPlay list limit (YouTube Music's lists cut short while driving), read only: at 2 minutes the CarPlay settings
  files (carplay.ini and the like) and the CarPlay programs themselves (Connectivity, /opt/conn/bin/carplay) copied to
  carplay_limit/ with a listing; every minute the system log's lines on limits, driving and the speed threshold appended to
  carplay_limit_slog.txt with the time.

## G30-NEXTHUD v3.45

- The basic theme's car without the halo (v3.44's neon effect); its sport red and the colour change stay.
- Sport: the torque and the rpm as two ring gauges (30 segments, 270 degrees, a soft glow; the rpm's green / amber / red with its peak
  held, the gear in it) and the rpm large between them with a line under it, all flashing from 6000 (was two numbers and a bar).

## G30-NEXTHUD v3.44

- 플로팅 straight on as draft B: three darts a lane, far apart (none over another), one place every 1.5 s.
- The carpet's head as part of the carpet: its glass and its bright edges, no white rim or core.
- Reverse: no words and no big figure; the nearest distance small ("45cm") just outside its arc, away from the car.
- Sport: the rpm and torque panel in every theme, in the info lines' place (10 rows lower, under the whole car).
- The basic theme's car: sport a neon red with a red halo and floor light; the other modes white with a faint cool halo.
- The close-up theme's sport colour the same neon red.
- A drive mode change: the new colour opens out from the car's middle to both sides (1.4 s, eased), a soft 48 px edge with a
  fine glint of light along it, the halo swelling and settling (the basic and the close-up theme).

## G30-NEXTHUD v3.43

- Several lanes to take: 기본 / 클로즈업 a carpet up each (turning side by side), 플로팅 a stream up each (straight on), 카드형 the way
  as wide as them.
- The lanes sooner: the iPhone's held set of this junction drawn too (until it is passed); a change of the lanes goes to NEXTHUD at
  once (was at most every 500 ms).
- The lane marks on the road half as tall (as paint, not standing up).
- The turn signal's arrows during a route small at the top corners, off the road.
- 플로팅: straight-on darts 1.4 x larger; the turn's row five darts (was eight).
- The car's warning: red and blinking only over the limit in its text, else amber and steady; under it our picture reclaimed
  sooner (1 s / 0.25 s, was 3 s / 1 s) and its state sent at once.
- The arrival: with 60 m or less left of the route the arrival screen (by what is left); a route ending within 60 m of its end shows
  "도착" for 3 s.
- Over 300 m the next guidance's distance small and named ("다음 안내 1.4km"), the big figure only within 300 m (road and cards).
- Reverse: where the nearest is in words under its distance ("뒤 오른쪽"), a pointer at its arc, that arc drawn over the others.
- S / M: driving.drivingStyle read and logged too.
- Every gear / drive-mode change logged with its time (the S / M search; the brake's changes had used the log's 120 lines up).
- Menus: "›" (a slimmer angle) in front of a page's name instead of ">".

## G30-NEXTHUD v3.42

- The close-up theme: the headlights flash twice only once the zoom has ended (the entrance's own flash left out in this theme; no
  hazards), each a quarter second, then an afterglow.

## G30-NEXTHUD v3.41

- 기본 route: the flowing chevrons go along the whole way, round the bend and out to the head, turning with it (were on the
  straight shaft only).

## G30-NEXTHUD v3.40

- 카드형 route: the way as glass (fainter at the bottom, fuller towards the head), fine white rims, the head with a bright rim and a
  pale core, a band of light running up it; the road's white right edge gone (it read as a lane line at the end).

## G30-NEXTHUD v3.39

- The turn shown only within 300 m (was 1 km); farther the way is drawn straight on (every route style).
- 플로팅's slant (keep left / right, 45 and 30 degree exits): its row lower and kept between the distance (row 46) and the bottom
  line, fading out at both ends (it rose into the gear row and sank into the song).

## G30-NEXTHUD v3.38

- The AR theme is gone (a stored AR theme shows as 기본); its floating darts stay as the route style 플로팅.
- The close-up theme: arrived and fully zoomed, the hazards blink twice (with the headlights' flash); none while it comes.
- The turn signal white (front and rear); the brake and tail lights stay deep red.
- The basic route (carpet): the chevrons flow smoothly every frame, fading in and out, each over a soft glow; a band of light runs
  along the carpet; the head with a bright rim and a pale core.
- The arrival: "도착" without its box (side view and road view); the side car from 300 m, its distance carried on by the car's speed
  between the iPhone's figures and its place eased every frame, its wheels turning.
- 플로팅: eight darts, larger and closer together as the turn nears (one height apart at 300 m, 0.6 at the turn), faster (1 s .. 0.6 s).
- A theme change plays the entrance in the new theme's look (neon: the cyan car and its halo).
- Parking sensors: PDCRangeFront2 / Rear2 read (eight zones, cm; 253 nothing, 254 off) into the view's six.
- The cards theme: solid cards (brighter face, rounded, rim, a coloured tab; the song's with ♪).
- The close-up theme: sport a deep ruby red, eco a sapphire blue (comfort white), the brightest lines with a light sheen; every car
  picture of the theme in that colour (the entrance, the turn round, backing away, the rear).
- Parking: the view when slow with something within 60 cm (out again over 90 cm).
- The close-up theme: a new drive mode's colour sweeps across the car from the left (1.2 s) with a soft band of light at its edge.
- S / M gears: driving.shiftIndicator read and logged (driving.gear never says S or M); the gear as S1 / M2 once a log shows its form.
- Every car picture refined: thinner lines (tools/nexthud_assets.py: the thickening 9 -> 5 px at the drawings' size), the turn
  signals' strips narrower.

## G30-NEXTHUD v3.37

- Menus: ">" in front of a page's name ("> HUD 테마"); "차로 표시 시작 거리" and "경고창 아래 차로 표시" at the bottom of the CarPlay
  settings page.
- The basic and the close-up theme: the turn and straight on as the carpet on the road again (the floating darts in neon and AR).
- 길안내 방식: 기본 (the carpet), 플로팅 (floating darts), 카드형 (the cards' screen), KOMBI. A theme change sets the theme's own
  (basic / close-up: 기본, neon / AR: 플로팅, cards: 카드형); it can be changed apart after.
- The close-up theme: the car white in comfort, blue in eco pro, red in sport; it comes forward in 1 s (was 0.5 s); arrived, its
  headlights flash twice with a bloom and a streak of light, then an afterglow.
- The neon theme: a halo round the car (its lines blurred, pink to cyan, breathing).
- Lamps: the headlights LED white-blue, the turn signal a yellow amber, the tail and brake lights a deep red.
- The cards theme: the cards as panels (a faint glass face, a bright top edge, a cyan bar on the left).
- The cards theme's route: with a turn the street stays left of the picture (the way's head ran over it).
- Parking sensors: sensors.PDCRangeFront2 / Rear2 too (the first pair never came); with values, the parking view also when slow
  (under 8 km/h) and something within 50.

## G30-NEXTHUD v3.36

- The car picture menu is gone: the car picture follows the theme. The checkbox "깜빡이 때 뒷모습으로" moved to the HUD theme page.
- The close-up theme is back (fifth choice): the basic theme with the car brought close, in the drive mode's colour. Turned round for
  the turn signal, the rear is shown close too (the side shown backs away, the car turns, the other side grows). No backing away
  for the signal any more.
- Drive modes by the log: 4 comfort, 3 sport, 9 eco pro (2 sport plus).
- Torque: -1 Nm is shown (missing only when its line is missing).
- Keep left / right and 45 or 30 degree exits: the turn darts tilted 45 degrees, the row climbing to that side.
- Menus: the ">" rows first, the checkboxes under them (NEXTHUD, CarPlay settings).

## G30-NEXTHUD v3.35

- The theme 카펫 is named 기본 (Basic).
- Basic (and neon, AR) lanes (the driver: "draw the lane information well and use it"): the lane marks bolder and the lanes to take bright (status 2 full, 1 most, the rest dim); the lanes to take glow as a strip up the road to the junction; straight on, the darts go up the lane to take (towards the vanishing point), not the road's middle.
- Cards theme, from the driver's photos:
  - The song and the street overlapped: the street 4 rows lower, both 240 px wide at most.
  - The gear and the distance's unit were cut off at the HUD's bottom and right edge: the orange line 6 rows up, the gear 8 up, the distance 7 up and ending at x 256.
  - The turn signal's arrows overlapped the guidance: in this theme they sit in the bottom band between the gear and the distance.
  - The road's lines and the way looked too different: every road line has a soft glow under it, as the way does.
- Not yet: the theme chosen in the menu not applying (the photos show the cards screen with 카펫 ticked): the next log shows what the menu wrote and what NEXTHUD read. AR diagonal arrows: after the log's guidance types.
- Checks: no new imports, no misaligned buffers in the 9 libraries, no __aeabi divisions, all screens inside the HUD's sight.

## G30-NEXTHUD v3.34

- Drive modes (the driver, 2026-12-18: comfort showed SPORT, sport COMFORT, eco COMFORT+): the car's numbers are read as 4 comfort, 2 sport, 9 eco pro (from those three); 3 sport plus, 5 comfort plus, 6 adaptive by their places, to be confirmed by the next log. The sport panel and every mode colour go by this.
- Torque: shown when negative (the engine braking: it vanished as "-" before); "-" only when none came. The big font has a minus sign.
- AR Sport panel: the torque and the rpm side by side, the same big size (Nm, rpm), the gear small at the top left. The rpm bar: 24 lit segments with a glow, the rpm eased (no jumps), green / amber from 4800 / red from 6000, the last second's highest held as a segment, the whole bar flashing as a shift light from 6000 rpm; redrawn every 80 ms.
- The close-up moved from the HUD theme to the car picture: 정면 + 클로즈업 and 뒷모습 + 클로즈업 (the theme gone; a stored theme 7 is carpet). No more close-up whatever the car picture. The close-up car is in the drive mode's colour (comfort pale blue, sport red, eco teal; its lamps keep theirs) and eases into a new mode's colour; its floor light too. The rear close-up grows to new 1.7 x rear drawings (kCloseRearPic: off, tail, brake, the signals) and shows its lamps close; it backs away only for reverse.
- Greetings: the front (+ close-up) drives in from the right, turns to the driver and (close-up) comes on closer; the rear drives in, turns away, drives off into the distance and comes back (0.6 s each), then (close-up) grows on.
- Straight on: the turn's glass darts pointing up the road, the near one up to 56 px wide (was 26), spaced so none overlaps, the second lit with the band of light.
- The darts float all together, slowly (2 s, 2 px): one phase each read as a wave.
- Checks: no new imports, no misaligned buffers in the 9 libraries, no __aeabi divisions, all screens inside the HUD's sight (close-up on and off), menu XML whole.

## G30-NEXTHUD v3.33

- The 3D car pictures are gone (the driver: "all of it looks wrong: back as it was"): v3.31 and v3.32 taken out whole. The option 3D 차 그림 (흰색), its menu checkbox and text, the rendered pictures, the render tools and the model's credit are removed; every car picture is the driver's drawings again. Everything else is v3.30 (the glass darts, the USB install and log fixes of v3.28).
- Checks: no new imports, no misaligned buffers in the 9 libraries, no __aeabi divisions, all screens inside the HUD's sight.

## G30-NEXTHUD v3.32

- 3D 차 그림 (흰색), everywhere (the driver: "the front and rear too, all the same, when white is chosen"): with the option on, the still front (lights off / on, the turn signals), the still rear (off, tail, brake; the signals), the close-up theme's front and the AR theme's bumper are 3D as well. The model is the LCI and the driver's 2019 car is not, so they are drawn over as the pre-LCI car: two separate rounded kidneys with chrome rims and slats, the twin corona rings and the eyebrow in the headlights (lit: yellow-white, glowing), the front signal in the eyebrow and on the mirrors, red tail-light lenses (tail and brake brighter, with a glow; the signal in the lower part, amber), the plates blank. The turns to the rear and up to the top view use the same tail lights.
- The top view lost the car's rear (the camera saw 4.5 m of a 4.94 m car): its frames are rendered wider, and the renderer now refuses a picture that touches its edge.
- All 3D pictures rendered 5 degrees up (was 9: the still front came out too tall for rows 2 .. 90). The still front and rear are 112 x 89; the close-up grows from the still's width to its own.
- libcpprobe.so 1.92 -> 2.27 MB.
- Checks: no new imports, no misaligned buffers in the 9 libraries, no __aeabi divisions, all screens inside the HUD's sight (option on and off).

## G30-NEXTHUD v3.31

- New option: 3D 차 그림 (흰색) (menu: 차 그림, a checkbox; nexthud_car3d, off by default). The car pictures rendered from a 3D G30 model, its paint white and shaded (the driver chose the shaded look of three drafts): the side view (idle, the side car's drive-in, the arrival, its wheels turning), the turn from the side to the front (the greeting), the turn to the rear (the turn signal, reverse) and the turn up over the rear to the top view with the tail lights off and lit (reverse, the PDC view). The still front and rear stay the driver's drawings, as does the close-up theme: the model is the LCI, the driver's 2019 car is not; the turns cross-fade into them as before.
  - tools/nexthud_render3d.py renders them once (pyrender, EGL) into tools/nexthud/3d; tools/nexthud_assets.py packs them (16 colours, 4 bits a pixel). Each is scaled to the drawing's height, so the turns keep the drawings' sizes and places.
  - Credit (CC BY 4.0) in NOTICE: "BMW 5-Series Sedan (G30) LCI" by Mona x Supercars.
- libcpprobe.so 1.67 -> 1.92 MB.
- Checks: no new imports, no misaligned buffers in the 9 libraries, no __aeabi divisions, all screens inside the HUD's sight (also with the option on), menu XML whole.

## G30-NEXTHUD v3.30

- The turn darts, more premium (the driver): glass. A soft five-ring halo; the body a gradient from deep and faint at the back to pale and full at the tip; a white rim over a coloured outer line; a fine inner bevel line 2 px inside; a glint along the upper outer edge; on the front (lit) one a band of light sweeping from the tip to the back while it leads. Under each a faint squashed reflection on the ground with a small light, both shrinking and fading as it floats up.
- Drawing cost: about 2.8 ms a frame on the build machine (the halos sampled once a pixel, the body 4 x 4).
- Checks: no new imports, no misaligned buffers in the 9 libraries, no __aeabi divisions, all screens inside the HUD's sight.

## G30-NEXTHUD v3.29

- The turn arrows' shape as the driver's photo (the driver: "the ends are pointed there, flat here"): a dart, not a bent bar. A sharp tip, two sharp back points, the back cut in deeply to a notch about a third of the way from the tip (80 x 125 as in the photo), a bright ~2 px rim all round over a translucent pale body and a soft halo. The body is filled in one pass (4 x 4 samples a pixel): as two triangles their shared edge showed as a line down the middle. Flow, float and shadow-light as v3.28.
- Checks: no new imports, no misaligned buffers in the 9 libraries, no __aeabi divisions, all screens inside the HUD's sight.

## G30-NEXTHUD v3.28

- Install from USB without taking the stick out and back (the driver: it still needed that):
  - NEXTHUD (always running with the HUD) starts the update helper when an install request waits 4 s unanswered. Before, only the KOMBI worker (running with the iPhone's route guidance) or the USB logger's beat (a stick put in again) did, so after a wake from standby the press waited for the stick. spawn() by dlsym (no new import), every buffer 8-byte aligned.
  - update.sh looks at the sticks in the background with a 10 s limit (a stick gone stale after standby hangs every read) and again every 3 s for 30 s (pressed right after putting the stick in). The helper ends an update.sh still running after 4 minutes (not once it handed over to the restart), so a hung one never blocks the next press.
  - The steps on the HUD for a few seconds: request taken, waiting for the USB stick, found (version) and copying, done and restarting, or why it stopped (no patch folder, two patches, a file missing, nothing earlier to go back to).
  - The install's own log on the disk (carplaymenu/update.log, 200 KB then .old): kept through a restart or a power cut.
- USB log, complete and safe in one go:
  - Every copy is written as name.new, flushed, then renamed over the last good copy and flushed again (2026-12-18: carplaymenu.log came back as 11 KB of zero bytes: the car went off between the copy and the flush).
  - Copied right when the stick is found, then every minute: also update.log(.old), the last three installs' operation logs, nexthud.car, the cluster and boot marks, and state.txt (the update helper, a waiting request, a running install, the HUD note, the plugin's processes, /dev/shmem, the backups).
- Turn arrows as the driver's photo: within 300 m a row of tall "<" chevrons across the view under the distance, the same size side by side, growing as the turn comes nearer (28 .. 46 px). They flow towards the turn one place a second (born faint, growing, the front one lit white, fading out past the last place), float and bob each on its own over a soft light on the ground that shrinks as they rise. Every theme with chevrons (carpet, neon, AR, close-up), in its colours; straight on keeps its stream up the road, now floating in every theme.
- Checks: no new imports, no misaligned buffers in the 9 libraries, no __aeabi divisions, all screens inside the HUD's sight, boot.sh and update.sh parse, menu XML whole.

## G30-NEXTHUD v3.27

- Smaller: the pictures are stored 4 bits a pixel (every one has at most 16 colours; tools/nexthud_assets.py pack4, nexthud.h picIdx). libcpprobe.so 2.33 MB -> 1.67 MB, the plugin folder 3.6 -> 3.0 MB. Every screen renders the same, pixel for pixel (checked against v3.26's 615 screens and 89 animation frames; only the clock's line differed, by the time).
- USB log: the free space. The head unit has no df ("df: cannot execute" in the 2026-12-18 log): libcpprobe.so answers CPM_DF with statvfs64 / statvfs (found by dlsym, no new import; an 8-aligned buffer) for the plugin folder, /var/opt/hmi/data/rw, /var, /fs/sda*, /fs/mmc*, /fs/etfs, /opt, /, /tmp, /dev/shmem and the stick, with the raw bytes too, into system.txt (== df).
- Checks: no new imports, no misaligned buffers in the 9 libraries, no __aeabi divisions, all screens inside the HUD's sight.

## G30-NEXTHUD v3.26

- Close-up theme, closer (the driver chose it from the drafts): the car 1.7 x (238 px pictures from the drawings, was 1.3 x), its top at row -24, and the two info lines 10 px higher (rows 82 and 111) while it is close. Car and lines rise together as it comes forward and sink back as it backs away.
- Checked as an animation (frames rendered and compared): 
  - The car's lower front showed through the info text halfway through the move: under the top line's row nothing of the car is drawn now, ever, and the fade comes in over the first quarter of the way.
  - At 80 ms a frame the larger car jumped about 20 px a frame: while it moves the screen is redrawn every 40 ms now, and the move takes 0.5 s (backing away before reverse or the turn to the rear: 0.4 s, 10 frames). The change per frame now rises and falls evenly (eased), with no jumps at the start or the end.
- Checks: no new imports, no misaligned buffers in the 9 libraries, no __aeabi divisions, all screens inside the HUD's sight.

## G30-NEXTHUD v3.25

- New theme: close-up (클로즈업, nexthud_theme 7; menu HUD 테마, the fifth choice). The front car comes forward, 1.3 x larger (182 px pictures made from the driver's drawings, not an upscale), its top at the screen's top, its lower front fading out over rows 68 .. 91 so both info lines stay. Route guidance as the carpet's.
  - Turn signal: the car backs away to the plain car's size and place in 0.4 s and shows the signal there (with "turn to the rear" on: it backs away first, then turns to its rear); after the signal it comes forward again.
  - Reverse: it backs away first, then turns round and up to the top view as before; out of reverse it comes forward again.
  - The front car whatever the car picture setting; the greeting is the front car's.
- Checks: no new imports, no misaligned buffers in the 9 libraries, no __aeabi divisions, all screens (5 themes) inside the HUD's sight, menu XML ids whole.

## G30-NEXTHUD v3.24

- AR theme: the chevrons float (the driver: "in AR the arrows need a floating movement"). Lifted about 3 px over their light on the ground, they bob 2 .. 3 px (by their size) once every 1.6 s, each a little after the one before, so the stream ripples; the light below shrinks and dims as they rise. Turn and straight on. The other themes keep them on the ground.
- USB log: a read-only look for the head unit's own car pictures (the iDrive car, the PDC top view; images-vehicle.db on NBT). At 3 minutes, once a stick folder, into NEXTHUD_LOG/.../vehicle_img: a list by name with sizes (list.txt), the folders' full listing (tree.txt), the picture databases (up to 150 MB each) and up to 400 car-ish pictures (copied.txt says which). Detached with a 240 s hard kill; nothing is written to the head unit, nothing sent to the car.
- Checks: no new imports, no misaligned buffers in the 9 libraries, no __aeabi divisions, all screens inside the HUD's sight.

## G30-NEXTHUD v3.23

- Moving arrows on every theme (the driver: "the dynamic arrows on the other themes too"):
  - Carpet and neon: the turn and straight on as the AR theme's chevron stream (born small, growing as they glide into the turn, one cycle every 1.2 s, redrawn every 80 ms). Carpet in cyan, neon cyan in a pink halo, AR by the drive mode; red while a red warning blinks. The U-turn keeps its bend.
  - Cards: the path is a faint rail and small chevrons stream up it to the head, each turning with the path and growing as it goes.
- HUD bounds check: every screen (4 themes, gear-line modes, idle, greeting, signals, Sport, 10 route types with and without lanes, warnings, reverse, transition frames) rendered and checked against the visible area x 7 .. 269, rows 0 .. 148.
  - Fixed: the cards' boxes, lines, side road and exit box (x 10 .. 266); the warning car pictures; the lane road widths and its shift; the reverse R box; the Sport rpm text and bar; the turn-signal tips (11 px in); the arrival pin (x 40 / W-41) and the car's start and the ground line; the route gear column (x 12, the left signal and the cards' text moved with it).
  - The drawing itself now stops at the edges of the visible area, so nothing can be drawn outside it: 0 screens out (was 376).
- Checks: no new imports, no misaligned buffers in the 9 libraries, no __aeabi divisions.

## G30-NEXTHUD v3.22

- Gear column (기어 표시: 왼쪽 세로): it was lost in the pictures (the driver).
  - AR theme: with the column on, the bumper is drawn 214 px wide (new kBumpPicN), right of the column, its glow and mode name moved with it. The greeting fades in at that size too. The Sport panel shows the gear itself.
  - The column has a black plate behind it (the HUD shows black as no light): the road, the card's lines or a picture under it go, and the letters stand clear.
  - During a route the left turn-signal arrow moves 24 px in from the edge so it does not cover the column's N and D.
- Checks: no new imports, no misaligned buffers in the 9 libraries.

## G30-NEXTHUD v3.21

- AR theme in Sport (Sport+, Race): under the bumper, in place of the info lines, a sport panel. It shows the gear (D small, its number large), the torque large with Nm, and the rpm as a bar across (green, amber from 5000, red from 6500, a tick every 1000) with the number at its right ("2450 rpm", red from 6500). Every text is measured to stay inside rows 88 .. 146 and the picture's width; values not received show "-". Comfort and Eco keep the info lines.
- CarPlayMenu reads engine.RPMSpeed and engine.torque (read only; the car file at most every 100 ms for them) and driving.mode35up. The drive mode is driving.mode, else driving.mode35up (driving.mode never came on the 2026-12-18 drive). Their raw values go to NEXTHUD's log too (rawe, rawm35).
- Checks: no new imports, no misaligned buffers in the 9 libraries.

## G30-NEXTHUD v3.20

- Cards (map card):
  - A turn ends our road at the junction: its lines stop there and a side road opens to the turn's side (the driver: lanes running on past a turn read as straight on).
  - The way to take is one smooth path: up the lane, round a 10 px bend into the turn's direction, out along it, with round joints and the head on the last heading. U-turns and slight and sharp turns follow the same path.
  - No speed in the card (the car's own HUD shows it under ours); the gear alone, bottom left.
- AR chevrons stream (the driver: dynamic, changing size): each is born small and faint, glides into the turn (or up the road straight on) growing to full size, and fades as the next comes, one cycle every 1.2 s. While they show the loop runs every 80 ms (else 250) and posts every 80 ms.
- Reverse view: the turn up starts exactly where the rear car stands. The first frame is the rear car's body size (110 px), centred on row 47 (it had been 131 px on row 56). The top views have smoother lines (brightened, 10 greys). The sensor arcs are drawn in 2-degree steps with a soft glow.
- The first drive (2026-12-18 12:44): the HUD showed the reverse view. PDCStatus came (1), but sensors.PDCRangeFront / Rear and driving.mode never did, and carplaymenu.log came empty. The car file now carries their raw values (rawf / rawr / raws / rawm; 1024 bytes, NEXTHUD reads 1100), and NEXTHUD logs each change ("cds raw", the first 200).
- Checks: no new imports, no misaligned buffers in the 9 libraries.

## G30-NEXTHUD v3.19

- Reverse view: the nearest distance shows without its place in words (뒤 가운데 ...); the arcs show where.
- Checks: no new imports, no misaligned buffers in the 9 libraries.

## G30-NEXTHUD v3.18

- Reverse view, in every theme including AR. In reverse (the CDS gear R) the HUD turns up from the car's rear to a view from above (the driver's sheets top_off_sheet / top_lit_sheet.png, 8 frames, the generator's mark covered). Out of reverse it turns back.
  - Entering: the plain screen's front car first turns to its rear (v3.5's turn). The AR bumper, a route or the side view fades into the rear instead.
  - The screen: the car from above, its front up, its tail lights lit with the headlights or the brake. The parking sensors' six zones in front and six behind are arcs round the bumpers, nearer and redder as an object comes closer: green from 90, amber from 45, red under 45, blinking under 30. A zone with no object is a faint grey arc. The nearest distance shows large top left with its place (뒤 가운데 ...), and R top right. The car takes the theme's colour (neon cyan, AR the drive mode's).
  - It shows over a route and a warning too, and redraws every 250 ms.
- CarPlayMenu reads sensors.PDCRangeFront, sensors.PDCRangeRear and sensors.PDCStatus (read only) and passes them in the car file (now 400 bytes; NEXTHUD reads 448). The values are taken as cm, 250 and over as no object. The first drive's log tells: NEXTHUD logs every change ("pdc: front ... rear ... status ...", the first 400) and CarPlayMenu the raw values (the first 300 of each).
- Checks: no new imports, no misaligned buffers in the 9 libraries.

## G30-NEXTHUD v3.17

- The menu, reorganised (the design "NEXTHUD 메뉴 새 구성 시안"): every page has 8 rows or fewer, every setting is reached in 3 steps or fewer, and one set of words is used throughout (길안내 중 / 평상시, 윗줄 / 아랫줄). Setting files and values are unchanged.
  - CarPlay 고급 설정 (HUD menu): HUD에 CarPlay 길안내, NEXTHUD >, 업데이트 · 관리 >, 재시작해서 적용. USB update, going back and the HUD debug log moved to the new page 업데이트 · 관리 (1111).
  - NEXTHUD: NEXTHUD 켜기, HUD 테마 >, 길안내 방식 >, 화면 정보 >, 차 그림 >, 시작 인사 >, 기어 표시 >, 과속 경고 >.
  - 길안내 방식: 테마 따라가기 / KOMBI.
  - 화면 정보: 평상시 윗줄 >, 평상시 아랫줄 >, 길안내 중 윗줄 >, 길안내 중 아랫줄 >, 노래는 바뀔 때만 5초.
  - 시작 인사: the greeting switch (시작 인사 켜기) and its phrases on one page. 차 그림: the pictures and "깜빡이 때 뒷모습으로".
  - The line pages have one check for the song and its artist (노래 · 가수): ticking it sets the artist to the same line.
- AR theme greeting: no car drives in. The bumper screen (the drive mode's colours, its glow, the mode's name) fades in from black over 2 s, then the headlights flash twice. A changed car picture replays the same in the AR theme.
- Checks: no new imports, no misaligned buffers in the 9 libraries, no menu component without its model or page.

## G30-NEXTHUD v3.16

- The arrival is seen from the side (the driver), in the carpet, neon and AR themes, with no road in perspective. A glowing ground line runs across the picture. The pin stands on it at the destination's side: the right edge, or the left edge (straight ahead: the right), with rings spreading on the ground round it. The car, seen from the side, drives towards the pin from the other edge as the distance shrinks. It sits at the far edge at 150 m and more and stops with its nose 20 px short of the pin, never over it. It faces the way it goes (mirrored for a destination on the left), and its wheels turn with the distance. Its lines take the theme's colour. From 50 m the tag ("도착" / "왼쪽 도착" / "오른쪽 도착") sits under the pin.
- Checks: no new imports, no misaligned buffers in the 9 libraries.

## G30-NEXTHUD v3.15

- The arrival, as the driver meant it. A destination on the right has its pin out at the right edge of the road, and the car comes up the left side. A destination on the left is the other way round. Straight ahead, the pin is in the middle and the car comes up the left lane. The car stops level with the finish line and never comes over the pin. Near, it stays whole on the screen.
- The tag ("도착" / "왼쪽 도착" / "오른쪽 도착") sits on the ground under the pin.
- Checks: no new imports, no misaligned buffers in the 9 libraries.

## G30-NEXTHUD v3.14

- Route guidance is a choice again, on "During a route": "as the theme" (default) or "KOMBI arrows (classic)". The classic choice closes NEXTHUD during a route and lets the KOMBI's own arrows show, as up to v3.12. It is the new tune nexthud_route_style (0 / 1); the old checkbox's file is not read.
- New option on "Without a route" and "During a route": "the song only 5 s when it changes" (nexthud_song_once). With it on, the song and its artist show for 5 s after the song changes, then the line's other items. A pause and the same song again do not show it again. It applies to every theme's lines and the cards' map card.
- Arrival in the carpet, neon and AR themes: the car seen from behind drives up to the destination as the distance shrinks. It sits at the bottom at 150 m and more and reaches the finish line at 0 m. For a destination left or right of the road, it moves over to that side in the last 40 % and stops beside the pin. Its lamps follow the car (the tail lights, the brake, the turn signal), and its lines take the theme's colour (neon cyan, AR the drive mode's). The pin stands over it at a steady size. The tag, top right, reads "도착", "왼쪽 도착" or "오른쪽 도착".
- Checks: no new imports, no misaligned buffers in the 9 libraries.

## G30-NEXTHUD v3.13

- The theme decides how a route looks: the separate "기존 경로 안내" (KOMBI arrows) checkbox is gone from "During a route", and NEXTHUD ignores a stored one. The route's top and bottom info stay selectable there, as the plain screen's lines.
- The drive-mode theme is now named "AR". Its chevrons follow the drive mode's colour (turn, straight, the farther carpet, the arrival pin) and now cast a soft light on the ground under each.
- The arrival in every theme is a jewel-like pin. It has a halo, a fine white rim, the theme's colour, a highlight up left and a glowing white core. It casts its light on the ground, with rings spreading round its foot. The finish line glows and fades to the sides. From 50 m "도착" shows in a dark round-cornered tag beside the pin. In the cards theme's map card, the finish box is a small pin.
- Neon: a glowing horizon with a pink haze, the grid fading to the sides and into the distance (it ran across the whole picture), floor lines out to the horizon, and a pink and cyan floor light under the car.
- Carpet: a soft cyan floor light under the car.
- Cards: frames and boxes have round corners.
- Checks: no new imports, no misaligned buffers in the 9 libraries.

## G30-NEXTHUD v3.12

- Drive theme, the chevrons redrawn as in the driver's example. Each one is a sharp arrowhead with a notched back. It has a translucent body in the drive mode's deep colour, a lighter core towards the tip, a fine bright rim all round and a soft three-ring halo. The running lit one is fuller and white. They are larger (15 px at 300 m to 30 px at the turn) and closer together.
- Drive theme, straight on: four upright chevrons pointing up stand one behind the other down the middle of the road (of the lane to take with lane marks), smaller as they go. The lit one runs away from the car every 500 ms. This shows for straight on and for a turn still farther than 300 m; from 300 m the turn's chevrons take over. U-turns and the arrival stay as on the carpet theme.
- Checks: no new imports, no misaligned buffers in the 9 libraries.

## G30-NEXTHUD v3.11

- New "Drive mode" theme (6). The plain screen shows the front bumper close up instead of the car, with a soft glow under and behind it. The bumper, the glow and the gear colour change slightly with the drive mode: cool white for Comfort, red for Sport / Sport+ / Race, teal for Eco Pro. The mode's name sits above the bumper. The mode is read from the CDS driving.mode (CarPlayMenu, read only) and passed in the car file.
- The drive theme's route: from 300 m to the turn, upright chevrons stand at the junction instead of the carpet's bend. There are 5 for a right angle, 4 for a sharp turn and 3 (rising) for a slight one. They grow as the turn nears, fade in from 300 to 220 m and out under 20 m, and a white one runs along them into the turn every 500 ms. Farther turns, U-turns and the arrival stay as on the carpet theme.
- The colourful theme is removed; a stored colourful setting opens as the drive theme. "AR 카펫" is now "카펫". Theme menu: 카펫 (default) / 네온 / 카드형 / 드라이브 모드.
- Checks: no new imports, no misaligned buffers in the 9 libraries.

## G30-NEXTHUD v3.10

- Cards theme: the route screen is now a map card, as in the driver's example. The song (else the date and the time) and the street are on top. A small road in perspective sits right: the centre line is yellow and the lanes are dashed (the iPhone's own lanes when it sends them). The way to take runs on it in cyan, with a box at its end for the exit number or the finish. The maneuver in words and what is left are on the left. An orange line runs across, with the speed (and the gear) under it left and the distance right. Turns over 1 km ahead show straight on.
- The fighter-jet theme is removed. A stored fighter-jet setting opens as AR carpet. Theme menu: AR carpet (default) / Neon / Cards / Colourful.
- Colourful theme: a rainbow rule under the big row. The date is shorter, with the heading (8 directions) after it. With no song, the drive time and the distance driven show in its place. The route arrow is brighter (it read brown far off).
- Checks: no new imports, no misaligned buffers in the 9 libraries.

## G30-NEXTHUD v3.9

- New "Colourful" theme (5): a close-up of the front bumper (cyan to pink gradient, headlights and blinkers lit as on the car) with the time (cyan), gear (magenta), speed (orange), date, place, song and artist filling the screen. During a route a time and speed line is added next to the distance, and the floor arrow is drawn orange to magenta with yellow edges.
- AR carpet is now the default theme; the old "classic" theme is removed. A stored classic setting opens as AR carpet.
- Theme menu: AR carpet (default) / Neon / Fighter-jet HUD / Cards / Colourful.
- Fixed the layer fade for strengths that fall towards the near rows (unsigned division).
- Checks: no new imports, no misaligned buffers in the 9 libraries.

## G30-NEXTHUD v3.8

- The fighter-jet and the cards themes have their own plain screen too (v3.7: the route screen only).
  - 전투기 HUD: every car picture green (front, side, rear, the greeting, the turn to the rear; its lamps keep their colours), a
    sight's corners round the car, the heading small top left, under the car the top line's items in a box, the gear in a box and the
    speed in a box, the bottom line's items under them; the greeting green.
  - 카드형: two framed cards across under the car, one a line (the top line's items, the bottom line's; the greeting in the first),
    a green bar inside them on the turn signal's side, the gear in a small card left of the car (D small, its number large).
- Pictures drawn through one tint while it is on (pictureA / picture): the lamps (red, amber, yellow) keep their colour.

## G30-NEXTHUD v3.7

- The turn on the road, checked for every turn and distance on the PC: a tight bend (15 a 10-degree piece, was 31: a wide sweep that
  filled the bottom), a short exit (80, a sharp turn 45), a smaller head (2.8 x 2.4 hw, was 3.6 x 3.2), a narrower path without lanes
  (hw 56, was 76), the chevrons on the straight shaft only and under the head (one lay over the bend at an angle: the odd white mark
  of the 2026-12-18 photo), the junction by the distance shown (z 340 .. 560).
- The arrival: a chequered finish line across the road and a location pin floating on it, fading in over 0.8 s; under 30 m the pin
  glows in and out and "도착" over it (was a flag popping up on a line).
- The limit sign 8 px lower and a little smaller (the HUD cut its top off).
- The turn signal during a route low at the sides (rows 89 .. 111; at 46 it ran over the distance and the top line); in the cards
  theme that side's card framed green.
- Two more themes (HUD 테마): 전투기 HUD (green lines: a heading tape, the distance and the speed in boxes, the gear box, a horizon
  with the flight-path mark and a turn caret, the maneuver's picture, the street at the bottom) and 카드형 (two framed cards: the
  maneuver's picture and the distance; the street, what is left, the song; the gear row under them).

## G30-NEXTHUD v3.6

- The KOMBI worker takes the HUD over at once only when NEXTHUD gave it away on purpose (기존 경로 안내 at a route:
  /dev/shmem/nexthud.release); any other close keeps the 10 s it waited before v3.2. NEXTHUD's first open is refused at every boot
  and closes: from v3.2 on the worker stepped in at that moment, and the driver saw a green line on the HUD at the start since v3.2.
- nexthud.log: every line with its time (KST, ms).

## G30-NEXTHUD v3.5

- The rear car: 인트로 > 차 그림 has 뒷모습 (the driver's drawings rear_off / rear_tail / rear_brake / rear_hazard.png): the turn
  signal on the side it really is (left / right from rear_hazard.png's halves), the tail lights with the headlights, the brake lights
  with the brake; its greeting drives in and turns away (rear_sheet.png, 100 .. 170 degrees, with wheels), then the tail lights twice.
- The front car turns to its rear for the turn signal (and back 1.5 s after it): 19 steps of 30 ms through the greeting's drawings,
  the side view and the rear sheet. 인트로 > 깜빡이 때 뒷모습으로 (on by default) turns it off. Only on the plain screen: a route or a
  warning shows at once, unturned.
- The brake: CarPlayMenu subscribes to driving.brakeContact too (read only), its value (true / false or a number) into nexthud.car
  ("brake"); its first 100 values to the menu log, NEXTHUD's car line logs it.
- The gear column (왼쪽 세로): D alone, no gear number.
- The car's warning: the BMW navigation writes maneuver 0's description again every ~3 s while its warning shows (the KOMBI record
  of 2026-12-17 16:46: its box over our picture for 20 s). rgkombi counts these writes (client 1, 0x0A, nexthud.state warn_n) and
  NEXTHUD puts its picture back after each, at most once a second; after the warning at once (300 ms, was 3 s: our picture came back
  7 s late).
- Lanes: NEXTHUD draws only the set the iPhone shows now for the turn's own junction (rg_view lanes_live / lanes_own): not a held
  set (kept for the KOMBI's lane row) and not another junction's on the way. A lane to take with its highlight angle only ("2/90/")
  is drawn that way (it had no mark). Every change of the lanes during a route goes to nexthud.log with the time, the place and the
  distance shown.

## G30-NEXTHUD v3.4

- HUD 테마 has three choices: 기본 (the v3.2 look, kept, with v3.3's fixes: the lower turn, the 1 km rule by the distance shown), AR 카펫
  (the default), 네온. The setting's values stay (0 AR carpet, 1 neon; 2 the classic look), so a choice made in v3.3 keeps.
- Smooth in every theme: the path, its edges and the chevrons are drawn into a layer (the most cover of any piece) and put on the
  picture at once, their strength eased row by row in 1/256 steps. No seams where the bend's pieces overlapped, no bands where the
  carpet fades (v3.3 faded in steps of 1/16 piece by piece).

## G30-NEXTHUD v3.3

- HUD theme (NEXTHUD > HUD 테마): AR 카펫 (default) or 네온.
  - AR carpet: the route as a light cyan carpet on the road, fading into the distance, with bright edges; white chevrons flowing on
    it; a rounder bend (10 degrees a piece); a glow round the head.
  - Neon (synthwave): pink road lines with a glow, a violet horizon and a grid coming on towards the car, the path as a cyan
    outline with a pink glow and a hollow head, pink chevrons, the distance cyan with a pink glow, the info lines cyan / pink, the
    front car in cyan.
- The turn on the road lower (z 330 .. 490, was 400 .. 580): the driver found the arrow too high.
- A turn more than 1 km ahead as straight on by the distance the HUD shows (the iPhone's text with its unit), not only the number
  (it was 0 while the text said km, and turns showed from far off).
- The gear menu moved to the NEXTHUD page and has a fourth choice, 왼쪽 세로 (a column P R N D3): left of the front car, and during
  a route at the left edge under the distance. During a route 윗줄 / 아랫줄 put the gear row in that line's place.
- The warning screen: the turn signal on its car (amber over it), no arrows at the edge over the car. A warning without a number
  ("과속주의") shows the limit there (police's cameras / kept warnings) or else the speed now, red.

## G30-NEXTHUD v3.2

- The turn signal on the front car itself: the driver's drawings car_signal_left/right.png and car_hazard.png (lit every 350 ms);
  with the headlights on, car_on.png with their amber over it. The green arrows at the edges stay only where no front car is shown
  (route, warning, side view).
- The gear: D1 .. D8 at once (5 = D1, as the Gauge App's car and this car at a standstill in 1st); v3.1 showed only D.
- The greeting: the three phrases wider than the HUD's line (they scrolled: "좋은 하루 되세요", "무사히, 멋지게", "좋은 하루가
  시작됩니다") are gone; random picks from the five left. Shown 5 s (was 4).
- "기존 경로 안내" now means the KOMBI's own flat arrow and lane row: during a route NEXTHUD closes the HUD (and 10 s after the route
  takes it back); the drawn flat arrow (v2.9) is gone. The KOMBI worker (rgkombi.cpp nhAlive) sends its arrows at once when NEXTHUD's
  alive file goes, not 10 s later.
- The greeting's turn: new drawings (tools/nexthud/intro_side.png, intro_sheet.png: 90, 80 .. 10 degrees, no wheels); wheel.png put in
  each wheel arch, its face squashed to the angle and turned with the distance moved. 48 frames of drive and turn at 40 ms with one
  ease-out, a fade into the front car, the headlights twice. The v1.0 turn drawings (car_turn*.png) are no longer built in.

## G30-NEXTHUD v3.1

- Fixed: the car's values never reached the HUD. v3.0 wrote /dev/shmem/nexthud.car.tmp and renamed it, but QNX's /dev/shmem has
  no rename(), so nexthud.car never existed (the 2026-12-17 log: CarPlayMenu got turnSignal 1/2/3, headlights, gear; NEXTHUD logged
  no "car:" line). Now one fixed NUL-padded record written over the old one at offset 0, as rghook.c's route file.
- The gear: the car sends 5 for D at a standstill. D alone until a value of 6 or more comes once since the start; then D1 .. D8.
  The menu log keeps the first 400 gear values (one drive's shifts) to confirm it.
- Install without putting the stick in again: after a wake from standby the update helper was gone, and the menu's request waited
  until the USB logger's beat or 90 s without one. NEXTHUD's worker (rgkombi.cpp updateKick) now starts it ("boot.sh helper") when
  a request is still there after 4 s; the waiting request is then done. At most once in 20 s; the same aligned spawn() set as
  usbLogKeep.
- The socket look at the CDS (ports 4004/4099, v2.5 .. v3.0) is gone.
- mm-ipod's core is written into the plugin log once per core (its mark kept in the settings folder), not at every boot.

## G30-NEXTHUD v3.0

- The car's own turn signal, headlights and gear, from the head unit's Car Data Service. The v2.8 test proved a raw socket to 4004
  needs a signed sign-in; the open NBT EVO plugins (NbtAad, deathwalker80/nbt-evo-apps, MGD4096's Gauge App) instead subscribe through
  the HMI plugin framework, bmw::PluginApp::cdsAddPropertyChangedEventHandler, which needs nothing more than being a plugin with
  asyncCallbacks yes — as CarPlayMenu already is. CarPlayMenu now subscribes to controls.turnSignal, controls.headlights,
  controls.lights and driving.gear 1.5 s after onInit (on the plugin thread, through bmw::PluginApp::post) and writes the values to
  /dev/shmem/nexthud.car. Both framework calls are looked up at run time (dlsym), so a firmware without them only logs it and the
  plugin still loads. File nexthud_no_cds turns it off. Read only.
- NEXTHUD reads that file: the green turn arrows (no longer only with the debug log), the P R N D gear row with the gear number, and the
  lit front car with the headlights. The raw values are logged in carplaymenu.log ("CDS controls.turnSignal #n = ...") and
  nexthud.log ("car: turnSignal ..."), because the meanings of turnSignal / headlights are not documented; until confirmed:
  1 left, 2 right, 3 both; gear 1 N, 2 R, 3 P, 4 D, 5.. the gear number.

## G30-NEXTHUD v2.9

- "Car picture" menu renamed to "인트로" (Intro), and the greeting phrase is set inside it now (one place for the car direction and the
  greeting). The front close-up car picture was removed: the car is again just 정면 / 옆모습+바퀴.
- The gear row (P R N D, the current gear in cyan, the rest grey) is now a separate menu choice — off / top line / bottom line
  (NEXTHUD > Without a route > Gear row) — instead of a car picture. It owns whichever line it is put on. The gear value still needs a
  source (the CDS, once it answers, or reverse), so until then it shows no active gear.
- Headlights: when a headlight signal is available the front car shows lit (kCarOn140). No head-unit source yet, so it is a hook.
- Greeting: eight phrases, and a random mode. The menu (인트로 > 시작 인사 문구) offers 랜덤 (one of the eight each start) or a fixed one;
  all eight are in the random pool.
- Route guidance can be AR (the current road-laid arrow) or "기존 경로 안내" — a flat Mapbox-style maneuver arrow with a flat lane row,
  like the stock HUD (NEXTHUD > During a route > 기존 경로 안내).

## G30-NEXTHUD v2.8

- CDS read request, read only (src/nexthudcds.h). With the debug log on, NEXTHUD now actually asks the car data service: it connects
  to 4004/4099 as a local client and sends one standard Apache Etch packet (SIG 0xDEADBEEF + a short tagged-data probe), then logs
  the reply. It presents and forges no certificate and runs no sign-in; the BMW CDS normally needs a signed SAS/APP_AUTH
  certificate, so if the service requires it the reply is a close or silence, and we stop there. The log shows "service replied N
  bytes: <hex>" (promising) or "closed / no reply (the signed sign-in is likely required)". This only asks; nothing is sent to the car.
- Greeting phrase: changing it in the menu now shows the new phrase on the HUD at once for 4 s.
- Car picture → "From the front": changing to it replays the drive-in-and-turn-to-front intro, like at connect.
- The side view's drive-in is now a smooth blocking animation (~1.3 s, 40 ms a frame) instead of being eased on the main loop's slow
  beat, so it no longer looks choppy; the wheels spin while it drives in.
- New car picture "Front close-up (gear)": the grille and headlights of the front car at 2x, with a P R N D gear row under it that
  lights the current gear. The gear value comes from a gear source (g_gear): the CDS, once it answers, or reverse — until then the
  row shows no active gear.
- Log timestamps now follow Korean time (TZ=KST-9) instead of UTC, where the head unit's date honours it.

## G30-NEXTHUD v2.7

- Turn signal, a new way to find it (src/nexthudcds.h, plugin/boot.sh). The USB logger now walks the whole /pps tree (it can list
  directories; NEXTHUD cannot), reads every leaf node with its value into probe_N.txt, and writes the nodes whose name or value
  mentions turn/indicator/blinker to /dev/shmem/nexthud_turn_nodes. NEXTHUD reads that small list, locks on to the first node that
  parses as a turn signal, polls it live and draws the green arrow (debug log on). Read only; nothing sent. If the list is empty, the
  signal is not published in /pps on this firmware and the log says so once (no more 3-second repeats).
- probe rebuilt so it can never stall the USB logger (v2.6 hung after netstat and never reached /pps, so probe_5 and the later logs
  were lost). It runs fully detached with a 25-second hard kill, walks /pps first, and drops the netstat / /dev listings that hung it.
- Car picture: the plain "from the side" (no wheels) choice is gone from the menu; now just "From the front" and "From the side,
  wheels turning" (the side view always rolls its wheels). nexthud_car reads car>=1 as the rolling side view.
- The side view drives in from the right and stops as the side view when CarPlay connects (it no longer turns to face the front), and
  plays again from the start when the car picture is changed in the menu. The wheels spin while it drives in.
- Greeting phrase is chosen in a new menu row (NEXTHUD > Greeting phrase): name + drive safely (default), drive safely, welcome, or
  good day (nexthud_greet).
- A route's remaining distance now reads "남은 거리 5.5km" (was "남은 5.5km").

## G30-NEXTHUD v2.6

- A turn-signal pre-test, read only (src/nexthudcds.h, src/nexthud.h). With the debug log on ("hud_debug"), NEXTHUD reads a set of
  likely /pps vehicle nodes (cds/vehicle, cds/controls, cds/driving, cds/sensors, car/vehicle, car/controls, car/lights,
  car/sensors, qnxcar/drivecontrol, qnxcar/sensors, qnxcar/lights, iap2_wifi/vehicle) whole, logs each readable one once (so its
  fields are seen in one test), and locks on to the first whose field name begins with "turn" or holds "indicator"/"blinker". It
  then polls that node and, when the signal is left/right/both, draws a green arrow at the HUD's edge, blinking ~1.4 Hz. Scans every
  3 s until a node is found. Nothing is written and nothing is sent — only existing files are read, so no new imports over v2.5.
- Why a pre-test: the turn signal is on no network link (the signal test), and the service on 4004 stays silent without the BMW-app
  sign-in, which is not reproduced. A /pps node the head unit publishes is the one source a local reader may use without it; this
  build finds whether such a node exists on this firmware (TB-006.025.001) and shows the signal if it does. If none does, the log
  lists what each node holds, and the signed-in CDS would be the only remaining source.
- The CDS probe (v2.5) is unchanged but now refreshes its alive file around the probe so the worker does not reclaim the HUD during it.

## G30-NEXTHUD v2.5

- A read-only look at the head unit's car data service (src/nexthudcds.h): the 2026-12-17 probe found the Etch service BMW Apps use
  LISTENing on 127.0.0.1:4004 (and 4099). Once a boot, with the debug log on (the "hud_debug" switch), NEXTHUD connects to those
  ports and reads what the service offers on its own (it sends nothing, offers no certificate, signs in to nothing), and reads a few
  /pps vehicle nodes; all to /dev/shmem/nexthud.log (the USB log copies it). It only observes: nothing of the car's is changed. The
  socket calls are looked up from libsocket as the PiP's are, so no new imports.

## G30-NEXTHUD v2.4

- v2.3 could not be installed: update.sh refused its boot.sh ("the new boot.sh does not parse", 2026-12-17). The head unit's ksh
  (pdksh) cannot parse a case inside $( ... ) (the pattern's ")" ends the $( early); v2.3 put one there twice (the interface names
  without sed). Now a function (ifnames). build.sh refuses any script with a case inside $( ) from now on.
- Otherwise as v2.3 (the side view facing left, " >" on the rows that open a page, the update helper after a standby, probe without
  head / grep / sed / find, the signal test once).

## G30-NEXTHUD v2.3

- The side view's wheels clockwise again (v2.0 turned them the other way: the greeting draws the picture mirrored, so there they
  turned backwards); the no-route side view mirrored, facing left as the greeting's car that drove in from the right.
- The rows that open a page end in " >" (NEXTHUD, Car picture, Without a route, During a route, Speed warning, Top / Bottom line info,
  Top / Bottom info).
- The update helper after a wake from standby: "boot.sh usblog" (NEXTHUD's worker, after the logger's beat stopped) starts it too, and
  the logger starts it at each look when it is gone; a request left meanwhile is done (until v2.2 "Install from USB and restart"
  did nothing until the stick was put in again). The keeper waits 90 s (was 5 minutes), at most once in 3 minutes.
- No head, grep, sed, find or uptime on the head unit ("cannot execute"; v2.2's probe wrote nothing): boot.sh uses ksh's own reads
  (lim, isksh, running) instead.
- The signal test once: it writes "done" into its TEST folder; delete that file for another (v1.9 .. v2.2: at every drive).

## G30-NEXTHUD v2.2

- The USB log looks for the head unit's car data service (the one BMW Apps / Connected read: gear, turn signals, doors ...; the
  signal test of 2026-12-17 found none of them on any network interface): probe_1.txt a minute after the stick is seen and
  probe_5.txt at 5 minutes (an iPhone connected by then): netstat -an / -rn, pidin, /dev/name, /dev, /pps, the program folders and
  the names with car data words. Read only: nothing is asked of any service.
- With TEST the interfaces' sample waits until after the signal test (at 6 minutes): at 2 minutes it took 3 .. 5 minutes, and the
  test "in 1 minute" came that much later (2026-12-17: sample until 01:23:11, the test at 01:24:20).

## G30-NEXTHUD v2.1

- The menu: NEXTHUD > NEXTHUD on, Greeting, Car picture >, Without a route > (Top line info >, Bottom line info >), During a route >
  (Top info >, Bottom info >), Speed warning >. During a route its own items (until v2.0 the no-route top line's, with "top line
  info during a route", gone): the street, what is left of the route and the seven, each top (right of the distance), bottom (under
  the route) or off (nexthud_rline_<item>), each line in turn or joined (nexthud_rtop_mode, nexthud_rbot_mode). Defaults as v2.0's:
  the street on top, the song and its artist under the route.
- Speed warning > (nexthud_speed_src): the car's warning (as until v2.0: its own warning box, read from the KOMBI link), Police camera
  data, or Both (the car's first, else the cameras). The police's list (공공데이터포털 15028200, 2026-12 file: 44,933 rows; 27,309
  speed cameras of a 20 .. 120 km/h limit, one per spot; tools/nexthud_cams.py -> src/nexthudcams.h): the camera ahead along the GPS
  course (rghook.c now reads GPRMC's course too) within 500 m and 30 m + a quarter of the way to the side, the nearest; shown with its
  limit's sign and the distance ("단속 50 · 300m", "보호구역 30 · ..."), amber, red and blinking over the limit; a section check from
  its start camera to its end camera (or 40 minutes).
- Keep where the car's warnings come (on by default; nexthud_no_learn turns it off): where the car's warning comes, its limit and the
  course are kept (<cfg>/nexthud_learned, one line each, up to 1024; none of the same course within 100 m); with the cameras, a kept
  point within 120 m ahead on the same course shows its limit for 25 s.
- 8-byte aligned too: hud.h's g_learn / g_learntMap / g_learnt / g_wideMs, rghook.c's two "done" flags, cpm.cpp's kFlips and
  logTouchHeader's flag.

## G30-NEXTHUD v2.0

- The side view's wheels turn the right way: counter-clockwise, the car going left nose first (tools/nexthud_assets.py
  side_frames: until v1.9 clockwise, so the greeting's car looked as if it reversed in and then came forward; the no-route side
  view with its wheels turning too). The greeting's turn as in v1.9 (a turntable sheet was tried and left out).

## G30-NEXTHUD v1.9

- The USB log after a wake from standby (2026-12-17: a morning drive with nothing written, only the night before's folder; the
  head unit woke without a boot, and the logger boot.sh starts at boot was gone): the logger writes a beat at every look
  (/dev/shmem/carplaymenu-usblog.beat); NEXTHUD's worker in mm-ipod (rgkombi.cpp usbLogKeep) starts "ksh boot.sh usblog" (the USB
  log alone) when it stopped for 5 minutes, at most once in 10 minutes; everything handed to that spawn 8-byte aligned. A logger
  still there after a standby (a minute that took more than 5) starts a new folder: one folder a drive, each with its signal test.
- The signal test: TEST in any case (Test, test ...), in NEXTHUD_LOG or at the stick's top; when the stick is seen with it, 3, 2
  and 1 minute before the test a line on the HUD for 6 s ("0/10 3분 뒤 시작").
- The bottom line under the route with the lane marks too (until v1.8 it waited while they were there: the song went at every
  junction).
- A turn more than 1 km ahead shown as the road straight on (the arrow, no junction); the turn within 1 km. Not the arrival.
- The environment strings handed to spawn() / spawnle() 8-byte aligned too (rghook.c, rgkombi.cpp).

## G30-NEXTHUD v1.8

- Everything handed to spawn() / spawnle() / spawnl() 8-byte aligned, strings too (only the inheritance struct had to be, the
  info15 / 16 SIGBUS; the rest as a rule): rghook.c's KOMBI capture and watch command lines (sc[1100], sc[512], from 3.6, on the
  stack) and their "/bin/ksh", "ksh", "-c"; rgkombi.cpp's fd maps and paths; cpm.cpp's restart.sh / update.sh, "/bin/ksh", "ksh",
  "usb", "back".

## G30-NEXTHUD v1.7

- The menu again: NEXTHUD > NEXTHUD on, Greeting at the start, Car picture > (from the front / from the side / from the side, wheels
  turning), Top line info >, Bottom line info >, Top line info during a route. The nine rows of the items (song, artist, date,
  time, place, drive time, distance, song on its own line) and the two of the car picture gone; so are the old KOMBI HUD info pages
  (283, 303, 323, 347), no row led there since v1.0 (the clock stays UTC+9).
- Top line info / Bottom line info: the same seven items on both (date, time, song, artist, place, drive time, distance driven),
  each ticked on one line only (ticking it on a line takes it off the other: nexthud_line_<item> 0 off, 1 top, 2 bottom), and for
  several items "in turn" (one every 4 s, a long one scrolling) or "joined, scrolling" (one line, " · " between, colours kept).
  Defaults: top in turn: date, time, place, drive time, distance; bottom joined: song, artist.
- Where: no route, the top line under the car, the bottom line under it (rows 121..148); a route, the top line's items with the
  street (and what is left) top right when "Top line info during a route" is on, the bottom line under the route (not with lane
  marks).
- The date and the time are two items now (one line together until v1.6, when both were on).

## G30-NEXTHUD v1.6

- The lane marks with the arrow (v1.5's arrow started past the marks, dim, and the two did not meet): the arrow runs up its own lane
  from the bottom as without lane information (its wide band, chevrons marching on every 500 ms, bright head) and that lane's mark
  is left out; the other lanes' marks dim (good lanes 8/16, the rest 5/16), leaning to the vanishing point as the road's lines do,
  all the same height.

## G30-NEXTHUD v1.5

- Each lane's directions painted on the road, as the arrows on a real road (until the first v1.5 draft a 2D row under the road):
  each mark one smooth shape (round strokes and joins, no gaps: a U-turn's bend and a straight-and-right lane's two ways meet), the
  way to take cyan, the lane's other ways white, good / preferred lanes bright, the rest dim. All the marks the same height (a turn's
  and a U-turn's as tall as straight on's), leaning half way to the vanishing point. Painted a little before the turn, they come
  nearer and grow with the distance; the arrow starts past them.
- A left / right turn: the junction. Our road's lanes end at the crossing road, which goes off to both sides (its edges and a dashed
  middle); our road beyond it only as dim edges. Straight on: the lanes on to the end as before.
- The turn arrow's way out shortened when its head would go off the picture's side.
- The arrival (end of route, destination left / right): a bar across the road where it ends, the road beyond it dim, and a chequered
  flag standing there on the destination's side (until v1.4 the plugin's flat picture).
- No lane information from the iPhone (TMAP sends it near a junction only): the road's edges alone and the arrow in the middle
  (until v1.4: a made-up three-lane road, the middle lane tinted).
- 8-byte aligned too: hud.h's last-guidance values (g_lastAngle, g_lastJ, g_lastRoad, g_lastNum, g_lastUnit, 4 / 1 as in 3.6) and
  the car warning watch's line buffers.

## G30-NEXTHUD v1.4

- The car's speed warning without a route: the car blinks red with its headlights on (every 300 ms: red and lit, then its own white
  lines); the limit sign / the average speed as before.
- The warning during a route: the route stays (it took the whole picture until v1.3); the arrow and its chevrons blink red every
  300 ms and the warning's text takes the top line, red.
- The car warning watch's file (/dev/shmem/kombi_alert.err): every line with its mm-ipod, appended, and "tcpdump running" after 3 s
  (v1.2's "tcpdump ended at once" came from the older session's watch, ending as its mm-ipod went, written into the new file).
- Everything handed to spawn() 8-byte aligned (the car warning watch's and the BMW-route watch's argv / envp / arguments and
  rghook.c's envp; they were 4 or 1, as in 3.6; info15/16's SIGBUS was the inherit buffer).

## G30-NEXTHUD v1.3

- The whole picture blinked once after the greeting (v1.2's log: mm-ipod started again as CarPlay connected, its KOMBI worker
  stepped aside again and counted it as "drawn", NEXTHUD sent its route start again). The worker counts only when its arrows had
  really been shown; NEXTHUD sends its route start again only when the count goes up (mm-ipod starting again starts it at 0).
- "Song on its own line" also during a route: the song stays on its line (rows 121..148) the whole route, the road ends at row 118
  while it is there.
- USB log: the signal test, with a folder TEST in NEXTHUD_LOG, once, 3 minutes after the stick is found: NEXTHUD shows each step
  (nothing, left signal, right signal, hazard lights, all off, gear P, R, N, D, P), every interface but lo and Wi-Fi is recorded
  in full meanwhile, with each step's time and a snapshot of /pps (the shared system state) at each step, and the system log:
  NEXTHUD_LOG/<date_time>/signal_test/. Read only.

## G30-NEXTHUD v1.2

- Long texts scroll (they were cut with ".."): 1.5 s still, then 20 px a second, round again; posts every 250 ms while one moves.
- The safe area down to row 148 (v1.1's test mark in the car: the red speed line stays at about row 155 and only curves up at the
  right edge); the test mark is gone. The route's road and arrow reach down to row 148.
- "Song on its own line" now puts the song on a line of its own under the date (rows 121..148, x 12..255), the car as large as
  without it (v1.1 made the car smaller and put the song on top).

## G30-NEXTHUD v1.1

- The blink and the CarPlay arrows' street names ("교차로", "이정동") flashing into NEXTHUD's picture (the first drive of v1.0, its
  KOMBI record: NEXTHUD's route start again every few seconds): the KOMBI worker read NEXTHUD's alive file as "stopped" when it
  found it empty (written 4 times a second, truncated first) or a time just after its own clock (now - t went round), so it drew
  its arrows for a moment and stepped aside again (NEXTHUD's route start again = the blink). Now the worker keeps the last good time
  and takes a time ahead of its own as fresh; NEXTHUD writes the file as 12 bytes over the old ones, never empty.
- Menu "NEXTHUD": "Song on its own line" (off by default): the song alone on the top line, the car smaller (110 px from the front,
  183 px from the side), the date and the rest under it in turn. "Info in turn during a route" (off by default): off, the route
  shows only the distance, the street (with the exit), the road and the arrow.
- The menu without "Lane row from" and "Lanes under the car's warning (test)" (the CarPlay arrows' own; NEXTHUD draws its own lanes;
  the saved settings stay).
- The route's distance and top line 10 px in from each side (the HUD cut the edges off).
- Test: a cyan corner mark and "T" in the bottom right (rows 126..156, under the safe area): is the space clear of the car's red
  speed line while driving?
- The "Update from USB" row: "[v1.1] USB 업데이트" (the version first: "(현재 G30-NEXTHUD-v1.0)" was cut off).

## G30-NEXTHUD v1.0 (2026-12-16; version file G30-NEXTHUD-v1.0, numbering starts again; after G30-3.9's drive)

- The plugin's own song line ("HUD info without a route") is gone, and its menu row: NEXTHUD shows the song (the driver). It was
  also what stayed frozen on the HUD when NEXTHUD's alive file looked old for 3 s (NEXTHUD waits up to 2 s for each cluster
  reply): the CarPlay arrows came back, drew, and stepped aside again over a picture they had replaced.
- That, fixed three ways: NEXTHUD writes its alive file on every pass (4 a second) and before every call to the cluster; the KOMBI
  worker waits 10 s (was 3) before it takes over; and each time it steps aside again it counts (state file gen=), and NEXTHUD puts
  its route start back when the count changes.
- The car's warning (the driver turned the BMW navigation's own warning box off): always the warning picture, the headlights
  blinking every 300 ms (posts every 250 ms then); our route start again when it comes, when its text changes and 3 s after it.
  The pause option of G30-3.9 / 3.10 is gone.
- No route: the car (120 px) and the info line under it at rows 100..118 (G30-3.9's line was under the car's speed line). The
  menu has a row each: the song, the artist, the date, the time (files nexthud_no_song, nexthud_artist, nexthud_no_date,
  nexthud_no_clock); several in turn every 5 s.
- The car from the side (the driver's drawings, tools/nexthud/side_body.png and wheel.png), 200 px, on the no-route screen, and its
  wheels turning (four frames 18 degrees apart, one every 300 ms): menu rows "Car from the side" and "Wheels turning" (files
  nexthud_side, nexthud_wheels; both off by default). The wheels turn only while the car moves: rghook.c reads the speed from the
  head unit's own GPS sentences to the iPhone (LocationInformation 0xFFFB, $GPRMC speed over ground; read only, the first 8
  sentences logged with the debug log) and the state file carries it (speed=, km/h x10); from 5 km/h on, still after 2 s under
  3 km/h or with no speed, a step every 600 / 400 / 250 ms by speed. The warning stays the front view (its headlights blink).
- With no route: the song and the artist over the car (when playing), the date and the time under it ("2026.12.16.(수) 10:01"),
  and under that the place (the municipality from the head unit's GPS position: KOSTAT 2018 boundaries, tools/nexthud_geo.py),
  the time since the start and the distance driven (the GPS speed added up), the chosen ones in turn every 5 s (menu rows: show
  the place, the drive time, the distance; all on by default). rghook.c reads the position from the same $GPRMC as the speed.
- After the first drive of v1.0 (too small, flicker, no USB log): text 20 px (was 13), the distance 40 px figures (was 30), the
  car 140 px from the front / 233 px from the side, one line under it (the greeting, then the date, the song, the place, the drive
  time, the distance in turn every 4 s); the route's road and arrow larger (road from row 40, 0.45 of a lane), one line top right
  (the street, then the info); the warning screen larger. The chevrons step every 500 ms (posts every 500 ms in a route, not 250).
  The USB logger: no pid check any more (after an installed update the old logger's pid could stand for another ksh, so none ran):
  each run of boot.sh starts its own and writes a token, an older logger ends; NEXTHUD_LOG/status.txt tells when a logger wrote.
- The greeting: once a boot, when NEXTHUD first has the HUD, the car drives in from the right, curves towards the driver (75, 60,
  45, 30, 15 degrees: the driver's drawings) and stops facing the driver flashing its headlights twice; a frame every 150 ms, 34
  frames; a refused post ends it. Menu row "Greeting at the start" (on by default).
- Then, under the car, "<name>님 안전운전하세요." for 4 s (the iPhone's name: DeviceInformationUpdate 0x4E09, read by rghook.c;
  "의 iPhone" / "'s iPhone" left off; none: "안전운전하세요."), alone: the song, the date, the place, the drive time and the
  distance come after it. The greeting's pictures at the no-route front car's size, all standing on its row, so it ends just where
  that car is.
- The route laid flat, AR style, filling the picture: the road from row 36 down to the safe area (86 rows, wider than the picture at
  the bottom), the arrow 0.4 of a lane wide, the road moved away from the turn's side so that the head stays in the picture. The
  arrow's shaft dim with bright chevrons on it marching on towards the head (a quarter of their spacing every 250 ms; the route
  posted every 250 ms). Above the horizon: the distance big on the left; on the right the chosen info as with no route (the song,
  the artist, the date, the time) and what is left of the route in turn every 5 s, and under it the street (with the exit).
- The route arrow larger: 0.3 of a lane wide, its head 3.6 x 3.2 of that, the turn between 1.5 and 2.4 road depths ahead.
- The USB log goes on for the whole drive (up to 2000 KOMBI files) and starts again in a new folder when the stick comes back;
  nexthud.log is kept up to 1 MB.
- G30-3.10's changes are in (safe area, the road and lanes, whole messages read, retries, the process kept running).
- Checked: imports of every library as G30-3.6's; the worker's frame 984 bytes (1016 before: the song line's code is gone); every
  static handed to the system 8-byte aligned, spawn()'s inheritance buffers too; no division by a variable. Not car-verified.

## G30-3.10 (2026-12-16, NEXTHUD; after G30-3.9's first drive, no log of it)

- A safe area: the car's own speed line covers the picture from about row 123, so nothing is drawn below row 122 (the song, the
  date and what is left were hidden there). No route: the info on the top line, the car under it.
- A route as on the road: the road across the right of the picture narrowing to the horizon, its lanes as TMAP gives them, the
  lanes to take tinted, and a wide arrow laid on the ground from the lane to take, round the turn and out, its turn nearer as the
  distance falls (roundabouts, arrival, ferry: the plugin's own picture, large). The lane strip is gone.
- (나) The car's warning: our route start again when it comes and when its text changes (at most every 3 s), so the warning
  picture is on top; the log tells how they take turns. (가) unchanged.
- Taken for the drop the driver saw when a song changed (the plugin's song line came back and stayed): the sink connection's
  messages were read 64 bytes at most, a longer one ended the session; now every message is read whole on both connections. A
  refused post is tried twice more; the first retry after a close is in 10 s; the cancel is sent unless a BMW route runs; each
  close is logged with its reason and the song. A NEXTHUD process that ends is started again by boot.sh after 10 s, five times a
  boot at most.
- Imports, the worker's frame and the 8-byte check as G30-3.9. Not car-verified.

## G30-3.9 (2026-12-16, NEXTHUD)

- **NEXTHUD**: our own pictures in the windscreen HUD through the G30 picture-in-picture (G30-3.8's test showed it on this car:
  006.025.001, newDisplaySink HUD 277 x 160, 20 pictures). A loop of its own (libcpprobe.so NEXTHUD_RUN=1, src/nexthud.h), started
  by boot.sh after the bootloop guard (not in safe mode): while CarPlay runs and the menu's "NEXTHUD on" is ticked, it opens the
  picture-in-picture and draws: no route, the driver's car (tools/nexthud, his drawings) and the chosen info in turn every 5 s (the
  song, date and time; one alone, or none); a route, the street, the distance in big digits, the maneuver with its lanes (the
  plugin's own drawings, hudshapes.h) laid on a road narrowing to the top, the exit number and what is left; the car's warning,
  the car with blinking headlights and the limit sign or the section's average speed read from the warning's text. Posted when
  the picture changes (at most every 400 ms) and every 5 s.
- The car's warning, a menu choice: (나, default) the warning picture is posted under it; (가) "Pause the picture under the car
  warning" posts nothing then. Either way the captured route start goes again 3 s after it ends (the BMW navigation writes its
  warning into maneuver 0's description, where the picture is).
- librghook-kombi / -both: the KOMBI worker writes /dev/shmem/nexthud.state (guidance, lanes, the song, the warning and its text,
  the BMW-route yield; at most every 500 ms, once a second anyway) and steps aside while NEXTHUD's alive file
  (/dev/shmem/nexthud.alive) is fresh (3 s), as for a BMW route; stale = the CarPlay arrows back with a whole graph. NEXTHUD writes
  that file before it opens, removes it when it closes, and gives up after 6 refusals in a row (30 s, then 5 minutes apart).
- Menu: "NEXTHUD >" on the first page: NEXTHUD on, Pause the picture under the car warning (가), Show the song, Show date and time
  (files nexthud_off, nexthud_warn_pause, nexthud_no_song, nexthud_no_clock; read every 2 s).
- Fonts: Noto Sans CJK KR Bold (SIL OFL 1.1), 13 px (ASCII, the 2350 KS X 1001 syllables, a few signs) and 30 px digits, 2 bits a
  pixel, generated with the car pictures by tools/nexthud_assets.py into src/nexthudart.h.
- Checked: imports of every library as G30-3.6's; the worker's stack frame unchanged (1016 bytes); every static handed to the
  system 8-byte aligned in the built files, spawn()'s inheritance buffers too; no division by a variable. The USB log no longer
  starts G30-3.8's test picture and copies nexthud.log and nexthud.state. Not car-verified.

## G30-3.8 (2026-12-16, NEXTHUD)

- NEXTHUD's first test: one picture through the G30 picture-in-picture (src/pip.h, src/pipscreen.h from st1ng 2.0.0-beta.14, a port
  of NBT-AAD's PR 232 verified on a G30 with 007.039.008; this car has 006.025.001). In libcpprobe.so (NEXTHUD_TEST=1, src/nexthud.h),
  started by boot.sh's USB logger once a boot, a minute after it found the stick: Screen's displays written down, DisplaySink 0xB009
  subscribed from the unit's own address, the PiP resource on the factory guidance instance 0xC8 (no controller of ours, no address
  added on vlan73), a white frame, red / green / blue bars and a cyan arrow posted once a second for 20 s, then the captured cancel.
  Log /dev/shmem/nexthud.log, copied to the stick. Every struct and buffer it hands to the system is 8-byte aligned (pip.h Addr, Tv,
  the RPC buffers; pipscreen.h's arrays; the statics, checked in the built file). Not car-verified.
- The USB log folder is NEXTHUD_LOG (was MAPHUD_LOG). The other libraries are byte for byte G30-3.6's.

## G30-3.7 (2026-12-16)

- The drive log on a USB stick, for MAPHUD (boot.sh): with a folder MAPHUD_LOG at the top of the stick (or one folder down), each
  boot writes MAPHUD_LOG/<date_time>: the KOMBI link in full (vlan73, service discovery included, 1600 bytes a packet, files of
  20000 packets), a 20 s sample of every network interface at 2 and 10 minutes, and every minute rghook.log, the plugin log and
  the route guidance file; every 5 minutes sloginfo, hogs and the plugin's KOMBI record; flushed every minute. A ksh started by
  boot.sh as the update helper; nothing of ours is spawned from a library, nothing is sent. Without the folder: nothing but the
  look for it. Not car-verified (the driver skipped the test run). Libraries unchanged from G30-3.6 (byte for byte).

## G30-3.6 (2026-12-16)

- New menu row "Lanes under the car's warning (test)" (off by default; file kombi_warn_lanes). The KOMBI records of every warning:
  the BMW navigation writes maneuver 0's description anew with its warning model and an empty lane list, and zeroes model 0x22, so
  the row went whatever the car position was (G30-3.3's wider section changed nothing: the driver, 2026-12-16, G30-3.5). With the
  switch on, once for each warning model: our model 0x22 again and the BMW navigation's own description with our lane model in its
  lane list (kombi.h Graph::warnLanes). Not car-verified; off = G30-3.5's behaviour.
- The installed version in the menu: the row "Update from USB (now G30-3.6)" (texts.py reads carplay-advanced.sh's VERSION).
- A refused HUD info is cleared at once (2026-12-15 22:53: the info "refused" twice had been drawn and stayed for the evening).
- Car-verified 2026-12-16: the update helper (G30-3.4) works, "Update from USB" installed a version from the stick.

## G30-3.5 (2026-12-15 night)

- The HUD info (the song name without a route) is never shown with the destination flag and "0 m" any more (the driver's photo:
  "\u266a song.." with the flag and 0 m). That was the fallback after one refused info frame, kept for the session. A refused info
  is now tried again after 10 s as it was (no icon, empty distance), three times a session, then the info is off for the session.
  kombi.h Output::showInfo. Why the KOMBI refused it that evening is not known yet (no log of that drive).

## G30-3.4 (2026-12-15)

- Fixed: "Update from USB" and "Go back to the previous version" did nothing in the car (log: "update.sh not started": the HMI
  process could not start a process of its own). The menu now leaves a request file and a helper started by boot.sh at every boot
  runs update.sh for it (within 2 s). Driving behaviour is unchanged from G30-3.3.

## G30-3.3 (2026-12-15, G30_HUD_Patch_3.3.zip; after G30-3.2's first drive: the lane row shows, no blink reported)

- G30-3.2 on the car (08:17 to 08:27): no frame refused with the car position -1, 42 0x11 of ours in ten minutes, nothing of ours
  under the two warnings, a leaked distance emptied once. The lane row shows (the driver).
- **The lane section reaches 3000** (was 99): under its warning the BMW navigation's 0x11 carries the distance to the camera (0 to
  1010 m in the records) in place of -1, outside the section, and the row went (the driver: no lane row under the warning). With the
  wider section that position lies inside it. Nothing more of ours goes under the warning. kombi.h kWarnTopM.
- TMAP's orange (recommended) and white (possible) lanes both come as status 2 (no status 1 in any record): the HUD shows both as
  recommended; nothing to tell them apart. Shared lanes keep all their arrows (the driver's choice).
- update.sh looks in every folder of /mnt, /fs and /media for the stick, counts the same patch once, and on "no patch" writes what
  those folders hold and df to the log. The log lines name the version (G30-3.3).

## G30-3.2 (2026-12-15, G30_HUD_Patch_3.2.zip; G30-3.1 that G30 HUD Installer can install)

- G30-3.1 did not install (2026-12-15 08:11, "No complete plugin ... update.sh version"; nothing on the car changed): G30 HUD
  Installer uploads a fixed list of plugin files, without the two new ones. carplay-advanced.sh now writes update.sh (its own copy,
  the same text as plugin/update.sh) and version (VERSION) into the uploaded folder when they are missing, then checks and installs
  as before. Nothing else changed from G30-3.1.

## G30-3.1 (2026-12-14, G30_HUD_Patch_3.1.zip; G30-3.0, never driven, checked against every HU log again)

- **No position feed between the graphs** (posBmw frame): the BMW navigation's 0x11 and ours differ in more than the position (the
  destination text and unit, other bytes), and G30-3.0 still sent ours every 100 ms: two senders taking turns, as in the blink of
  info13 to G30-2.6. Now one 0x11 / 0x21 after each graph and none between; the BMW navigation's own 0x11 (-1, every 0.2 to 0.5 s)
  has the KOMBI check the lane section. kombi.h Output::feed.
- **The distance alone under the car's warning** (30 warnings in the KOMBI records): the BMW navigation's warning shows maneuver 0
  without an arrow, with ManeuverDistance 0 (0x1D000000) emptied; the watch notices it 0.65 to 1.1 s late and a distance update of
  ours sent meanwhile (one in each G30-2.6 warning, 2026-12-14 08:20 and 08:22) filled it again. When the warning is noticed and a
  distance update of ours went within 1.5 s before, that distance is emptied again, once. kombi.h Output::tick (kLeakMs).
- **"Always": the stale-distance rule only when the set comes** (replayed over three drives' RG messages, old and new logic side by
  side: lane row 1245 s -> 2737 s, 305 s -> 305 s, 128 s -> 185 s): a set nearer than its own junction when it comes takes the
  maneuver's own distance once that arrives; driving away and "junction passed" then work as before. rghook.c lanes_stale.
- **Update from USB looks in /mnt/umass*** (where NBT-AAD USB Tools finds the sticks on these units) and /fs/usb*; G30-3.0 looked in
  /fs/usb* only. plugin/update.sh.
- spawn()'s inheritance buffers at 8-byte addresses in librghook-kombi.so and -both.so; imports as G30-2.7's.

## G30-3.0 (2026-12-14, G30_HUD_Patch_3.0.zip; G30-2.7 with the car position -1, the lane hold fixed for "Always", a G30 menu in Korean, update from USB and go back)

- **The lane row with TMAP, without the blink** (every KOMBI record from 2026-12-09 to 12-14 read again): the BMW navigation sends its
  destination info 0x11 with the car position -1.0 every 0.2 to 0.5 s while the car moves, in every record and every version. The KOMBI
  draws the lane row only while the position of the last 0x11 lies inside the maneuver's lane section (NBT-AAD j29_graph.hpp), so the
  row came and went with each of them (info13 to G30-2.6: the blink) or, with G30-2.7's 0x21 alone, never came (2026-12-14 16:31: four
  lane rows sent and accepted, none drawn). Now our route frame is moved so the car position we claim is -1.0 itself: every 0x11 and
  0x21 of ours carries -1 (-10 tenths), maneuver 0 sits the section's span below it, its lane section from there to 100 m above -1,
  maneuvers 1 to 4 at a fixed offset below maneuver 0 (order kept for in-place updates). The BMW navigation's 0x11 then changes
  nothing on the KOMBI. A frame the KOMBI refuses with it: G30-2.6's frame (the template's positions, the 0x11 every 100 ms) for the
  session. kombi.h posBmw, iToF64, Graph::start / shiftPos / distance / position, Output::dropShift.
- **"Always, every junction": a junction's lanes no longer dropped** (2026-12-14 16:34, 2 km before 서산세무서): the set ("954m")
  came while the distance was still the previous maneuver's (286 m); the maneuver's own (3654 m) came a moment later and the hold
  took it for driving away. With "Always", a set that names its junction's distance cannot belong to a maneuver nearer than that
  junction: a shorter least distance was the previous maneuver's and is replaced. And a held set ends once the car has gone its
  junction's distance (+30 m): the junction passed, as TMAP takes it off its screen. rghook.c lanes_shown (LANE_STALE_M, LANE_PASSED_M).
- **The menu without the confusing rows**: "Lane row moves toward the turn", "Lane row under the car's warning", "Redraw after a
  warning" and "Lane position as before" are gone and fixed (the row stays where it came; nothing of ours under the car's warning; one
  whole graph 3 s after it; the car at -1). Their files from older versions are not read. rgkombi.cpp readTuning.
- **The menu in Korean** (the head unit runs in Korean, DeviceLanguage::ko): texts.py KO, files ko.txt and ko-KR.txt.
- **"Update from USB" and "Go back to the previous version"** (first page, each a page with one button): plugin/update.sh. From a USB
  stick with the patch zip unpacked onto it (nbtevo-carplay-advanced/plugin, at the top or one folder down; exactly one), or the
  plugin folder the last install / update / go-back replaced (the newest committed backup in /var/opt/carplay-advanced-backups;
  pressed again it goes forward). As the installer: staged and compared in a new backup folder first, the running folder moved to it,
  the links made with the new boot.sh, then the head unit restarts (restart.sh). Only the plugin folder changes. plugin/version
  (G30-3.0) names the version; the installer copies update.sh and version too. cpm.cpp onUsbUpdate / onGoBack (actions 404, 409).
- spawn()'s inheritance buffers checked in the build: Slog and Alert at 8-byte addresses in librghook-kombi.so and -both.so; imports of
  every library as G30-2.7's.

## G30-2.7 (2026-12-14, G30_HUD_Patch_2.7.zip; G30-2.6 with the lane row's position in the guidance status only)

- **The arrow and its distance no longer blink while a lane row shows** (a G30 drive with TMAP, 2026-12-14 08:15 KST: the KOMBI
  record and a video). The BMW navigation sends its own destination info 0x11 without a route (-1.0 and the car's heading) whenever
  the car turns, every 0.4 to 0.9 s; the lane feed's 0x11 put the route position back every 100 ms, and each -1.0 / position pair
  made the KOMBI fade the arrow and its distance out and in (the video: off about 0.25 s every 0.84 s, the BMW navigation's 0x11
  times to the millisecond). Before a lane row came (no feed) its -1.0 alone blinked nothing. Now the feed puts the position in
  the guidance status 0x21 only (route distance, tenths of a metre), which the BMW navigation does not send; the 0x11 keeps what
  the whole graph or the BMW navigation last put there. Whether the KOMBI keeps the lane row on the 0x21 alone is to be seen in
  the car: the new checkbox **"Lane position as before (may blink)"** (first page; file kombi_pos_dest, action 396, model 397,
  text 95) sends the 0x11 too, as until G30-2.6, applied within 2 s. kombi.h posDest, Graph::position; rgkombi.cpp readTuning,
  tuneSig; cpm.cpp kFlips[7], onFlip7.
- Not changed: the distance alone just before the car's warning (the warning watch sees it 0.65 to 1.1 s late: tcpdump hands over
  the packets about once a second, so no delay of ours could keep out of that window), and the template's maneuvers 1 to 4 (the
  HUD shows maneuver 0 only).
- spawn()'s inheritance buffers checked in the build: Slog and Alert at 8-byte addresses in librghook-kombi.so and -both.so.

## G30-2.6 (2026-12-12, G30_HUD_Patch_2.6.zip; G30-2.5 with the redraw as a menu choice and the section check's distance as news)

- **"Redraw after a warning >" on the first page**: "3 s, once" (default, as G30-2.5) or "1.5 s and 6 s" (as G30-2.4); the file
  kombi_alert_redraw (1 / 2), read at each route start. The checkbox "Redraw 4 times after a warning" (G30-2.3) and FULL-slim8's
  four redraws are gone. cpm.cpp kTunes[8] (actions 380..383, models 384..387; two of them shown), handlers onTune80..83.
- **The BMW navigation's distance under its warning counts as news of it**: a G30's section speed check shows the average speed and
  the distance left ("90km/h", "200 m"); the distance comes as 0x0A, the average speed as 0x0D. A 0x0A while the warning shows (ours
  send nothing then) now keeps the warning from being taken as ended (kAlertMaxMs, 300 s).
- Otherwise as G30-2.5.

## G30-2.5 (2026-12-12, G30_HUD_Patch_2.5.zip; G30-2.4 with one redraw after a warning)

- **One whole graph 3 s after the car's warning ends** (was two, at 1.5 s and 6 s; the driver: not so tight, and once). Nothing
  of ours goes until then (alertHold), so no in-place frame comes before it. The menu's "Redraw 4 times after a warning" still
  gives FULL-slim8's four (1, 3, 6 and 10 s).
- Otherwise as G30-2.4.

## G30-2.4 (2026-12-12, G30_HUD_Patch_2.4.zip; G30-2.3 with the highway change as a slight turn)

- **iAP2 "change highway left / right" (52 / 53) go as a slight left / right (KOMBI 2 / 3), not as a lane change (32 / 33).** A G30
  with TMAP (photos): 53 at an IC ("추부IC 교차로", 5.9 km) showed as a small lane change icon without the street line, where a
  junction's slight right (50, KOMBI 3) and a straight on (1) the same day were full arrows with the street. The lane arrows'
  turn way (turnWay) is the same 45 degrees.
- Otherwise as G30-2.3.

## G30-2.3 (2026-12-12, G30_HUD_Patch_2.3.zip; G30-2.2 with its switches as menu rows)

- **Three checkboxes on the first page** (the driver cannot make files in the settings folder): "Lane row moves toward the turn"
  (kombi_lane_move), "Lane row under the car's warning" (kombi_lanes_under_alert), "Redraw 4 times after a warning"
  (kombi_alert_redraw4, new). All off by default, as G30-2.2; each applies from the next route. They are cpm.cpp kFlips 5..7
  (presentOn), handlers onFlip5..7 registered in both menus, models set at start; the HUD-only menu keeps the rows (build.sh).
- Otherwise as G30-2.2.

## G30-2.2 (2026-12-12, G30_HUD_Patch_2.2.zip; G30-2.1 with the lane row still)

- **The lane row stays where it came** (the driver: the aim is a row that looks still, not one that moves smoothly). Its position
  is the one the graph sent (the car at the start of its lane section, posFollow) until the next graph, still sent every feedMs()
  so the KOMBI keeps the row; G30-2.0's smoothing only with the switch `kombi_lane_move` (the row moves toward the car as before).
- Otherwise as G30-2.1.

## G30-2.1 (2026-12-12, G30_HUD_Patch_2.1.zip; G30-2.0 with its menu fixed before it went into a car)

- **The G30 menu without iDrive control had three submenu actions left pointing at the pages it took out** (hmiAction 40 -> 41,
  43 -> 44, 49 -> 50). G30-1.0 left none such; a menu row or page the HMI cannot resolve has stopped the HMI before (info15's
  radio button without a handler). They are gone; the HUD-only menu (built by build.sh) had none. The libraries as G30-2.0.

## G30-2.0 (2026-12-12, G30_HUD_Patch_2.0.zip; from a G30's HU log of a 2-hour drive with G30-1.1/1.2, its KOMBI record, photos and videos)

- **Nothing of ours under the car's warning.** The KOMBI record: while the BMW navigation's warning showed ("과속주의", "70 km/h구간"),
  our lane row position (0x09 infos 0x11 and 0x21, every 100 ms) and distance (0x0A info 0x1D) still went (FULL-slim6), and the
  BMW navigation wrote its countdown into the same elements; a video shows the whole HUD going off and on about once a second,
  neither the warning nor the arrow shown, the distance alone ("9 km"). Now no arrow, distance, lane row, HUD info or clear of
  ours goes while a warning shows and for kAlertSettleMs after it (kombi.h alertHold); a maneuver or lane row that changed meanwhile
  goes as a whole graph after it. Test switch `kombi_lanes_under_alert`: FULL-slim6's lane row and distance under the warning.
- **Two whole graphs after a warning, not four** (1.5 s and 6 s after its end; FULL-slim8: 1, 3, 6 and 10 s). Every whole graph
  blinks the HUD (a video: graph, blank, small arrow, graph), and in a town a warning came every few tens of seconds (about 20
  whole graphs in 8 minutes after the start). The 30 s fallback resend waits for the first of them (it went in place 1 s after a
  long warning: FULL-slim7's blank). Test switch `kombi_alert_redraws` 1..4 (4 = FULL-slim8's).
- **A warning without news counts as ended after 300 s** (was 60 s): 30 km/h zones and a section speed check showed for minutes
  with no new 0x0D for over 60 s, and our graph went over them (5 times in the drive). Its empty 0x0D still ends it at once.
- **The lane row moves smoothly**: the row's position went every 107 ms but the iPhone's distance changed every 720 ms, so the row
  stepped. Between updates the distance goes down at the speed the iPhone's last step showed, for no longer and no further than
  that step, at most 40 m, and never back up; a distance grown and kept 3 s is a real correction (as backHold). Test switch
  `kombi_no_smooth`.
- **The KOMBI capture keeps the drive**: Connectivity starts mm-ipod twice at each connection, the first ending within 3 s, and its
  empty record took kombi_cap.pcap.old's place; only a record of 200 KB or more becomes kombi_cap.pcap.old now.
- **No iDrive control in the G30 menu** (knob tilts, rotation as zoom, touchpad): not used in the G30. The menu: Full-screen
  CarPlay, CarPlay directions in HUD, Lane row from, HUD info without a route, HUD debug log, Restart to apply. Its files stay
  as they are (all off).
- Otherwise as G30-1.2 (its whole graph after the distance alone, kUnknownMs, never seen in the drive: the iPhone always sent the
  maneuver's data; kept).

## G30-1.2 (2026-12-12, G30_HUD_Patch_1.2.zip; G30-1.1 and a fix for the distance alone, its cause taken as the driver asked)

- **After a motorway exit (and in a section speed check) the HUD showed the distance alone, no arrow** (a G30, G30-1.0; its record
  lost, see G30-1.1). Taken, at the driver's word, to be the iPhone (TMAP) naming a maneuver it sent no data for: 0x5201 with a
  maneuver index and the distance, no 0x5202 for it. After the 3 s wait (kUnknownMs) that maneuver's straight arrow now goes as a
  whole graph, as at a route start, which always draws, and when its data (or another maneuver's) comes, that goes as a whole graph
  too (`kombi: maneuver N still without its data after 3 s ...`, `kombi: maneuver N with its data again: as a whole graph`). Until
  now both went in place, as distance and arrow frames into the graph shown, which may leave the arrow out. In place again after
  them. The HUD blinks once at each. Output::wholeNext; the worker's two new variables are statics (its frame as before, 1016 bytes).
- Otherwise as G30-1.1.

## G30-1.1 (2026-12-12, G30_HUD_Patch_1.1.zip; from a G30's HU log: a drive's records gone once CarPlay connected again)

- **rghook.log is kept across CarPlay sessions.** Each new mm-ipod opened it with O_TRUNC, so a drive's lines (a route at 09:40)
  were gone when the phone connected again at 10:03 and the log was collected after it. Now it is appended to, each session
  starting with `===== CarPlay session (mm-ipod pid N) from HH:MM:SS UTC (HH:MM KST); log ... =====`; past 3 MB it goes to
  rghook.log.1 (the one before dropped) and a new file starts. lseek, rename and getpid are looked up at run time: nothing new is
  linked. Test switch `rghook_log_truncate`: one session only, as before.
- **The KOMBI capture writes each packet as it comes** (tcpdump -U): the same drive's kombi_cap.pcap.old was empty (0 bytes), its
  buffer never written. If tcpdump ends at once with -U, it starts again without it (`tcpdump -U ended at once, again without -U`).
- Otherwise as G30-1.0. With the HUD debug log on, every route guidance update (distance, maneuver type, description, road, lanes,
  time of day) was already in rghook.log; it now survives the next connection.

## G30-1.0 (2026-12-12, G30_HUD_Patch_1.0.zip; the G30 line starts again at 1.0: 1.6.5-FULL-slim8 with a G30-only menu)

- **The menu holds only what a G30 (Ethernet KOMBI) shows**: Full-screen CarPlay, CarPlay directions in HUD, Lane row from, HUD
  info without a route, iDrive control, HUD debug log (from HUD effects), Restart to apply. Gone: HUD effects (colour, fill, blink,
  next turn, large lane arrows: the MOST HUD's drawing, not the KOMBI's), Car and HUD type (6WA / 6WB / MINI), and Lane row tuning
  but its "Lane row from". Only the pages and their buttons went (plugin/CarPlayMenu.xml); every action, model and handler stays.
- **Their settings at the defaults, their files not read**: GPS jitter hold 30 m, wait for lanes 1.5 s, resend while lanes shown,
  sync, shared lane arrows, position follows distance, destination distance off, resend after a camera warning 10 s (on a
  G30 as before; its file is still read, as a test switch), and Fill toward the turn off on the KOMBI (a G30 took the bar's values and showed no bar). A file
  left by the older menu cannot change them unseen. The test switches without menu rows (kombi_feed_ms, kombi_feed_slow,
  kombi_lane_feed_still, kombi_alert_restore, kombi_no_alert_restore, kombi_alert_watch_off) stay.
- The 2 s change watch (slim5) looks at kombi_lanes_within only.
- Otherwise as FULL-slim8.

## 1.6.5-FULL-slim8 (2026-12-11, local build on 1.6.5-FULL-slim7; from a G30's HU log with FULL-slim5 and its driver)

- **After a rear speed camera the arrow did not come back, the distance alone shown** (slim5, slim6 and slim7 alike). The BMW
  navigation ended its warning (an empty 0x0D) at the camera, 10 m before it, but the KOMBI kept the warning up until the car had
  gone on past the camera (the driver). Our resend 1.6 s after the end (in place, taken with code 0) came while it still showed,
  and the in-place frames after it never brought the arrow back: the warning's own layout (the BMW navigation's root, distance and
  text elements) stays in the KOMBI's graph, only our distance element kept changing. Now, after a warning, the maneuver or the HUD
  info goes as a whole graph, as at a route start, which always draws: 1, 3, 6 and 10 s after the warning's end, each while the
  last graph went before it (`the maneuver sent again as a whole graph: the car's warning ended`). The HUD blinks briefly at each.
  Our own frames only; nothing of the car's is sent or changed.
- Otherwise as FULL-slim7.

## 1.6.5-FULL-slim7 (2026-12-11, local build on 1.6.5-FULL-slim6; from a G30's HU log with FULL-slim6)

- **After the car's speed warning, the arrow, the street and the lane row came back blank, the distance alone shown**, until the
  next warning (twice in one drive). The KOMBI record: after a warning of over 30 s, the 30 s fallback resend was due the moment
  the warning went and went 0.63 s / 0.73 s after its end; the KOMBI took it (code 0) and showed nothing, and as it counted as
  drawn, the resend for the warning's end did not go. The same frames 1.3 s .. 1.7 s after an end were shown each time. Now
  nothing goes within 1 s of the end (kAlertSettleMs, was 0.5 s), a graph sent then does not count, and the maneuver or the HUD
  info goes once more 3 s after the end (kAlertAgainMs), in place. Our own frames only; nothing of the car's is sent or changed.
- Otherwise as FULL-slim6.

## 1.6.5-FULL-slim6 (2026-12-11, local build on 1.6.5-FULL-slim5)

- **The lane row goes on under the car's speed warning**: in a G30 the warning and the lane row are separate parts of the HUD
  (the driver's report), so the lane row's position is sent every 100 ms while the warning shows as at any other time. The
  maneuver and the HUD info (the street line, where the warning shows) still wait until it has ended.
- Otherwise as FULL-slim5.

## 1.6.5-FULL-slim5 (2026-12-11, local build on 1.6.5-FULL-slim4)

- **The menu's lane row settings and "Fill toward the turn" apply within 2 s**, mid-route too: until slim4 they were read at the
  connection and at each route start only, so a change made while guided (a G30's HU log: "Lane row from" and "Fill toward the
  turn" changed during a route, no route started after them) did nothing that drive. The KOMBI worker compares the settings' files
  every 2 s and reads the tuning again when one changed (`kombi: the menu's lane row settings changed: applied now`).
- Otherwise as FULL-slim4.

## 1.6.5-FULL-slim4 (2026-12-11, local build on 1.6.5-FULL-slim3; from a G30's HU log with FULL-slim2)

- **No emoji to the KOMBI**: a YouTube title starting with U+1F3A4 ("\U0001f3a4Singer&Singer - ...") went as "\u266a \U0001f3a4Sin.." (a surrogate
  pair); the KOMBI accepted it (code 0) and showed nothing, the street line blank, for that song only. Signs above U+FFFF, the
  variation selectors U+FE00-FE0F and U+200D are taken out of the song's title and artist before they are measured and cut
  (kombi.h dropWide), and out of every text to the KOMBI (utf16be); no space is doubled where one went. U+266A, U+266B and U+25B6
  (shown in a G30) are kept.
- Otherwise as FULL-slim3 (the car's warning watch with the capture's filter).

## 1.6.5-FULL-slim3 (2026-12-11, local build on 1.6.5-FULL-slim2; from a G30's HU log with FULL-slim2)

- **The car's warning watch ran 3 s and ended, every minute** (`car warning watch ended (no tcpdump?)` after each start), so it
  never saw the BMW navigation's warnings and the maneuver and the HUD info went again every 10 s / 20 s as before, though the
  KOMBI record of the same drive has every warning and its end ("30 km/h구간", "과속주의 ", "60 km/h구간", then an empty text).
  The KOMBI capture's tcpdump ran the whole drive beside it; the watch's differed in its filter (variable offsets into the TCP
  data) and in having no stdin. The watch now uses the capture's own filter (the head unit's TCP segments with data to the KOMBI)
  with stdin /dev/null, and finds the SOME/IP method and info itself, every message within a segment's first 300 bytes (was the
  first message only). tcpdump's own errors go to /dev/shmem/kombi_alert.err and into rghook.log when the watch ends
  (`kombi: car warning watch: tcpdump said: ...`).
- Otherwise as FULL-slim2.

## 1.6.5-FULL-slim2 (2026-12-11, local build on 1.6.5-FULL-slim1; from a G30's mm-ipod core)

- **The cause of mm-ipod stopping (info15, info16, FULL-slim1)**: SIGBUS (signal 10) in libc on the KOMBI worker thread, at its
  first spawn(). The `struct inheritance` handed to spawn() was a `static u8[512]`, aligned to one byte: the linker put Slog's at
  .bss+0x8228 until info12 (4-aligned by luck) and at +0x8f33 (odd) once info13 added the warning watch's statics, the watch's own
  at +0x88af; libc reads it with word loads, and the ARM core faults on an unaligned one. Both buffers are 8-byte aligned now
  (`unsigned long long[64]`). Not the stack: the worker's thread has 132 KB (0x21000) and used 1.6 KB when it stopped.
- Otherwise as FULL-slim1.

## 1.6.5-FULL-slim1 (2026-12-11, local build: every change of info13-16 on 1.6.5-lanes10-info12, with less stack than info12)

info15 and info16 stopped mm-ipod in a G30 when CarPlay connected, both at the KOMBI sender's first spawn (tcpdump, or sloginfo
with the watch off); info13 had grown the worker thread's frame by 264 bytes (1512 -> 1776). Taken as the worker's stack running out
there (not confirmed by a core yet). This build:

- **The worker's stack below info12's**: its frame 1016 bytes (info12 1512: the view `rg_view v` is static now); the warning watch's
  functions not inlined into it, their buffers static; rghook.c's lane judging not inlined into its callers, its log buffer static.
  Every other function's frame as in info12 (readTuning and manOf 8 bytes more); the deepest path from the worker 4720 bytes
  (info12 5216). Imports as info12.
- **The car's warning watch on again** (`kombi_alert_watch_off` turns it off).
- **mm-ipod's core into the menu log after each boot** (the mark in /dev/shmem/carplaymenu-core_seen, not kCfgDir).
- Otherwise as info16: the turn's own lanes only, the lane row's position every 100 ms (and the last one while held), the
  warning watch's resend when a warning ends, a lane to take without its lighter way, "Lane row from: Always, every junction"
  (with its handler).

## 1.6.5-lanes10-info16 (2026-12-10, local build on 1.6.5-lanes10-info15; from a G30's HU log after info15)

- **The car's warning watch off by default**: with info15 mm-ipod stopped (/var/dump/mm-ipod.core) right after the KOMBI sender
  started, where only the watch's start (rgkombi.cpp Alert: a ksh and tcpdump on a pipe) was new. It runs only with the switch file
  `kombi_alert_watch` until the cause is known; without it the maneuver and the HUD info go again every 10 s / 20 s as before.
- **"Lane row from: Always, every junction" had no handler** (info15): a tap stopped the HMI. Its handler is there; a radio button
  without one is never registered.
- **mm-ipod's core into the menu log**: once per new /var/dump/mm-ipod.core (its size and checksum in `core_seen`), the menu plugin
  writes it as hex into /dev/shmem/carplaymenu.log ("core <offset>: ..."), which the HU log collector prints; read only, on its own
  thread.

## 1.6.5-lanes10-info15 (2026-12-10, local build on 1.6.5-lanes10-info14)

- **"Lane row from: Always, every junction (as TMAP)"**: a fifth choice in Lane row tuning > Lane row from (`kombi_lanes_within` 1):
  the lane row at any distance and with every set the iPhone shows, whichever junction it is for (rghook.c's own-junction check of
  info13 off, as until info12 with "Any distance"). The default stays 800 m with the turn's own junction only. From the next route.

## 1.6.5-lanes10-info14 (2026-12-10, local build on 1.6.5-lanes10-info13; a photo of TMAP and the HUD at the same junction)

- **A lane to take without its lighter way**: TMAP's lane to take came as "left (-90), also -45" (TMAP draws a bright left arrow
  and a faint half-left one), and the KOMBI drew the pair as one half-left arrow under the left turn. A way that turns less to the
  same side as the lane's own (at most 60 degrees less) is left out of the lane's arrows (kombi.h manOf). Straight and right, U-turn
  and left, straight and left as before.

## 1.6.5-lanes10-info13 (2026-12-10, local build on 1.6.5-lanes10-info12; from a G30 drive with TMAP, rghook.log and the KOMBI record)

- **Only the turn's own lanes**: TMAP shows the lanes of the next junction that has any, often one before the turn (its set came
  140 m before a left turn and showed under the left arrow, two lanes straight on to take, until the turn's own set at 139 m).
  TMAP names each set by its distance (the description, "582m", "1.2km"): a set whose distance matches the maneuver's is shown,
  another junction's is not (rghook.c lanes_judge; the MOST HUD and the KOMBI alike). A set without a distance (other apps) as
  before. Switch `lanes_any_junction`: every set, as until info12.
- **The lane row's position every 100 ms** (was 180; `kombi_feed_ms` 180 as before): the BMW navigation sends its own destination
  info without a route (a heading in it) whenever the car turns, also while CarPlay's lane row shows (119 times in 2 minutes near a
  junction); it stayed on the KOMBI until our next position, 130 ms on average. While a position grown back by GPS is held, the
  last one goes again (until info12 nothing went then, about 1.2 s every 8 s, and the BMW navigation's info stayed that long).
- **The car's warning watched** (rgkombi.cpp Alert, kombi.h AlertState): the BMW navigation's warning text to the KOMBI
  ("80 km/h구간", "과속주의 ", "30 km/h구간"; method 0x0D) and its end (the same, empty), from a read-only tcpdump on vlan73. Once it
  works (it saw the BMW navigation's frames): nothing sent again while a warning shows (no resend, no lane row position), the
  maneuver or the HUD info again 0.5 s after it ended, else every 30 s only (was every 10 s / 20 s). A warning without news for
  60 s counts as ended. No tcpdump, nothing seen yet, or `kombi_alert_watch_off`: every 10 s / 20 s as before.

## 1.6.5-lanes10-info12 (2026-12-09, local build on 1.6.5-lanes10-info11; diagnostics only)

- **Route guidance log lines with the time**: with the HUD debug log on, each iPhone route guidance line (`RG 0x52..`, the
  distance, the maneuver and its lanes) ends with ` @HH:MM:SS.mmm` (UTC), to line the iPhone's lanes up with what went to the
  KOMBI in the KOMBI record (tcpdump's time), for the lane row moving up and down.

## 1.6.5-lanes10-info11 (2026-12-09, local build on 1.6.5-lanes10-info10; diagnostics only)

- **KOMBI traffic record for a whole drive**: no SOME/IP service discovery (port 30490, most of the traffic when parked), only
  TCP segments with data and UDP; at most 80000 packets (about 2 hours). How it went (started, tcpdump's own errors, ended) in
  /dev/shmem/kombi_cap.pcap.err, the session before's in .err.old.

## 1.6.5-lanes10-info10 (2026-12-09, local build on 1.6.5-lanes10-info9; diagnostics only)

- **KOMBI traffic record (HUD debug log on)**: for each CarPlay session the head unit's traffic with the KOMBI (160.48.199.96,
  vlan73) is recorded read only with tcpdump (no promiscuous mode) into /dev/shmem/kombi_cap.pcap, memory only, at most 40000
  packets of 300 bytes; the session before is kept as kombi_cap.pcap.old. Started by a ksh that ends it with mm-ipod (as the
  watcher), so it runs the whole drive. For finding the car's speed camera warning; nothing is sent. Switch kombi_capture_off.

## 1.6.5-lanes10-info9 (2026-12-08, local build on 1.6.5-lanes10-info8)

- **"Title - Artist (long: cut)"** is cut as "Title (long: cut)" is, the same ending as that one; info8's own U+2026 is gone.

## 1.6.5-lanes10-info8 (2026-12-08, local build on 1.6.5-lanes10-info7; the info's resend later, "Title - Artist" on one line)

- **HUD info sent again after 20 s** (kombi.h kInfoResendMs), not after the maneuver's "Resend after a camera warning" seconds
  (10 s on a G30): the camera warning has ended by then. That menu's Off still turns it off.
- **Song display "Title - Artist (long: cut)"** (`kombi_info_song` 4) is one line, never in parts: cut to the street line's width
  with U+2026 "..." (one sign; the other choices keep ".."). The KOMBI draws it in its own font.

## 1.6.5-lanes10-info7 (2026-12-08, local build on 1.6.5-lanes10-info6; the HUD info and the car's speed camera warning)

- **HUD info sent again after a camera warning**: the same info text is sent again in place every "Resend after a camera warning"
  seconds (10 s on a G30 by default; Off in that menu turns it off) when nothing redrew it meanwhile, as the maneuver already was
  (kombi.h restoreMs). The warning leaves the street line blank when it ends; the song came back only with the next song before.
  Never a whole graph for it: a KOMBI that refuses it keeps the info as it is.
- **Song display "Title (long: cut)"** shows the title alone: while the phone has no title it showed the artist instead, which read
  as title and artist in turn. "Title and artist in turn" keeps doing so.
- **Settings read safely**: the menu writes each choice whole to a side file and renames it over the setting, and the KOMBI worker
  keeps the value read before when a setting file reads back empty or garbled. A song setting change is logged with the value before
  it (`kombi: song setting changed: ... -> ...`, rghook.log), so a change nobody made can be traced.
- **Camera warning diagnostics (debug log only, read only)**: the system log words also cover safety / enforcement / speed limit
  warnings. A page change of the song (a long title in parts, title and artist in turn) still redraws the street line and hides a
  camera warning shown there: this head unit gives no sign of the warning yet; a later version can hold the page while it shows once
  its log line is known.

## 1.6.5-lanes10-info6 (2026-12-08, local build on 1.6.5-lanes10; song order and a sign before the song)

- **Song display** gets a fifth choice, **Title - Artist (in parts)** (`kombi_info_song` 4; 3 stays "Artist - Title"). The menu's
  four-choice rows take a fifth with its own ids (cpm.cpp Tune action4 / model4: action 340, model 342, text 82).
- **Sign before the song** (HUD info without a route > Sign before the song; file `kombi_info_note`): None (default), Note
  (U+266A), Two notes (U+266B), Play triangle (U+25B6), before the song on every page, after the clock. The KOMBI draws the text
  in its own font: a sign it lacks may show as a blank or a box, so it is a choice to try in the car. Read every 2 s, no restart.
- Menu ids 340..363 (page 347, button 344 in page 283), texts 82..87; the HUD-only menu keeps page 347.

## 1.6.5-lanes10 (2026-12-08, local build on 1.6.5-lanes9-info5; the lane row's position every 180 ms)

G30 + TMAP: the lane row under the arrow still went and came while driving (TMAP's own screen kept it). A write-up of a working G30
lane row with TMAP: the factory navigation sends the car's route position every 1000 ms; sending it every 180 ms (Type 17 and
Type 33 in sync, TMAP's distance converted to the KOMBI's position) made the row's up-and-down pull much smaller. lanes2/lanes8
already had the sync and the conversion; the position went at most every 500 ms (the plugin's tick) and, since 1.6.4, only when
TMAP's distance had moved (about once a second).

- While a lane row is shown, its position goes every 180 ms (kombi_feed_ms, 100..499) between the 500 ms ticks, moved or not
  (the factory's is periodic too). Only the position frames (0x11 + 0x21); the arrow, the lanes and their rules are lanes9's.
- kombi_feed_slow: as lanes9 (every 500 ms at most, a moved position only). "Recommended settings" removes it.
- The tuning line in rghook.log names the position period.

## 1.6.5-lanes9-info5 (2026-12-07, local build on 1.6.5-lanes9; HUD info without a route)

- **Song display** (HUD info without a route > Song display; file `kombi_info_song`) replaces info4's "Long title in parts":
  Title, long in parts (default) / Title, long cut with ".." / **Title and artist in turn** (the title first, then the artist,
  every 3 s, each cut with "..") / Artist - Title in parts. Applies in 2 s; the clock (Clock and now playing) stays in front.

### was 1.6.5-lanes9-info4 (2026-12-07, local build on 1.6.5-lanes9; HUD info without a route)

info3's tests seen on the G30: Icon "None (test A)" (direction 0) and Distance field "Empty (test A)" (no text, unit m) show the
line alone, no flag and no "0m". Those are now fixed (the Icon / Distance field pages are gone); a KOMBI that refuses them still
gets the flag and "0 m" for the session.
- The song is its **title alone** (no artist).
- **Long title in parts** (HUD info without a route; checkbox, on by default; file `kombi_info_cut` = off): on, a title longer
  than the street line goes in parts every 3 s (info3's pages); off, it is cut with "..". Applies in 2 s. "Recommended settings"
  of Lane row tuning does not touch it.

### was 1.6.5-lanes9-info3 (2026-12-07, local build on 1.6.5-lanes9; HUD info without a route)

info2 seen on the G30's HUD (20:21, UTC+9 right; "Artist - Title" cut after the artist): two changes.
- A song longer than the street line goes in pages of whole words (a word too long by characters), the clock in front of each,
  the next every 3 s and round again; a new song starts at its first page. No ".." any more; the " - " never starts or ends a page.
- **Icon** and **Distance field** (HUD info without a route > Icon / Distance field; files `kombi_info_icon`, `kombi_info_dist`):
  tests for a line without the flag and "0 m". The KOMBI's enums have no published "none": Icon: Flag (10, default), None test A
  (direction 0), None test B (255), Straight arrow (1); Distance field: 0 m (default), Empty test A (no text, unit m), B (unit 2),
  C (unit 255). A test the KOMBI refuses falls back to the flag and "0 m" for the session (logged); one it accepts shows whatever
  the KOMBI draws for it, to be judged on the car.

### was 1.6.5-lanes9-info2 (2026-12-07, local build on 1.6.5-lanes9; HUD info without a route)

info1 with the song shown only while it plays (the playback status). The whole of info1's entry below applies.

### was 1.6.5-lanes9-info1 (2026-12-07, local build on 1.6.5-lanes9; HUD info without a route)

### Added
- **HUD info without a route** (menu: CarPlay Advanced Settings > HUD info without a route; Off by default; file `kombi_info`:
  1 clock, 2 now playing, 3 both). While neither a CarPlay route nor the BMW navigation guides, the Ethernet KOMBI (cluster and
  HUD) shows the clock and / or the song CarPlay plays ("Artist - Title") in the street line of a route graph of our own: the
  destination flag (direction 10, car-verified), "0 m", no bar, no lanes. The text is cut to the HUD's street width with "..".
  - The menu's choice applies within 2 s (the worker reads the file every 2 s): no iDrive restart, no route needed. Only the first
    install of this version needs the usual restart.
  - Any route takes over at once: a CarPlay route clears the info (the factory cancel) and starts its own graph; a BMW route
    replaces it as it replaces the CarPlay arrows. The info comes back 3 s after the route.
  - A KOMBI that refuses the info's graph turns the info off for the session; the route arrows are not affected.
  - **Clock time zone** (same page; file `kombi_clock_utc`, hours): the head unit's clock is read as UTC (as rghook.log's times);
    UTC+9 (Korea, Japan) by default, UTC+0 for a head unit whose clock is already local, UTC+8, UTC+10.
- **CarPlay now playing** (rghook.c): the title, the artist and the playback status from iAP2 NowPlayingUpdate (0x5001). The
  song shows only while it plays: stopped or paused for 3 s (not at once: a short pause or a track change does not blink), it
  goes (Now playing: nothing shown; Clock and now playing: the clock alone), and comes back when it plays again. A phone that
  sends no status keeps the title shown. A new CarPlay connection forgets the last song. If the head unit's driver
  subscribes itself (0x5000 among its IdentificationInformation messages), its updates are only read; otherwise the hook adds
  0x5000 / 0x5001 to the identification and sends StartNowPlayingUpdates (title, artist and playback status only) once after
  StartRouteGuidanceUpdates, with the same sequence renumbering, and the 0x5001 are replaced for the driver as route guidance is.
- The KOMBI worker starts with the CarPlay session (as the MOST client does), not with the first route message.
- "Recommended settings" in Lane row tuning resets the lane row settings only, not the HUD info.

### Not verified in a car
- How the KOMBI / HUD draws the flag with "0 m" and a clock or a song name, and whether this phone sends NowPlayingUpdates over
  iAP2 during CarPlay (if it does not, "Now playing" shows nothing and the clock still works).

## 1.6.5-lanes9 (2026-12-07, local build on 1.6.5; lanes8 with the destination's distance)

### Added
- **Destination distance** (menu: Lane row tuning > Destination distance; off by default; file `kombi_dest_text`). The KOMBI's
  destination info (0x11, type 17) has a distance text and a unit byte, as ManeuverDistance has: the template's "2.6" mi, replayed
  unchanged until lanes8. On, every destination info sent carries the iPhone's distance to the destination (RouteGuidanceUpdate:
  its text and unit, else its metres in km with one decimal): with the graph, with the lane row's position, and without a lane
  row when the text changes (at most every 2 s). Only the text: the route positions stay as they are.
  - Not tried in a car: where the cluster or the HUD shows it is to be seen there. A KOMBI that refuses a destination info with
    our text gets the same again with the template's (the arrow is never lost) and the template's for the rest of the session
    (`the KOMBI refused the destination's distance` in the log).
- **Not added: the arrival time.** No field of the template's destination info changes with a route: the values near its end
  are the same in the cancel frame, so none of them is the arrival time. Without a capture of the BMW navigation's own frames
  with a known arrival time, a guess could show a wrong time or have the frame refused.

### Changed files
- `rgview.h` / `rghook.c`: the destination's distance (metres, units, text) in rg_view. `kombi.h`: Man::rem, Graph::patchDest,
  Output::destFor / dropDest / destUpdate. `rgkombi.cpp`: the switch. Menu: a fifth switch (`cpm.cpp` kFlips, presentOn).
- Tests: `test_kombi.py` (the text from the iPhone, off by default, in the graph and the feed, without a lane row, refused).

## 1.6.5-lanes8 (2026-12-07, local build on 1.6.5; lanes7 with the lane section and position following the distance)

### Changed
- **The lane section and the car's position follow the iPhone's distance** (G30, TMAP: "fine while the car stands; driving, the
  lane row goes and comes and moves up and down"). Standing, nothing is sent; driving, the distance updates go, and with them
  the KOMBI had two places for the car: the distance to the turn (the iPhone's, 600 m say) and a position held at the template's
  180 m before the turn, its lane section's start. Now the lane section starts where the car is when the row goes (the metres to
  the turn, at least the template's 180 m, plus the 100 m margin) and the position is the turn's + the iPhone's metres, so the
  KOMBI's position, its section and the distance agree all the way in; the graph's own positions (0x11, 0x21) are already there.
  A write-up of a working G-series lane row with TMAP names this: "TMAP's distance converted to the KOMBI's position".
  - Menu: "Lane row tuning > Lane position follows distance" (on, recommended); off = `kombi_pos_template`, the template's 180 m
    as until lanes7.
  - The position goes when it has moved, at most every 500 ms, only toward the turn (GPS jitter hold), as in lanes7.

### Checked
- Host tests: the section and the positions with the distance (600 m: section 700 m, position turn + 600 m, then 590, 150), the
  switch (180 m), Naver Map's lanes staying on the KOMBI in both modes with the positions never going back; the menu (the fourth
  switch) and the summary line; everything before unchanged. Every library: the same imports as 1.6.5's.

## 1.6.5-lanes7 (2026-12-07, local build on 1.6.5; lanes6 with the settings in the car's menu)

### Added
- **"Lane row tuning" in the menu** (CarPlay Advanced Settings, both menus, after "Car and HUD type"): the lane row's settings
  chosen in the car, no files by hand and no new install. A change applies from the next route (librghook-kombi.so reads them
  again at each route start; until now only when CarPlay connected).
  - Lane row from: 300 m / 500 m / 800 m (recommended) / Any distance (`kombi_lanes_within`)
  - GPS jitter hold: Off / 20 m / 30 m (recommended) / 50 m, at most 3 s (`kombi_back_hold_m`, 0 = off)
  - Wait for lanes after a turn: Off / 1.0 s / 1.5 s (recommended) / 2.0 s (`kombi_lane_wait_ms`)
  - Resend after a camera warning: Off / 5 s / 10 s (recommended) / 20 s (`kombi_alert_restore`, 0 = off)
  - Shared lane arrows, Sync lane position, Resend while lanes shown: on (recommended); off = `kombi_lanes_single`,
    `kombi_no_dist_sync`, `kombi_no_restore_with_lanes`
  - Recommended settings: every one of these files removed (also `kombi_feed_ms`): the defaults.
  - A value written by hand that is none of the choices lights no button and still applies.
- Each route start logs one line with the settings in use: `kombi: lane row tuning: from 800 m ..., resend 10 s`.

### Checked
- Host tests: the menu (both XMLs, the plugin's tables, the texts in every language), the settings read again at a route start
  and back to the defaults when removed, 0 = off; all KOMBI tests as before.
- Every library in plugin/: the same imports as 1.6.5's.
- Not tried in a car: whether the HMI shows the new submenu has to be seen there. If it does not, the guidance is not affected
  (librghook-kombi.so does not need the menu) and the files work as before.

## 1.6.5-lanes6 (2026-12-07, local build on 1.6.5; lanes5 with the lane wait kept to turns reached)

### Changed
- **A reroute draws its new arrow at once.** lanes3's wait for the next maneuver's lanes (up to 1.5 s, the old arrow staying) is
  for a turn made: the iPhone moves on and sends the next lanes a moment later. A reroute (a turn missed or left, the route
  found again) also brings another maneuver, and there the old arrow is wrong: it stayed up to 1.5 s more. Now the wait applies
  only when the maneuver shown was reached: its last distance within 100 m. Otherwise the new maneuver goes at once, as 1.6.5.
- Checked with the reroute: the hold of a distance growing back (lanes5) is not applied to the position sent with a new graph
  (forced), so a new route's position always goes as it is; on a maneuver kept the same by a reroute it is held at most 30 m and
  3 s. The status distance (lanes2) goes with that position.

## 1.6.5-lanes5 (2026-12-07, local build on 1.6.5; lanes4 with a narrower hold)

### Changed
- **The distance growing back: held only up to 30 m and 3 s** (was up to 100 m, without a time limit, in lanes3/4). The lane
  row's position moves only in the last 180 m before the turn; holding a position up to 100 m ahead of the car could make the
  KOMBI take it for at the turn and end the row early, and a real correction (the turn placed again) stayed wrong until the car
  caught up. GPS jitter grows the distance by tens of metres and shrinks it again within seconds: up to 30 m back is held for at
  most 3 s, anything further or longer goes at once. Switch `kombi_back_hold_m` (10..200 m); `kombi_no_back_hold` = no hold.

## 1.6.5-lanes4 (2026-12-07, local build on 1.6.5; lanes3 with one change undone)

### Changed
- **The G30's resend every 10 s (1.6.5, camera warning) again also while a lane row is shown, as in 1.6.5.** lanes3 left it out
  while a row was shown; a camera warning within the row's distance (the last 800 m before a turn) would then have left the
  arrow and distance blank until the turn was passed, where they are needed most. The arrow comes first. Switch
  `kombi_no_restore_with_lanes`: no resend while a row is shown (only if the row is seen to move every 10 s). The up and down
  movement reported was on 1.6.4, which has no resend.

## 1.6.5-lanes3 (2026-12-07, local build on 1.6.5; includes lanes1 and lanes2)

Aim: the lane row clearly shown and as still as can be on a G30 (Ethernet KOMBI with the HUD), TMAP. Every change has a switch
that gives the behaviour of 1.6.5 back, in `/var/opt/hmi/data/rw/carplaymenu/`.

### Changed
- **A new maneuver waits for its lanes** (`kombi_lane_wait_ms`, default 1500, 0 = off). After a turn the iPhone names the next
  maneuver and sends its lane set in separate updates. Drawn at once, the next arrow went without a row and the row came in a
  second block 1.5-5 s later: the row slid in after the arrow. Now, when the next maneuver is near enough for a row (within
  `kombi_lanes_within`) and has no lanes yet, the old one stays up to 1.5 s; arrow and row then go in one block. No lanes within
  the wait: the arrow goes without them, as before. Not for the first maneuver of a route, nor beyond the row's distance.
- **The first row of a maneuver without the 5 s wait.** A row that appears on a maneuver shown without one goes once steady
  (1.5 s), not 5 s after the graph. Changes of a row shown keep the 5 s limit (1.6.1).
- **The distance growing back does not move the row's position back** (`kombi_no_back_hold`). TMAP's distance to the turn grows
  for a moment now and then (GPS); the position moved the car back toward the start of the lane section and the KOMBI re-checked
  the row. A position up to 100 m behind the last one sent is not sent; further back (a real correction) it is, and a new graph
  always starts from the distance as it is.
- ~~**The G30's resend (1.6.5, camera warning) not while a lane row is shown**~~ (undone in lanes4). Each resend draws the maneuver block with its row again. The row is shown only near the turn, and the next maneuver's
  own graph brings the arrow back after a warning there; without a row the resend is as in 1.6.5.

### Kept from lanes1 / lanes2
- Shared lanes with all their arrows (`kombi_lanes_single` = one arrow), refused -> one arrow for the session.
- Guidance status 0x21 route distance with the 0x11 position (`kombi_no_dist_sync`), position at most every 500 ms
  (`kombi_feed_ms`).

### Checked here (not in a car)
- Host tests: 69 KOMBI tests (`test_kombi.py`, `test_rgkombi.py`) pass, among them 11 for lanes1-3; the tests from before run with
  the behaviour of 1.6.5 and are unchanged. The rest of the suite fails as on the untouched 1.6.5 (installer tests: no ksh here).
- `librghook-kombi.so`, `librghook-both.so`, `libcpprobe.so`: the same imports as 1.6.5's (no new imports, no division helpers).

## 1.6.5-lanes2 (2026-12-07, local build on 1.6.5)

### Changed
- **One position for the KOMBI: the guidance status (type 33, 0x21) synchronised with the position (type 17, 0x11)** (G30, TMAP:
  the lane row moving up and down near junctions, pulled up and pushed back down while turning). The factory route start has the
  car's route position twice: 4132 m in the 0x11 destination info (body[22]) and 41320 (tenths of a metre) in the last guidance
  status 0x21 (body[47]). Until now only the 0x11 moved with the car; every 0x21 kept the template's 41320. A write-up of a working
  G-series lane row with TMAP names this: Type 17 and Type 33 positions synchronised, and the position sent more often.
  - Each position update now goes as the 0x11 and, right after it, the 0x21 with 10 x the same position.
  - A whole graph sent after a position (in-place updates once refused) carries that position in its 0x11 and 0x21, not the
    template's. A new route (or a lost link) starts from the template's as before, and its position follows at once.
  - Switch `kombi_no_dist_sync`: the 0x21 as the template's, only the 0x11 moves (as until 1.6.5).
- **The lane row's position at most every 500 ms (was 1000)**, still only when it has moved. Switch `kombi_feed_ms` (100..5000).
  The plugin's tick is 500 ms, so less than 500 means every tick; the write-up's 180 ms would need a faster tick.
- **Not tried in a car**, neither: the 0x21's field was read from the factory frames, not from a KOMBI's documentation.

### Changed files
- Rebuilt: `librghook-kombi.so`, `librghook-both.so`, `libcpprobe.so` (`kombi.h`: `Graph::distFrame` / `curPos`, `position`,
  `start`; `Output::feed`; `distSync`, `feedMs`; `rgkombi.cpp`: the two switches).
- Tests: `test_kombi.py` (`test_status_distance_follows_the_position`, `test_status_distance_switch_off`, `test_feed_ms`). The
  tests from before run with the behaviour until 1.6.5 (sync off, 1000 ms) and are unchanged.

## 1.6.5-lanes1 (2026-12-07, local build on 1.6.5)

### Changed
- **Shared lanes with all their arrows on the KOMBI** (G30, TMAP: the HUD's lane row unlike TMAP's at junctions). The iPhone sends
  every way a lane leads (up to 4 angles; a straight-and-left lane has two), but the KOMBI got one arrow per lane: the highlight
  angle, else the first. A shared lane now goes with all its distinct arrows, left to right, as the lane model's counted arrow
  list (NBT-AAD's decoding: lane = 1 | kind | 1 | n | arrows | hints | 0). One-way lanes go exactly as before. Lane boundaries
  compare the whole arrow list.
  - **Not tried in a car.** The factory frames only ever had one arrow per lane. If the KOMBI refuses a lane row with a shared
    lane, the same row goes again with one arrow per lane and that stays for the session (`the KOMBI refused shared lanes` in the
    log), so the arrow is never lost.
  - Switch `kombi_lanes_single` in `/var/opt/hmi/data/rw/carplaymenu/`: one arrow per lane, as until 1.6.5.

### Changed files
- Rebuilt: `librghook-kombi.so`, `librghook-both.so`, `libcpprobe.so` (`kombi.h`: `Lanes::na` / `more`, `hasShared`, `sameWays`,
  `encodeLaneModel` multi, `manOf`, `Output::dropMulti`; `rgkombi.cpp`: `kombi_lanes_single`).
- Tests: `test_kombi.py` (`test_shared_lanes_all_arrows`, `test_shared_lanes_refused_go_single`, `test_shared_lanes_single_switch`,
  `test_shared_lane_ways_from_the_iphone`; the fake KOMBI decodes lane models and can refuse shared lanes).

## 1.6.5 (2026-12-06)

### Fixed
- **G30: CarPlay arrow and distance blank on the HUD after the car's own speed camera warning** ([bugfinderx issue
  #10](https://github.com/bugfinderx/Carplay-advanced-installer/issues/10), 2018 G30 530i, ID5_2211-490-2222A, 6WA cluster and
  windscreen HUD, Ethernet KOMBI, Naver Map, a video). The warning (a camera, the limit and a countdown) takes the HUD's guidance
  area. When it ended, the area stayed blank until the next maneuver: distance updates don't bring it back, a new maneuver does.
  - On a G30 the plugin now sends the maneuver shown again, the same way a new maneuver is sent, every 10 s when nothing else has
    redrawn it. After a warning, the arrow and distance are back within 10 s. Distance updates don't reset the 10 s; a redraw
    does.
  - **This car only.** The car is recognised by the model Connectivity writes from the coding into its `carplay.ini`
    (`Model=G30-...`), and the log shows what was found: `kombi: car G30-...: the maneuver sent again every 10 s ...`. It is off
    on the J29 / A90 Supra, where redraws were what made the arrow flicker (1.6.3), and on every other car.
  - Switches in `/var/opt/hmi/data/rw/carplaymenu/`: `kombi_alert_restore` turns it on for any car (a number in it sets the
    seconds, 3 to 60); `kombi_no_alert_restore` turns it off.
  - While a warning is still counting down, a resend may show the arrow for a moment, until the warning's next step (about once
    a second) draws it again.

### Added
- With *HUD debug log* on, system log lines that mention a camera (or radar, danger zone) go into `/var/iap/rghook.log` (at most
  10 a minute). If the warning's own lines show up there, a later version can bring the arrow back exactly when it ends instead
  of every 10 s.

### Changed files
- Rebuilt: `librghook-kombi.so`, `librghook-both.so` (`kombi.h`: `restoreMs`, `Output::tick`; `rgkombi.cpp`: `carModel`,
  `alertRestore`, `diagLine`). No new imports.
- Installer 1.6.5 (version only).
- Tests: `test_kombi.py` (the maneuver again after 10 s without a redraw), `test_rgkombi.py` (on for a G30 only: J29, another car,
  no `carplay.ini`, the switches; the resend end to end; the camera lines of the system log).

### Known limits
- Not tried in a car. A *HUD debug log* `/var/iap/rghook.log` from a drive past a speed camera would show the `kombi: car ...`
  line, when the maneuver was sent again, and any camera lines of the system log.
- If the G30's `carplay.ini` names the model differently, the log says `the maneuver not sent again`; then create the file
  `kombi_alert_restore` to turn it on.

## 1.6.4 (2026-12-03)

### Fixed
- **A left turn's lane row under a right turn** (J29 / A90 Supra, cluster and HUD: "lane guidance shows a left turn when CarPlay
  navigation says make a right"). This was an error in the plugin, present since 1.5.5 (`rghook.c` `lanes_shown`):
  - After a turn, the iPhone moves on to the next maneuver a moment before it changes the lanes it shows. The plugin took the lanes
    still shown as the next turn's own. When the iPhone had no lanes for that turn, the 1.5.5 lane hold kept them all the way to
    it. Otherwise the KOMBI kept them for at least 5 s.
  - Now a lane set stays with the turn it came with. Another turn gets it only if it is the same turn renumbered (same kind of
    turn within 250 m, which some apps do). A passed turn's set is never shown again, even if the iPhone keeps showing it.
  - The same fix applies to the MOST HUD (F-series, MINI), which uses the same lane data.
  - `tests/test_rghook_passed_lanes.py`: 4 of its 9 tests fail on 1.6.3's code.
- **Two 1.6.3 changes that could also show the wrong arrow, reverted:**
  - 1.6.3 kept the previous arrow for up to 8 s while the iPhone named the next maneuver before sending its data. That arrow, with
    its lane row, was the turn just made, while CarPlay already showed the next turn. Back to 1.6.2: a 3 s wait, then straight on
    until the data comes.
  - 1.6.3 drew *no turn*, *straight ahead* and *follow road* by the exit angle. They are straight on again, as car makers' own
    CarPlay guidance draws them (Audi MHI3's mapping). Maneuver types newer than the plugin knows still go by the angle.
- **A lane to take that leads several ways** (for example left, straight and right) and doesn't say which way to take now gets
  the arrow nearest the turn. Before, it got the first one listed, which is left: a filled left arrow under a right turn.
- **Lane row flashing** (J29 / A90: "does not stay filled and just flashes"). The KOMBI checks the lane row again each time it
  gets the car's position. Since 1.5.7 the plugin sent the position every second even when it hadn't moved. It now goes only when
  it has moved, as NBT-AAD's lane row (shown working on a J29) does. This is the likeliest cause in the code, not a proven one.
  Create the file `kombi_lane_feed_still` in `/var/opt/hmi/data/rw/carplaymenu/` to send it every second as before.

### Added
- **Fill toward the turn on the KOMBI** (G-series, J29). The KOMBI draws its own arrow, so the MOST HUD's fill can't be done
  there. The setting now drives the KOMBI's own red distance bar instead: hidden until 300 m before the turn (or the whole step,
  if shorter), then filling in tenths up to the turn. It applies from the next CarPlay route.
  - **Not tried in a car.** Values between 0 and 100 have never been sent to this KOMBI, so which way the bar moves is the
    KOMBI's. If it refuses the bar, the bar is off for the rest of the session (`the KOMBI refused its distance bar` in the log),
    and the same frame goes again without it, so the arrow is never lost. If it moves the wrong way, turn the setting off.
- **HUD debug log** now also turns on the detailed CarPlay guidance and KOMBI lines in `/var/iap/rghook.log`, from the next route.
  Before, only the `debug_log` test switch did, so a J29 had no way to turn them on from the menu.

### The HUD settings on a J29 / A90 Supra (Ethernet KOMBI)
The car draws the arrow, distance and lane row with its own graphics, so settings that change the plugin's MOST pictures have
nothing to act on:
- *CarPlay directions in HUD*: works.
- *Fill toward the turn*: the distance bar, above (new, untested).
- *HUD debug log*: works (new).
- *Blink near the turn*, *Effect colour*: no effect. The KOMBI's guidance interface has no blink or colour.
- *Show the next turn*: no effect. On the KOMBI the street line is part of the maneuver: a next-turn distance in it would redraw
  the arrow every few seconds, the flicker fixed in 1.6.3.
- *Large lane arrows*: no effect. The KOMBI draws its own lane row.
- *Car and HUD type*: no effect. It picks the MOST cluster's layout; the installer finds the KOMBI by itself.

### Changed files
- Rebuilt: every `librghook*.so`. `libCarPlayMenu.so`, `libCarPlayMenu-hud.so` and `libcpprobe.so` are unchanged from 1.6.3.
  - `rghook.c`: `lanes_shown` (lane ownership), `rg_debug_log` (`hud_debug`), `rg_view.step`.
  - `kombi.h`: `direction`, `turnWay` / `nearestWay`, `Output::feed`, `barFor` / `dropBar`.
  - `rgkombi.cpp`: `kUnknownHoldMs` removed; `hud_fill` and `kombi_lane_feed_still` read.
  - No new imports.
- Installer 1.6.4 (version only).
- Tests: `test_rghook_passed_lanes.py` (new), `test_kombi.py`, `test_rgkombi.py`.

### Known limits
- Not tried in a car. A short video and a *HUD debug log* `/var/iap/rghook.log` from one drive would confirm the lane row: its
  `RG lanes ...` lines show which set went with which turn.

## 1.6.3 (2026-12-01)

### Fixed
- **Wrong arrows and flickering on the J29 / A90 Supra's cluster and HUD** (Ethernet KOMBI, Google Maps and Apple Maps). No log
  came with the report, so these are the causes the code allowed:
  - *No turn*, *straight ahead*, *follow road* and maneuver types newer than the plugin's list now take their arrow from the exit
    angle (straight, half, turn, tight, U-turn), as the MOST HUD has always drawn them. The KOMBI showed straight on for them,
    whatever the angle said.
  - With an arrow shown, a maneuver the iPhone names before sending its data keeps the arrow shown for up to 8 s. Before, it
    became a straight arrow after 3 s, then the real turn when the data came: a wrong arrow and one more redraw.
  - A maneuver the iPhone sends again without its type (an update of some of its fields) now keeps its type and street. Before, it
    turned into a straight arrow with no street until it came whole again. This also applies to the MOST HUD.
  - On the maneuver already shown, a different arrow or street is drawn only after it has stayed the same for 1 s. A new maneuver is
    still drawn at once. Each redraw makes the KOMBI draw the arrow again, so an arrow or street going back and forth flickered.
- **MINI 6WB pacing switching off and on in every picture** (st1ng issue #46, the v1.6.2 bench report: no freeze in 1527 states,
  but 467 "3 answers in a row later than 150 ms" and 466 "the terminal answers again" lines in 480 pictures, 1385 late answers,
  703 ms for a picture of 15 calls). The cluster answers most calls at once, but about three calls of every picture not within
  150 ms. The single wait for all calls went off and back on in every picture, and each picture lost about 450 ms waiting.
  - Answers are now counted per function, and a call waits only for an answer to its own function.
  - A function not answered within 150 ms three times in a row is no longer waited for. The others still are.
  - It is waited for again once one of its answers arrives, at most three times. After that it isn't waited for again that session.
  - The log names it at most three times (`function 210 not answered within 150 ms 3 times in a row ...`), instead of two lines
    per picture.
  - A cluster that stops answering altogether costs six waits, then none until it answers again.
  - In the host tests' model of such a cluster (one function never answered), every picture after the first takes 360 ms instead
    of 810 ms. Switch `hud_ack_wait` 0 still turns all waiting off.
  - "Layout 6WA after the layout request was not answered" is expected on this MINI. Its terminal doesn't answer the size
    question, and the 6WA profile's handles are the ones it draws on, as the bench's read-backs show. Unchanged.

### Investigated, not fixed
- **US J29 / A90 Supra: the speed limit sign switching to the European one and back**, on the cluster and the HUD. No cause was
  found in the plugin:
  - Nothing it sends names a speed limit or a sign style.
  - The KOMBI frames are a US car's own route start (miles and feet), with only the arrow, distance, street and lanes changed.
  - Both photos are parked, with no CarPlay arrow up, one in a garage. Other makes document the same symptom when the navigation's
    country isn't known yet (no GPS fix at start).
  - Still open: whether the KOMBI's sign follows the guidance state, which every CarPlay route start and clear changes, as a BMW
    route does. So the KOMBI lines in `/var/iap/rghook.log` now start with the time of day (UTC), and every route start
    (`KOMBI: route start (the whole graph)`) and clear (`KOMBI: cleared`) is logged without the debug log.
  - With the times the sign changed, the log shows whether the two line up. The arrow fixes above also mean fewer KOMBI updates.

### Changed files
- Rebuilt: `libCarPlayMenu.so`, `libCarPlayMenu-hud.so`, `libcpprobe.so` and every `librghook*.so`:
  - `kombi.h`: `byAngle`, `direction`, `Man::index`, `steadyMan`, the route start line.
  - `rgkombi.cpp`: `kUnknownHoldMs`, `stampLog`.
  - `rghook.c`: the 0x5202 merge.
  - `hud.h`: `FktAns`, `fktAns`, `paceAfter`.
  - No new imports.
- Installer 1.6.3 (version only).
- Tests: `test_kombi.py` (mapping by angle, flip-flops, new maneuver at once), `test_rgkombi.py` (arrow held, update without
  type, the time-stamped lines), `test_hud_issue46.py` (the fake terminal answers per function; quiet functions, a late one, a
  dead terminal).

### Known limits
- Not tried in a car. For the arrows, a `debug_log` rghook.log from a drive with Google Maps would show which cause it was. Its
  0x5202 lines carry the types and exit angles, and `RG maneuver N updated without its type` marks the merge.
- The speed sign is open, as described above.

## 1.6.2 (2026-12-01)

### Fixed
- **MINI 6WB cluster restarting on lane pictures** (st1ng issue #46: MINI F56, 6WB digital cluster, no windscreen HUD; two bench
  videos, with 1.5.5 and 1.6.0). Drawing IMG-1219, IMG-1220 and IMG-1221 five seconds apart, the cluster went blank within an
  eighth of a second of IMG-1221, its first lane picture, showed "COLD" and restarted, on both versions. So it is the picture, not
  the traffic (1.5.9).
  - In the MINI's 50-pixel picture box a lane arrow is a few pixels, and halving the outlines to that box, then stretching them
    5/4 for the 6WB, rounded some into shapes a renderer can fail on. In 8000 sampled lane pictures 5 % had an outline that crossed
    itself, 1.3 % one with no area, and 20 % points doubling back or two parts pinched at one pixel. None of the pictures without
    lanes, and none at the 6WA box's full size, had the first two.
  - Every rounded outline is now cleaned before it goes out: repeated points and points on a straight line are dropped, nothing
    under one square pixel is sent, an outline pinched at one pixel goes as two polygons, and one that still crosses itself goes
    as its hull. The only visible difference can be a pixel or two in a lane arrow. Rings (roundabouts), which the cluster drew
    fine, stay as they were.
  - Affects the MINI box, a measured box and the 6WB. BMW 6WA pictures at full size go exactly as before.

### Changed files
- Rebuilt: `libCarPlayMenu.so`, `libCarPlayMenu-hud.so`, `libcpprobe.so`, `librghook-most.so`, `librghook-both.so`
  (`hudshapes.h`: `validPoly`, `selfCrosses`; `hud.h`: `sendPoly`, `sendSplit`). No new imports.
- Installer 1.6.2 (version only).
- Tests: `tests/test_hud_valid_poly.py` (new): every polygon of 700 sampled pictures through the MINI 6WB and MINI paths.

### Known limits
- Not tried in a car. The bench run from IMG-1219 would show it: IMG-1221 drawn, and the lane fixtures after it.

## 1.6.1 (2026-12-01)

### Fixed
- **Lane row going off and growing back in while driving** (bugfinderx issue #3: G-series HUD on the Ethernet KOMBI, TMAP; a
  video). From 1.6 to 1.8 km before a left turn the lane row under the arrow kept going away for 0.5-3 s and drawing itself back
  in, and stayed still while the car stood. Far from the turn TMAP sends the lanes of the junctions on the way, which change as the
  car drives. Each new row was sent to the KOMBI, and the KOMBI shows a new row by taking the old one away and drawing it in.
  - The lane row now shows only within 800 m of the turn, and once shown stays until 1000 m (GPS jumps). Switch
    `kombi_lanes_within`: another distance (100 to 5000 m), or 0 for any distance as before.
  - A new row on the same turn goes out only after 1.5 s unchanged (was 1 s), and at most every 5 s (was 3 s).
  - Lanes held for a turn (1.5.5) give way only when the distance grows 250 m past the closest seen (was 50 m): a GPS jump in a
    city could end the hold and take the row away.
  - The MOST HUD (F series) and the MINI are not affected, apart from the 250 m.

### Changed files
- Rebuilt: every `librghook*.so` (`kombi.h`: `lanesWithin`, `kLanesSlackM`, `kCandTicks`, `kLaneChangeMs`; `rgkombi.cpp`: the
  switch; `rghook.c`: `LANE_HOLD_BACK`). No new imports.
- Installer 1.6.1 (version only).
- Tests: `test_kombi.py` (`test_lanes_near_the_turn_only`, `test_lanes_within_switch`; the lane tests at 3 ticks / 5 s),
  `test_rghook_issue49.py` (250 m).

### Known limits
- Not tried in a car, and read from the video, not a log. If the row still moves near the turn, a HUD debug log from one drive
  (`/var/iap/rghook.log`, its `KOMBI: maneuver direction` lines) shows how often TMAP changes the lanes there.

## 1.6.0 (2026-12-01)

### Removed
- **Restart CarPlay** (menu button since 1.4.3, both menus). Its handler, `src/cprestart.h` and the watcher thread in mm-ipod
  (`rghook.c restart_watch`, which read a request file every 300 ms while CarPlay was connected) are gone with it, as are their
  tests. With the HUD-only menu the HUD settings now apply at the next CarPlay connection (unplug and reconnect the iPhone) or with
  *Restart to apply*. The menu reads: ..., Car and HUD type >, iDrive control >, Restart to apply.

### Changed
- **Restart to apply is faster** (`plugin/restart.sh`, `libcpreboot.so`):
  - It starts at once: no 1 s sleep first.
  - It flushes the files, then asks the head unit for its own restart, `OnOffDSICommander appreset`. This is the installer's
    method, found the same way (`/opt/core/bin`, `/opt/car/bin`, else hu-jacinto's with `on -f`); only `appreset`, never its other
    commands.
  - If the unit is still running 5 s after appreset, appreset fails, or the unit has no OnOffDSICommander: the ECU reset over HSFZ
    as before, with shorter waits: 0.5 s per address without the diagnostic port (was 1.5 s), 2 s per identification question
    (3 s), 3 s for the reset's answer (5 s), 8 s before the system reboot call (15 s), and no extra 1 s sleep before it.
  - Pressing it again while it is restarting does nothing. Until now a second press started a second ECU reset.
  - Each step is logged with the time in `/dev/shmem/carplaymenu.log`, so a log shows which method restarted the unit.

### Changed files
- Rebuilt: `libCarPlayMenu.so`, `libCarPlayMenu-hud.so` (no Restart CarPlay; imports only removed), every `librghook*.so` (no
  watcher thread), `libcpreboot.so` (timeouts), `CarPlayMenu.xml`, `CarPlayMenu-hud.xml`, `CarPlayMenu_ALL_Texts.zip` (no text
  32). `plugin/restart.sh` rewritten. No new imports.
- Installer 1.6.0 (version; its MINI hint says Restart to apply).
- Tests: `test_menu_car_type.py` (`test_restart_carplay_removed`; restart.sh run under ksh with stand-ins: the order, a failed
  appreset, no OnOffDSICommander, a second press). Removed: `test_cprestart.py`, `test_rghook_restart.py`.

### Known limits
- Not tried in a car. `OnOffDSICommander appreset` is what the installer uses from its SSH shell, and the PirouetteFlip fork
  reports it working from its menu; started from the HMI here, it may be refused (then the ECU reset follows at once) or return
  success without restarting (then 5 s later): only in that last case is 1.6.0 slower than 1.5.10, by about 4 s. The log says which.

## 1.5.10 (2026-12-01)

### Fixed
- **Korean multi-part names cut after the '/' or ','** (bugfinderx issue #2: BMW G30, NBT Evo ID6, 6WB + HUD, TMAP, KakaoNavi
  and Naver Map). On the Ethernet KOMBI (cluster and HUD) "유덕IC / 나주,무안" showed "유덕IC /", and "여성발전센터, 5.18 자유공원
  방면" showed "여성발전센터,". The street is fitted to the HUD's width (14 digits unless `kombi_road_max` says otherwise), and a
  Hangul syllable is nearly two digits wide, so these names do not fit whole. Whole words were dropped from the end, and
  "나주,무안" (no space after the comma) counted as one word.
  - The cut may now also fall after a '/', '·' or ',' inside a word, except a comma between digits ("1,200"): "유덕IC / 나주",
    "유덕IC/나주·무안" -> "유덕IC/나주" (not "나주·무").
  - The line never ends on a separator or a space: "여성발전센터", not "여성발전센터,".
  - A trailing "방면" / "방향" ("toward") is dropped first when the line is too wide: "5.18 자유공원 방면" -> "5.18 자유공원".
  - Streets that fit, and exit lines (1.5.6), are unchanged.
  - To show more of a long name: if the HUD shows more than 14 digits, measure it with `kombi_road_ruler` and set
    `kombi_road_max` (README).

### Changed files
- Rebuilt: `librghook-kombi.so`, `librghook-both.so` (`kombi.h`: `fitRoad`, `trimSeps`, `isToward`). No new imports.
- Installer 1.5.10 (version only).
- Tests: `tests/test_kombi.py` (`test_multi_part_names`, `test_multi_part_names_every_width`).

### Known limits
- Not tried in a car. The MOST HUD (F series) is not affected: its optional shortening (*Shorten long street names*) already
  cuts a list at '/' and ',' without the separator.

## 1.5.9 (2026-12-01)

### Changed
- **Gentler drawing traffic on the MOST cluster and HUD** (st1ng issue #46: MINI F56, 6WB digital cluster, no windscreen HUD;
  on a bench that sent a new picture every 100 ms for 20 minutes the cluster went blank four times for about 1.6 s, "COLD" then
  "OK", just after the lane pictures, which have about twice the polygons of the others). The cause is not known and nothing
  proves the plugin's traffic did it; these changes make that traffic gentler without changing any picture:
  - **Each drawing call waits for the cluster's answer**, at most 150 ms, instead of going 20 ms after the last whether it was
    answered or not. A cluster that answers within 20 ms sees no change; one that never answered (the silent F56 of issue #45) is
    never waited for. Three late answers in a row turn the wait off until the cluster answers again (logged). Switch
    `hud_ack_wait` 0: the old fixed 20 ms.
  - **Another street name updates only the street line**, not the whole picture. Until 1.5.8 every change of the street name drew
    the picture again; Korean apps rename a junction every few seconds, which is up to 50 polygon calls each time on a 6WB.
  - **A rest after each picture** as long as it took (at most 2 s) before the next one; the distance and street keep updating, and
    a new maneuver that comes meanwhile is drawn when the rest is over. A route's first picture never waits.
  - **A picture line in the log**: polygons, calls, bytes, milliseconds and late answers, with *HUD debug log* on or whenever an
    answer came late, so a bench video can be lined up with the traffic.

### Not changed
- No picture looks different. A limit on polygons was tried and dropped: the heaviest pictures (25 polygons: 8 lanes, a junction
  with 8 side roads and the fill effect) get their polygons from the lanes' combined drawings, the side roads and the fill, and
  leaving out a lane's second way saved nothing.
- The Ethernet KOMBI (G series, Supra) is not touched: it gets no MOST drawing calls.

### Changed files
- Rebuilt: `libCarPlayMenu.so`, `libCarPlayMenu-hud.so`, `libcpprobe.so`, `librghook-most.so`, `librghook-both.so` (`hud.h`:
  `paceAfter`, `g_pAns`, `showRound`, `g_picFree`, the picture line, switch `hud_ack_wait`). No new imports.
- Installer 1.5.9 (version only).
- Tests: `tests/test_hud_issue46.py` (new).

### Known limits
- Not tried in a car. Whether issue #46's blackouts came from the traffic is still open; the picture line and the answers' timing
  in a HUD debug log from the reporter's bench would show it.

## 1.5.8 (2026-12-01)

Merges upstream's 1.5.0 (st1ng/nbtevo-carplay-advanced, commit `f4fcbd6`) into 1.5.7. The two lines split at 1.4.6 and both called
a release 1.5.0: this line's 1.5.0 is the lane-outline grid join (ghackt issue #16), upstream's has the features below. A three-way
merge with 1.4.6 as the base; everything 1.5.7 had stays.

### Added (from upstream 1.5.0)
- **HMI `ID5_1811-490-1827D Build 34`** (BMW F32, PR #16 by michalkulesza): all options; HUD directions and knob tilts tested in a
  car, Full-screen CarPlay not tried yet (`tilt_1811.json`, `kFsCode1811`, installer rows).
- **HMI `ID5_1803-510-1749I Build 66`** (BMW F30 335d, upstream issue #22): all options, from the car's own HMI scan, with which the
  full install ran in that car (`tilt_1803i.json`, `kFsCode1803i`, installer rows).
- **Car and HUD type > BMW 6WB, HUD only** (`hud_car hud_only`, upstream issue #1): the 6WB layout drawn on the windscreen HUD
  (82/02) alone, no copies.
- **HUD texts learnt from the BMW navigation** (upstream issue #28, BMW F06 with an analog cluster and a HUD): when the cluster
  refuses the street and distance on the usual fields, the plugin takes the fields the BMW navigation writes to (drive one route
  with it while CarPlay is connected) and keeps them in `hud_texts_seen`.
- **6WB from the set-up** (upstream issue #6, BMW F35): a set-up whose picture is the 6WB's decides the layout before the size question.
- **Touchpad in the HUD-only menu on iDrive 6** (upstream issue #29, BMW F06, HMI 2403-525): *iDrive control > Touchpad > Enable
  touchpad* and *Touchpad sensitivity*, set up in Connectivity's `carplay.ini` copy (`carplay-conn.ini`, removed only when the
  menu wrote it). *Restart to apply* in the HUD-only menu too.
- **The menu in Chinese** (zh-CN / zh simplified, zh-TW traditional). 1.5.8 adds Chinese for this line's own rows: *Show the next
  turn*, *Large lane arrows*, *MINI + HUD*.
- **Full-screen CarPlay on 1607-490 Build 153**: upstream's `patchCommon1607` (Barlows, PR #18, tested in the F20) replaces this
  line's, with its test on the real layout (`CPA_LAYOUTS`).
- Tests run on macOS too (`test_pinch_paths.py`, `cprestart.h`'s `/proc` paths in 256 bytes, the installer test's sed script).

### Changed
- **MINI + HUD's menu ids:** 159-162 and text 36 (1.5.3-1.5.7: 147-150 and text 33, which upstream's 1.5.0 gave to *BMW 6WB, HUD
  only*). The menu XML and the plugin are installed together, and `hud_car` keeps the word (`mini_hud`), so a car set to MINI + HUD
  stays on it. *Car and HUD type* now lists Automatic, BMW 6WA cluster, BMW 6WB cluster, BMW 6WB cluster + HUD, BMW 6WB, HUD only,
  MINI, MINI + HUD.
- The route-guidance debug line: upstream's `addk` (the same overflow 1.5.4 fixed) clamps after each `snprintf`; 1.5.4's clamp in
  the loop went, its clamp before the newline stays.
- The HUD-only menu, at start: the navigation's set-up is still listened to (1.4.9, issue #13), and the iDrive 6 touchpad copy is
  written (upstream).

### Kept from this line (where upstream differs)
- *Restart to apply* still tries the ECU reset over HSFZ first (1.4.2), then sync + `sysmgr_reboot`. Upstream's 1.5.0 calls only the
  reboot, as the ECU reset was not tried in a car there.

### Changed files
- Rebuilt: everything in `plugin/` (`libCarPlayMenu.so`, `libCarPlayMenu-hud.so`, `libcpprobe.so`, `libcppinch.so`,
  `libcpreboot.so`, every `librghook*.so`), `CarPlayMenu.xml`, `CarPlayMenu-hud.xml`, `CarPlayMenu_ALL_Texts.zip`. No new imports
  (each one is in 1.5.7's or upstream 1.5.0's build), no division helpers, no static constructors in the preloads.
- Sources: `cpm.cpp`, `hud.h`, `rghook.c`, `pbwpatch.h`, `cprestart.h`, `texts.py`, `build.sh`, new `tilt_1811.json`,
  `tilt_1803i.json`; installer 1.5.8 (with upstream's rows and the `idrive6` marker; its usage line said 1.5.2).
- Tests: upstream's `test_hud_texts_seen.py` (new; on Linux the kept file is made empty first, as this line's HUD tests do, since
  0x301 is QNX's O_CREAT but not Linux's), `test_builds.py`, `test_layout.py`, `test_hud_6wb_path.py`, `test_installer.py`,
  `test_pinch_paths.py`; `test_menu_car_type.py` (seven car types, MINI + HUD's ids, the HSFZ restart kept); `test_hud_issue45.py`
  (MINI + HUD is car type 6 inside `hud.h`, 5 is `hud_only`).
- Docs: README and AGENTS.md merged (upstream's overview, builds and credits; this line's 1.4.7-1.5.7 sections).

### Known limits
- Not tried in a car as a whole. Upstream's features are as car-tested as upstream says (above); nothing of this line changed for
  them beyond the menu ids.

## 1.5.7 (2026-12-01)

### Fixed
- **Lane row still going within seconds with Naver Map** ([ghackt/Carplay-advanced-installer issue
  #49](https://github.com/ghackt/Carplay-advanced-installer/issues/49), a video from the car: BMW G30, NBT Evo ID6, Ethernet KOMBI
  with the HUD). With 1.5.5 the turn arrow and distance were right, but the lane row under the arrow went about a second after it
  came, 190 m before a right turn, while the arrow and distance stayed. The issue has no log, so 1.5.7 fixes the three causes the code
  allows:
  - **The lane hold ended on the same turn.** 1.5.5 kept the lanes only while the maneuver kept its number, type, step length and
    road. Each of those can change while the turn stays the same. Korean apps name a junction after the destinations on its sign
    and switch between them every few seconds (NBT-AAD issue #129, TMAP). A CarPlay app can also hand iOS its maneuvers again on
    each update, and iOS gives each one a new number. Now only another maneuver type ends the hold. Driving away (the distance
    growing more than 50 m past the closest seen), arriving, and new lanes from the app still end it as before. A maneuver that
    the iPhone names before its data arrives also keeps it.
  - **The KOMBI got no position update after the row was drawn.** The lane row stays while the car's position, sent to the KOMBI,
    lies inside the junction's section. That position only went when it moved. It stays at 180 m while the turn is further away,
    and it stays put while the car stands, so nothing followed the update that drew the row. Now it goes once a second while a
    row is shown. If the G30's KOMBI drops a row whose position has gone stale, this keeps it; a KOMBI that doesn't just gets the
    same position again.
  - **A view without metres put the car at the turn.** The KOMBI now takes the metres from the distance text ("190 m", "0.3 km",
    "500 ft") when the iPhone sent none, so the position isn't placed at the junction itself.
  - The MOST HUD (F-series, MINI) gets the same hold, since it reads the same lanes.
  - With `debug_log`, rghook.log now says when held lanes carry over to a renumbered maneuver ("now maneuver ..."), and the KOMBI's
    maneuver line gives the number of lanes sent ("maneuver direction 02, 190 (2 lanes)").

### Changed files
- Rebuilt: every `librghook*.so` (`rghook.c` `lanes_shown`; `kombi.h` `Output::feed`, `metresOfText`, `manOf`). The rest of
  `plugin/` is unchanged. No new imports.
- Installer 1.5.7 (version only).
- Tests: `tests/test_rghook_issue49.py` (the same turn under another name, step length, number, or named before its data keeps
  the lanes; another type, the next turn further on and arrival end them); `tests/test_kombi.py` (the position once a second while
  a row is shown, held further away and standing, none without a row; metres from the distance text);
  `tests/test_rgkombi.py` (end to end: lanes once, then a new number and sign name every second, and the row stays on the KOMBI).
  All of them fail on 1.5.6.

### Known limits
- Not tried in a car, and still no log. Which of the three causes the G30 hit isn't known. A `debug_log` rghook.log from a drive
  past such a junction (create `/var/opt/hmi/data/rw/carplaymenu/debug_log`, restart, drive, send `/var/iap/rghook.log`) would
  show what Naver Map sends and what went to the KOMBI.

## 1.5.6 (2026-11-30)

### Fixed
- **Exit lines showing the first word of a place name** (ghackt, Toyota GR Supra J29 / A90 and other Ethernet KOMBI cars, in the
  cluster and the windscreen HUD). "Exit 104 Port Angeles" came out as "Exit 104  Port", and "Exit 23B I-95 N Port Angeles" as
  "Exit 23B  I-95 N Port": the street fitting dropped words from the end down to the first, which is useless for a place's name.
  - The exit number still comes first and whole ("Exit 23B"), and the route number with its direction stays ("I-95 N").
  - A place name that does not fit loses its **first** words: "Exit 104 Angeles", "Exit 23B I-95 N Angeles". If not even its last
    word fits, the name is left out: "Exit 23B I-95 N", "Exit 104".
  - On an exit's line a word is never cut in half ("Jefferson Davis Highway" gave "Jeffers", now "Davis").
  - One space after the exit number instead of two, as "Exit 23B I-95 N" is written. That leaves the name a little more room:
    "Exit 104 Angeles" fits the default 14-digit field.
  - Other streets (not an exit) are fitted as before.

### Changed files
- Rebuilt: `librghook-kombi.so`, `librghook-both.so` (`kombi.h`: `fitExitRoad`, with fitRoad's short forms split out as
  `shortForms`, `splitWords`, `roadOut`; fitRoad itself unchanged). The rest of `plugin/` is unchanged.
- Installer 1.5.6 (version only).
- Tests: `tests/test_kombi.py` (`test_exit_place_names`, `test_exit_road_fit`; the exit lines with one space),
  `tests/test_rgkombi.py` (the same, end to end).

### Known limits
- Not tried in a car. A suffix before a '/' ("WM Floyd Parkway/Shirley") is not shortened, as before: only a street's last word
  is taken for its suffix.

## 1.5.5 (2026-11-30)

### Fixed
- **Lanes gone after a second with Naver Map** ([ghackt/Carplay-advanced-installer issue
  #49](https://github.com/ghackt/Carplay-advanced-installer/issues/49): BMW G30, NBT Evo, Ethernet KOMBI with the HUD). Naver Map
  sends a junction's lanes once and then empty ones on the 1-second distance updates. The KOMBI kept a row that went for 2.5 s
  (1.3.1's `kLaneGapMs`), then dropped it.
  - librghook now keeps the last lanes shown for a maneuver while the iPhone shows none. That covers LaneGuidanceShowing off, a lane
    index with an empty set or none, and the set sent again without lanes.
  - They are dropped when the maneuver changes, when the car drives away from it (the distance grows more than 50 m past the
    closest seen), or on arrival. "The maneuver changes" means another index, type, step length or road, because a reroute numbers its
    maneuvers from the start again. New lanes from the iPhone always replace the held ones; route-state gaps within a route keep them.
  - For the KOMBI (G-series, J29) and the MOST HUD (F-series, MINI) alike: both read the same state (`rg_view_get`, the
    routeguidance file).
  - Apps that keep sending their lanes (Apple Maps, Google Maps) are unchanged, except that a lane row the app hides before the turn
    now stays until the turn. The switch file `lanes_no_hold` (in the plugin's settings folder) brings back the iPhone's lanes only.
  - With `debug_log`, rghook.log says when lanes are held and why the hold ended.

### Changed files
- Rebuilt: every `librghook*.so` (`rghook.c` `lanes_shown`). The rest of `plugin/` is unchanged. No new imports.
- Installer 1.5.5 (version only).
- Tests: new `tests/test_rghook_issue49.py` (held through each kind of empty, to 20 m; replaced by new lanes; ended by another
  maneuver, a reroute's maneuver with the same index or only another road, driving away (50 m kept, 51 m ends), arrival; kept
  through route-state gaps; the switch; the file and the KOMBI view the same in every case; four of them fail on 1.5.4).

### Known limits
- Not tried in a car, and the issue has no log: the tests follow the issue's description of what Naver Map sends.

## 1.5.4 (2026-11-30)

### Fixed
- **mm-ipod could crash on a long text from the iPhone** (found while testing this release). librghook builds a 600-byte debug line
  for every route-guidance message, even with the debug log off. A text field longer than that pushed the line's index past the buffer
  (`snprintf` returns the length it would have written), and the line's closing newline was then written outside the buffer, onto
  mm-ipod's stack. Whether that crashed depended on the stack's layout. 256 characters of Hangul are 768 bytes, so a long Korean
  description or road name could do it. The line is now cut at its end. valgrind showed the write in 1.5.3 and earlier;
  `test_route_guidance_longer_than_the_hold_buffer` failed now and then because of it.

### Added
- **The next turn on the HUD, before the street** ([ghackt/Carplay-advanced-installer issue
  #44](https://github.com/ghackt/Carplay-advanced-installer/issues/44): BMW F31 320d, NBT Evo retrofit with a G30 touch display, 6WA
  cluster with a windscreen HUD, Korea; the request's photo is another user's 6WB HUD showing "↱ 2.0km 별내역/상하").
  - Menu *HUD effects > Show the next turn* (switch `hud_next`): the street line becomes "<arrow> <distance> <street>", e.g.
    "↱ 2.0km 서하남IC": the maneuver after the current one and its distance from it, in the iPhone's units. Off by default.
  - librghook publishes the next maneuver (`next_maneuver_index`, `_type`, `_exit_angle`, `_driving_side`, `_step_length`,
    `_step_string`), once the iPhone has sent it, also after the start-marker skip; last in the record.
  - Arrows: ↑ ↖ ↗ ↰ ↱ ↶ ↷ (Unicode, sent as UTF-16 on every cluster). Roundabouts and ramps by their exit angle; nothing in front for
    an arrival, the start marker or a ferry. If the cluster's font lacks the arrows, `hud_next` with the word `ascii` writes < > ^ U.
- **Long street names fitted** (the same issue: "when a road name is too long, the text gets cut off"). Switch
  `hud_street_max <n>` (6..64 half-width characters; Hangul, CJK, full-width forms and the arrows count 2): bracketed parts go
  first, then trailing list items ("A/B/C", "A, B"), then trailing words, then the end is cut; the next-turn prefix stays whole.
  `hud_street_ruler` shows "1234567890..." in the street line to measure the field (the last digit seen whole is the number to use).
  Off by default: nothing is shortened without the switch.
- **Large lane arrows** (the same issue: "the lane guidance indicator under the arrow is too small"). Menu *HUD effects > Large lane
  arrows* (switch `hud_lanes_large`): the lane strip y 72..119 instead of 84..119 (+34 % height), x 70..170, lanes up to 36 wide,
  the maneuver at 8/16 above it instead of 10/16. Off by default; 1.5.1's wider lanes stay the normal ones.

### Not changed (the speed camera icons in the same issue)
- CarPlay's route guidance (iAP2) carries no speed camera or speed limit data, so the phone app's camera warnings cannot reach the
  HUD. Both camera icons the reporter saw are the BMW navigation's own warning (which is why turning it off removes them). The
  white border is most likely that icon drawn with the colour our picture left on the shared picture instance. A HUD debug log
  taken during a camera warning would show which calls it makes, so that can be fixed properly; until then, turning off the BMW
  navigation's speed camera warning keeps the HUD to CarPlay's directions only.

### Changed files
- Rebuilt: `libCarPlayMenu.so`, `libCarPlayMenu-hud.so`, every `librghook*.so` (`rghook.c`: the next maneuver, the debug line),
  `libcpprobe.so` (it builds `hud.h` in), `CarPlayMenu.xml` (ids 151-158), `CarPlayMenu-hud.xml`, `CarPlayMenu_ALL_Texts.zip` (texts
  34, 35). `libcppinch.so`, `libcpreboot.so` unchanged. No new imports, no division helpers, no static constructors.
- `src/hud.h` (`composeStreet`, `fitStreetCp`, `nextArrow`, `readStreetSwitches`), `src/hudshapes.h` (`laneGeom`), `src/rghook.c`
  (the next maneuver; the debug line's bound),
  `src/cpm.cpp`, `src/texts.py`, `build.sh`, installer 1.5.4 (version only).
- Tests: new `tests/test_hud_issue44.py` (the published next maneuver, after the start-marker skip, not when unsent or a start
  marker; the street line with and without a next turn or street; arrows per type and `ascii`; UTF-16 on a 6WA and a 6WB; the
  fitting stages; the prefix kept; the ruler; the normal and large lane strips for 1..8 lanes; the menu rows);
  `tests/test_menu_car_type.py` (the HUD effects rows); `tests/test_rghook_link.py` (a 2.2 KB Latin and a Hangul road: the debug line
  cut and on a line of its own; fails on 1.5.3 every time).

### Known limits
- Not tried in a car. Whether a 6WA cluster's font has the arrows (else `hud_next` `ascii`), how wide each cluster's street field
  is (measure it with `hud_street_ruler`), and how the large lane strip looks on a small HUD picture.
- MOST HUDTerminal only; the Ethernet KOMBI (G-series, J29) has its own street fitting (`kombi_road_max`) and no next-turn line.

## 1.5.3 (2026-11-30)

### Fixed
- **Nothing in the HUD on a MINI F56 with the factory HUD** ([ghackt/Carplay-advanced-installer issue
  #45](https://github.com/ghackt/Carplay-advanced-installer/issues/45)).
  - The setup: MINI F56, NBT Evo, factory HUD, HMI `NBTevo_ID5_2103_Release ID5_2103-520-2051A Build 37` (HmiMain3D `418906bf…`,
    `libconn_carplay.so` `062a20f4…`, the same as 1703 / 1803 / 1903), installed with the phone app 1.7.0 (installer 1.5.2):
    not in the supported list, so HUD-only (`librghook-most.so`, no Ethernet KOMBI). *Car and HUD type* set to MINI, HUD still dark.
  - The issue has the install log only, no HUD log, so the cause is not proven. Two gaps in 1.5.2 fit it:
    - On a MINI the second HUDTerminal (82/02) got copies only after the BMW navigation was seen setting it up; the menu had no MINI
      choice for a car with a HUD. Which terminal is a MINI's HUD is only known from the F54's firmware (82/00 "hud", 82/02 "kombi"),
      and the F56 of issue #41 (no HUD) showed 82/00 in its cluster.
    - 1.5.2's switch to transmission type 4 (issue #41, a 2021 MINI F56 too) needs the terminal to refuse with code 41. A terminal that
      answers nothing at all with 0 stayed on 0.
- **Now:**
  - *Car and HUD type > MINI + HUD* (switch `hud_car` `mini_hud`): the MINI box and the 6WA layout as *MINI*, drawn on 82/00 (on 82/02
    when it is the only one) and copied to the other HUDTerminal whenever the registry has one, with that terminal's own handles once a
    set-up gave them. `hud_inst` still decides over it. *MINI* alone is unchanged. In both menus (the HUD-only one too).
  - The transmission type: with 0, when the terminal drawn on neither took nor refused one of our calls (any code) by the first
    picture's summary line (3 s after it), while at least 4 of those calls were seen coming back on MOST (proof that they went out),
    4 is tried once. Never from 4 (the issue #41 F56 drew with 4 and answered nothing), never a second switch, not when the size
    question with 0 was answered or refused, not without the echoes, not with `hud_tx` fixed. A terminal that answers 0 (the F54, every
    BMW so far) is never touched. 4 taken is kept in `hud_tx_found` as before.
  - The first picture's summary line also says how many calls were seen going out and whether copies go to a second terminal; with
    HUD debug log a message's DSI variant tag / value is shown when it is not the plain 2 / 0 (a send status).
  - The clear of an arrow a finished CarPlay session left (`libcpprobe.so`, HUD-only installs) reads the car type before the
    terminals, so it clears the second terminal's copy too with *MINI + HUD* (and *BMW 6WB cluster + HUD*, which it missed before
    unless that terminal's set-up had been kept).
- **The install's filesystem flush on the head unit** (the same log: "Note: sync is not installed; no explicit filesystem flush will
  be requested", then the phone app's ECU reset). hu-omap has no `sync` command. The installer now flushes through `libcpprobe.so`
  (`CPM_SYNC=1`: libc's `sync()`, as `libcpreboot.so` does before its reboot) at the commit and after a rollback: the new plugin's copy,
  else the installed one, else the one moved into the backup. An older `libcpprobe.so` without it only probes, and the install goes on
  with a note. A `sync` command, where there is one, is used as before.

### Changed
- Installer 1.5.3: the HMI build of issue #45 in the reported HUD builds (`hud_reports`); the cluster line names a MINI next to the
  BMW 6WA / 6WB; the HUD-only install says to choose *MINI* or *MINI + HUD* on a MINI and how the transmission type is set.
- `.claude/skills/hmi-menu/check_menu.py` knows the car-type table (`kCars`) and *Restart CarPlay* (`kActRestartCarPlay`): it
  reported their rows as unhandled.

### Changed files
- Rebuilt: `libCarPlayMenu.so`, `libCarPlayMenu-hud.so`, `librghook-most.so`, `librghook-both.so` (`hud.h`, `cpm.cpp`),
  `libcpprobe.so` (`CPM_SYNC`, the clear's car type; its one new import, `sync`, is `libcpreboot.so`'s, car-proven), `CarPlayMenu.xml` (ids 147-150),
  `CarPlayMenu-hud.xml`, `CarPlayMenu_ALL_Texts.zip` (text 33). `libcppinch.so`, `libcpreboot.so`, `librghook.so`,
  `librghook-kombi.so` unchanged. No division helpers, no static constructors.
- `src/hud.h`, `src/cpm.cpp`, `src/probe.cpp`, `src/texts.py`, `build.sh`, `carplay-advanced.sh`.
- Tests: new `tests/test_hud_issue45.py` (MINI + HUD on one and two terminals, `hud_inst` over it, MINI alone unchanged; the silence
  rule on a silent terminal, one silent with both types, no echoes, an answering one, the size answered with 0, `hud_tx`, a kept 4;
  the debug line; the left-over clear on both terminals); `tests/test_installer.py` (the flush through `libcpprobe.so` on install, HUD-only install and uninstall, an older
  library, none at hand; the report entry; the MINI lines); `tests/test_menu_car_type.py` (six car types).

### Known limits
- Not tried in a car. Which HUDTerminal the F56's HUD is, whether it answers 0, 4 or nothing, and whether our calls come back to us
  there are what the next `rghook.log` with HUD debug log on (or `hud-probe`) will show.
- *MINI + HUD* copies with the same handle numbers until the navigation's set-up of the second terminal is seen (the HUD-only menu
  learns it when the HMI starts: restart the head unit once after installing).

## 1.5.2 (2026-11-29)

### Fixed
- **Nothing in the cluster on a MINI F56 with the factory digital cluster: every HUD call refused with code 41**
  ([issue #41](https://github.com/st1ng/nbtevo-carplay-advanced/issues/41)).
  - The setup: MINI F56, NBT Evo ID6, HMI `ID5_2111-540-2142A Build 28`, factory digital cluster (MINI F5x / F60 family), no
    windscreen HUD, MOST HUDTerminal 82/00 at 0101 (no 82/02), the F54's handles (1 2 3 4 5/6, bar 0x16).
  - With 1.3.0 every call was refused with ErrorAck code 41 ("not available"; the hud-probe's 128 size questions,
    `fkt c04 op 9 len 3: 00 05 41`), and no picture showed. The reporter's research build sent every HUDTerminal call with DSI
    transmission type 4 instead of 0, and the maneuvers and distances showed on the cluster (170 m right, 10 m left). 4 is the BMW
    navigation's own type. A MINI F60 with the same cluster got code 41 for every HUDTerminal call of another project's driver
    (Sq00ky/Supra-iDrive6-Android-Auto issue #176).
- **Now:**
  - Every HUDTerminal call (the copies to 82/02, the test channel and the installer's clear of a left-over arrow too) goes with the
    transmission type in use. It starts at 0, as before.
  - When the picture buffer's size is refused with code 41, it is asked again with 4. An answer, or no answer at all (the
    reporter's run had none and still drew with 4), switches to 4. Three calls refused with 41 and none taken switch too. At most
    twice a session (0 -> 4 -> 0), so a terminal that refuses both ends where it started.
  - Only code 41 counts, and only for answers to our own calls: an F54, a 6WA or a 6WB that takes 0 is never switched (a test
    covers an F54 that refuses 4 with 41). The layout checks that switch 6WA <-> 6WB on refusals wait while code 41 points at the type.
  - A 4 the cluster took is kept in `hud_tx_found`, so the next start, the HUD-only sender in mm-ipod and the clear start with it;
    a 0 the cluster took removes it.
  - Switch `hud_tx` `0` / `4` fixes the type, `auto` (or no file) is automatic. Installer: `install --hud-tx 0|4|auto` writes or
    removes it; `status` shows it.
  - `hud-probe` asks the sizes once with 0 and once with 4, marks the answers to 4, and counts per type the refusals and those with
    code 41, with a note when 0 is refused with 41 and 4 is not. Its error list now says ErrorAck is `[handle][code]`. The test channel
    takes `tx 0` / `tx 4` lines; `tools/hud_probe.sh` takes `TX=0|4`.
  - The log: the type at the start, every switch with its reason, the first picture's summary line with the type and the refusals
    with 41; with HUD debug log, an answer's own type when it is not 0 (whether the cluster answers with the request's type is not
    known).
  - The F56's HMI build is in the installer's list of reported HUD builds.

### Changed files
- Rebuilt: `libCarPlayMenu.so`, `libCarPlayMenu-hud.so`, `librghook-most.so`, `librghook-both.so`, `libcpprobe.so` (all built
  with `hud.h`). Installer 1.5.2. No new imports, no division helpers, no static constructors.
- `src/hud.h`, `src/probe.cpp`, `carplay-advanced.sh`, `tools/hud_probe.sh`.
- Tests: new `tests/test_hud_issue41.py` (a fake F56 with and without a size answer with 4, an F54 that must never switch, a
  terminal refusing both, the switch file, the kept file, copies, the test channel, AudioMaster, the layout checks waiting, the
  error codes); `tests/test_installer.py`: `hud-probe` with both types, `--hud-tx` on the head unit and from a computer.

### Known limits
- Not tried in a car: the automatic switch (the reporter's build used a fixed 4), whether the F56 answers the size question with 4
  (the MINI box stays when it does not), the street and unit texts there (no street came from the iPhone on that route), a cold start
  and the end of a route. F55, F57 and F60 are untested.
- AudioMaster (the media volume gesture) still goes with 0.

## 1.5.1 (2026-11-29)

### Fixed
- **Navigation arrow with an excessively thick white outline, and undersized lane guidance, on the 6WB cluster**
  ([ghackt issue #24](https://github.com/ghackt/Carplay-advanced-installer/issues/24)).
  - The setup: BMW F30 320i, NBT Evo ID6, 6WB cluster, Apple Maps, no HUD.
  - The arrow's white polygon outline was too thick, so the arrow looked heavily bordered and jagged next to BMW's own graphics.
  - The lane-guidance arrows under the maneuver were too small and hard to tell apart at a glance.
- **Now:**
  - The default cluster outline width (`g_lw`) is **3** instead of 6, so the arrow reads as a clean filled shape. `hud_linewidth`
    still overrides it on the car (0..20; `0` = fill only, no outline) — set it if you want it even thinner or back to 6.
  - `kLaneMaxW` is **30** instead of 26: with 1 to 3 lanes (the common case) each lane arrow is ~15% larger. The strip still fits
    for every lane count 1..8 (no clipping), and the thinner outline makes the lanes clearer too.
  - No change to the Ethernet-KOMBI route-graph path; only the HUD/MOST cluster drawing is affected.

## 1.5.0 (2026-11-24)

### Fixed
- **Lane arrows still with inner outlines, and rough edges with small bits sticking out, on the cluster and the HUD** ([ghackt issue
  #16](https://github.com/ghackt/Carplay-advanced-installer/issues/16), follow-up to #12).
  - The setup: F33 LCI, 6WB with windscreen HUD, 1.4.9, `hud_linewidth` 1, `hud_box_1` 37 0 195 158, `hud_box_2` 24 0 96 72.
  - The photos showed the lanes left-turn / straight / straight / straight + right, turning into U-turn + left at 0 m.
  - In the 271 m photo, the fork arrow's grey branch had a box inside it, and the straight + right lane showed an inner shape.
  - In the 0 m photo, the U-turn + left lane showed two arrows outlined over each other.
  - The left-turn arrow had bumps at its head.
- **Why 1.4.8's join still left inner outlines and bumps:**
  - It joined two pieces at a time and rounded the result to whole units after each join. The errors added up: the test pictures
    had 69 teeth (a sharp turn at an edge of 1.4 units or less), against 28 before. Pieces that only touched after a rounding were
    never joined, which left the box inside the fork's grey branch.
  - It refused anything that would leave a hole. The pieces of a U-turn + left (or U-turn + straight) lane leave a sliver of 0.6 to
    4.4 square units between them, so those lanes stayed two outlines.
  - With `hud_box_1` 37 0 195 158, one unit is 1.6 px on the cluster, so a one-unit tooth shows.
- **Now:**
  - Each group of overlapping pieces of one colour is drawn on a grid four times finer than the picture's units. Gaps of up to 12
    square units are filled; the only holes in any picture's pieces are these slivers (no ring or pin has one). The group's outer
    edge is traced, straightened to within half a unit, and only then rounded.
  - The fork's branches, every lane (U-turn combinations included) and the left-turn arrow are each one clean outline per colour.
    No two outlines of one colour overlap in any test picture, apart from the optional progress fill (see Known limits).
  - Every outline sent loses its teeth. A vertex with a triangle of half a square unit or less goes, and at an edge of 1.4 units or
    less, the end with the smaller triangle goes if that triangle is 2 square units or less. Arrow tips make big triangles and stay.
  - A piece of one colour is moved next to the earlier pieces of that colour when nothing it passes overlaps it, so it can join
    them. What is drawn is the same; this joins the arrow under the progress fill.
  - Anything the grid can't do (a real hole, pieces that don't connect, a group over 128 x 128 units) gets 1.4.9's exact join.
  - What is drawn stays the same: every changed sample is next to an outline, nothing inside or outside a shape changes.
- **Bumps from the scaling itself:** after the points are mapped into `hud_box_1` (1.6 px per unit) and the HUD's box (0.7 px per
  unit), points that land on each other, spikes and half-pixel teeth are taken out of the AddPolygon sent, with its count fixed.
  On the HUD, close points used to land on the same pixel and make spikes.
- **Outlines of more than 73 points:** these were sent unscaled on the cluster (not moved into `hud_box_1`) and not copied to the
  HUD at all, because the copy buffers were 300 bytes. They are now up to 394 bytes (96 points plus the closing one). No picture
  had that many points yet (55 at most in 1.4.9, 41 now), so this hadn't shown.

### Changed
- `hud_union` `0` now turns off the grid join and the tooth removal too (1.4.7's drawing, for comparing).
- Joining takes about 0.35 ms per picture on a PC (1.4.9: 0.15 ms). It runs only when the picture changes. About 110 KB more
  static memory in each library that draws.

### Changed files
- Rebuilt: `libCarPlayMenu.so`, `libCarPlayMenu-hud.so`, `librghook-most.so`, `librghook-both.so`, `libcpprobe.so` (all built
  with `hudshapes.h` / `hud.h`). Installer 1.5.0. No new imports, no division helpers (the grid uses a shift-and-subtract
  `udiv32`).
- Tests:
  - `tests/test_hud_shapes.py`:
    - the issue's lanes and U-turn combinations are one outline per lane;
    - the fork is one outline per colour;
    - no picture has teeth;
    - whole pictures may differ only next to an outline (now up to 8 % of samples, since thin lanes have many samples there);
  - new `tests/test_hud_issue16.py`:
    - scaling into `hud_box_1` and the HUD's box leaves no repeated points, spikes or teeth (fill and outline, the outline still
      closed);
    - an outline with nothing to clean is sent as it was;
    - a 90-point outline is mapped and copied (fails on 1.4.9);
  - `tests/test_hud_6wb_path.py`: the HUD copy may have fewer points than the cluster's.

### Known limits
- Not tried in a car. On the HUD the lane arrows are still small, because the copy is the cluster picture shrunk into
  `hud_box_2`.
- With the progress fill (`hud_fill`), parts of the arrow of one colour can still overlap where the fill colour lies between
  them in drawing order, as in 1.4.9.
- If anything looks worse, `echo 0 > /var/opt/hmi/data/rw/carplaymenu/hud_union` brings back 1.4.7's drawing for comparing.

## 1.4.9 (2026-11-24)

### Fixed
- **HUD-only install on a 6WB cluster: nothing on the cluster or the windscreen HUD** ([ghackt issue
  #13](https://github.com/ghackt/Carplay-advanced-installer/issues/13): 2018 F30 320i, 6WB with factory HUD, HUD-only 1.4.7, "BMW 6WB
  cluster + HUD"; CarPlay guidance on the centre screen, nothing in the cluster or HUD with either map app). No log came with the
  report, so this release fixes the two gaps in this setup that fit the symptom, and says more in the logs:
  - **The handles were guessed.** The cluster gives out its surface numbers (handles) when the BMW navigation sets up its HUD
    instances, once, at HMI start. In a HUD-only install the drawing runs in mm-ipod, which starts with each CarPlay connection, so it
    never saw that set-up and used a built-in 6WB profile (picture plane 0x1f/0x20). That fits some 6WB clusters (issue #2's F11) but
    not all: an F30 6WB drew on a 126 x 77 picture with 6WA-style numbers (PR #13). The full install learns the set-up in the HMI and
    keeps it; the HUD-only menu runs in the HMI too, but didn't listen. **Now it does:** a MOST client of its own that only listens
    (it sends nothing; mm-ipod is still the one sender) keeps each set-up it sees in `hud_handles` / `hud_handles_2`, and mm-ipod
    draws on those handles from its next start.
  - **A guessed 6WB layout is now checked.** When the 6WB layout comes from the menu's car type or the profile (not the `hud_layout`
    switch) and the cluster has no 221 x 158 plane, the 6WA layout is used instead, with the picture box fitted to the real picture
    size (126 x 77 gives (36,16)-(89,69), as PR #13's F30). It happens when either:
    - the picture answers a real size that isn't the plane's, or 0x1f answers 0 x 0 while picture 5 has a size;
    - or the cluster refuses the first picture's calls on the plane and takes none.
    Copies to the HUD (82/02) stay as chosen. A 6WB that answers 221 x 158 (issue #2's F10), or doesn't answer at all, is unchanged.

### Added
- New log lines:
  - The HUD-only menu: `CarPlayMenu: HUD-only: listening for the BMW navigation's HUD set-up ...` at HMI start, then
    `HUD: HUD-only: handles on 82/0x kept for mm-ipod: ...` for each terminal, or after 2 minutes that no set-up was seen.
  - mm-ipod: `HUD: cluster layout 6WA after all (...)` with the reason, and the picture sizes it found.
- `hud-probe` (installer) also shows those HUD-only menu lines from `/dev/shmem/carplaymenu.log`.
- Switch file `hud_learn` in `/var/opt/hmi/data/rw/carplaymenu/`: `0` turns the HUD-only menu's listener off. It is on by default.
- Installer note for HUD-only installs: restart the head unit once after installing, because the set-up is only learnt when the
  HMI starts.

### Changed files
- Rebuilt: `libCarPlayMenu-hud.so` (the listener), `libCarPlayMenu.so`, `librghook-most.so`, `librghook-both.so`, `libcpprobe.so`
  (all built with `hud.h`). Installer 1.4.9. No new imports, no division helpers.
- Tests: new `tests/test_hud_issue13.py` with a fake cluster:
  - the listener keeps both terminals' set-ups, never sends a message, and says once when it saw none in 2 minutes;
  - mm-ipod then draws on the kept handles, with copies on 82/02's own;
  - an F30-like 6WB (picture 5 126 x 77, no plane) goes to the 6WA layout, both by sizes and by refusals;
  - a 6WB with the plane, a silent cluster and the `hud_layout` switch are left alone;
  - a kept set-up whose picture isn't the plane.

### Known limits
- Not tried in a car. What the reporter (or anyone with a 6WB and no directions) should send, after one head-unit restart and a
  CarPlay route:
  - the output of the installer's `hud-probe` action (with CarPlay connected);
  - `/var/iap/rghook.log`;
  - the HMI version line.
  rghook.log shows whether the iPhone sends guidance at all (`IdentificationInformation patched`, `IdentificationAccepted`,
  `inject StartRouteGuidanceUpdates`). If it doesn't, the cause is on the iPhone side, not the cluster.
- If the cluster's own bar shows over the speed (as on PR #13's F30), `hud_hide` "21 22" hides it. With a learnt set-up it is hidden
  by itself.

## 1.4.8 (2026-11-24)

### Fixed
- **6WB cluster: lane arrows drawn as several boxes with outlines inside them** ([ghackt issue
  #12](https://github.com/ghackt/Carplay-advanced-installer/issues/12): F33 LCI, 6WB with windscreen HUD, `hud_linewidth` 1). The lane
  drawings are made of pieces laid over each other: shaft, bend and arrowhead. Up to 1.4.7 only pieces that shared an edge were
  joined into one polygon, so each overlapping piece was sent separately and on a 6WB got its own outline inside the arrow. This was
  worst on straight + left/right lanes. Thicker outlines (6 px before 1.4.7) mostly covered it, which fits the report. Pieces of
  one colour that overlap are now joined into one outline:
  - a straight + left lane is 2 polygons (the branch to take and the other branch) instead of 7;
  - one-way lanes are one polygon;
  - the same happens on the windscreen HUD copy, the 6WA and the MINI;
  - pictures need far fewer MOST calls (all test pictures with lanes: 2893 polygons down to 836).
  The filled area is unchanged: at crossings the outline moves by at most half a pixel. Anything that can't become one clean outline
  is left as before, such as a shape with a hole or two pieces that only touch at a corner.

### Added
- Switch file `hud_union` in `/var/opt/hmi/data/rw/carplaymenu/`: `0` draws overlapping pieces apart as in 1.4.7 (for comparing).
  Default on. A `CarPlayMenu: HUD: hud_union 0` line is logged when it is off.

### Changed files
- Rebuilt: `libCarPlayMenu.so`, `libCarPlayMenu-hud.so`, `librghook-most.so`, `librghook-both.so`, `libcpprobe.so` (all built with
  `hudshapes.h`). Installer 1.4.8. No new imports, no division helpers.
- Tests: `tests/test_hud_shapes.py`:
  - every lane type is one polygon per colour, its raster unchanged away from the outline, and `hud_union 0` gives more polygons;
  - direct cases of the join: overlapping, a cross, one inside the other, apart, touching at a corner, a U closed into a ring (stays two);
  - whole pictures: the raster may differ only within 2 px of an outline (at most 3 % of samples).
  `tests/test_hud_6wb_path.py`: the echo test draws four pictures, since each picture is now fewer calls.

### Known limits
- Not tried in a car yet. With `hud_linewidth` 1 the lane arrows should show one outline each. If anything looks wrong,
  `echo 0 > /var/opt/hmi/data/rw/carplaymenu/hud_union` brings back 1.4.7's drawing after the next CarPlay connection (HUD-only) or
  a restart (full install). Photos with it on and off would help.
- Lane arrows on the windscreen HUD are still small: the HUD copy is the cluster picture shrunk into its box (`hud_box_2`).

## 1.4.7 (2026-11-23)

### Fixed
- **6WB cluster with a windscreen HUD: coarse, blobby arrows and lanes on the HUD** ([ghackt issue
  #9](https://github.com/ghackt/Carplay-advanced-installer/issues/9): F33 LCI, F32, Korean F32 LCI). The HUD gets a copy of the
  cluster's picture shrunk into its smaller picture box: in the reporter's log (35,4)-(85,67) of a 120 x 72 buffer, half the cluster
  picture's width. The outlines were drawn 6 px wide on both, so on the HUD they were twice as thick next to the arrow. The copy's
  outline width now scales with its box (3 px there, at least 1). The cluster keeps 6 px. That the look came back right after
  starting and stopping a BMW route (the navigation sets its own width until our next picture) fits this.

### Added
- Switch files in `/var/opt/hmi/data/rw/carplaymenu/` (6WB only), as the reporter asked:
  - `hud_linewidth`: the cluster's outline width, 0..20 (default 6).
  - `hud_linewidth_2`: the HUD copy's outline width, 0..20, instead of the scaled one.
  - `hud_box_1` "x0 y0 x1 y1": the cluster's own picture moved and resized into that box of the 221 x 158 plane (default
    (66,18)-(166,143)); the HUD copy keeps its own box (`hud_box_2`).
  Each is logged on a `CarPlayMenu: HUD:` line, with `outlines N px on the cluster, M px on the copies` once per session.

### Changed files
- Rebuilt: `libCarPlayMenu.so`, `libCarPlayMenu-hud.so`, `librghook-most.so`, `librghook-both.so`, `libcpprobe.so` (all built with
  `hud.h`). Installer 1.4.7. No new imports.
- Tests: `tests/test_hud_6wb_path.py`: with the report's 120 x 72 answer the copies' box is (35,4)-(85,67) and their outlines 3 px,
  the cluster's 6; the default box 3 px; the switches; `hud_box_1` moving the cluster picture only; the 6WA unchanged.

### Known limits
- Not tried in a car. If 3 px still looks heavy, `echo 2 > /var/opt/hmi/data/rw/carplaymenu/hud_linewidth_2` (or 1), then the next
  CarPlay connection (HUD-only) or a restart (full install).
- The HUD copy is still the cluster's picture shrunk: thin details (lane arrows) stay small on a 120 x 72 buffer.

## 1.4.6 (2026-11-21)

1.4.5 with the fix from the G30's rghook.log (ghackt issue #5): the reporter's car sends the directions to the Ethernet KOMBI, which
1.4.5's MOST fix does not reach.

### Fixed
- **Ethernet KOMBI (G-series): the arrow went off mid-route and came back only with the next maneuver** (ghackt issue #5, the
  reporter's rghook.log from a 2018 G30 530i). The iPhone's app kept switching the route state through the route: Route Set, then
  No Route Set, Loading, No Route Set, Loading ... (1, 0, 3, 0, 3, 0, 3, 1). The KOMBI keeps the arrow for 8 s of No Route Set, but
  counted those 8 s from the last Route Set, time in Loading included, so the arrow was cleared every few cycles ("guidance gap
  longer than 8 s: route ended", four times in the log). Now Loading / Locating within a route restarts the 8 s, and while in them
  the arrow is still updated from what the iPhone sends (distance, next maneuver; never a "0 m" from a message without a distance).
  Only Arrived, a No Route Set longer than 8 s, or switching the directions off clears it.
- **MOST HUD, the same app:** every No Route Set cleared the picture at once until the next maneuver. It now gets the same 8 s, as
  the KOMBI has had since 1.3.1.

### Changed files
- Rebuilt: `librghook-kombi.so`, `librghook-both.so`, `librghook-most.so`, `libCarPlayMenu.so`, `libCarPlayMenu-hud.so`,
  `libcpprobe.so`. Installer 1.4.6. No new imports.
- Tests: `tests/test_rgkombi.py`: 12 s of 0 / 3 / 0 / 3 keeps the arrow, the distance in Loading still sent, no "0 m", Route Set
  again without a whole graph.

### Known limits
- Not tried in a car. The MOST HUD's 8 s grace is not covered by a test (the worker loop); the KOMBI's is.
- What the speed camera alert itself sends is not in the log (debug_log was off).

## 1.4.5 (2026-11-21)

1.4.4 with the fix for ghackt issue #5 (G30 HUD) on the MOST HUD.

### Fixed
- **HUD: guidance gone after a speed camera alert, and alerts missing with both HUD effects on** ([ghackt issue
  #5](https://github.com/ghackt/Carplay-advanced-installer/issues/5), 2018 G30 530i, NBT Evo ID6). The HUD already stepped aside
  while the BMW navigation draws a whole picture, but a warning drawn with only a few calls (a speed camera alert) went unnoticed:
  it hid the CarPlay picture, which came back only with the next maneuver, and the blink and fill effects kept painting over the
  warning. Now any drawing by another client while the CarPlay picture is up pauses ours (no effects, no distance updates) until
  that client has been quiet for 4 s, then the CarPlay picture is drawn again whole. A client that keeps drawing for more than 15 s
  is ignored for the rest of the session, as before, so the picture can never be kept away for good.

### Changed files
- Rebuilt: `libCarPlayMenu.so`, `libCarPlayMenu-hud.so`, `librghook-most.so`, `librghook-both.so`, `libcpprobe.so` (all built with
  `hud.h`). Installer 1.4.5. No new imports.
- Tests:
  - `tests/test_hud_6wb_path.py`: a warning by another client covers the picture, which is drawn again 4 s after it; nothing is
    covered without a picture; a sender that never stops is ignored after 15 s.

### Known limits
- The speed camera fix for the MOST HUD (issue #5) is built from the report (no log yet). If the warning shows for longer than 4 s without being
  redrawn, CarPlay's picture comes back over it after 4 s. A log with *HUD debug log* on during an alert shows the warning's calls
  (`HUD seen ... fkt ...` lines).
- Not tried in a car.
- The installer's supported list is not involved: iDrive 6 and every HUD-only install do not check the HMI build.

## 1.4.4 (2026-11-20)

1.4.3 with Restart CarPlay moved and working, and the fixes below.

### Changed
- **Restart CarPlay** is now in the main *CarPlay Advanced Settings* menu **right under *Car and HUD type***, in the full and the
  HUD-only menu (in 1.4.3 it was the last row). A test build gave it a Media/Radio row of its own; in the car that row landed under
  NBT-AAD's *Open Android Auto* and restarted nothing. There is one Media/Radio entry only.
- **Restart CarPlay stops only mm-ipod**, CarPlay's session process (checked: it never targeted Android Auto). Not nbt-aad or
  mm-renderer, not CarPlay's acpd, mdnsd or mm-renderer, never Connectivity. It now finds mm-ipod from `/proc/<pid>/exefile` or,
  where that cannot be read, from `/proc/<pid>/as` the way nbt-aad does (devctl `DCMD_PROC_MAPDEBUG_BASE`, the values from its
  binary), and logs every step on a `Restart CarPlay:` line in `/dev/shmem/carplaymenu.log`: each mm-ipod found (pid, path, how),
  stopped, the new session, or why not (no session, a refused signal with its errno). Its thread is detached.
- **Restart CarPlay when the HMI may not stop mm-ipod.** In the car the button still restarted nothing. The HMI process (where the
  menu runs) is likely not allowed to signal mm-ipod (the 1.4.1 reboot from the HMI did nothing either). Now, when a signal is
  refused, or the HMI sees no mm-ipod at all, the menu leaves a request in RAM (`/dev/shmem/carplaymenu-cprestart`) and
  `librghook.so`, which runs inside mm-ipod while *CarPlay directions in HUD* is on, ends mm-ipod itself within 300 ms (a process may
  always signal itself); Connectivity then starts a new session. Only a request newer than that mm-ipod and less than 10 s old counts.
  It is logged in `/dev/shmem/carplaymenu.log` (`asked mm-ipod to end itself`, `mm-ipod ended itself`) and `/var/iap/rghook.log`
  (`restart: asked by the menu`).

### Fixed
- **Roundabouts drawn straight through on the HUD** ([ghackt issue #4](https://github.com/ghackt/Carplay-advanced-installer/issues/4):
  KakaoNavi showed the 9 or 2 o'clock exit). The roundabout picture turns by the exit angle the iPhone sends; an app that sends none
  (or 0) got the straight-through picture. Then the angle now comes from the maneuver's text when it names a clock direction, as
  Korean navigation apps do ("9시 방향" = 9 o'clock, also "2 o'clock"), or else, for "take exit n", from the n-th road of the
  junction going round (anticlockwise, clockwise in left-hand traffic). An angle the iPhone does send is used as before. Applies to
  the MOST HUD and the KOMBI.
- **Lag when swiping or changing pages in CarPlay.** The knob / touchpad hook in Connectivity (`libcppinch.so`) looked up the original
  touch function again for every touch event: a library lookup (`dlopen` + `dlsym`) for each move of a swipe on the touchscreen, and
  for each touchpad event. It now looks each one up once. Each knob rotation also opened two switch files on the disk; the switches of
  the input path are now read at most once a second, so a menu change still applies within a second.
- **mm-ipod's iAP2 link held up by our code:**
  - The iPhone's route guidance went to a file on the flash disk (`/var/iap/pps/routeguidance`), written by mm-ipod's iAP2 reader
    thread about once a second while guiding. A slow flash write held the iPhone's whole link. The file is now in RAM
    (`/dev/shmem/carplaymenu-routeguidance`), written in place as one fixed record, since `/dev/shmem` has no rename (as NBT-AAD
    found). The old file is removed, and an old route can no longer show after a reboot.
  - HUD-only install: the MOST HUD started on that same reader thread right after the iPhone authenticated (loading the DSI library,
    reading a dozen switch files, connecting to MOST), and its threads ran at that thread's priority. It now starts on a thread of
    its own at normal priority (10), as the KOMBI sender already did.
- **mm-ipod or Connectivity not starting because of a missing or broken file of ours:**
  - The wrappers that start mm-ipod and Connectivity with our libraries now start the process without the library if it is missing,
    and start the original binary if our copy of it is missing (before, CarPlay or Connectivity did not start).
  - The plugin's copy of mm-ipod / Connectivity is now written aside and renamed into place only when complete, and made again
    when its size is not the original's. A copy cut by a power cut, or one left from before a head unit software update, used to stay
    forever.

### Changed files
- Rebuilt: `libCarPlayMenu.so`, `libCarPlayMenu-hud.so`, `libcppinch.so`, `librghook.so`,
  `librghook-most.so`, `librghook-kombi.so`, `librghook-both.so`, `libcpprobe.so` (its HUD reads the new file path),
  `CarPlayMenu.xml`, `CarPlayMenu-hud.xml`. Installer 1.4.4; its HUD-only
  mm-ipod wrapper as above; `tools/hud_sim.sh` writes the new file. `libcpreboot.so` and `restart.sh` are unchanged from 1.4.2.
- New libc imports in the plugin, all used by programs that run on the NBT Evo (nbt-aad, HmiMain3D): `devctl`, `lseek`, `rename`,
  `pthread_detach`, `__get_errno_ptr`.
- Tests:
  - `tests/test_cprestart.py`: a fake `/proc` with real processes. Only mm-ipod is found (from `exefile` and from `as`), SIGTERM,
    SIGKILL when SIGTERM is ignored, Connectivity untouched, the new session seen, no session; refused signals: mm-ipod ends itself
    on the request, or is reported when it has no librghook.
  - `tests/test_rghook_restart.py`: which requests end an mm-ipod (newer than its start, under 10 s, the clock's wrap).
  - `tests/test_pinch_paths.py`: the hook against a stand-in `libconn_carplay.so`. 300 touch events make 1 library lookup (300 in
    1.4.3), and 200 knob rotations read the switches once.
  - `tests/test_wrappers.py`: the three wrappers run with each file present and missing; the atomic copy.
  - `tests/test_menu_car_type.py`: one Media/Radio entry, Restart CarPlay under Car and HUD type in both menus.
  - `tests/test_hud_6wb_path.py`: the HUD reads the padded record as before.
  - `tests/test_rghook_roundabout.py`: the exit angle from the clock direction (Korean and English) and from the exit number, the
    iPhone's own angle kept, other pictures untouched.

### Known limits
- The restart from inside mm-ipod needs *CarPlay directions in HUD* on (librghook is in mm-ipod only then).
- Not tried in a car. That Connectivity starts a new session by itself while the iPhone stays connected is expected from its
  starting mm-ipod for every session, but not confirmed. If the log says `no new CarPlay session within 30 s`, unplug and reconnect
  the iPhone.
- The roundabout fix is built from the report's description (no log yet): if KakaoNavi words its roundabouts differently, the HUD
  still draws them straight. With the switch file `debug_log` in `/var/opt/hmi/data/rw/carplaymenu/`, `/var/iap/rghook.log` shows
  the text it sends (the `RG 0x5202` lines).
- The swipe-lag fix covers what our code added to each touch. With *Full-screen CarPlay* on, the iPhone also renders a bigger
  picture (1184 to 1440 wide), which this release does not change.

## 1.4.3 (2026-11-20)

### Changed
- **Restart head unit is now Restart CarPlay**, and it restarts CarPlay instead of the head unit. It is NBT-AAD's restart routine,
  taken from the nbt-aad program (`nbt::mmr::Launcher::stop` / `findProcess`), aimed at CarPlay instead of NBT-AAD:
  - **find:** CarPlay's session process **mm-ipod** is found the way nbt-aad finds its processes, by scanning `/proc` and matching
    the end of each `/proc/<pid>/exefile` path. That covers the system's mm-ipod and the wrapper's copy.
  - **stop:** SIGTERM, then up to 10 checks 50 ms apart; if it is still there, SIGKILL, then up to 10 checks 20 ms apart.
  - **new session:** Connectivity, which starts mm-ipod for every CarPlay session, starts a fresh one. The plugin watches up to 30 s
    for it and logs it.
  - **never Connectivity:** stopping it makes the head unit's watchdog reset the unit a minute later.
  - **runs in a thread of its own**, so the menu answers at once.

  It applies everything mm-ipod reads when it starts. In the HUD-only install that is the whole HUD: Car and HUD type, HUD effects,
  effect colour and the debug log, with no reboot. The full menu keeps *Restart to apply* to restart the head unit, with 1.4.2's ECU
  reset first. Every step is in `/dev/shmem/carplaymenu.log` (`Restart CarPlay: ...`).
- **HUD effects:** *Effect colour >* is now the first row, above *Fill toward the turn* and *Blink near the turn*, in both menus.

### Changed files
- New: `src/cprestart.h`. Rebuilt: `libCarPlayMenu.so`, `libCarPlayMenu-hud.so`, `CarPlayMenu.xml`, `CarPlayMenu-hud.xml`,
  `CarPlayMenu_ALL_Texts.zip` (text 32 "Restart CarPlay"). `libcpreboot.so` and `restart.sh` are unchanged from 1.4.2.
- Tests: `tests/test_cprestart.py` (a fake `/proc` with real processes: only mm-ipod found, SIGTERM, SIGKILL when SIGTERM is
  ignored, Connectivity untouched, the new session seen, no session); the main menu and HUD effects order in
  `tests/test_menu_car_type.py`.

### Known limits
- In the car, this build's Restart CarPlay did nothing; see 1.4.4.
- Not tried in a car. That Connectivity starts a new session by itself while the iPhone stays connected is expected from its
  starting mm-ipod for every session, but not confirmed. If the log says `no new CarPlay session within 30 s`, unplug and reconnect
  the iPhone.

## 1.4.2 (2026-11-20)

### Changed
- **Car and HUD type** is now in the main *CarPlay Advanced Settings* menu, right after *HUD effects >*, in the full and the HUD-only
  menu (it was under HUD effects).
- **Restart head unit** is now the last row of the main menu, in both menus (it was at the end of Car and HUD type).

### Fixed
- **The head unit did not restart from the Restart head unit button.** 1.4.1 called the reboot (`sysmgr_reboot`) from a process
  the HMI started. That is not the installer's root shell, and the unit did not restart or acknowledge anything. The button now sends
  the restart the phone app CarPlay Advanced Installer 1.6.7 uses (taken from the app: `HeadUnitReset` / `HsfzCodec`). That is a
  diagnostic **ECU reset, UDS `11 01`, to the head unit (ECU 0x63) from tester 0xF4 in a BMW HSFZ frame on TCP 6801**. As in the
  app, the head unit must first identify itself (ReadDataByIdentifier 0xF187 or 0xF190). The reset is sent once and never repeated;
  `51 01` is the head unit's acknowledgement, and "response pending" (`7F 11 78`) is waited out. From inside the car it goes to the
  head unit's own HSFZ port: 127.0.0.1 first, then the unit's other IPv4 addresses. If there is no acknowledgement, or the unit is
  still running 15 s later, the old reboot call follows as a fallback. Every step goes to `/dev/shmem/carplaymenu.log`
  (`ECU reset: ...`).
- **Restart to apply** (full menu, `restart.sh`) sends the same ECU reset first.
- The installer's own restart (`--restart-hmi`, `restart`) is unchanged: `libcpreboot.so` sends the ECU reset only when the menu asks
  for it (`CPREBOOT_HSFZ=1`).

### Changed files
- Rebuilt: `libcpreboot.so`, `libCarPlayMenu.so`, `libCarPlayMenu-hud.so`, `CarPlayMenu.xml`, `CarPlayMenu-hud.xml`; `restart.sh`
  edited.
- Tests: `tests/test_reboot_hsfz.py` (`reboot.c` built for the computer against a fake HSFZ server: acknowledged, second DID,
  no identity, refused, sent without an answer, no port, without the switch) and the main-menu layout in
  `tests/test_menu_car_type.py`.

### Known limits
- Not tried in a car. That the head unit's HSFZ port answers from inside the unit (127.0.0.1 or its own address) is expected from the
  app reaching it at the unit's address, but not confirmed. If the log shows `no HSFZ port with ECU 0x63 on this unit`, the old reboot
  call is what remains.

## 1.4.1 (2026-11-20)

### Added
- **Car and HUD type > Restart head unit.** A button at the end of the Car and HUD type submenu, in the full and the HUD-only
  menu, that reboots the head unit when a car type choice has not taken by itself. With the full install it does what *Restart to
  apply* does (`restart.sh`). The HUD-only install has no `restart.sh`, so there it starts the same reboot directly
  (`libcpreboot.so`: flush, then `sysmgr_reboot`). The boot-loop guard counts it as an asked-for restart, not a failed boot.

### Changed
- Rebuilt: `libCarPlayMenu.so`, `libCarPlayMenu-hud.so`, `CarPlayMenu.xml`, `CarPlayMenu-hud.xml`, `CarPlayMenu_ALL_Texts.zip`
  (text 32 "Restart head unit").
- Tests: `test_restart_head_unit_row` in `tests/test_menu_car_type.py`.

### Known limits
- Not tried in a car. Like *Restart to apply*, it reboots at once, with no confirmation.

## 1.4.0 (2026-11-20)

1.3.11 plus the car type setting below. (The 1.3.12 made earlier from the 1.3.1-6wb merge was withdrawn and is not part of this.)

### Added
- **HUD effects > Car and HUD type.** A submenu, in the full and the HUD-only menu, to say which cluster and HUD the car has instead
  of letting the plugin guess:
  - *Automatic* (default): detection as before.
  - *BMW 6WA cluster* (also an analog cluster with a windscreen HUD, as in issue #27): the BMW picture box even on a unit that
    carries the MINI layout package, and the 6WA layout.
  - *BMW 6WB cluster*: the 6WB layout without asking the cluster, and no copies to a windscreen HUD.
  - *BMW 6WB cluster + HUD* (issues #2, #25, #26): the 6WB layout, drawn on the cluster (82/00) and copied to the windscreen
    HUD (82/02).
  - *MINI*: the MINI picture box and the 6WA layout.

  The menu writes the switch file `hud_car` (`auto`, `6wa`, `6wb`, `6wb_hud`, `mini`). It applies after a restart with the full
  menu, and at the next CarPlay connection with the HUD-only menu. `hud_layout`, `hud_box` / `hud_box_6wa` and `hud_inst` still
  decide over it. A measured picture buffer still fits the box as before. No effect on an Ethernet KOMBI (G-series, J29).

### Changed
- `hud-probe` lists `hud_car` and the plugin's car type line.
- Switch words may contain `_` (and `-` is read as `_`).
- Rebuilt: `libCarPlayMenu.so`, `libCarPlayMenu-hud.so`, `librghook-most.so`, `librghook-both.so`, `libcpprobe.so`,
  `CarPlayMenu.xml`, `CarPlayMenu-hud.xml`, `CarPlayMenu_ALL_Texts.zip`.
- Tests: `tests/test_menu_car_type.py` (both menus, the plugin's table, texts, hud.h's words) and the car types in
  `test_hud_6wb_path.py`.

### Known limits
- Not tried in a car. The menu texts are English in every language, like the rest of the menu.

## 1.3.11 (2026-11-20)

From st1ng issue #27 (`ID5_1903-490-1837J Build 41`, Korea, HUD-only install with 1.3.0: the CarPlay directions show in the
factory HUD, but no street or road name). The F10 of issue #25 also logged `no street from the iPhone (maneuver_road and
current_road empty)`.

### Fixed
- **Empty street line when the iPhone sends no road name.** The street line now falls back from the road after the maneuver, to
  the current road, to the iPhone's maneuver description. librghook already received that description but the HUD never used it.
  The log says which one it used. Switch `hud_street` = `road` keeps road names only, as before.
- **Hangul.** Korean road names go as before (UTF-16 on 6WA/MINI; on a 6WB, the 1.3.9 coding). If the cluster or HUD refuses a
  text with Hangul, the texts go again with Hangul romanized (Revised Romanization, each word capitalised: 강남대로 becomes
  Gangnamdaero). On a 6WB that means ISO-8859-15. Switch `hud_text_enc` = `roman` always romanizes, for a HUD that accepts Hangul
  but draws nothing.

### Changed
- Rebuilt: `librghook-most.so`, `librghook-both.so`, `libCarPlayMenu.so`, `libCarPlayMenu-hud.so`, `libcpprobe.so`.
- `src/hud.h`: the guidance file's path is a build macro (`HUD_PPS`, same default) so tests can feed it.
- Tests (`test_hud_6wb_path.py`): street fallback order, `hud_street road`, romanization, refused Hangul then romanized (6WA and
  6WB), accepted Hangul unchanged.

### Known limits
- The cause in issue #27 isn't confirmed without that car's `/var/iap/rghook.log` (HUD debug log on, during a route on named
  roads). Both reports were short test drives (a car park, 200 m), where Apple Maps often has no road name.
- That car's HmiMain3D (`233ac909…`) is a second 1903 Build 41 variant, not the one in `supported_table` (`027cf939…`). The
  HUD-only install doesn't need it; a full install there would go through the HMI scan.

## 1.3.10 (2026-11-20)

From st1ng issue #25 (BMW F10/F11, `ID5_1807-490-1809H Build 29`). With the phone app's Update28 (1.3.8) the reporter saw the
directions in the cluster and in the windscreen HUD: 1.3.8's 6WB and HUD fixes work in that car. The app still said "This software
is not in the supported list" and installed HUD-only.

### Why the full install still isn't offered
- ghackt's phone app (Carplay-advanced-installer) has its own built-in list of supported HmiMain3D / libconn_carplay.so hashes and
  chooses `--mode hud` or `--mode full --hmi <build>` before it runs this script. 1807 is not in that list yet, so adding it to
  this script's `supported_table` (1.3.7) does not change what the app chooses. The script itself accepts
  `install --mode full --kind id5 --hmi ID5_1807-490-1809H_Build_29`.
- The app needs a new entry: HmiMain3D `5e74cde50c01dbf9c104188fadf50c6f8642c5d0715038d150d85dda4e2112c7`, build
  `ID5_1807-490-1809H_Build_29`, kind `id5`, full mode. Its libconn_carplay.so hash has not been reported. If the app also
  requires that hash, it has to come from the car (`sh carplay-advanced.sh status`).

### Changed (installer only, the plugin libraries are unchanged from 1.3.9)
- A HUD-only install on a build that is in `supported_table` now says so in its log, with the command for the full install, so
  the reason shows in an app's log.
- A HUD-only install on iDrive 5 no longer ends with "Fullscreen, knob tilts and the touchpad are native on iDrive 6". It now says
  they need the full install. The iDrive 6 wording is unchanged.
- Tests: `test_hud_only_note_for_a_supported_build`, `test_hud_only_end_message_by_kind`.

## 1.3.9 (2026-11-20)

From issue #26 (BMW with a 6WB cluster and a windscreen HUD, `ID5_2007-510-2013A Build 26`, `hud_inst` "0 2"): Chinese street
names showed as question marks, and the HUD cut the arrow off.

### Fixed
- **Chinese (and other non-Latin) street names on a 6WB showed as "?????"** (`setText`). Up to 1.3.8 the plugin itself replaced
  every character outside ISO-8859-15 with `?` on a 6WB. Now Latin text keeps ISO-8859-15, and any other text goes as UTF-16 (MOST
  coding 00, as on the 6WA and MINI). If the cluster refuses that, it tries UTF-8 and then Latin only (the rest left out, never
  `?`), drawing the texts again each time. Switch `hud_text_enc` = `utf16`, `utf8` or `latin` fixes one coding.
- **The windscreen HUD cut the arrow off** (`box2Points`). The HUD on 82/02 showed only the top of the copied picture, and a
  straight line cut off the arrowhead at about y 90 of the plane, while the cluster showed it whole. The copies' picture now goes into
  its own box: switch `hud_box_2` (`x0 y0 x1 y1` in plane coordinates, or `full` for unchanged); else the box fitted to 82/02's
  picture buffer if it answers a size smaller than 221 x 158; else (88,12)-(144,82), above the cut. The cluster's own picture is
  unchanged.
- The plugin build had no `strncmp`; the switch words are compared by a small helper instead.

### Changed
- Rebuilt: `librghook-most.so`, `librghook-both.so`, `libCarPlayMenu.so`, `libCarPlayMenu-hud.so`, `libcpprobe.so`.
- Tests (`test_hud_6wb_path.py`): codings and fallbacks (Latin, Chinese as UTF-16, refused UTF-16 / UTF-8, fixed by switch, 6WA
  unchanged), and the copies' box (default, fitted to a smaller 82/02, full-plane answer, `hud_box_2` both forms).

### Known limits
- Whether the 6WB's font has Chinese characters is not known. If names show as boxes or nothing, set `hud_text_enc` to `latin`.
- The HUD box is placed from one photo. If the arrow is still cut or too small, set `hud_box_2` (for example `80 10 152 100`) and
  report what shows. Both changes are untried in a car.

## 1.3.8 (2026-11-20)

From the HUD debug log of a BMW F10 with a 6WB cluster and a windscreen HUD (NBT Evo retrofit, `ID5_1807-490-1809H Build 29`,
HUD-only install, MOST; ghackt/Carplay-advanced-installer issue #2).

### Fixed
- **6WB cluster taken for a 6WA** (`detectLayout`, `layoutRetry`). This cluster answers ImageGetSize for the 6WB plane 0x1F
  (221 x 158) and also for handle 5 (126 x 126). 1.3.6 chose 6WB only when 5 did not answer, so it drew on the 6WA handles 1..6:
  the cluster accepted every call and showed nothing. Now 0x1F answering 221 x 158 means 6WB, whether 5 answers or not. The log
  also prints 0x1F's size (`layout probe: 0x1f is 221 x 158`). Confirmed in that car by forcing it with `hud_layout` = `6wb`.
- **Nothing sent to the windscreen HUD on a 6WB** (`mirror6wb`). Both HUDTerminals were on the cluster (82/00 and 82/02 at device
  0102), but copies to 82/02 only started after the BMW navigation was seen setting it up. A HUD-only install starts after that
  set-up, so it logged `copies 0`. Now, on a 6WB with 82/02 in the registry, every picture and text also goes to 82/02 with the
  same 6WB handles. 82/02's own handles replace them once its set-up is seen. `hud_inst` = `0` turns the copies off. A 6WA or a MINI
  is unchanged, because there 82/02 is the cluster's own terminal.

### Changed
- Rebuilt: `librghook-most.so`, `librghook-both.so`, `libCarPlayMenu.so`, `libCarPlayMenu-hud.so`, `libcpprobe.so`.
- Tests: `test_hud_6wb_path.py` has a fake F10 cluster that answers both sizes, plus checks that copies go to 82/02 (same handles,
  the size question kept on 82/00), that `hud_layout` starts them too, and that none are sent without 82/02, with `hud_inst` `0`,
  or on a 6WA.

### Known limits
- Whether 82/02 is this car's windscreen HUD, and whether it takes the 6WB handles, is untried. If it stays dark, run the
  installer's `hud-probe` (sizes 0x01..0x40 on both terminals, `6wb-hud` / `6wa-hud` test pictures) and send `/var/iap/rghook.log`.

## 1.3.7 (2026-11-20)

### Added
- **Support for HMI `NBTevo_ID5_1807_Release ID5_1807-490-1809H Build 29`** (BMW F11 NBT Evo retrofit, 6WB cluster with HUD;
  ghackt/Carplay-advanced-installer issue #2). The full install now offers every option on this build: Full-screen CarPlay, knob
  tilts, touchpad (tap as click, two-finger back), rotation as zoom and the HUD directions. Before, it got only the HUD-only install.
  - Its HMI is 006_017_006's code moved by 0x2f28: handleTouchInput 0x43ef54, controller send 0x1fd9fe4, track send 0x1fd9f44,
    proxies +0x4e60 / +0x52b0, CTouchData +4 / +8 / +0x14 / +0x18.
  - Knob tilts: `src/tilt_1807.json` (19 words). As in 1903, "pressed" is kept in r7, so the two words that store it use r7.
  - Full-screen CarPlay: `kFsCode1807`, the seven CARPLAY_FULLSCREEN (variant 0x9c71) reads forced on, as in 006.
  - The installer's HMI scan finds all of it, flag code included, and its output matches the built-in table (`scan` row).
- `supported_table`: HmiMain3D `5e74cde50c01dbf9c104188fadf50c6f8642c5d0715038d150d85dda4e2112c7` and its scan hash.
  `install --full` installs without asking on this build.
- Tests: `test_kbuilds_1807`, `test_installer_lists_1807`, and, with `CPA_HMI_1807` set to the stock HmiMain3D, `Build1807`
  (every word the plugin compares before it writes) and `HmiScan1807Test` (the scan gives exactly the built-in values).

### Changed
- `plugin/libCarPlayMenu.so` and `plugin/libCarPlayMenu-hud.so` rebuilt with the new build entry. The other files in `plugin/`
  are unchanged.
- `hud_reports`: the 1807 line notes that it has been a known build since 1.3.7.
- README and AGENTS.md: the supported-software tables list 1807-490 Build 29.

### Known limits
- This build's `libconn_carplay.so` hash has not been reported, so its entry is matched by HmiMain3D alone. Run
  `sh carplay-advanced.sh status` on the car and report the hash to add the row.
- Its layouts and `carplay.ini` have not been seen, so it uses 006's settings (`pbw 1, pbwBmw 1, ini 1`). If the layout does not
  match, the plugin logs that and changes nothing.
- Not tried in a car in full mode yet.
- The blank HUD from issue #2 is not addressed by this release. Needed: `/var/iap/rghook.log` with "HUD debug log" on, after a
  CarPlay route.
