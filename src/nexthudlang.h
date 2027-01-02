// v2.0 (issue #29): the HUD's words in English: tr("우회전") gives the English one when the HUD is English (nexthud_lang: 0 as the car's
// language, 1 Korean, 2 English; the car's from its units value, 12 Korean), else the text itself. Included by nexthud.h (inside its namespace)
#pragma once
alignas(8) bool g_en = false;
struct Word { const char *ko, *en; };
alignas(8) static const Word kWords[] = {
  { "주행시간 %u:%02u", "Time %u:%02u" }, { "주행거리 %u.%ukm", "Trip %u.%ukm" }, { "주행거리 %u.%umi", "Trip %u.%umi" },
  { "%s 구간", "%s zone" }, { "%s 보호구역", "%s school" }, { "%s 단속", "%s camera" }, { "%s 보호", "%s school" },
  { "평균 %s", "Avg %s" }, { "평균 %d", "Avg %d" }, { "과속주의", "Slow down" }, { "과속방지턱", "Speed bump" }, { "방지턱", "Bump" }, { "미끄럼지역", "Slippery road" }, { "미끄럼", "Slippery" }, { "평균", "Average" }, { "현재 속도", "Your speed" },
  { "다음 회전", "Next turn" }, { "다음 안내", "Next" }, { "남은 거리 %s%s", "%s%s left" }, { "%s%s 남음", "%s%s left" }, { "출구 %s %s", "Exit %s %s" },
  { "출구 %s", "Exit %s" }, { "왼쪽 출구", "Exit left" }, { "오른쪽 출구", "Exit right" }, { "출구", "Exit" }, { "진입로", "Ramp" },
  { "왼쪽 유지", "Keep left" }, { "오른쪽 유지", "Keep right" }, { "페리", "Ferry" }, { "왼쪽 도착", "On the left" }, { "오른쪽 도착", "On the right" },
  { "도착", "Arrived" }, { "도착 예정", "Arrival" }, { "목적지", "Destination" }, { "유턴", "U-turn" }, { "회전교차로", "Roundabout" }, { "안내", "Ahead" },
  { "왼쪽 급회전", "Sharp left" }, { "좌회전", "Turn left" }, { "왼쪽 방향", "Bear left" }, { "오른쪽 급회전", "Sharp right" }, { "우회전", "Turn right" },
  { "오른쪽 방향", "Bear right" }, { "직진", "Straight on" }, { "물체 없음", "All clear" }, { "센서 대기 중", "No sensor data" },
  { "오일", "Oil" }, { "냉각수", "Coolant" }, { "주행가능", "Range" },
};
const char *tr(const char *ko) {
  if (g_en)
    for (u32 i = 0; i < sizeof kWords / sizeof kWords[0]; i++) {
      const char *a = kWords[i].ko, *b = ko;
      while (*a && *a == *b)
        a++, b++;
      if (*a == *b)
        return kWords[i].en;
    }
  return ko;
}
// v2.0.2 (issue #36): the units: metric, or US (mph, ft, mi, F, in; nexthud_units 1). Everything is kept and compared in metric, only what is
// written is changed. No division by a variable
alignas(8) bool g_us = false;
alignas(8) bool g_dateUs = false;  // the date as 12/30/2026 (nexthud_date_style 1)
int tqShown(int nm) { return g_us ? (nm * 7376 + (nm < 0 ? -5000 : 5000)) / 10000 : nm; }  // test39 (issue #36): lb-ft
const char *tqUnit() { return g_us ? "lb-ft" : "Nm"; }
int mphOf(int kmh) { return (kmh * 1000 + 804) / 1609; }
int speedNum(int kmh) { return g_us ? mphOf(kmh) : kmh; }
const char *speedUnit() { return g_us ? "mph" : "km/h"; }
struct alignas(8) UnitText { char s[24]; };
UnitText speedText(int kmh) {
  UnitText t;
  snprintf(t.s, sizeof t.s, "%d%s", speedNum(kmh), speedUnit());
  return t;
}
// a distance the US way: feet (by 10, from 200 on by 50) under 1000, else miles, a tenth under 10. The unit as the iPhone's: 4 ft, 1 mi
int usDist(int m, char *num, u32 cap) {
  const int ft = m * 3281 / 1000, r = ft < 200 ? (ft + 5) / 10 * 10 : (ft + 25) / 50 * 50;
  if (m < 100000 && r < 1000) {
    snprintf(num, cap, "%d", r);
    return 4;
  }
  const int t = m < 100000000 ? (m * 10 + 804) / 1609 : m / 161;
  if (t < 100)
    snprintf(num, cap, "%d.%d", t / 10, t % 10);
  else
    snprintf(num, cap, "%d", (t + 5) / 10);
  return 1;
}
UnitText distText(int m) {
  UnitText t;
  if (!g_us) {
    snprintf(t.s, sizeof t.s, "%dm", m);
    return t;
  }
  alignas(8) char n[16];
  const int u = usDist(m, n, sizeof n);
  snprintf(t.s, sizeof t.s, "%s%s", n, u == 4 ? "ft" : "mi");
  return t;
}
UnitText nearText(int cm) {  // the parking sensors'
  UnitText t;
  snprintf(t.s, sizeof t.s, g_us ? "%din" : "%dcm", g_us ? (cm * 100 + 127) / 254 : cm);
  return t;
}
// the notes of the install, the map and the options ("title|message", written by the scripts too): each known piece replaced, the longer
// ones first in the table
alignas(8) static const Word kNotes[] = {
  { "지도 업데이트 완료", "Map updated" }, { "지도 복사 완료", "Map copied" }, { "지도 복사 중", "Copying the map" }, { "USB를 빼지 마세요", "keep the USB in" },
  { "주변 차량 주행 표시 중단", "Vehicles while driving: off" }, { "주변 차량 주행 표시 끝", "Vehicles while driving: off" }, { "주변 차량 보기 켜짐", "Vehicles around: on" },
  { "주변 차량 보기 꺼짐", "Vehicles around: off" }, { "주변 차량 보기 중단", "Vehicles around: stopped" }, { "멈췄을 때만 보입니다", "shown only at a standstill" },
  { "카메라 신호 간격이 달라졌습니다", "the camera's pace changed" }, { "이하 · 시험 중", "and below · test" }, { "GPS 수신 대기 중", "waiting for GPS" },
  { "안심주행 안내음 꺼짐", "Voice without route: off" }, { "안심주행 안내음 켜짐", "Voice without route: on" }, { "안심주행 안내음", "Voice without route" },
  { "재시작하면 적용됩니다", "after a restart" }, { "다른 앱으로 적용됨: 그 앱에서 끄세요", "set by another app" }, { "이 차에서는 지원하지 않습니다", "not supported in this car" },
  { "준비하지 못했습니다 (그대로 유지)", "not ready (nothing changed)" }, { "완료: 순정 원본 백업은 남김", "Done, originals kept" }, { "이미 진행 중입니다", "already running" },
  { "다른 설치가 진행 중입니다", "another install is running" }, { "부팅 파일을 확인할 수 없음", "boot file not verified" }, { "재시작 준비 실패", "restart not prepared" },
  { "삭제하지 못함", "could not remove" }, { "(그대로 유지)", "(kept)" }, { "USB를 기다리는 중 (30초)", "waiting for the USB (30 s)" },
  { "USB에 패치 폴더가 없습니다", "no patch on the USB" }, { "USB에 서로 다른 패치", "different patches on USB:" }, { "버전 파일이 없는 패치", "patch without a version" },
  { "USB의 패치 파일이 빠짐", "patch files missing on USB" }, { "이전 버전이 없습니다", "no earlier version" }, { "저장 공간 부족", "not enough space" },
  { "기록을 확인하세요", "see the log" }, { "복사 실패", "copy failed" }, { "복사 중입니다", "copying" }, { "복사 중", "copying" }, { "재시작합니다", "restarting" },
  { "삭제 준비 중", "getting ready" }, { "요청 받음: 패치를 찾는 중", "looking for the patch" }, { "요청 받음", "request taken" },
  { "30초 뒤 삭제 (취소: USB 빼기)", "in 30 s (pull USB to cancel)" }, { "USB에 지도가 없습니다", "no map on the USB" }, { "최신 지도입니다", "The map is up to date" },
  { "지도 업데이트", "Map update" }, { "설치된 지도", "Installed map" }, { "삭제 실패", "not deleted" }, { "삭제 완료", "deleted" }, { "취소됨", "cancelled" },
  { "주행 기록", "Drive log" }, { "시작됨", "started" }, { "이전 버전으로", "Back to the earlier version" }, { "패치 삭제", "Remove the patch" }, { "USB 설치", "USB install" },
  { "찾음", "Found" }, { "실패", "Failed" }, { "완료", "Done" }, { "없음", "none" }, { "유지", "kept" }, { "지도", "Map" }, { "개", "" },
};
void trNote(const char *s, char *d, u32 cap) {
  u32 n = 0;
  while (*s && n + 1 < cap) {
    const char *to = nullptr;
    for (u32 i = 0; i < sizeof kNotes / sizeof kNotes[0] && g_en; i++) {
      const char *a = kNotes[i].ko, *b = s;
      while (*a && *a == *b)
        a++, b++;
      if (!*a) {
        to = kNotes[i].en, s = b;
        break;
      }
    }
    if (!to)
      d[n++] = *s++;
    else
      while (*to && n + 1 < cap)
        d[n++] = *to++;
  }
  d[n] = 0;
}
