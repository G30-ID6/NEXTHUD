#pragma once
// HUD chrome language: follows iDrive (CDS vehicle.language), as the menu texts do.
// ru / ko / otherwise English. Override: carplaymenu/nexthud_lang = ru|ko|en.
// Included from nexthud.h inside namespace nexthud.

enum {
  kLangKo = 0,
  kLangRu = 1,
  kLangEn = 2
};
alignas(8) int g_lang = kLangKo;
alignas(8) int g_langCds = -1;  // last vehicle.language number, -1 none

// CDS / MOST CurrentLanguage: 2 EN_UK, 3 EN_US, 12 Korean, 14 Russian (IDEmu CIC, CAFD LANGUAGE_MASTER values).
int langFromCds(int n) {
  if (n == 14)
    return kLangRu;
  if (n == 12)
    return kLangKo;
  if (n == 2 || n == 3)
    return kLangEn;
  return -1;  // unknown: keep Korean so a Korean car does not jump to English
}

int langFromWord(const char *s) {
  if (!s || !s[0])
    return -1;
  if (s[0] == 'r' && s[1] == 'u' && (!s[2] || s[2] == '\n' || s[2] == '\r'))
    return kLangRu;
  if (s[0] == 'k' && s[1] == 'o' && (!s[2] || s[2] == '\n' || s[2] == '\r'))
    return kLangKo;
  if (s[0] == 'e' && s[1] == 'n' && (!s[2] || s[2] == '\n' || s[2] == '\r'))
    return kLangEn;
  return -1;
}

const char *langWord(int lang) {
  return lang == kLangRu ? "ru" : lang == kLangEn ? "en" : "ko";
}

enum {
  TR_DAY0,
  TR_DAY1,
  TR_DAY2,
  TR_DAY3,
  TR_DAY4,
  TR_DAY5,
  TR_DAY6,  // Thu Fri Sat Sun Mon Tue Wed (1970-01-01)
  TR_DRIVE_TIME,
  TR_DRIVE_DIST,
  TR_GREET1,
  TR_GREET2,
  TR_GREET3,
  TR_GREET4,
  TR_GREET5,
  TR_GREET6,
  TR_GREET7,
  TR_GREET8,
  TR_ARRIVE,
  TR_ARRIVE_L,
  TR_ARRIVE_R,
  TR_NEXT_TURN,
  TR_NEXT_GUIDE,
  TR_REM,
  TR_EXIT,
  TR_LEFT,
  TR_DEST,
  TR_UTURN,
  TR_ROUND,
  TR_EXIT_ONLY,
  TR_GUIDE,
  TR_SHARP_L,
  TR_LEFT_TURN,
  TR_SLIGHT_L,
  TR_SHARP_R,
  TR_RIGHT_TURN,
  TR_SLIGHT_R,
  TR_STRAIGHT,
  TR_WARN_SECTION,
  TR_WARN_ZONE,
  TR_WARN_CAM,
  TR_WARN_ZONE_S,
  TR_WARN_CAM_S,
  TR_SPEED_NOW,
  TR_SPEED_AVG,
  TR_USB,
  TR_TEST_SIG,
  TR_TEST_GEAR,
  TR_GEAR_D,
  TR_GEAR_S,
  TR_GEAR_M,
  TR_GEAR_MP,
  TR_GEAR_MM,
  TR_TEST_DONE,
  TR_TEST_READY,
  TR_TEST_SAVE,
  TR_TEST_BRAKE,
  TR_LOG_NONE,
  TR_LOG_OK,
  TR_LOG_BUSY,
  TR_PDC_NONE,
  TR_PDC_WAIT,
  TR_N
};

// clang-format off
alignas(8) static const char *const kTr[3][TR_N] = {
  { // ko
    "목", "금", "토", "일", "월", "화", "수",
    "주행시간", "주행거리",
    "오늘도 행복한 하루!", "오늘도 좋은 하루 되세요!", "좋은 에너지를 가득 싣고 출발~", "오늘도 무사히, 멋지게!",
    "기분은 풀악셀, 운전은 안전하게!", "TODAY IS YOUR DAY!", "GOOD VIBES ONLY!", "오늘도 좋은 하루가 시작됩니다!",
    "도착", "왼쪽 도착", "오른쪽 도착",
    "다음 회전", "다음 안내",
    "남은 거리", "출구", "남음",
    "목적지", "유턴", "회전교차로", "출구", "안내",
    "왼쪽 급회전", "좌회전", "왼쪽 방향", "오른쪽 급회전", "우회전", "오른쪽 방향", "직진",
    "구간", "보호구역", "단속", "보호", "단속",
    "현재 속도", "평균",
    "USB 설치", "신호 시험", "기어 변속 시험",
    "D 로 바꾸세요", "S 로 바꾸세요", "M 으로 바꾸세요", "M 에서 + 한 번", "M 에서 - 한 번",
    "끝", "준비", "잠시 후 로그 저장", "브레이크를 밟고 정차한 채로",
    "USB 로그 없음 (NEXTHUD_LOG 폴더)", "저장됨 · USB 빼도 됩니다", "로그 저장 중 · USB 빼지 마세요",
    "물체 없음", "센서 대기 중",
  },
  { // ru
    "чт", "пт", "сб", "вс", "пн", "вт", "ср",
    "В пути", "Пробег",
    "Хорошего дня!", "Удачной дороги!", "Свежий старт!", "Спокойной дороги!",
    "Полный газ, но безопасно!", "TODAY IS YOUR DAY!", "GOOD VIBES ONLY!", "День только начинается!",
    "Прибытие", "Слева", "Справа",
    "Далее поворот", "Далее",
    "Осталось", "Съезд", "ост.",
    "Финиш", "Разворот", "Круговое", "Съезд", "Далее",
    "Круто налево", "Налево", "Левее", "Круто направо", "Направо", "Правее", "Прямо",
    "участок", "зона", "камера", "зона", "камера",
    "сейчас", "средняя",
    "USB", "Сигналы", "Проверка КПП",
    "Включите D", "Включите S", "Включите M", "В M нажмите +", "В M нажмите -",
    "Готово", "Пауза", "Скоро сохраним лог", "Держите тормоз, стойте",
    "Нет USB-лога (папка NEXTHUD_LOG)", "Сохранено · можно вынуть USB", "Пишем лог · не вынимайте USB",
    "Нет объектов", "Датчики…",
  },
  { // en
    "Thu", "Fri", "Sat", "Sun", "Mon", "Tue", "Wed",
    "Trip", "Driven",
    "Have a good day!", "Have a safe trip!", "Fresh start!", "Safe and sound!",
    "Full throttle, safe drive!", "TODAY IS YOUR DAY!", "GOOD VIBES ONLY!", "A good day begins!",
    "Arrive", "Arrive left", "Arrive right",
    "Next turn", "Next",
    "Left", "Exit", "left",
    "Destination", "U-turn", "Roundabout", "Exit", "Guide",
    "Sharp left", "Turn left", "Slight left", "Sharp right", "Turn right", "Slight right", "Straight",
    "section", "zone", "camera", "zone", "camera",
    "now", "avg",
    "USB install", "Signal test", "Gear test",
    "Shift to D", "Shift to S", "Shift to M", "In M press +", "In M press -",
    "Done", "Ready", "Saving the log shortly", "Hold the brake and stay stopped",
    "No USB log (NEXTHUD_LOG folder)", "Saved · you can unplug USB", "Saving log · do not unplug USB",
    "No object", "Sensors…",
  },
};
// clang-format on

const char *tr(int id) {
  int lang = g_lang;
  if (lang < 0 || lang > 2)
    lang = kLangKo;
  if (id < 0 || id >= TR_N)
    return "";
  return kTr[lang][id];
}

bool langIsRu() {
  return g_lang == kLangRu;
}

// nexthud_lang override, else CDS / persisted nexthud_hmi_lang, else Korean
void langRead(int cdsLang) {
  alignas(8) char b[8];
  int over = -1;
  for (int i = 0; i < 2 && over < 0; i++) {
    alignas(8) char p[128];
    snprintf(p, sizeof p, "%s/nexthud_lang", kCfgDirs[i]);
    if (readFile(p, b, sizeof b) > 0)
      over = langFromWord(b);
  }
  if (over >= 0) {
    g_lang = over;
    return;
  }
  if (cdsLang >= 0) {
    int m = langFromCds(cdsLang);
    if (m >= 0) {
      g_lang = m;
      g_langCds = cdsLang;
      return;
    }
    g_langCds = cdsLang;
  }
  for (int i = 0; i < 2; i++) {
    alignas(8) char p[128];
    snprintf(p, sizeof p, "%s/nexthud_hmi_lang", kCfgDirs[i]);
    if (readFile(p, b, sizeof b) > 0) {
      int m = langFromWord(b);
      if (m >= 0) {
        g_lang = m;
        return;
      }
    }
  }
}
