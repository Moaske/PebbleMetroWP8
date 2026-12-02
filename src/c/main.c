#include <pebble.h>

// ─── Screen & tile geometry ─────────────────────────────────────────────────
// Two platforms: Emery (Pebble Time 2, 200x228) and Basalt (Pebble Time /
// Time Steel, 144x168). Both are full-colour (2-bit/channel, 64 colours) —
// Basalt is purely a resolution difference, not a colour-depth one.
//
// Basalt row arithmetic (Emery is the same shape at 64/132/200):
//   Row 1: 95 (time)   + 3 (gap) + 46 (date)                          = 144
//   Row 2: 46 (slot A) + 3 (gap) + 95 (weather)                       = 144
//   Row 3: 46 (slot B) + 3 + 46 (slot C) + 3 + 46 (slot D)            = 144
//
// Slots A-D are the four user-configurable squares; each draws whichever
// ContentId s_slot[] holds for it, so they carry no fixed meaning.
#if defined(PBL_PLATFORM_EMERY)
  #define SCREEN_W        200
  #define SCREEN_H        228
  #define TILE_GAP        4
  #define TILE_SQ         64
  #define TILE_DBL        132
  #define TILE_ICON_SIZE  28
  #define ARROW_ICON_SIZE 24
  #define TILE_PAD_X      4
  #define TILE_PAD_Y      3

  #define TIME_Y_OFFSET   (-5)
  #define TIME_X_OFFSET   2
  #define LABEL_H         12
  #define ICON_Y_OFFSET   9
  #define VALUE_Y_OFFSET  40
  // Template 2 (two stacked value lines).
  // T2_LINE2_Y deliberately equals VALUE_Y_OFFSET so the bottom line sits at
  // exactly the same height as template 1's value line -- same font, so they
  // must line up across tiles.
  // T2_LINE1_Y is one icon-height above it: zero vertical gap between the two
  // icon rows, which the glyphs' own internal padding already separates.
  #define T2_ICON_SIZE    18
  #define T2_LINE2_Y      VALUE_Y_OFFSET
  #define T2_LINE1_Y      (T2_LINE2_Y - T2_ICON_SIZE)
  #define T2_LINE_H       (T2_ICON_SIZE + 4)
  #define T2_LABEL_W      23   // 18px icon + 5px clear space before the value
  #define T1_VAL_RIGHT_INSET 2  // pulls the value line in from the tile's right edge
  // Icon and text share a row box, and Pebble draws both from the box top.
  // The 18pt icon's ink therefore hangs ~4px below the 14pt text's (roughly
  // the point-size difference), so the icon is lifted rather than the text
  // pushed down -- the text line is already where it should be, level with
  // template 1's value.
  #define T2_ICON_Y_NUDGE (-4)

  // Wide-tile variants (music / calendar). Both put an icon in the TITLE row
  // rather than on a value line, which is what freed the two value lines to
  // sit on template 2's own Y positions. The icon reuses T2_LABEL_W as the
  // text indent so the title lines up with a dual tile's value column, and it
  // needs only half template 2's lift: it is level with the small title font,
  // not with a full-size value line.
  #define TITLE_ICON_NUDGE  (-2)
  // Calendar: title, a times line in the value font, then a two-line
  // description in the title font. CAL_DESC_LH is deliberately tighter than
  // the font's own leading -- at natural leading the fourth row does not fit,
  // which is why the two description lines are drawn separately rather than
  // left to Pebble's own word wrap.
  #define CAL_TIMES_Y       (LABEL_H + 2)
  // +16, not the +18 the mockup wanted: on the real display a descender on
  // the second line all but touched the tile's bottom edge. The times line
  // stays where it is, so the 2px comes out of the gap below it.
  #define CAL_DESC_Y        (CAL_TIMES_Y + 16)
  #define CAL_DESC_LH       13
  // Each line gets a slightly taller box than the line pitch so descenders
  // ('p', 'g') are not clipped; the last box ends level with the tile's own
  // bottom edge, inside the gap before the next row.
  #define CAL_DESC_BOX_H    (CAL_DESC_LH + 3)
  // The apparent temperature follows the current one in the smaller value
  // font. Pebble draws every string from its box top, so the smaller font has
  // to be pushed DOWN by the difference in ascent for the two baselines to
  // meet -- the mirror of T2_ICON_Y_NUDGE, which lifts a larger glyph for the
  // same reason.
  #define FEELS_Y_NUDGE     4

  // Claude usage: two value lines on template 2's own Y positions, each with a
  // thin gauge tucked above it.
  //
  // The gauge spans 90% of the TILE, not of the padded inner box, so it runs
  // slightly into the padding on both sides -- which is the point, it reads as
  // a rule across the tile. The width shares the tile's parity so that
  // centring lands on a whole pixel.
  #define CU_GAUGE_W        118    // 90% of TILE_DBL (132), rounded to even
  #define CU_GAUGE_H        3
  // Measured from the line's INK, not its draw position: s_font_sb starts
  // inking some rows below the y it is drawn at, so a gauge placed relative
  // to the y would float.
  //
  // That offset is 4 rows, NOT the 6 the desktop TTF measures at the same
  // nominal size -- checked on the real display, where the first version sat
  // directly on the tops of the digits. So 22 + 4 - 2 (gap) - 3 (height) = 21,
  // and likewise 40 -> 39. Anything else derived from the mockup's metrics
  // wants the same 2px correction.
  #define CU_GAUGE1_Y       21
  #define CU_GAUGE2_Y       39
  // Ink-flush alignment of the two value lines with the gauge above them.
  // Pebble draws a glyph at cursor + offset_left and advances by the glyph's
  // own advance, so a string's ink sits inside its box by the first glyph's
  // left bearing, and at the right by (advance - left - width) of the last.
  // Those are baked into the font resource, so they are constants here --
  // measured off resources/fonts/seguisb.ttf rendered exactly the way
  // tools/font/fontgen.py bakes it (set_pixel_sizes(0, 14), MONO target).
  #define CU_DIGIT_LSB      { 1, 1, 1, 1, 0, 1, 1, 0, 1, 1 }   // '0'..'9'
  #define CU_DIGIT_RSB      { 0, 1, 1, 1, 0, 1, 0, 1, 0, 0 }   // '0'..'9'
  #define CU_DASH_LSB       1    // the "--" placeholder

  #define WEATHER_LEFT_MARGIN    6
  #define WEATHER_TOP_OFFSET     14
  #define WEATHER_ICON_Y_SUB     3
  #define WEATHER_ICON_W         36
  #define WEATHER_ICON_H         38
  #define WEATHER_TX_OFFSET      40
  #define WEATHER_CUR_Y_OFFSET   4
  #define WEATHER_CUR_H          22
  #define WEATHER_HL_Y_OFFSET    26

  #define DATE_DAY_Y_OFFSET   6
  #define DATE_DAY_H          26
  #define DATE_DM_Y_OFFSET    30
  #define DATE_DM_H           24


#elif defined(PBL_PLATFORM_BASALT)
  #define SCREEN_W        144
  #define SCREEN_H        168
  #define TILE_GAP        3
  #define TILE_SQ         46
  #define TILE_DBL        95
  #define TILE_ICON_SIZE  20
  #define ARROW_ICON_SIZE 17
  #define TILE_PAD_X      3
  #define TILE_PAD_Y      2

  #define TIME_Y_OFFSET   (-4)
  #define TIME_X_OFFSET   1
  #define LABEL_H         9
  #define ICON_Y_OFFSET   7
  #define VALUE_Y_OFFSET  29
  #define T2_ICON_SIZE    13
  #define T2_LINE2_Y      VALUE_Y_OFFSET
  #define T2_LINE1_Y      (T2_LINE2_Y - T2_ICON_SIZE)
  #define T2_LINE_H       (T2_ICON_SIZE + 4)
  #define T2_LABEL_W      16   // 13px icon + 3px clear space before the value
  #define T1_VAL_RIGHT_INSET 2
  #define T2_ICON_Y_NUDGE (-3)   // 13pt icon vs 10pt text

  // See the Emery block for what these do. Basalt has 42px of inner height
  // for four rows against Emery's 58, so the description sits tighter: at
  // Emery's 13px pitch the second line overran the tile by 1px.
  #define TITLE_ICON_NUDGE  (-2)
  #define CAL_TIMES_Y       (LABEL_H + 1)
  // See the Emery block: half the lift, this display being that much smaller.
  #define CAL_DESC_Y        (CAL_TIMES_Y + 11)
  #define CAL_DESC_LH       9
  #define CAL_DESC_BOX_H    (CAL_DESC_LH + 3)
  // 4 here too, not 3: this follows the fonts' actual ascent difference
  // (15 against 11), which happens not to match the point-size difference the
  // way it does on Emery.
  #define FEELS_Y_NUDGE     4

  // See the Emery block. 85 is odd like TILE_DBL (95), so it still centres on
  // a whole pixel. The real ink offset here is 3, one less than the mockup's
  // 4: 16 + 3 - 2 - 2 = 15, 29 + 3 - 2 - 2 = 28.
  #define CU_GAUGE_W        85
  #define CU_GAUGE_H        2
  #define CU_GAUGE1_Y       15
  #define CU_GAUGE2_Y       28
  // See the Emery block. Same font at 10px, so the bearings differ: here it
  // is '7' that reaches the end of its advance and every other digit that
  // leaves a column.
  #define CU_DIGIT_LSB      { 0, 0, 0, 1, 0, 1, 1, 0, 0, 0 }   // '0'..'9'
  #define CU_DIGIT_RSB      { 1, 1, 1, 1, 1, 1, 1, 0, 1, 1 }   // '0'..'9'
  #define CU_DASH_LSB       1

  #define WEATHER_LEFT_MARGIN    4
  #define WEATHER_TOP_OFFSET     10
  #define WEATHER_ICON_Y_SUB     2
  #define WEATHER_ICON_W         26
  #define WEATHER_ICON_H         27
  #define WEATHER_TX_OFFSET      29
  #define WEATHER_CUR_Y_OFFSET   3
  #define WEATHER_CUR_H          16
  #define WEATHER_HL_Y_OFFSET    19

  #define DATE_DAY_Y_OFFSET   4
  #define DATE_DAY_H          19
  #define DATE_DM_Y_OFFSET    22
  #define DATE_DM_H           17

#endif

#define ROW1_Y          0
#define ROW2_Y          (ROW1_Y + TILE_SQ + TILE_GAP)
#define ROW3_Y          (ROW2_Y + TILE_SQ + TILE_GAP)
#define ROWS_BOTTOM     (ROW3_Y + TILE_SQ)

#define COL1_X          0
#define COL2_X          (COL1_X + TILE_SQ + TILE_GAP)
#define COL3_X          (COL2_X + TILE_SQ + TILE_GAP)

#define ARROW_CENTER_X  (SCREEN_W - 4 - ARROW_ICON_SIZE / 2)
#define ARROW_CENTER_Y  (ROWS_BOTTOM + (SCREEN_H - ROWS_BOTTOM) / 2)

// ─── AppMessage keys ──────────────────────────────────────────────────────────
// package.json's array-style "messageKeys" get their numeric IDs allocated by
// the build tool -- NOT sequential from 0 in declaration order. The build
// injects the real values as MESSAGE_KEY_<Name>, so alias those rather than
// hardcoding numbers that may not match.
#define KEY_ACCENT_R     MESSAGE_KEY_ACCENT_R
#define KEY_ACCENT_G     MESSAGE_KEY_ACCENT_G
#define KEY_ACCENT_B     MESSAGE_KEY_ACCENT_B
#define KEY_AQI          MESSAGE_KEY_AQI
#define KEY_WEATHER_CODE MESSAGE_KEY_WEATHER_CODE
#define KEY_TEMP_HIGH    MESSAGE_KEY_TEMP_HIGH
#define KEY_TEMP_LOW     MESSAGE_KEY_TEMP_LOW
#define KEY_TEMP_CURRENT MESSAGE_KEY_TEMP_CURRENT
#define KEY_SUNRISE_MIN  MESSAGE_KEY_SUNRISE_MIN
#define KEY_SUNSET_MIN   MESSAGE_KEY_SUNSET_MIN
#define KEY_UV_INDEX     MESSAGE_KEY_UV_INDEX
#define KEY_WIND_SPEED   MESSAGE_KEY_WIND_SPEED
#define KEY_WIND_DIR     MESSAGE_KEY_WIND_DIR
#define KEY_PRECIP_PROB  MESSAGE_KEY_PRECIP_PROB
#define KEY_TILE_A       MESSAGE_KEY_TILE_A
#define KEY_TILE_B       MESSAGE_KEY_TILE_B
#define KEY_TILE_C       MESSAGE_KEY_TILE_C
#define KEY_TILE_D       MESSAGE_KEY_TILE_D
#define KEY_WEEK_REF_DN  MESSAGE_KEY_WEEK_REF_DN  // offset-week start, days since 1970-01-01
#define KEY_WEEK_SRC     MESSAGE_KEY_WEEK_SRC     // 0 = start date, 1 = CSV table
#define KEY_WEEK_TABLE   MESSAGE_KEY_WEEK_TABLE   // packed school-year table
#define KEY_WIND_UNIT    MESSAGE_KEY_WIND_UNIT     // WindUnit below
#define KEY_OZONE        MESSAGE_KEY_OZONE          // ug/m3
#define KEY_THEME        MESSAGE_KEY_THEME
#define KEY_TEMP_UNIT    MESSAGE_KEY_TEMP_UNIT
#define KEY_DATE_ORDER   MESSAGE_KEY_DATE_ORDER
#define KEY_LOCATION     MESSAGE_KEY_LOCATION
#define KEY_PHONE_BATTERY  MESSAGE_KEY_PHONE_BATTERY
#define KEY_PHONE_CHARGING MESSAGE_KEY_PHONE_CHARGING
// Added with the plugin system. All of these arrive from a plugin source via
// PebbleKit JS rather than from the settings page.
#define KEY_FEELS_LIKE   MESSAGE_KEY_FEELS_LIKE     // apparent temperature, same unit as TEMP_CURRENT
#define KEY_IS_DAY       MESSAGE_KEY_IS_DAY         // 1 = daylight at the weather location
#define KEY_POLLEN_TIER  MESSAGE_KEY_POLLEN_TIER    // 0..3, see POLLEN_LABELS
#define KEY_POLLEN_OK    MESSAGE_KEY_POLLEN_OK      // 1 = in Europe and in season
#define KEY_MUSIC_TITLE  MESSAGE_KEY_MUSIC_TITLE
#define KEY_MUSIC_ARTIST MESSAGE_KEY_MUSIC_ARTIST
#define KEY_MUSIC_PLAYING MESSAGE_KEY_MUSIC_PLAYING
#define KEY_CAL_TIMES    MESSAGE_KEY_CAL_TIMES      // "09:00-10:30" or "All day"
#define KEY_CAL_TITLE    MESSAGE_KEY_CAL_TITLE
#define KEY_WIDE_SLOT    MESSAGE_KEY_WIDE_SLOT      // WideSlot below
#define KEY_TILE_AVAIL   MESSAGE_KEY_TILE_AVAIL     // AVAIL_* bitmask
// Claude usage. The percentages arrive as plain 0-100 ints; the reset times
// arrive already rendered as "DD/MM@HH", because the phone knows the user's
// timezone and the watch would otherwise have to be told it.
#define KEY_CU_SESSION       MESSAGE_KEY_CU_SESSION
#define KEY_CU_SESSION_RESET MESSAGE_KEY_CU_SESSION_RESET
#define KEY_CU_WEEKLY        MESSAGE_KEY_CU_WEEKLY
#define KEY_CU_WEEKLY_RESET  MESSAGE_KEY_CU_WEEKLY_RESET
// Non-empty means the phone cannot currently see the usage, and says why.
// Shown in place of the figures, which would otherwise sit there unchanged
// and read as "you have used nothing" rather than "I cannot tell".
#define KEY_CU_STATUS        MESSAGE_KEY_CU_STATUS
// KEY_WIND_BFT is deliberately NOT read here. The phone converts to Beaufort
// before sending, so the toggle reaches the watch as WIND_UNIT = WIND_UNIT_BFT
// alongside an already-converted WIND_SPEED. Reading the toggle as well would
// give two sources of truth for the same thing.

// ─── Persistent storage keys ─────────────────────────────────────────────────
#define PERSIST_ACCENT_R   100
#define PERSIST_ACCENT_G   101
#define PERSIST_ACCENT_B   102
#define PERSIST_THEME      103
#define PERSIST_TEMP_UNIT  104
#define PERSIST_DATE_ORDER 105
#define PERSIST_AQI          106
#define PERSIST_WMO_ICON     107
#define PERSIST_TEMP_HIGH    108
#define PERSIST_TEMP_LOW     109
#define PERSIST_TEMP_CURRENT 110
#define PERSIST_LOCATION     111
#define PERSIST_SUNRISE_MIN  112
#define PERSIST_SUNSET_MIN   113
#define PERSIST_UV_INDEX     114
#define PERSIST_WIND_SPEED   115
#define PERSIST_WIND_DIR     116
#define PERSIST_PRECIP_PROB  117
#define PERSIST_TILE_A       118
#define PERSIST_TILE_B       119
#define PERSIST_TILE_C       120
#define PERSIST_TILE_D       126
#define PERSIST_WEEK_REF_DN  122
#define PERSIST_HRM_LAST     123
#define PERSIST_WIND_UNIT    124
#define PERSIST_OZONE        125
#define PERSIST_HR_DAY       127   // start-of-day the average accumulator covers
#define PERSIST_HR_SUM       128
#define PERSIST_HR_COUNT     129
#define PERSIST_HR_SCANNED   130   // first minute not yet folded into the average
#define PERSIST_HR_REST      131
#define PERSIST_HR_REST_DAY  132   // the day s_hr_rest was last computed for
#define PERSIST_WEEK_SRC     133
#define PERSIST_WEEK_TABLE   134
#define PERSIST_FEELS_LIKE   135
#define PERSIST_IS_DAY       136
#define PERSIST_POLLEN_TIER  137
#define PERSIST_POLLEN_OK    138
#define PERSIST_WIDE_SLOT    139
#define PERSIST_TILE_AVAIL   140
// Usage IS persisted, unlike music and calendar. It is a slowly-moving figure
// whose last known value stays roughly true, so showing it beats an empty
// tile for the second or two before the phone answers on relaunch.
#define PERSIST_CU_SESSION       141
#define PERSIST_CU_SESSION_RESET 142
#define PERSIST_CU_WEEKLY        143
#define PERSIST_CU_WEEKLY_RESET  144
// Music and calendar are NOT persisted. Both go stale within minutes, and a
// watchface that reopened showing yesterday's meeting would be worse than one
// showing nothing until the phone speaks. TILE_AVAIL is persisted, though,
// because it is what tells those tiles apart from "no data yet".

#define FLIP_DURATION_MS   200
#define FLIP_DELAY_MS      1000
// Long enough for the first frame to be on screen before the heart-rate
// history scans run, short enough that a stale figure is never actually seen.
#define HR_PRIME_DELAY_MS  300

// ─── Globals ─────────────────────────────────────────────────────────────────
static Window *s_window;
static Layer  *s_canvas_layer;

// Every redraw request goes through here. s_canvas_layer is NULL between
// window_unload and the next window_load, and a timer or health event that
// fires in that gap would otherwise dereference a freed pointer.
static void mark_dirty(void);

static GColor  s_accent;
// Must match config.json's accent_color defaultValue, or a fresh install shows
// one colour until the user first opens settings. Indigo #5500FF, an exact
// Pebble-64 value, so GColorFromRGB() leaves it alone.
static uint8_t s_accent_r = 0x55, s_accent_g = 0x00, s_accent_b = 0xFF;

static bool s_theme_light = false;
// No longer a setting. The weather plugin's text shape is the only thing that
// knows which unit the user picked in the Pebble app, so the unit arrives WITH
// the figures and this just records which suffix to draw.
static bool s_temp_unit_fahrenheit = false;
static bool s_date_order_mdy = false;
// The numbering is wire format: it is what the phone sends and what
// PERSIST_WIND_UNIT holds, so existing entries keep their values and new ones
// are only appended. 0/1 kept the meaning the original bool had.
//
// The watch no longer converts anything -- the phone sends a figure already in
// the user's unit (or in Beaufort, if the toggle is on) and names the unit
// here. m/s and knots are new, and exist because the Pebble app offers them
// and the old three-way setting did not.
typedef enum {
  WIND_UNIT_KMH   = 0,
  WIND_UNIT_MPH   = 1,
  WIND_UNIT_BFT   = 2,
  WIND_UNIT_MS    = 3,
  WIND_UNIT_KNOTS = 4,
  WIND_UNIT_COUNT
} WindUnit;
static WindUnit s_wind_unit = WIND_UNIT_KMH;

// Which content the wide tile in row 2 draws. Wire format again: these are the
// values wide_slot_select sends and PERSIST_WIDE_SLOT holds.
typedef enum {
  WIDE_WEATHER  = 0,
  WIDE_MUSIC    = 1,
  WIDE_CALENDAR = 2,
  WIDE_CLAUDE   = 3,
  WIDE_COUNT
} WideSlot;
static WideSlot s_wide_slot = WIDE_WEATHER;

// Which plugin sources the phone actually found, so a tile can say "no plugin"
// instead of sitting on "--" forever. Must match the AVAIL_* values in
// index.js.
#define AVAIL_WEATHER 1
#define AVAIL_AIR     2
#define AVAIL_POLLEN  4
#define AVAIL_MUSIC   8
#define AVAIL_CAL     16
#define AVAIL_CLAUDE  32
static int s_tile_avail = 0;

// Temperatures arrive in the user's own unit, so there is no value that is
// safely "no reading" -- 0 is a real temperature in both C and F. -999 is
// outside any of them and keeps these ordinary ints.
#define TEMP_UNKNOWN (-999)

static int  s_aqi          = 0;
static int  s_wmo_icon     = 0;
static int  s_temp_high    = TEMP_UNKNOWN;
static int  s_temp_low     = TEMP_UNKNOWN;
static int  s_temp_current = TEMP_UNKNOWN;
static int  s_sunrise_min  = -1;   // minutes since local midnight, -1 = unknown
static int  s_sunset_min   = -1;
static int  s_uv_index_x10 = -1;   // UV * 10, keeps one decimal without floats
static int  s_wind_speed   = -1;   // km/h
static int  s_wind_dir     = -1;   // degrees
static int  s_precip_prob  = -1;   // % chance, coming hour
static int  s_ozone        = -1;   // ug/m3
static long s_week_ref_dn  = -1;   // offset-week start date, -1 = not configured
static bool s_week_use_csv = false;  // false = offset from start date, true = CSV table
// The system samples heart rate only every few minutes, so a peek very often
// returns 0 simply because no fresh reading exists -- that is normal, not an
// error. Cache the last good value (persisted) so the tile keeps showing the
// most recent real measurement instead of blinking to "--" between samples.
static int  s_hrm_last     = -1;
// Today's average and the overnight resting rate; see the heart-rate section
// below for how each is derived.
static int32_t s_hr_sum     = 0;
static int32_t s_hr_count   = 0;
static time_t  s_hr_day     = 0;   // start-of-day the accumulator belongs to
static time_t  s_hr_scanned = 0;   // first minute not yet folded into the sum
static int     s_hr_rest    = -1;  // resting BPM, -1 = never had enough data
static time_t  s_hr_rest_day = 0;  // day s_hr_rest covers; 0 = never computed
static char s_location[32] = "";
static int  s_phone_battery = -1;
static bool s_phone_charging = false;

// Already in the user's unit, like s_temp_current.
static int  s_feels_like = TEMP_UNKNOWN;
// -1 unknown, 0 night, 1 day. The provider knows this for the weather's own
// location, which is better than deriving it from sunrise/sunset in the
// PHONE's timezone -- see is_night_now().
static int  s_is_day = -1;
static int  s_pollen_tier = -1;     // 0..3, -1 = no figure
static bool s_pollen_ok   = false;  // in Europe and in season

// Volatile by design; see the persist-key block above.
static char s_music_title[48]  = "";
static char s_music_artist[48] = "";
static bool s_music_playing    = false;
static char s_cal_times[20] = "";
static char s_cal_title[64] = "";

// Claude usage: percentages 0-100, -1 when nothing has arrived yet.
static int  s_cu_session = -1;
static int  s_cu_weekly  = -1;
static char s_cu_session_reset[12] = "";   // "DD/MM@HH"
static char s_cu_weekly_reset[12]  = "";
// Deliberately NOT persisted: on relaunch the phone re-subscribes and says
// again whether it can see the usage, and a banner restored from the last
// run would be a guess about the present.
static char s_cu_status[28] = "";

// Set once at startup: true when the Health permission was refused, so the
// health tiles can say "n/a" rather than showing a plausible-looking zero.
static bool s_health_denied = false;

static int  s_steps   = 0;
static int  s_sleep_h = 0;
static int  s_sleep_m = 0;

typedef enum {
  TILE_TIME = 0, TILE_DATE, TILE_SLOT_A, TILE_WEATHER,
  TILE_SLOT_B, TILE_SLOT_C, TILE_SLOT_D, TILE_COUNT
} TileId;

static bool      s_tile_flipping[TILE_COUNT];
static int       s_flip_phase[TILE_COUNT];
static AppTimer *s_flip_timer[TILE_COUNT];
static AppTimer *s_flip_delay_timer;
static AppTimer *s_hr_prime_timer;

// ─── Weather icons ───────────────────────────────────────────────────────────
static const char *WEATHER_ICONS[] = {
  "a","b","c","d","e","f","g","h","i","j","k","l","m",
};
#define WEATHER_ICON_NIGHT_CLEAR         "n"
#define WEATHER_ICON_NIGHT_PARTLY_CLOUDY "o"

static bool is_night_now(void) {
  // The provider's own answer wins when we have it: it is evaluated at the
  // weather's location, whereas the fallback below compares local clock time
  // on the WATCH against sunrise/sunset there. Those agree at home and drift
  // apart the moment the two are in different timezones.
  if (s_is_day >= 0) return s_is_day == 0;
  if (s_sunrise_min < 0 || s_sunset_min < 0) return false;
  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  int now_min = t->tm_hour * 60 + t->tm_min;
  if (s_sunrise_min < s_sunset_min) {
    return (now_min < s_sunrise_min) || (now_min >= s_sunset_min);
  }
  // Degenerate ordering (polar latitudes): treat the gap as night.
  return (now_min >= s_sunset_min) && (now_min < s_sunrise_min);
}

static const char *weather_icon_for(int idx) {
  if (idx < 0 || idx >= (int)(sizeof(WEATHER_ICONS)/sizeof(WEATHER_ICONS[0]))) idx = 0;
  if (is_night_now()) {
    if (idx == 0) return WEATHER_ICON_NIGHT_CLEAR;
    if (idx == 1) return WEATHER_ICON_NIGHT_PARTLY_CLOUDY;
  }
  return WEATHER_ICONS[idx];
}

// ─── Icon glyphs (MetroIcons.ttf) ────────────────────────────────────────────
// One MDI font replaces every icon bitmap. Colour is free (glyphs follow
// graphics_context_set_text_color, so no _DARK asset pairs) and sizing is
// free (a font resource bakes at whatever size its name declares, whereas
// graphics_draw_bitmap_in_rect clips rather than scales).
#define ICON_STEPS      "0"
#define ICON_SLEEP      "1"
#define ICON_AQI        "2"
#define ICON_WATCH      "3"
#define ICON_PHONE      "4"
#define ICON_HEART      "5"
#define ICON_CALORIES   "6"
#define ICON_UV         "7"
#define ICON_WIND       "8"
#define ICON_WIND_DIR   "9"
#define ICON_PRECIP     ":"   // umbrella open  - rain expected
#define ICON_PRECIP_DRY ">"   // umbrella closed - no rain expected
#define ICON_SUNSET     "?"
#define ICON_SUNRISE    "@"
#define ICON_WEEK_ISO   ";"
#define ICON_WEEK_EDU   "<"
#define ICON_ARROW      "="
#define ICON_UV_ALERT   "Y"   // sun with alert - high UV
#define ICON_ALERT      "Z"   // octagram - poor air quality / high ozone
#define ICON_SMOG       "p"
#define ICON_HAND_HEART "q"   // resting heart rate (mdi hand-heart)
#define ICON_POLLEN     "r"   // mdi flower-pollen
#define ICON_MUSIC      "s"   // mdi music
#define ICON_ASTERISK   "t"   // mdi asterisk
// Same glyph as ICON_WEEK_ISO -- mdi calendar was already in the font for the
// week tile. Named separately so the two uses can be told apart at the call
// site, and so one can be repointed later without disturbing the other.
#define ICON_CALENDAR   ";"

static const char *MOON_ICONS[] = { "A","B","C","D","E","F","G","H" };

// ─── Date tile localization ──────────────────────────────────────────────────
typedef struct {
  const char *lang_prefix;
  const char *weekdays[7];
} LocaleWeekdays;

static const LocaleWeekdays WEEKDAY_TABLE[] = {
  { "en", { "SUN","MON","TUE","WED","THU","FRI","SAT" } },
  { "fr", { "DIM","LUN","MAR","MER","JEU","VEN","SAM" } },
  { "de", { "SO","MO","DI","MI","DO","FR","SA" } },
  { "es", { "DOM","LUN","MAR","MIE","JUE","VIE","SAB" } },
  { "it", { "DOM","LUN","MAR","MER","GIO","VEN","SAB" } },
  { "nl", { "ZO","MA","DI","WO","DO","VR","ZA" } },
  { "pt", { "DOM","SEG","TER","QUA","QUI","SEX","SAB" } },
};
#define WEEKDAY_TABLE_COUNT (sizeof(WEEKDAY_TABLE)/sizeof(WEEKDAY_TABLE[0]))

static const char *const *locale_weekdays(void) {
  const char *locale = i18n_get_system_locale();
  for (size_t i = 0; i < WEEKDAY_TABLE_COUNT; i++) {
    size_t n = strlen(WEEKDAY_TABLE[i].lang_prefix);
    if (strncmp(locale, WEEKDAY_TABLE[i].lang_prefix, n) == 0) {
      return WEEKDAY_TABLE[i].weekdays;
    }
  }
  return WEEKDAY_TABLE[0].weekdays;
}

// ─── Configurable tile content ───────────────────────────────────────────────
// The numeric values are persisted and are also the values the Clay selects
// send, so existing entries must keep their IDs -- new content types are only
// ever APPENDED. CONTENT_HR_AVG keeps slot 5, which used to be the last-sample
// heart rate tile: anyone who had that selected now gets today's average,
// which is the intended upgrade rather than a silent reset to AQI.
typedef enum {
  CONTENT_AQI = 0,
  CONTENT_STEPS,
  CONTENT_SLEEP,
  CONTENT_MOONPHASE,
  CONTENT_RAIN,
  CONTENT_HR_AVG,      // 5  (was the last-sample HRM tile)
  CONTENT_CALORIES,
  CONTENT_WEEKNR,
  CONTENT_SUNSET,
  CONTENT_WIND,
  CONTENT_UV,
  CONTENT_UV_SMOG,
  CONTENT_BATTERY,
  CONTENT_HR_REST,     // 13
  CONTENT_HR_DUAL,     // 14 - current sample over resting
  CONTENT_WEATHER_SM,  // 15 - condition icon, current temp, feels-like
  CONTENT_POLLEN,      // 16
  CONTENT_COUNT
} ContentId;

// Pollen tiers as the OpenMeteo plugin defines them (0..3). These are the
// plugin's own SHORT forms -- the long ones ("Very High") overrun a square
// tile's value line.
static const char *POLLEN_LABELS[] = { "Low", "Mod", "High", "V high" };

static ContentId s_slot[4] = { CONTENT_AQI, CONTENT_STEPS, CONTENT_SLEEP, CONTENT_BATTERY };

// ─── Moon phase ──────────────────────────────────────────────────────────────
// Computed on-watch. Open-Meteo's `daily=moon_phase` only appears in a
// user-filed GitHub issue, not their official parameter docs, so relying on
// it would build on an unverified field. The phase is deterministic anyway,
// changes once a day, and a local calculation keeps working offline.
// Reference new moon 2000-01-06 18:14 UTC; synodic month 29.530588853 d.
// Integer maths throughout: (elapsed * 8) peaks near 2.0e7, inside int32.
#define MOON_REF_EPOCH   947182440L
#define MOON_SYNODIC_SEC 2551443L

// Half-width of the window in which one of the four PRINCIPAL phases (new,
// first quarter, full, last quarter) is reported. Those are astronomical
// instants, not periods -- an equal 8-way split gave each of them a 3.7-day
// window, so "New Moon" stayed on screen for nearly two days after the moon
// had visibly become a waxing crescent. Half a day either side matches what
// almanacs and other watchfaces show.
//
// Note this is NOT a geolocation issue: the moon is ~384,000 km away, so
// parallax across the whole Earth shifts the apparent phase by under 0.3% of
// a cycle (~2 hours). The phase NAME is the same worldwide; only the
// crescent's visual tilt changes with latitude.
#define MOON_PRINCIPAL_WINDOW_SEC 43200L   // 0.5 day

static int moon_phase_index(void) {
  long e = (long)time(NULL) - MOON_REF_EPOCH;
  e %= MOON_SYNODIC_SEC;
  if (e < 0) e += MOON_SYNODIC_SEC;

  const long W = MOON_PRINCIPAL_WINDOW_SEC;
  const long Q = MOON_SYNODIC_SEC / 4;

  if (e < W || e >= MOON_SYNODIC_SEC - W) return 0;  // New Moon
  if (e < Q - W)                          return 1;  // Waxing crescent
  if (e <= Q + W)                         return 2;  // First quarter
  if (e < 2 * Q - W)                      return 3;  // Waxing gibbous
  if (e <= 2 * Q + W)                     return 4;  // Full Moon
  if (e < 3 * Q - W)                      return 5;  // Waning gibbous
  if (e <= 3 * Q + W)                     return 6;  // Last quarter
  return 7;                                          // Waning crescent
}

static const char *MOON_NAMES[] = {
  "New Moon","Waxing Cres","First Qtr","Waxing Gib",
  "Full Moon","Waning Gib","Last Qtr","Waning Cres",
};

// ─── Alert thresholds ────────────────────────────────────────────────────────
// Each governs only which icon a tile shows, never the value it prints.
#define UV_ALERT_THRESHOLD     5    // UV index at/above which the sun icon gains an alert
#define OZONE_ALERT_THRESHOLD  100  // ug/m3
#define AQI_ALERT_THRESHOLD    60   // European AQI 60+ is "Poor" or worse
// The windsock cut-in used to be a plain "30 km/h", which stopped meaning
// anything once the figure can arrive in five different units: 30 mph is a
// gale, and Beaufort never reaches 30 at all, so the sock would never appear.
// One threshold per unit, all the same wind: 30 km/h is ~19 mph, ~8.3 m/s,
// ~16 knots, force 5.
static bool wind_is_strong(int speed) {
  if (speed < 0) return false;
  switch (s_wind_unit) {
    case WIND_UNIT_MPH:   return speed >= 19;
    case WIND_UNIT_BFT:   return speed >= 5;
    case WIND_UNIT_MS:    return speed >= 8;
    case WIND_UNIT_KNOTS: return speed >= 16;
    default:              return speed >= 30;
  }
}

// ─── UV classification (WHO bands) ───────────────────────────────────────────
// Shared by both UV tiles so their icon rule can't drift apart.
static const char *uv_alert_icon(void) {
  if (s_uv_index_x10 < 0) return ICON_UV;
  return (s_uv_index_x10 / 10 >= UV_ALERT_THRESHOLD) ? ICON_UV_ALERT : ICON_UV;
}

static const char *uv_classification(int uv_x10) {
  int uv = uv_x10 / 10;
  if (uv <= 2)  return "Low";
  if (uv <= 5)  return "Moderate";
  if (uv <= 7)  return "High";
  if (uv <= 10) return "Very High";
  return "Extreme";
}

// ─── Week numbers ────────────────────────────────────────────────────────────
// days_from_civil: days since 1970-01-01 for a proleptic-Gregorian y/m/d.
// Pure integer arithmetic -- avoids depending on mktime(), whose behaviour on
// Pebble's cut-down libc is not something worth betting on.
static long days_from_civil(int y, int m, int d) {
  y -= (m <= 2);
  long era = (y >= 0 ? y : y - 399) / 400;
  long yoe = y - era * 400;                                   // 0..399
  long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;  // 0..365
  long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;           // 0..146096
  return era * 146097 + doe - 719468;
}

static bool is_leap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
static int  days_in_year(int y) { return is_leap(y) ? 366 : 365; }

// ISO-8601 week number, generalised so the week can start on Sunday too.
// ISO weeks start on Monday, full stop -- so every caller passes 1 and there
// is no setting for it any more. The wstart parameter is kept only because the
// arithmetic reads more clearly with the start day named than with the 1s
// folded into it.
static int week_number(const struct tm *t, int wstart) {
  int year    = t->tm_year + 1900;
  int ordinal = t->tm_yday + 1;                       // 1-based day of year
  int wd      = ((t->tm_wday - wstart) + 7) % 7 + 1;  // 1..7, start day == 1
  int week    = (ordinal - wd + 10) / 7;

  if (week < 1) {
    // Falls in the final week of the previous year.
    week = (ordinal + days_in_year(year - 1) - wd + 10) / 7;
  } else if (week > 52) {
    // Only a real week 53 if enough of it lands in this year.
    if ((days_in_year(year) - ordinal) < (4 - wd)) week = 1;
  }
  return week;
}

// Weekday of a day-number. 1970-01-01 was a Thursday (tm_wday == 4).
static int weekday_of_daynum(long dn) {
  int wd = (int)((dn + 4) % 7);
  return wd < 0 ? wd + 7 : wd;
}

// Offset week: 0 for the week containing the configured start date, counting
// up and wrapping after 52 (so 0..52 inclusive = 53 distinct values).
// Returns -1 when no start date has been configured yet.
static int offset_week_number(const struct tm *t, int wstart, long ref_dn) {
  if (ref_dn < 0) return -1;

  long today_dn    = days_from_civil(t->tm_year + 1900, t->tm_mon + 1, t->tm_mday);
  int  today_wd    = ((t->tm_wday - wstart) + 7) % 7;
  long today_start = today_dn - today_wd;

  int  ref_wd      = ((weekday_of_daynum(ref_dn) - wstart) + 7) % 7;
  long ref_start   = ref_dn - ref_wd;

  long weeks = (today_start - ref_start) / 7;
  weeks %= 53;
  if (weeks < 0) weeks += 53;
  return (int)weeks;
}

// ─── School-year table (from the phone's CSV) ────────────────────────────────
// The phone parses the CSV and sends the WHOLE year, not just this week, so
// the tile keeps working with the phone off or out of range -- and rolls over
// correctly at midnight on its own. Layout, built in index.js:
//
//   byte 0        format version
//   then per ISO week 1..53, 3 bytes indexed by (week - 1):
//     +0  period number
//     +1  edu week code: 0 = blank, 1 = "V", 2 = "00", n >= 3 = decimal n-3
//     +2  first character of the Info column, ASCII; 0 = none
//
// "V" and "00" get their own codes because both have to come back exactly as
// the author typed them -- "00" is not "0", and V marks a holiday week.
#define WEEK_TABLE_WEEKS   53
#define WEEK_TABLE_STRIDE  3
#define WEEK_TABLE_VERSION 1
#define WEEK_TABLE_BYTES   (1 + WEEK_TABLE_WEEKS * WEEK_TABLE_STRIDE)   // 160

static uint8_t s_week_table[WEEK_TABLE_BYTES];
static int     s_week_table_len = 0;   // 0 = nothing received yet

// Formats one ISO week as e.g. "1:10T". Returns false when there is no table
// or no row for that week, so the caller can fall back.
static bool week_table_label(int iso, char *out, size_t sz) {
  if (s_week_table_len != WEEK_TABLE_BYTES) return false;
  if (s_week_table[0] != WEEK_TABLE_VERSION) return false;
  if (iso < 1 || iso > WEEK_TABLE_WEEKS) return false;

  const uint8_t *e = s_week_table + 1 + (iso - 1) * WEEK_TABLE_STRIDE;
  uint8_t period = e[0], code = e[1], info = e[2];
  if (period == 0 && code == 0 && info == 0) return false;   // week not listed

  char edu[8];
  if (code == 0)      edu[0] = '\0';
  else if (code == 1) { edu[0] = 'V'; edu[1] = '\0'; }
  else if (code == 2) { edu[0] = '0'; edu[1] = '0'; edu[2] = '\0'; }
  else                snprintf(edu, sizeof(edu), "%d", (int)code - 3);

  // The separator is narrow on purpose -- it costs width the value line does
  // not have. A hyphen leaves the widest string ("3-10T") at 35px of the 37px
  // available on Emery, 25px of 27px on Basalt.
  if (info) snprintf(out, sz, "%d-%s%c", (int)period, edu, (char)info);
  else      snprintf(out, sz, "%d-%s",   (int)period, edu);
  return true;
}

// ─── Sunrise/sunset formatting ───────────────────────────────────────────────
static void format_hhmm(int minutes, char *buf, size_t sz) {
  if (minutes < 0) { snprintf(buf, sz, "--:--"); return; }
  int h = minutes / 60, m = minutes % 60;
  if (clock_is_24h_style()) {
    snprintf(buf, sz, "%02d:%02d", h, m);
  } else {
    int h12 = h % 12; if (h12 == 0) h12 = 12;
    snprintf(buf, sz, "%d:%02d", h12, m);
  }
}

// ─── Tile rects ──────────────────────────────────────────────────────────────
static GRect tile_rect(TileId id) {
  switch (id) {
    case TILE_TIME:    return GRect(COL1_X, ROW1_Y, TILE_DBL, TILE_SQ);
    case TILE_DATE:    return GRect(COL3_X, ROW1_Y, TILE_SQ,  TILE_SQ);
    case TILE_SLOT_A:  return GRect(COL1_X, ROW2_Y, TILE_SQ,  TILE_SQ);
    case TILE_WEATHER: return GRect(COL2_X, ROW2_Y, TILE_DBL, TILE_SQ);
    case TILE_SLOT_B:  return GRect(COL1_X, ROW3_Y, TILE_SQ,  TILE_SQ);
    case TILE_SLOT_C:  return GRect(COL2_X, ROW3_Y, TILE_SQ,  TILE_SQ);
    case TILE_SLOT_D:  return GRect(COL3_X, ROW3_Y, TILE_SQ,  TILE_SQ);
    default:           return GRect(0, 0, 0, 0);
  }
}

// ─── HealthService ───────────────────────────────────────────────────────────
static void update_steps_data(void) {
  time_t start = time_start_of_today(), end = time(NULL);
  if (health_service_metric_accessible(HealthMetricStepCount, start, end)
        & HealthServiceAccessibilityMaskAvailable) {
    s_steps = (int)health_service_sum_today(HealthMetricStepCount);
  }
}

// Same-day running total that resets at midnight, matching how the built-in
// Pebble Health app reports sleep (and naturally folding in a nap).
static void update_sleep_data(void) {
  time_t start = time_start_of_today(), end = time(NULL);
  if (health_service_metric_accessible(HealthMetricSleepSeconds, start, end)
        & HealthServiceAccessibilityMaskAvailable) {
    int total = (int)health_service_sum_today(HealthMetricSleepSeconds);
    s_sleep_h = total / SECONDS_PER_HOUR;
    s_sleep_m = (total % SECONDS_PER_HOUR) / SECONDS_PER_MINUTE;
  }
}

// Peek the most recent heart rate the system already recorded. This never
// powers up the sensor for a fresh reading. A 0 result just means no sample
// has landed recently, so the cached last-good value is kept rather than
// overwritten -- that is what stops the tile flickering to "--".
static void update_hrm_data(void) {
#if defined(PBL_PLATFORM_EMERY)
  time_t now = time(NULL);
  if (health_service_metric_accessible(HealthMetricHeartRateBPM, now, now)
        & HealthServiceAccessibilityMaskAvailable) {
    HealthValue bpm = health_service_peek_current_value(HealthMetricHeartRateBPM);
    if (bpm > 0) {
      s_hrm_last = (int)bpm;
      persist_write_int(PERSIST_HRM_LAST, s_hrm_last);
    }
  }
#endif
}

// ─── Average and resting heart rate ──────────────────────────────────────────
// Both mirror what the Pebble companion app shows, so the tiles and the phone
// agree. The app is open source (coredevices/mobileapp, libpebble3), and both
// figures there are derived from the same per-minute history the watch itself
// records -- which health_service_get_minute_history() hands us directly, so
// no phone round-trip is involved.
//
// Emery only: Basalt has no optical sensor, and HealthMinuteData.heart_rate_bpm
// is simply always zero there.
#if defined(PBL_PLATFORM_EMERY)

// Records fetched per health_service_get_minute_history() call. A whole day is
// 1440 minutes; pulling them in chunks keeps the buffer off the heap (~12
// bytes per record) instead of allocating 17 KB in one go.
#define HR_MINUTE_CHUNK 60

// One shared scratch buffer rather than a local in each scanner.
// sizeof(HealthMinuteData) is 12, so HR_MINUTE_CHUNK records is 720 bytes --
// on Emery's 4 KB app stack that is nearly a fifth of it, and the resting
// scan's copy would land there while the firmware's own
// health_service_activities_iterate() frames are still below it, since
// rest_hr_scan_range() runs from inside its callback.
//
// Safe to share: every caller runs on the app event loop, one at a time, and
// no path has update_hr_average() and rest_hr_scan_range() live together.
static HealthMinuteData s_hr_rec[HR_MINUTE_CHUNK];

// From libpebble3 Health.kt / HealthConstants.kt.
#define REST_HR_MIN_READINGS    10   // fewer qualifying minutes -> no figure
#define REST_HR_LOWEST_MINUTES  5    // average of the N lowest
#define SLEEP_WINDOW_BEFORE_SEC (6  * SECONDS_PER_HOUR)   // 6 PM yesterday
#define SLEEP_WINDOW_AFTER_SEC  (14 * SECONDS_PER_HOUR)   // 2 PM today

// ── Average ──
// The companion app's query is:
//   SELECT AVG(heartRate) FROM health_data
//    WHERE timestamp >= dayStart AND timestamp < dayEnd AND heartRate > 0
// -- the plain mean of every non-zero per-minute reading recorded today.
//
// Re-reading all 1440 minutes on every health event would be far too costly
// for a watchface, so the sum and count accumulate incrementally: each pass
// reads only the minutes since the last one stopped. Both persist, so a
// restart part-way through the day resumes rather than throwing away the
// morning's readings.
static void update_hr_average(void) {
  time_t day = time_start_of_today();
  if (day != s_hr_day) {           // new day, or first run: start clean
    s_hr_day = day; s_hr_sum = 0; s_hr_count = 0; s_hr_scanned = day;
  }

  time_t now = time(NULL);
  // Minute history gains at most one record per minute, so a second pass
  // inside the same minute can only re-read flash to find nothing. Raising
  // your wrist repeatedly is exactly that case.
  if (now - s_hr_scanned < SECONDS_PER_MINUTE) return;

  time_t before = s_hr_scanned;

  // Bounded so a long gap (watch off the wrist, app reinstalled) can't spin
  // here indefinitely. 32 chunks covers more than a full day.
  for (int pass = 0; pass < 32 && s_hr_scanned < now; pass++) {
    time_t from = s_hr_scanned, to = now;
    uint32_t n = health_service_get_minute_history(s_hr_rec, HR_MINUTE_CHUNK, &from, &to);
    // Zero records, or a window that didn't advance, means there is nothing
    // further recorded yet -- including the current, still-incomplete minute.
    if (n == 0 || to <= s_hr_scanned) break;
    for (uint32_t i = 0; i < n; i++) {
      if (!s_hr_rec[i].is_invalid && s_hr_rec[i].heart_rate_bpm > 0) {
        s_hr_sum += s_hr_rec[i].heart_rate_bpm;
        s_hr_count++;
      }
    }
    s_hr_scanned = to;
  }

  if (s_hr_scanned != before) {    // only touch flash when something moved
    persist_write_int(PERSIST_HR_DAY,     (int32_t)s_hr_day);
    persist_write_int(PERSIST_HR_SUM,     s_hr_sum);
    persist_write_int(PERSIST_HR_COUNT,   s_hr_count);
    persist_write_int(PERSIST_HR_SCANNED, (int32_t)s_hr_scanned);
  }
}

static int hr_average(void) {
  if (s_hr_count <= 0) return -1;
  return (int)((s_hr_sum + s_hr_count / 2) / s_hr_count);   // round half up
}

// ── Resting ──
// Keeps only the N lowest readings seen plus a running total, so the whole
// scan needs a handful of ints rather than a list of every sleeping minute.
typedef struct {
  int lowest[REST_HR_LOWEST_MINUTES];   // ascending
  int n;                                // entries used in lowest[]
  int total;                            // every qualifying reading seen
} RestHrAccum;

static void rest_hr_add(RestHrAccum *a, int bpm) {
  a->total++;
  int i;
  if (a->n < REST_HR_LOWEST_MINUTES) {
    i = a->n++;
  } else {
    if (bpm >= a->lowest[REST_HR_LOWEST_MINUTES - 1]) return;
    i = REST_HR_LOWEST_MINUTES - 1;
  }
  for (; i > 0 && a->lowest[i - 1] > bpm; i--) a->lowest[i] = a->lowest[i - 1];
  a->lowest[i] = bpm;
}

static void rest_hr_scan_range(RestHrAccum *a, time_t from, time_t to) {
  for (int pass = 0; pass < 24 && from < to; pass++) {   // 24 h max per interval
    time_t s = from, e = to;
    uint32_t n = health_service_get_minute_history(s_hr_rec, HR_MINUTE_CHUNK, &s, &e);
    if (n == 0 || e <= from) break;
    for (uint32_t i = 0; i < n; i++) {
      if (!s_hr_rec[i].is_invalid && s_hr_rec[i].heart_rate_bpm > 0) {
        rest_hr_add(a, s_hr_rec[i].heart_rate_bpm);
      }
    }
    from = e;
  }
}

// HealthActivitySleep is the light-sleep CONTAINER; HealthActivityRestfulSleep
// marks the deep stretches nested inside it. Iterating the container alone is
// what the companion app's `filterNot { it.isDeep }` amounts to, and it avoids
// counting the deep minutes twice.
static bool sleep_interval_cb(HealthActivity activity, time_t time_start,
                              time_t time_end, void *context) {
  if (activity == HealthActivitySleep) {
    rest_hr_scan_range((RestHrAccum *)context, time_start, time_end);
  }
  return true;   // keep iterating
}

// Average of the REST_HR_LOWEST_MINUTES lowest readings taken during last
// night's sleep. Below REST_HR_MIN_READINGS qualifying minutes the companion
// app returns nothing rather than a figure drawn from too little data; here
// that means the previously computed value simply stays on screen.
//
// `force` must be true only when the underlying sleep data may have changed
// (a HealthEventSleepUpdate). Otherwise the cached figure for today is reused:
// this scan walks last night's sleep minute by minute out of the health
// database, which is far too expensive to repeat on every launch -- and a
// watchface is relaunched every single time the user comes back to it from
// another app.
static void update_hr_resting(bool force) {
  time_t day = time_start_of_today();
  // Guard on the day we last ATTEMPTED, not on having a value. A night with
  // too few readings to average legitimately produces nothing -- and if that
  // only armed the guard on success, the whole flash scan would repeat on
  // every relaunch for the rest of the day. A watchface is relaunched every
  // time the user returns to it from another app, so that is not rare.
  // Nothing is lost by skipping: HealthEventSleepUpdate passes force = true,
  // which is precisely the signal that the underlying data changed.
  if (!force && s_hr_rest_day == day) return;

  time_t search_start = day - SLEEP_WINDOW_BEFORE_SEC;
  time_t search_end   = day + SLEEP_WINDOW_AFTER_SEC;
  time_t now = time(NULL);
  if (search_end > now) search_end = now;
  if (search_end <= search_start) return;

  RestHrAccum a;
  memset(&a, 0, sizeof(a));
  health_service_activities_iterate(HealthActivitySleep, search_start, search_end,
                                    HealthIterationDirectionPast,
                                    sleep_interval_cb, &a);

  s_hr_rest_day = day;            // attempted today, however it turned out
  persist_write_int(PERSIST_HR_REST_DAY, (int32_t)s_hr_rest_day);
  if (a.total < REST_HR_MIN_READINGS || a.n <= 0) return;
  int sum = 0;
  for (int i = 0; i < a.n; i++) sum += a.lowest[i];
  s_hr_rest = (sum + a.n / 2) / a.n;                      // round half up
  persist_write_int(PERSIST_HR_REST, s_hr_rest);
}

#else
// Basalt: no optical heart rate sensor. The two updaters are called
// unconditionally from the health/wake handlers, so they need no-op stand-ins;
// hr_average() deliberately gets none, because its only call site is itself
// Emery-only and an unused static here would warn at build time.
static void update_hr_average(void) {}
static void update_hr_resting(bool force) { (void)force; }
#endif

// ─── Fonts ───────────────────────────────────────────────────────────────────
static GFont s_font_time;
static GFont s_font_med;
static GFont s_font_sm;
static GFont s_font_sb;          // semibold, unified tile value font
static GFont s_font_weather;     // MetroIcons, weather-tile size
static GFont s_font_icon_tile;   // MetroIcons, tile-centre size
static GFont s_font_icon_arrow;  // MetroIcons, nav-arrow size
static GFont s_font_icon_t2;     // MetroIcons, template-2 row size

static GColor theme_fg(void) { return s_theme_light ? GColorBlack : GColorWhite; }
static GColor theme_bg(void) { return s_theme_light ? GColorWhite : GColorBlack; }

// ─── Units ───────────────────────────────────────────────────────────────────
// Nothing is converted on the watch any more. Temperatures and wind speeds
// arrive already expressed in whatever the user chose in the Pebble app --
// a plugin's numericValue is always canonical (Celsius, metres per second)
// and only its text shapes carry the chosen unit, so the figure and the unit
// are read off the text together on the phone and sent here as a pair.
//
// That removes both conversions AND two settings: the watchface no longer asks
// for a temperature unit, and no longer has to ask for a wind unit either,
// since it is told which one it was given. The one wind setting left is the
// Beaufort toggle, which the phone applies to the m/s figure before sending.
static char temp_unit_char(void) { return s_temp_unit_fahrenheit ? 'F' : 'C'; }

static const char *wind_unit_str(void) {
  switch (s_wind_unit) {
    case WIND_UNIT_MPH:   return "mph";
    case WIND_UNIT_BFT:   return "bft";
    case WIND_UNIT_MS:    return "m/s";
    case WIND_UNIT_KNOTS: return "kn";
    default:              return "km/h";
  }
}

// ─── Wind direction arrow ────────────────────────────────────────────────────
// graphics_draw_text cannot rotate a glyph -- Pebble has no text rotation API
// at all -- so the font carries 16 pre-rotated copies of the navigation arrow
// at 'I'..'X' (22.5 degree steps, clockwise from north). This helper is the
// only thing that knows about them, which keeps the tile templates untouched.
//
// Open-Meteo reports the direction the wind blows FROM (meteorological
// convention). An arrow is far more readable pointing where the wind is
// going, so 180 degrees is added: wind from the north (0) draws an arrow
// pointing south, and the unrotated north-pointing glyph means wind from
// the south -- which matches how the base icon reads.
static const char *wind_arrow_glyph(int dir_deg) {
  static char glyph[2] = { 'I', '\0' };
  if (dir_deg < 0) return ICON_WIND_DIR;   // unknown: unrotated base arrow
  int to = (dir_deg + 180) % 360;
  int idx = ((to * 2 + 22) / 45) % 16;     // round(to / 22.5) without floats
  glyph[0] = (char)('I' + idx);
  return glyph;
}

// Open-Meteo's documented european_aqi bands.
static const char *aqi_classification(int aqi) {
  if (aqi < 20)  return "Good";
  if (aqi < 40)  return "Fair";
  if (aqi < 60)  return "Moderate";
  if (aqi < 80)  return "Poor";
  if (aqi < 100) return "Very Poor";
  return "Xtr Poor";
}

// ─── Content resolver ────────────────────────────────────────────────────────
// One spec covers both templates. `dual` selects which renderer runs; buf1/
// buf2 back any formatted value so nothing points at a dead stack temporary.
typedef struct {
  const char *title;
  bool        dual;
  // Template 1 normally clips the title to the inner width. The small weather
  // tile's title is a place name rather than a fixed label, so it borrows the
  // right-hand padding back the way the value line already does -- two more
  // pixels, which is the difference between "Eindhoven" fitting and not.
  bool        title_borrow;
  const char *icon;       // template 1
  const char *value;
  const char *l1_icon;    // template 2
  const char *l1_value;
  const char *l2_icon;
  const char *l2_value;
  char        buf1[24];
  char        buf2[24];
} TileSpec;

static void tile_spec_for(ContentId id, TileSpec *s) {
  s->dual = false;
  s->title_borrow = false;
  s->icon = ""; s->value = "--";
  s->l1_icon = ""; s->l1_value = ""; s->l2_icon = ""; s->l2_value = "";

  switch (id) {
    case CONTENT_AQI:
      s->title = "AQI";
      // Compared on the raw index, not the classification string, so the
      // icon switch and the "Poor" label can never disagree.
      s->icon  = (s_aqi >= AQI_ALERT_THRESHOLD) ? ICON_ALERT : ICON_AQI;
      s->value = aqi_classification(s_aqi);
      break;

    case CONTENT_STEPS:
      s->title = "STEPS";
      s->icon  = ICON_STEPS;
      // With manifestVersion 2 the Health permission can be refused, and the
      // accessibility checks then simply never fill these in. Saying "n/a"
      // beats a confident "0" that looks like a lazy day.
      if (s_health_denied) {
        s->value = "n/a";
      } else {
        snprintf(s->buf1, sizeof(s->buf1), "%d", s_steps);
        s->value = s->buf1;
      }
      break;

    case CONTENT_SLEEP:
      s->title = "SLEEP";
      s->icon  = ICON_SLEEP;
      if (s_health_denied) {
        s->value = "n/a";
      } else if (s_sleep_h == 0 && s_sleep_m == 0) {
        s->value = "--";
      } else {
        // Drop the trailing "m" on double-digit hours so the string stays
        // the 5-character width that is proven to fit.
        if (s_sleep_h >= 20) snprintf(s->buf1, sizeof(s->buf1), "%dh %02d",  s_sleep_h, s_sleep_m);
        else                 snprintf(s->buf1, sizeof(s->buf1), "%dh %02dm", s_sleep_h, s_sleep_m);
        s->value = s->buf1;
      }
      break;

    case CONTENT_MOONPHASE: {
      int p = moon_phase_index();
      s->title = "MOON";
      s->icon  = MOON_ICONS[p];
      s->value = MOON_NAMES[p];
      break;
    }

    case CONTENT_RAIN:
      s->title = "RAIN";
      s->icon  = (s_precip_prob > 20) ? ICON_PRECIP : ICON_PRECIP_DRY;
      if (s_precip_prob < 0) {
        s->value = "1h: --";
      } else {
        snprintf(s->buf1, sizeof(s->buf1), "1h: %d%%", s_precip_prob);
        s->value = s->buf1;
      }
      break;

    case CONTENT_HR_AVG:
      s->title = "AVG HR";
      s->icon  = ICON_HEART;
#if defined(PBL_PLATFORM_EMERY)
      if (s_health_denied) {
        s->value = "n/a";
      } else {
        int avg = hr_average();
        if (avg > 0) {
          snprintf(s->buf1, sizeof(s->buf1), "%d bpm", avg);
          s->value = s->buf1;
        } else {
          s->value = "-- bpm";
        }
      }
#else
      s->value = "n/a";   // Basalt has no optical heart rate sensor
#endif
      break;

    case CONTENT_HR_REST:
      s->title = "RHR";
      s->icon  = ICON_HAND_HEART;
#if defined(PBL_PLATFORM_EMERY)
      if (s_health_denied) {
        s->value = "n/a";
      } else if (s_hr_rest > 0) {
        snprintf(s->buf1, sizeof(s->buf1), "%d bpm", s_hr_rest);
        s->value = s->buf1;
      } else {
        s->value = "-- bpm";   // not enough sleeping minutes recorded yet
      }
#else
      s->value = "n/a";
#endif
      break;

    case CONTENT_HR_DUAL:
      // No "bpm" suffix: template 2 leaves 37px for the value on Emery (27px
      // on Basalt), which "74 bpm" overruns and would ellipsise. The two heart
      // glyphs already say what the numbers are.
      s->title   = "HRM";
      s->dual    = true;
      s->l1_icon = ICON_HEART;
      s->l2_icon = ICON_HAND_HEART;
#if defined(PBL_PLATFORM_EMERY)
      if (s_health_denied) {
        s->l1_value = "n/a";
        s->l2_value = "n/a";
      } else {
      if (s_hrm_last > 0) {
        snprintf(s->buf1, sizeof(s->buf1), "%d", s_hrm_last);
        s->l1_value = s->buf1;
      } else {
        s->l1_value = "--";
      }
      if (s_hr_rest > 0) {
        snprintf(s->buf2, sizeof(s->buf2), "%d", s_hr_rest);
        s->l2_value = s->buf2;
      } else {
        s->l2_value = "--";
      }
      }
#else
      s->l1_value = "n/a";
      s->l2_value = "n/a";
#endif
      break;

    case CONTENT_CALORIES: {
      time_t start = time_start_of_today(), end = time(NULL);
      int total = 0;
      s->title = "TODAY";
      s->icon  = ICON_CALORIES;
      if (health_service_metric_accessible(HealthMetricActiveKCalories, start, end)
            & HealthServiceAccessibilityMaskAvailable) {
        total += (int)health_service_sum_today(HealthMetricActiveKCalories);
      }
      if (health_service_metric_accessible(HealthMetricRestingKCalories, start, end)
            & HealthServiceAccessibilityMaskAvailable) {
        total += (int)health_service_sum_today(HealthMetricRestingKCalories);
      }
      if (s_health_denied) {
        s->value = "n/a";
      } else if (total > 0) {
        snprintf(s->buf1, sizeof(s->buf1), "%d cal", total);
        s->value = s->buf1;
      } else {
        s->value = "-- cal";
      }
      break;
    }

    case CONTENT_WEEKNR: {
      time_t now = time(NULL);
      struct tm *t = localtime(&now);
      // Top line is the ISO week, so it is ALWAYS Monday-based -- that is what
      // ISO-8601 means, and the CSV's first column holds ISO week numbers too.
      // Letting the first-day preference move it shifted both the displayed
      // number and the CSV row by one as soon as Sunday was chosen.
      int iso = week_number(t, 1);
      // The preference still governs the bottom line's own week count, which
      // is the only place "which day starts a week" is a matter of taste.
      int off = offset_week_number(t, 1, s_week_ref_dn);

      s->title    = "WEEKNR";
      s->dual     = true;
      s->l1_icon  = ICON_WEEK_ISO;
      s->l2_icon  = ICON_WEEK_EDU;
      // Always two digits, so week 5 reads "05".
      snprintf(s->buf1, sizeof(s->buf1), "%02d", iso);
      s->l1_value = s->buf1;

      // Bottom line: the CSV table when it is switched on AND has a row for
      // this week, otherwise the plain offset count. The fallback matters --
      // it covers a CSV that hasn't arrived yet, a week the author left out,
      // and the school year running past the end of the file.
      if (s_week_use_csv && week_table_label(iso, s->buf2, sizeof(s->buf2))) {
        s->l2_value = s->buf2;
      } else if (off < 0) {
        s->l2_value = "--";   // no start date configured yet
      } else {
        snprintf(s->buf2, sizeof(s->buf2), "%02d", off);
        s->l2_value = s->buf2;
      }
      break;
    }

    case CONTENT_SUNSET:
      s->title    = "SUN";
      s->dual     = true;
      s->l1_icon  = ICON_SUNRISE;
      s->l2_icon  = ICON_SUNSET;
      format_hhmm(s_sunrise_min, s->buf1, sizeof(s->buf1));
      format_hhmm(s_sunset_min,  s->buf2, sizeof(s->buf2));
      s->l1_value = s->buf1;
      s->l2_value = s->buf2;
      break;

    case CONTENT_WIND:
      s->title = "WIND";
      // Above the threshold the direction arrow gives way to a windsock --
      // at that speed "it is blowing hard" matters more than the bearing.
      s->icon  = wind_is_strong(s_wind_speed)
                   ? ICON_WIND : wind_arrow_glyph(s_wind_dir);
      if (s_wind_speed < 0) {
        s->value = "--";
      } else {
        snprintf(s->buf1, sizeof(s->buf1), "%d %s", s_wind_speed, wind_unit_str());
        s->value = s->buf1;
      }
      break;

    case CONTENT_UV:
      s->title = "UV";
      s->icon  = uv_alert_icon();
      if (s_uv_index_x10 < 0) {
        s->value = "--";
      } else {
        snprintf(s->buf1, sizeof(s->buf1), "%d: %s",
                 s_uv_index_x10 / 10, uv_classification(s_uv_index_x10));
        s->value = s->buf1;
      }
      break;

    case CONTENT_UV_SMOG:
      s->title   = "UV/SMOG";
      s->dual    = true;
      s->l1_icon = uv_alert_icon();
      s->l2_icon = (s_ozone >= OZONE_ALERT_THRESHOLD) ? ICON_ALERT : ICON_SMOG;
      if (s_uv_index_x10 < 0) {
        s->l1_value = "--";
      } else {
        snprintf(s->buf1, sizeof(s->buf1), "%d", s_uv_index_x10 / 10);
        s->l1_value = s->buf1;
      }
      if (s_ozone < 0) {
        s->l2_value = "--";
      } else {
        snprintf(s->buf2, sizeof(s->buf2), "%d", s_ozone);
        s->l2_value = s->buf2;
      }
      break;

    case CONTENT_BATTERY: {
      BatteryChargeState bat = battery_state_service_peek();
      s->title   = "BATT";
      s->dual    = true;
      s->l1_icon = ICON_WATCH;
      s->l2_icon = ICON_PHONE;
      snprintf(s->buf1, sizeof(s->buf1), "%d%%", bat.charge_percent);
      s->l1_value = s->buf1;
      // Phone side: "--" until it has ever reported, "CHRG" while plugged in.
      if (s_phone_battery < 0) {
        s->l2_value = "--";
      } else if (s_phone_charging) {
        s->l2_value = "CHR";
      } else {
        snprintf(s->buf2, sizeof(s->buf2), "%d%%", s_phone_battery);
        s->l2_value = s->buf2;
      }
      break;
    }

    case CONTENT_WEATHER_SM:
      // The place name takes the title row, which is why this tile exists at
      // all: it is the wide weather tile's information in a square, for people
      // who want the wide slot for music or their calendar instead. Long names
      // WILL ellipsise -- accepted, since the alternative is a tile labelled
      // "WTHR" that tells you nothing the icon does not.
      s->title        = (s_location[0] != '\0') ? s_location : "WTHR";
      s->title_borrow = true;
      s->icon         = weather_icon_for(s_wmo_icon);
      if (s_temp_current == TEMP_UNKNOWN) {
        s->value = (s_tile_avail & AVAIL_WEATHER) ? "--" : "n/a";
      } else if (s_feels_like == TEMP_UNKNOWN) {
        // Nothing in brackets -- either the source gave no apparent
        // temperature, or the user switched it off -- so there is room for the
        // unit letter that the two-figure form has to leave out.
        snprintf(s->buf1, sizeof(s->buf1), "%d°%c", s_temp_current, temp_unit_char());
        s->value = s->buf1;
      } else {
        // No unit letter: "18° (16°)" already fills the value line, and the
        // wide tile above (or the settings page) says which unit it is.
        snprintf(s->buf1, sizeof(s->buf1), "%d° (%d°)",
                 s_temp_current, s_feels_like);
        s->value = s->buf1;
      }
      break;

    case CONTENT_POLLEN:
      s->title = "POLLEN";
      s->icon  = ICON_POLLEN;
      if (!(s_tile_avail & AVAIL_POLLEN) && s_pollen_tier < 0) {
        // The OpenMeteo plugin is not installed at all.
        s->value = "n/a";
      } else if (!s_pollen_ok || s_pollen_tier < 0) {
        // Installed, but outside Europe or out of season -- the plugin sends
        // no tier at all then, which is different from not having asked yet.
        s->value = "--";
      } else {
        int tier = s_pollen_tier;
        if (tier > 3) tier = 3;
        s->value = POLLEN_LABELS[tier];
      }
      break;

    default:
      s->title = "";
      break;
  }
}

// ─── Template 1: title / centred icon / value ────────────────────────────────
static void draw_template_single(GContext *ctx, GRect inner, int px, const TileSpec *s) {
  int title_w = s->title_borrow ? inner.size.w + px - T1_VAL_RIGHT_INSET
                                : inner.size.w;
  GRect lbl_r = GRect(inner.origin.x, inner.origin.y, title_w, LABEL_H);
  graphics_draw_text(ctx, s->title, s_font_sm, lbl_r,
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);

  GRect icon_r = GRect(inner.origin.x, inner.origin.y + ICON_Y_OFFSET,
                       inner.size.w, TILE_ICON_SIZE + 4);
  graphics_draw_text(ctx, s->icon, s_font_icon_tile, icon_r,
                     GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);

  // Borrows back the right padding the tile fill already covers, less a
  // small inset so long ellipsised values don't run to the very edge.
  GRect val_r = GRect(inner.origin.x, inner.origin.y + VALUE_Y_OFFSET,
                      inner.size.w + px - T1_VAL_RIGHT_INSET,
                      inner.size.h - VALUE_Y_OFFSET);
  graphics_draw_text(ctx, s->value, s_font_sb, val_r,
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
}

// ─── Template 2: title / two right-aligned value lines ───────────────────────
// Values use s_font_sb rather than s_font_med: measured, a "WK:"-style text
// label plus a 3-character value needs 66px of the 60px available on Emery at
// s_font_med (47px of 43px on Basalt), whereas at s_font_sb it fits in 49px
// (35px). The label column is an icon glyph at the mini size.
static void draw_template_dual(GContext *ctx, GRect inner, int px, const TileSpec *s) {
  GRect lbl_r = GRect(inner.origin.x, inner.origin.y, inner.size.w, LABEL_H);
  graphics_draw_text(ctx, s->title, s_font_sm, lbl_r,
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);

  const int   ys[2]     = { T2_LINE1_Y, T2_LINE2_Y };
  const char *icons[2]  = { s->l1_icon,  s->l2_icon  };
  const char *values[2] = { s->l1_value, s->l2_value };

  for (int i = 0; i < 2; i++) {
    // T2_ICON_Y_NUDGE lifts the icon so its bottom sits on the text's
    // bottom, rather than hanging below it.
    GRect lab_r = GRect(inner.origin.x, inner.origin.y + ys[i] + T2_ICON_Y_NUDGE,
                        T2_LABEL_W, T2_LINE_H);
    graphics_draw_text(ctx, icons[i], s_font_icon_t2, lab_r,
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);

    // Left-aligned, so the value sits directly after the icon column. The
    // spacing comes from T2_LABEL_W being wider than the glyph itself
    // rather than from a separate padding value.
    GRect val_r = GRect(inner.origin.x + T2_LABEL_W, inner.origin.y + ys[i],
                        inner.size.w + px - T2_LABEL_W, T2_LINE_H);
    graphics_draw_text(ctx, values[i], s_font_sb, val_r,
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  }
}

// ─── Wide tile: shared title row ─────────────────────────────────────────────
// Music and calendar both put their icon up in the title row. The weather
// tile does not -- its icon IS its content.
static void draw_wide_title(GContext *ctx, GRect inner, const char *icon,
                            const char *title) {
  GRect icon_r = GRect(inner.origin.x, inner.origin.y + TITLE_ICON_NUDGE,
                       T2_LABEL_W, T2_LINE_H);
  graphics_draw_text(ctx, icon, s_font_icon_t2, icon_r,
                     GTextOverflowModeWordWrap, GTextAlignmentLeft, NULL);

  GRect lbl_r = GRect(inner.origin.x + T2_LABEL_W, inner.origin.y,
                      inner.size.w - T2_LABEL_W, LABEL_H);
  graphics_draw_text(ctx, title, s_font_sm, lbl_r,
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
}

// ─── Wide tile: NOW PLAYING ──────────────────────────────────────────────────
// Title and artist sit on template 2's own two Y positions, so the pair lines
// up exactly with a dual square tile beside it.
static void draw_wide_music(GContext *ctx, GRect inner, int px) {
  int w = inner.size.w + px - T1_VAL_RIGHT_INSET;
  const char *l1 = s_music_title;
  const char *l2 = s_music_artist;

  // The source reports whether the track is actually playing, so say which it
  // is rather than labelling a paused track "NOW PLAYING". Only when there IS
  // a track -- an empty tile stays under the normal heading.
  bool have_track = (l1[0] != '\0' || l2[0] != '\0');
  draw_wide_title(ctx, inner, ICON_MUSIC,
                  (have_track && !s_music_playing) ? "PAUSED" : "NOW PLAYING");

  if (!have_track) {
    // Nothing to show. Which of the two reasons it is matters: on iPhone the
    // music source does not exist at all, and no amount of waiting will fill
    // this in.
    l1 = (s_tile_avail & AVAIL_MUSIC) ? "Nothing playing" : "No music plugin";
    l2 = "";
  }

  GRect r1 = GRect(inner.origin.x, inner.origin.y + T2_LINE1_Y, w, T2_LINE_H);
  graphics_draw_text(ctx, l1, s_font_sb, r1,
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  GRect r2 = GRect(inner.origin.x, inner.origin.y + T2_LINE2_Y, w, T2_LINE_H);
  graphics_draw_text(ctx, l2, s_font_sb, r2,
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
}

// ─── Wide tile: CALENDAR ───────────────────────────────────────────────────
// Longest prefix of `s`, broken at a space, that fits `w` pixels -- measured
// with the real font rather than guessed from a character count, since a line
// of "Illiiill" and one of "WWWMMM" are nothing like the same width.
//
// Returns the byte length for line one. 0 means even the first word overruns,
// and the caller then lets Pebble ellipsise the whole thing on one line.
// Width of one unwrapped line of `s` in `font`. The box is far wider than any
// tile on purpose: what is wanted is the text's own width, not a wrapped
// height.
static int text_width(const char *s, GFont font) {
  GSize sz = graphics_text_layout_get_content_size(
      s, font, GRect(0, 0, 1000, 100),
      GTextOverflowModeWordWrap, GTextAlignmentLeft);
  return sz.w;
}

static int wrap_break(const char *s, GFont font, int w) {
  char buf[64];
  int best = 0;
  for (int i = 0; s[i] != '\0'; i++) {
    bool at_space = (s[i] == ' ');
    bool at_end   = (s[i + 1] == '\0');
    if (!at_space && !at_end) continue;

    int len = at_space ? i : i + 1;
    if (len <= 0 || len >= (int)sizeof(buf)) break;
    memcpy(buf, s, len);
    buf[len] = '\0';

    if (text_width(buf, font) <= w) best = len;
    else break;
  }
  return best;
}

static void draw_wide_calendar(GContext *ctx, GRect inner, int px) {
  // Indented to line up with the title TEXT, clearing the icon column.
  // The times line sits at CAL_TIMES_Y, which is high enough that the title
  // row's icon -- an 18pt glyph lifted by TITLE_ICON_NUDGE -- hangs into it:
  // left-aligned to the tile edge the two were touching. The music tile has
  // no such problem, because its first line starts 8px further down.
  // The cost is T2_LABEL_W of width, which the times line has to spare and
  // the description absorbs by wrapping a word earlier.
  int x = inner.origin.x + T2_LABEL_W;
  int w = inner.size.w + px - T1_VAL_RIGHT_INSET - T2_LABEL_W;
  draw_wide_title(ctx, inner, ICON_CALENDAR, "CALENDAR");

  if (s_cal_times[0] == '\0' && s_cal_title[0] == '\0') {
    const char *msg = (s_tile_avail & AVAIL_CAL) ? "Nothing upcoming"
                                                 : "No calendar plugin";
    GRect msg_r = GRect(x, inner.origin.y + CAL_DESC_Y, w, CAL_DESC_BOX_H * 2);
    graphics_draw_text(ctx, msg, s_font_sm, msg_r,
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
    return;
  }

  // Times keep the value font, which is what makes them the thing you read
  // first.
  GRect times_r = GRect(x, inner.origin.y + CAL_TIMES_Y, w, T2_LINE_H);
  graphics_draw_text(ctx, s_cal_times, s_font_sb, times_r,
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);

  // The description drops to the title font and wraps to two lines. Dropping a
  // size is exactly what buys the second line: at the value font there is only
  // room for one, and one line of an event title is usually not enough.
  int cut = wrap_break(s_cal_title, s_font_sm, w);
  GRect l1_r = GRect(x, inner.origin.y + CAL_DESC_Y, w, CAL_DESC_BOX_H);
  GRect l2_r = GRect(x, inner.origin.y + CAL_DESC_Y + CAL_DESC_LH,
                     w, CAL_DESC_BOX_H);

  if (cut <= 0 || cut >= (int)strlen(s_cal_title)) {
    // One line is enough, or the first word alone is too wide to break.
    graphics_draw_text(ctx, s_cal_title, s_font_sm, l1_r,
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
    return;
  }

  char line1[64];
  int n = cut < (int)sizeof(line1) - 1 ? cut : (int)sizeof(line1) - 1;
  memcpy(line1, s_cal_title, n);
  line1[n] = '\0';
  graphics_draw_text(ctx, line1, s_font_sm, l1_r,
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);

  // Second line is the remainder with its separating space skipped, left to
  // Pebble's own ellipsis if the event title runs long.
  const char *rest = s_cal_title + cut;
  while (*rest == ' ') rest++;
  graphics_draw_text(ctx, rest, s_font_sm, l2_r,
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
}

// ─── Wide tile: CLAUDE USAGE ─────────────────────────────────────────────────
// One row per limit: a gauge, then the percentage on the left and the time the
// limit resets on the right. The two text lines sit on template 2's own Y
// positions, so they line up with a dual square tile beside them.
static const uint8_t s_cu_digit_rsb[10] = CU_DIGIT_RSB;
static const uint8_t s_cu_digit_lsb[10] = CU_DIGIT_LSB;

// Blank columns before the first glyph's ink. A box pulled left by this much
// puts that ink on the column we are aiming at. Both strings in the row start
// with a digit, bar the "--" placeholder.
static int cu_leading_gap(const char *s) {
  char c = s[0];
  if (c >= '0' && c <= '9') return s_cu_digit_lsb[(int)(c - '0')];
  return (c == '-') ? CU_DASH_LSB : 0;
}

// Blank columns between the last glyph's ink and the end of its advance. A
// right-aligned box ends on the advance, so pushing the box out by this much
// lands the ink itself on the edge we are aiming at. The reset stamp always
// ends in an hour digit; anything else gets no correction rather than a wrong
// one.
static int cu_trailing_gap(const char *s) {
  size_t n = strlen(s);
  if (n == 0) return 0;
  char c = s[n - 1];
  return (c >= '0' && c <= '9') ? s_cu_digit_rsb[(int)(c - '0')] : 0;
}

static void draw_cu_row(GContext *ctx, GRect inner, int gauge_y, int line_y,
                        int pct, const char *reset) {
  int gx = inner.origin.x - TILE_PAD_X + (TILE_DBL - CU_GAUGE_W) / 2;
  GRect track = GRect(gx, inner.origin.y + gauge_y, CU_GAUGE_W, CU_GAUGE_H);

  // The track is the theme's background rather than a dimmed accent: there is
  // no mid-tone to dim towards on a 64-colour display, and a recess reads
  // correctly against the accent in both themes.
  graphics_context_set_fill_color(ctx, theme_bg());
  graphics_fill_rect(ctx, track, 0, GCornerNone);

  if (pct >= 0) {
    int fill = (pct >= 100) ? CU_GAUGE_W : (CU_GAUGE_W * pct) / 100;
    // Always leave a mark: a completely empty track reads as a broken tile
    // rather than as "none used yet".
    if (fill < 1) fill = 1;
    graphics_context_set_fill_color(ctx, theme_fg());
    graphics_fill_rect(ctx, GRect(track.origin.x, track.origin.y, fill, CU_GAUGE_H),
                       0, GCornerNone);
  }
  graphics_context_set_fill_color(ctx, theme_bg());   // leave the context as found

  // Both strings hang off the gauge's own x rather than the tile's padding,
  // so the row cannot drift away from the rule above it.
  int ty = inner.origin.y + line_y;

  // "--" while there is no figure to show, so the row keeps its shape.
  char buf[8];
  if (pct >= 0) snprintf(buf, sizeof(buf), "%d%%", pct);
  else          snprintf(buf, sizeof(buf), "--");

  // Pulling the box left by the first glyph's bearing puts its first inked
  // column on the gauge's first column.
  int lsb = cu_leading_gap(buf);
  graphics_draw_text(ctx, buf, s_font_sb,
                     GRect(gx - lsb, ty, CU_GAUGE_W + lsb, T2_LINE_H),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);

  if (reset[0] != '\0') {
    // Right alignment lands the END OF THE ADVANCE on the box edge, so the
    // box reaches past the gauge by whatever blank the last digit carries.
    graphics_draw_text(ctx, reset, s_font_sb,
                       GRect(gx, ty, CU_GAUGE_W + cu_trailing_gap(reset),
                             T2_LINE_H),
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentRight, NULL);
  }
}

static void draw_wide_claude(GContext *ctx, GRect inner, int px) {
  draw_wide_title(ctx, inner, ICON_ASTERISK, "CLAUDE USAGE");

  // A banner from the phone wins over the figures: whatever they say, they
  // are no longer current. Falls back to the installed check for the moments
  // before the phone has said anything at all.
  const char *banner = NULL;
  if (s_cu_status[0] != '\0') {
    banner = s_cu_status;
  } else if (s_cu_session < 0 && s_cu_weekly < 0 && !(s_tile_avail & AVAIL_CLAUDE)) {
    banner = "No Claude Usage plugin";
  }
  if (banner) {
    // Starts where the first value row would, not at the calendar tile's
    // description line: the message stands in for the figures, so it should
    // occupy the space they would have. Dropped to CAL_DESC_Y it read as text
    // adrift near the bottom with a hole under the title.
    int w = inner.size.w + px - T1_VAL_RIGHT_INSET;
    graphics_draw_text(ctx, banner, s_font_sm,
                       GRect(inner.origin.x, inner.origin.y + T2_LINE1_Y,
                             w, CAL_DESC_BOX_H * 2),
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
    return;
  }

  // No row labels: the top row is the session, the bottom the week, and the
  // tile has not got the width to spell that out next to a date stamp.
  draw_cu_row(ctx, inner, CU_GAUGE1_Y, T2_LINE1_Y, s_cu_session, s_cu_session_reset);
  draw_cu_row(ctx, inner, CU_GAUGE2_Y, T2_LINE2_Y, s_cu_weekly,  s_cu_weekly_reset);
}

// ─── Wide tile: weather ──────────────────────────────────────────────────────
static void draw_wide_weather(GContext *ctx, GRect inner, int px) {
  char buf[32];

  GRect loc_r = GRect(inner.origin.x, inner.origin.y, inner.size.w, LABEL_H);
  graphics_draw_text(ctx, s_location, s_font_sm, loc_r,
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);

  int left_margin = WEATHER_LEFT_MARGIN;
  int top = inner.origin.y + WEATHER_TOP_OFFSET;
  GRect icon_r = GRect(inner.origin.x + left_margin, top - WEATHER_ICON_Y_SUB,
                       WEATHER_ICON_W, WEATHER_ICON_H);
  graphics_draw_text(ctx, weather_icon_for(s_wmo_icon), s_font_weather, icon_r,
                     GTextOverflowModeWordWrap, GTextAlignmentLeft, NULL);

  int tx = inner.origin.x + left_margin + WEATHER_TX_OFFSET;
  // Borrow the right-hand padding back, as the high/low line already does --
  // the current line needs it now that the apparent temperature shares it.
  int tw = inner.size.w + px - left_margin - WEATHER_TX_OFFSET;

  // Current temperature, with the apparent temperature after it in the
  // smaller value font. Two fonts rather than one: "18°C (16°)" set entirely
  // in s_font_med overruns the line on BOTH platforms (85px against 82 on
  // Emery, 61 against 59 on Basalt), and the smaller figure also reads
  // correctly as the secondary one.
  // Figures arrive already in the user's unit; only the suffix is decided here.
  char feels[12];
  if (s_temp_current == TEMP_UNKNOWN) snprintf(buf, sizeof(buf), "--°");
  else snprintf(buf, sizeof(buf), "%d°%c", s_temp_current, temp_unit_char());
  feels[0] = '\0';
  if (s_feels_like != TEMP_UNKNOWN) {
    snprintf(feels, sizeof(feels), " (%d°)", s_feels_like);
  }

  int cur_w = text_width(buf, s_font_med);
  if (feels[0] != '\0' && s_temp_current != TEMP_UNKNOWN
        && cur_w + text_width(feels, s_font_sb) > tw) {
    // One case overruns: both figures negative AND in double digits, as in
    // "-18°C (-21°)". Dropping the unit letter off the big number buys 13px,
    // far more than enough, and the unit is still spelled out on the
    // high/low line right below.
    snprintf(buf, sizeof(buf), "%d°", s_temp_current);
    cur_w = text_width(buf, s_font_med);
  }

  GRect cur_r = GRect(tx, top + WEATHER_CUR_Y_OFFSET, tw, WEATHER_CUR_H);
  graphics_draw_text(ctx, buf, s_font_med, cur_r,
                     GTextOverflowModeWordWrap, GTextAlignmentLeft, NULL);
  if (feels[0] != '\0') {
    GRect feels_r = GRect(tx + cur_w, top + WEATHER_CUR_Y_OFFSET + FEELS_Y_NUDGE,
                          tw - cur_w, WEATHER_CUR_H);
    graphics_draw_text(ctx, feels, s_font_sb, feels_r,
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  }

  if (s_temp_high == TEMP_UNKNOWN || s_temp_low == TEMP_UNKNOWN) {
    snprintf(buf, sizeof(buf), "--°/--°");
  } else {
    snprintf(buf, sizeof(buf), "%d°%c/%d°%c",
             s_temp_high, temp_unit_char(), s_temp_low, temp_unit_char());
  }
  GRect hl_r = GRect(tx, top + WEATHER_HL_Y_OFFSET, tw,
                     inner.size.h - (top + WEATHER_HL_Y_OFFSET - inner.origin.y));
  graphics_draw_text(ctx, buf, s_font_sb, hl_r,
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
}

static void draw_tile_content(GContext *ctx, TileId id, GRect r) {
  GColor fg = theme_fg();
  graphics_context_set_text_color(ctx, fg);

  int px = TILE_PAD_X, py = TILE_PAD_Y;
  GRect inner = GRect(r.origin.x + px, r.origin.y + py,
                      r.size.w - px*2, r.size.h - py*2);
  char buf[32];

  switch (id) {
    case TILE_TIME: {
      time_t now = time(NULL);
      struct tm *t = localtime(&now);
      bool is_24h = clock_is_24h_style();
      if (is_24h) snprintf(buf, sizeof(buf), "%02d:%02d", t->tm_hour, t->tm_min);
      else        snprintf(buf, sizeof(buf), "%d:%02d",
                           t->tm_hour % 12 == 0 ? 12 : t->tm_hour % 12, t->tm_min);
      GRect tr = GRect(inner.origin.x + TIME_X_OFFSET, inner.origin.y + TIME_Y_OFFSET,
                       inner.size.w, inner.size.h);
      graphics_draw_text(ctx, buf, s_font_time, tr,
                         GTextOverflowModeWordWrap, GTextAlignmentLeft, NULL);
      // AM/PM top-right, 12h mode only. Slight overlap with the big digits
      // is an accepted trade-off.
      if (!is_24h) {
        GRect ampm_r = GRect(inner.origin.x, inner.origin.y, inner.size.w, LABEL_H);
        graphics_draw_text(ctx, t->tm_hour < 12 ? "AM" : "PM", s_font_sm, ampm_r,
                           GTextOverflowModeWordWrap, GTextAlignmentRight, NULL);
      }
      break;
    }

    case TILE_DATE: {
      time_t now = time(NULL);
      struct tm *t = localtime(&now);
      const char *const *days = locale_weekdays();
      GRect day_r = GRect(inner.origin.x, inner.origin.y + DATE_DAY_Y_OFFSET,
                          inner.size.w, DATE_DAY_H);
      graphics_draw_text(ctx, days[t->tm_wday], s_font_med, day_r,
                         GTextOverflowModeWordWrap, GTextAlignmentLeft, NULL);
      if (s_date_order_mdy) snprintf(buf, sizeof(buf), "%02d/%02d", t->tm_mon + 1, t->tm_mday);
      else                  snprintf(buf, sizeof(buf), "%02d/%02d", t->tm_mday, t->tm_mon + 1);
      GRect dm_r = GRect(inner.origin.x, inner.origin.y + DATE_DM_Y_OFFSET,
                         inner.size.w, DATE_DM_H);
      graphics_draw_text(ctx, buf, s_font_med, dm_r,
                         GTextOverflowModeWordWrap, GTextAlignmentLeft, NULL);
      break;
    }

    // The four configurable slots. Which content each draws comes from
    // s_slot[], so these identify a POSITION on screen, nothing more.
    case TILE_SLOT_A:
    case TILE_SLOT_B:
    case TILE_SLOT_C:
    case TILE_SLOT_D: {
      int slot = (id == TILE_SLOT_A) ? 0
               : (id == TILE_SLOT_B) ? 1
               : (id == TILE_SLOT_C) ? 2 : 3;
      TileSpec spec;
      tile_spec_for(s_slot[slot], &spec);
      if (spec.dual) draw_template_dual(ctx, inner, px, &spec);
      else           draw_template_single(ctx, inner, px, &spec);
      break;
    }

    // Row 2's wide tile. Which of the three it draws is the user's choice --
    // the tile keeps its name because its POSITION has not changed, the same
    // way the four slots keep theirs.
    case TILE_WEATHER:
      switch (s_wide_slot) {
        case WIDE_MUSIC:    draw_wide_music(ctx, inner, px);    break;
        case WIDE_CALENDAR: draw_wide_calendar(ctx, inner, px); break;
        case WIDE_CLAUDE:   draw_wide_claude(ctx, inner, px);   break;
        default:            draw_wide_weather(ctx, inner, px);  break;
      }
      break;

    default: break;
  }
}

// ─── Canvas ──────────────────────────────────────────────────────────────────
static void canvas_update_proc(Layer *layer, GContext *ctx) {
  graphics_context_set_fill_color(ctx, theme_bg());
  graphics_fill_rect(ctx, layer_get_bounds(layer), 0, GCornerNone);

  for (int id = 0; id < TILE_COUNT; id++) {
    GRect r = tile_rect((TileId)id);
    if (s_tile_flipping[id]) {
      int squish = (s_flip_phase[id] == 1) ? TILE_SQ / 4 : 3 * TILE_SQ / 4;
      GRect squished = GRect(r.origin.x, r.origin.y + (TILE_SQ - squish) / 2,
                             r.size.w, squish);
      graphics_context_set_fill_color(ctx, s_accent);
      graphics_fill_rect(ctx, squished, 2, GCornersAll);
    } else {
      graphics_context_set_fill_color(ctx, s_accent);
      graphics_fill_rect(ctx, r, 2, GCornersAll);
      draw_tile_content(ctx, (TileId)id, r);
    }
  }

  graphics_context_set_text_color(ctx, theme_fg());
  GRect arrow_r = GRect(ARROW_CENTER_X - ARROW_ICON_SIZE,
                        ARROW_CENTER_Y - ARROW_ICON_SIZE / 2 - 2,
                        ARROW_ICON_SIZE * 2, ARROW_ICON_SIZE + 6);
  graphics_draw_text(ctx, ICON_ARROW, s_font_icon_arrow, arrow_r,
                     GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
}

// See the forward declaration beside s_canvas_layer.
static void mark_dirty(void) {
  if (s_canvas_layer) layer_mark_dirty(s_canvas_layer);
}

// ─── Flip animation ──────────────────────────────────────────────────────────
// intptr_t, not int, for the void* round-trip: same size on Pebble's 32-bit
// ARM targets but not guaranteed portable C, which is what tripped Basalt's
// "cast to smaller integer type" warning.
static void flip_end_callback(void *context) {
  TileId id = (TileId)(intptr_t)context;
  s_tile_flipping[id] = false;
  s_flip_phase[id] = 0;
  s_flip_timer[id] = NULL;
  mark_dirty();
}

static void flip_phase1_callback(void *context) {
  TileId id = (TileId)(intptr_t)context;
  s_flip_phase[id] = 2;
  mark_dirty();
  s_flip_timer[id] = app_timer_register(FLIP_DURATION_MS, flip_end_callback, context);
}

static void start_flip(TileId id) {
  if (s_tile_flipping[id]) return;
  s_tile_flipping[id] = true;
  s_flip_phase[id] = 1;
  mark_dirty();
  s_flip_timer[id] = app_timer_register(FLIP_DURATION_MS, flip_phase1_callback,
                                        (void*)(intptr_t)id);
}

static void second_flip_callback(void *context) {
  start_flip((TileId)(intptr_t)context);
  s_flip_delay_timer = NULL;
}

static void trigger_wakeup_flips(void) {
  TileId first = (TileId)(rand() % TILE_COUNT), second;
  do { second = (TileId)(rand() % TILE_COUNT); } while (second == first);
  start_flip(first);
  s_flip_delay_timer = app_timer_register(FLIP_DELAY_MS, second_flip_callback,
                                          (void*)(intptr_t)second);
}

// ─── Wake detection ──────────────────────────────────────────────────────────
// The accelerometer's tap service is the ONLY wake trigger, deliberately.
//
// app_light.h exposes no backlight event -- only the app_light_is_on() getter
// -- so catching a backlight-on wake means polling it. At the 250ms needed for
// the flip to feel attached to the gesture that is ~345,600 timer wakeups a
// day, against 1,440 for the minute tick, and it bought nothing functional:
// just the decorative flip. Pebble's own battery guidance names short-interval
// timers as a drain and lists tap/wrist-shake detection among the CHEAP ways to
// trigger an animation, which is exactly this trade.
//
// accel_tap_service costs effectively nothing by comparison: the accelerometer
// is already running for Pebble Health's step counting, and the handler is
// driven by the sensor's own tap interrupt rather than by the app waking to
// look. The one thing lost is the flip when the backlight comes on WITHOUT a
// tap -- in practice a button press.
static void accel_tap_handler(AccelAxisType axis, int32_t direction) {
  update_steps_data();
  update_sleep_data();
  update_hrm_data();
  // Incremental, and further guarded below so repeated flicks within the same
  // minute don't each hit the health database -- per-minute data cannot have
  // changed in between.
  update_hr_average();
  trigger_wakeup_flips();
}

// Deferred so the watchface's first frame isn't waiting on flash reads. See
// the note in init(). update_hr_resting(false) leans on its day cache, so on
// nearly every launch this is a no-op and only the average is topped up.
static void hr_prime_callback(void *context) {
  s_hr_prime_timer = NULL;
  update_hr_average();
  update_hr_resting(false);
  mark_dirty();
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  mark_dirty();
}

// ─── AppMessage ──────────────────────────────────────────────────────────────
static void inbox_received_handler(DictionaryIterator *iter, void *context) {
  Tuple *t;
  bool accent_changed = false;
  uint8_t r = s_accent_r, g = s_accent_g, b = s_accent_b;

  if ((t = dict_find(iter, KEY_ACCENT_R))) { r = t->value->int32; accent_changed = true; }
  if ((t = dict_find(iter, KEY_ACCENT_G))) { g = t->value->int32; accent_changed = true; }
  if ((t = dict_find(iter, KEY_ACCENT_B))) { b = t->value->int32; accent_changed = true; }
  if (accent_changed) {
    s_accent_r = r; s_accent_g = g; s_accent_b = b;
    s_accent = GColorFromRGB(r, g, b);
    persist_write_int(PERSIST_ACCENT_R, r);
    persist_write_int(PERSIST_ACCENT_G, g);
    persist_write_int(PERSIST_ACCENT_B, b);
  }

  if ((t = dict_find(iter, KEY_THEME))) {
    s_theme_light = (t->value->int32 == 1);
    persist_write_int(PERSIST_THEME, t->value->int32);
  }
  if ((t = dict_find(iter, KEY_TEMP_UNIT))) {
    s_temp_unit_fahrenheit = (t->value->int32 == 1);
    persist_write_int(PERSIST_TEMP_UNIT, t->value->int32);
  }
  if ((t = dict_find(iter, KEY_DATE_ORDER))) {
    s_date_order_mdy = (t->value->int32 == 1);
    persist_write_int(PERSIST_DATE_ORDER, t->value->int32);
  }
  if ((t = dict_find(iter, KEY_WIND_UNIT))) {
    int32_t v = t->value->int32;
    // Clamped rather than trusted: an out-of-range value would fall through
    // every switch arm below and silently read as km/h anyway, so say so here.
    if (v < 0 || v >= WIND_UNIT_COUNT) v = WIND_UNIT_KMH;
    s_wind_unit = (WindUnit)v;
    persist_write_int(PERSIST_WIND_UNIT, v);
  }
  if ((t = dict_find(iter, KEY_WIDE_SLOT))) {
    int32_t v = t->value->int32;
    if (v < 0 || v >= WIDE_COUNT) v = WIDE_WEATHER;
    s_wide_slot = (WideSlot)v;
    persist_write_int(PERSIST_WIDE_SLOT, v);
  }
  if ((t = dict_find(iter, KEY_WEEK_REF_DN))) {
    s_week_ref_dn = (long)t->value->int32;
    persist_write_int(PERSIST_WEEK_REF_DN, (int32_t)s_week_ref_dn);
  }
  if ((t = dict_find(iter, KEY_WEEK_SRC))) {
    s_week_use_csv = (t->value->int32 == 1);
    persist_write_int(PERSIST_WEEK_SRC, t->value->int32);
  }
  // Length-checked before anything is copied: a short or oversized payload is
  // dropped whole rather than leaving a half-written table behind.
  if ((t = dict_find(iter, KEY_WEEK_TABLE))) {
    if (t->length == WEEK_TABLE_BYTES && t->value->data[0] == WEEK_TABLE_VERSION) {
      memcpy(s_week_table, t->value->data, WEEK_TABLE_BYTES);
      s_week_table_len = WEEK_TABLE_BYTES;
      persist_write_data(PERSIST_WEEK_TABLE, s_week_table, WEEK_TABLE_BYTES);
    } else {
      APP_LOG(APP_LOG_LEVEL_WARNING, "week table ignored: %d bytes", (int)t->length);
    }
  }

  if ((t = dict_find(iter, KEY_AQI)))          { s_aqi = t->value->int32;          persist_write_int(PERSIST_AQI, s_aqi); }
  if ((t = dict_find(iter, KEY_WEATHER_CODE))) { s_wmo_icon = t->value->int32;     persist_write_int(PERSIST_WMO_ICON, s_wmo_icon); }
  if ((t = dict_find(iter, KEY_TEMP_HIGH)))    { s_temp_high = t->value->int32;    persist_write_int(PERSIST_TEMP_HIGH, s_temp_high); }
  if ((t = dict_find(iter, KEY_TEMP_LOW)))     { s_temp_low = t->value->int32;     persist_write_int(PERSIST_TEMP_LOW, s_temp_low); }
  if ((t = dict_find(iter, KEY_TEMP_CURRENT))) { s_temp_current = t->value->int32; persist_write_int(PERSIST_TEMP_CURRENT, s_temp_current); }
  if ((t = dict_find(iter, KEY_SUNRISE_MIN)))  { s_sunrise_min = t->value->int32;  persist_write_int(PERSIST_SUNRISE_MIN, s_sunrise_min); }
  if ((t = dict_find(iter, KEY_SUNSET_MIN)))   { s_sunset_min = t->value->int32;   persist_write_int(PERSIST_SUNSET_MIN, s_sunset_min); }
  if ((t = dict_find(iter, KEY_UV_INDEX)))     { s_uv_index_x10 = t->value->int32; persist_write_int(PERSIST_UV_INDEX, s_uv_index_x10); }
  if ((t = dict_find(iter, KEY_WIND_SPEED)))   { s_wind_speed = t->value->int32;   persist_write_int(PERSIST_WIND_SPEED, s_wind_speed); }
  if ((t = dict_find(iter, KEY_WIND_DIR)))     { s_wind_dir = t->value->int32;     persist_write_int(PERSIST_WIND_DIR, s_wind_dir); }
  if ((t = dict_find(iter, KEY_PRECIP_PROB)))  { s_precip_prob = t->value->int32;  persist_write_int(PERSIST_PRECIP_PROB, s_precip_prob); }
  if ((t = dict_find(iter, KEY_OZONE)))        { s_ozone = t->value->int32;        persist_write_int(PERSIST_OZONE, s_ozone); }
  if ((t = dict_find(iter, KEY_FEELS_LIKE)))   { s_feels_like = t->value->int32;   persist_write_int(PERSIST_FEELS_LIKE, s_feels_like); }
  if ((t = dict_find(iter, KEY_IS_DAY)))       { s_is_day = (t->value->int32 == 1) ? 1 : 0; persist_write_int(PERSIST_IS_DAY, s_is_day); }
  if ((t = dict_find(iter, KEY_POLLEN_TIER)))  { s_pollen_tier = t->value->int32;  persist_write_int(PERSIST_POLLEN_TIER, s_pollen_tier); }
  if ((t = dict_find(iter, KEY_POLLEN_OK)))    { s_pollen_ok = (t->value->int32 == 1); persist_write_int(PERSIST_POLLEN_OK, s_pollen_ok ? 1 : 0); }
  if ((t = dict_find(iter, KEY_TILE_AVAIL)))   { s_tile_avail = t->value->int32;   persist_write_int(PERSIST_TILE_AVAIL, s_tile_avail); }

  // Music and calendar. Not persisted -- see the persist-key block. An empty
  // string is a meaningful value here (nothing playing, nothing upcoming), so
  // these are copied whenever the key is present rather than only when
  // non-empty.
  if ((t = dict_find(iter, KEY_MUSIC_TITLE))) {
    strncpy(s_music_title, t->value->cstring, sizeof(s_music_title) - 1);
    s_music_title[sizeof(s_music_title) - 1] = '\0';
  }
  if ((t = dict_find(iter, KEY_MUSIC_ARTIST))) {
    strncpy(s_music_artist, t->value->cstring, sizeof(s_music_artist) - 1);
    s_music_artist[sizeof(s_music_artist) - 1] = '\0';
  }
  if ((t = dict_find(iter, KEY_MUSIC_PLAYING))) s_music_playing = (t->value->int32 == 1);
  if ((t = dict_find(iter, KEY_CAL_TIMES))) {
    strncpy(s_cal_times, t->value->cstring, sizeof(s_cal_times) - 1);
    s_cal_times[sizeof(s_cal_times) - 1] = '\0';
  }
  if ((t = dict_find(iter, KEY_CAL_TITLE))) {
    strncpy(s_cal_title, t->value->cstring, sizeof(s_cal_title) - 1);
    s_cal_title[sizeof(s_cal_title) - 1] = '\0';
  }

  // Claude usage. Clamped rather than trusted, since the gauge width is
  // computed straight from the figure.
  if ((t = dict_find(iter, KEY_CU_SESSION))) {
    int32_t v = t->value->int32;
    if (v < 0) v = 0; else if (v > 100) v = 100;
    s_cu_session = v;
    persist_write_int(PERSIST_CU_SESSION, s_cu_session);
  }
  if ((t = dict_find(iter, KEY_CU_WEEKLY))) {
    int32_t v = t->value->int32;
    if (v < 0) v = 0; else if (v > 100) v = 100;
    s_cu_weekly = v;
    persist_write_int(PERSIST_CU_WEEKLY, s_cu_weekly);
  }
  if ((t = dict_find(iter, KEY_CU_SESSION_RESET))) {
    strncpy(s_cu_session_reset, t->value->cstring, sizeof(s_cu_session_reset) - 1);
    s_cu_session_reset[sizeof(s_cu_session_reset) - 1] = '\0';
    persist_write_string(PERSIST_CU_SESSION_RESET, s_cu_session_reset);
  }
  if ((t = dict_find(iter, KEY_CU_WEEKLY_RESET))) {
    strncpy(s_cu_weekly_reset, t->value->cstring, sizeof(s_cu_weekly_reset) - 1);
    s_cu_weekly_reset[sizeof(s_cu_weekly_reset) - 1] = '\0';
    persist_write_string(PERSIST_CU_WEEKLY_RESET, s_cu_weekly_reset);
  }
  // An empty string is meaningful here -- it is how the phone says the
  // figures are live again -- so this is copied whenever the key is present.
  if ((t = dict_find(iter, KEY_CU_STATUS))) {
    strncpy(s_cu_status, t->value->cstring, sizeof(s_cu_status) - 1);
    s_cu_status[sizeof(s_cu_status) - 1] = '\0';
  }

  // Slot assignments, range-checked so a stale setting can't index past the
  // content table.
  {
    const uint32_t slot_keys[4]    = { KEY_TILE_A, KEY_TILE_B, KEY_TILE_C, KEY_TILE_D };
    const uint32_t persist_keys[4] = { PERSIST_TILE_A, PERSIST_TILE_B, PERSIST_TILE_C, PERSIST_TILE_D };
    for (int i = 0; i < 4; i++) {
      if ((t = dict_find(iter, slot_keys[i]))) {
        int v = t->value->int32;
        if (v >= 0 && v < CONTENT_COUNT) {
          s_slot[i] = (ContentId)v;
          persist_write_int(persist_keys[i], v);
        }
      }
    }
  }

  if ((t = dict_find(iter, KEY_LOCATION))) {
    strncpy(s_location, t->value->cstring, sizeof(s_location) - 1);
    s_location[sizeof(s_location) - 1] = '\0';
    persist_write_string(PERSIST_LOCATION, s_location);
  }
  if ((t = dict_find(iter, KEY_PHONE_BATTERY)))  s_phone_battery = t->value->int32;
  if ((t = dict_find(iter, KEY_PHONE_CHARGING))) s_phone_charging = (t->value->int32 == 1);

  mark_dirty();
}

static void health_handler(HealthEventType event, void *context) {
  switch (event) {
    case HealthEventMovementUpdate:
      update_steps_data();
      break;
    case HealthEventSleepUpdate:
      update_sleep_data();
      // Last night's sleep intervals are what the resting figure is measured
      // over, so this is the only event that can change it -- and the only
      // place that may bypass the day cache.
      update_hr_resting(true);
      break;
    case HealthEventHeartRateUpdate:
      update_hrm_data();
      update_hr_average();
      break;
    case HealthEventSignificantUpdate:
      update_steps_data();
      update_sleep_data();
      update_hrm_data();
      update_hr_average();
      // NOT force. health_service_events_subscribe() synthesises a
      // SignificantUpdate on every subscribe, so this arm runs on every single
      // launch -- and a watchface relaunches each time the user comes back to
      // it. Forcing here re-ran the full sleep-minute flash scan every time,
      // stepping straight over the day cache and the deferral in init() that
      // exist precisely to stop that. SleepUpdate above is the event that
      // actually means the sleep data changed.
      update_hr_resting(false);
      break;
    default: break;
  }
  mark_dirty();
}

// ─── Window lifecycle ────────────────────────────────────────────────────────
static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);

#if defined(PBL_PLATFORM_EMERY)
  s_font_time       = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_TIME_52));
  s_font_med        = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_BOLD_18));
  s_font_sm         = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_REGULAR_12));
  s_font_sb         = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_SEGOEUISB_14));
  s_font_weather    = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_ICONS_36));
  s_font_icon_tile  = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_ICONS_28));
  s_font_icon_arrow = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_ICONS_24));
  s_font_icon_t2    = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_ICONS_18));
#elif defined(PBL_PLATFORM_BASALT)
  s_font_time       = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_TIME_38));
  s_font_med        = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_BOLD_13));
  s_font_sm         = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_REGULAR_9));
  s_font_sb         = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_SEGOEUISB_10));
  s_font_weather    = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_ICONS_26));
  s_font_icon_tile  = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_ICONS_20));
  s_font_icon_arrow = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_ICONS_17));
  s_font_icon_t2    = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_ICONS_13));
#endif

  s_canvas_layer = layer_create(bounds);
  layer_set_update_proc(s_canvas_layer, canvas_update_proc);
  layer_add_child(root, s_canvas_layer);
}

static void window_unload(Window *window) {
  layer_destroy(s_canvas_layer);
  s_canvas_layer = NULL;   // any timer/event callback that still fires must not deref it
  fonts_unload_custom_font(s_font_time);
  fonts_unload_custom_font(s_font_med);
  fonts_unload_custom_font(s_font_sm);
  fonts_unload_custom_font(s_font_sb);
  fonts_unload_custom_font(s_font_weather);
  fonts_unload_custom_font(s_font_icon_tile);
  fonts_unload_custom_font(s_font_icon_arrow);
  fonts_unload_custom_font(s_font_icon_t2);
}

// ─── Init / deinit ───────────────────────────────────────────────────────────
static void init(void) {
  srand(time(NULL));

  if (persist_exists(PERSIST_ACCENT_R)) {
    s_accent_r = persist_read_int(PERSIST_ACCENT_R);
    s_accent_g = persist_read_int(PERSIST_ACCENT_G);
    s_accent_b = persist_read_int(PERSIST_ACCENT_B);
  }
  s_accent = GColorFromRGB(s_accent_r, s_accent_g, s_accent_b);

  if (persist_exists(PERSIST_THEME))      s_theme_light = (persist_read_int(PERSIST_THEME) == 1);
  if (persist_exists(PERSIST_TEMP_UNIT))  s_temp_unit_fahrenheit = (persist_read_int(PERSIST_TEMP_UNIT) == 1);
  if (persist_exists(PERSIST_DATE_ORDER)) s_date_order_mdy = (persist_read_int(PERSIST_DATE_ORDER) == 1);
  if (persist_exists(PERSIST_WIND_UNIT)) {
    int32_t v = persist_read_int(PERSIST_WIND_UNIT);
    if (v < 0 || v >= WIND_UNIT_COUNT) v = WIND_UNIT_KMH;
    s_wind_unit = (WindUnit)v;
  }
  if (persist_exists(PERSIST_WIDE_SLOT)) {
    int32_t v = persist_read_int(PERSIST_WIDE_SLOT);
    if (v < 0 || v >= WIDE_COUNT) v = WIDE_WEATHER;
    s_wide_slot = (WideSlot)v;
  }
  if (persist_exists(PERSIST_WEEK_REF_DN)) s_week_ref_dn = (long)persist_read_int(PERSIST_WEEK_REF_DN);
  if (persist_exists(PERSIST_WEEK_SRC))   s_week_use_csv = (persist_read_int(PERSIST_WEEK_SRC) == 1);
  if (persist_exists(PERSIST_WEEK_TABLE)) {
    int n = persist_read_data(PERSIST_WEEK_TABLE, s_week_table, sizeof(s_week_table));
    s_week_table_len = (n == WEEK_TABLE_BYTES) ? n : 0;
  }
  if (persist_exists(PERSIST_HRM_LAST))   s_hrm_last = persist_read_int(PERSIST_HRM_LAST);
  if (persist_exists(PERSIST_HR_REST))     s_hr_rest = persist_read_int(PERSIST_HR_REST);
  if (persist_exists(PERSIST_HR_REST_DAY)) s_hr_rest_day = (time_t)persist_read_int(PERSIST_HR_REST_DAY);
  // Restore the average accumulator only if it belongs to today; otherwise
  // leave it zeroed so update_hr_average() rebuilds from this midnight.
  if (persist_exists(PERSIST_HR_DAY)
        && (time_t)persist_read_int(PERSIST_HR_DAY) == time_start_of_today()) {
    s_hr_day     = (time_t)persist_read_int(PERSIST_HR_DAY);
    s_hr_sum     = persist_read_int(PERSIST_HR_SUM);
    s_hr_count   = persist_read_int(PERSIST_HR_COUNT);
    s_hr_scanned = (time_t)persist_read_int(PERSIST_HR_SCANNED);
  }

  // Cached weather/location so the first draw after a restart shows the last
  // known values instead of blanks while the fresh fetch is still in flight.
  if (persist_exists(PERSIST_AQI))          s_aqi          = persist_read_int(PERSIST_AQI);
  if (persist_exists(PERSIST_WMO_ICON))     s_wmo_icon     = persist_read_int(PERSIST_WMO_ICON);
  if (persist_exists(PERSIST_TEMP_HIGH))    s_temp_high    = persist_read_int(PERSIST_TEMP_HIGH);
  if (persist_exists(PERSIST_TEMP_LOW))     s_temp_low     = persist_read_int(PERSIST_TEMP_LOW);
  if (persist_exists(PERSIST_TEMP_CURRENT)) s_temp_current = persist_read_int(PERSIST_TEMP_CURRENT);
  if (persist_exists(PERSIST_SUNRISE_MIN))  s_sunrise_min  = persist_read_int(PERSIST_SUNRISE_MIN);
  if (persist_exists(PERSIST_SUNSET_MIN))   s_sunset_min   = persist_read_int(PERSIST_SUNSET_MIN);
  if (persist_exists(PERSIST_UV_INDEX))     s_uv_index_x10 = persist_read_int(PERSIST_UV_INDEX);
  if (persist_exists(PERSIST_WIND_SPEED))   s_wind_speed   = persist_read_int(PERSIST_WIND_SPEED);
  if (persist_exists(PERSIST_WIND_DIR))     s_wind_dir     = persist_read_int(PERSIST_WIND_DIR);
  if (persist_exists(PERSIST_PRECIP_PROB))  s_precip_prob  = persist_read_int(PERSIST_PRECIP_PROB);
  if (persist_exists(PERSIST_OZONE))        s_ozone        = persist_read_int(PERSIST_OZONE);
  if (persist_exists(PERSIST_FEELS_LIKE))   s_feels_like   = persist_read_int(PERSIST_FEELS_LIKE);
  if (persist_exists(PERSIST_IS_DAY))       s_is_day       = persist_read_int(PERSIST_IS_DAY);
  if (persist_exists(PERSIST_POLLEN_TIER))  s_pollen_tier  = persist_read_int(PERSIST_POLLEN_TIER);
  if (persist_exists(PERSIST_POLLEN_OK))    s_pollen_ok    = (persist_read_int(PERSIST_POLLEN_OK) == 1);
  if (persist_exists(PERSIST_TILE_AVAIL))   s_tile_avail   = persist_read_int(PERSIST_TILE_AVAIL);
  if (persist_exists(PERSIST_CU_SESSION))   s_cu_session   = persist_read_int(PERSIST_CU_SESSION);
  if (persist_exists(PERSIST_CU_WEEKLY))    s_cu_weekly    = persist_read_int(PERSIST_CU_WEEKLY);
  if (persist_exists(PERSIST_CU_SESSION_RESET))
    persist_read_string(PERSIST_CU_SESSION_RESET, s_cu_session_reset, sizeof(s_cu_session_reset));
  if (persist_exists(PERSIST_CU_WEEKLY_RESET))
    persist_read_string(PERSIST_CU_WEEKLY_RESET, s_cu_weekly_reset, sizeof(s_cu_weekly_reset));
  if (persist_exists(PERSIST_LOCATION))     persist_read_string(PERSIST_LOCATION, s_location, sizeof(s_location));
  {
    const uint32_t pk[4] = { PERSIST_TILE_A, PERSIST_TILE_B, PERSIST_TILE_C, PERSIST_TILE_D };
    for (int i = 0; i < 4; i++) {
      if (persist_exists(pk[i])) {
        int v = persist_read_int(pk[i]);
        if (v >= 0 && v < CONTENT_COUNT) s_slot[i] = (ContentId)v;
      }
    }
  }

  memset(s_tile_flipping, false, sizeof(s_tile_flipping));
  memset(s_flip_phase,    0,     sizeof(s_flip_phase));
  memset(s_flip_timer,    0,     sizeof(s_flip_timer));

  app_message_register_inbox_received(inbox_received_handler);
  app_message_open(512, 64);

  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);

  accel_tap_service_subscribe(accel_tap_handler);

  health_service_events_subscribe(health_handler, NULL);

  // manifestVersion 2 lets the user refuse the Health permission outright.
  // Every read below is already guarded by an accessibility check, so a
  // refusal breaks nothing -- but it leaves the figures at their defaults,
  // which would show as a confident "0" steps. Asking the service directly
  // tells the two apart: NoPermission is a refusal, whereas a merely absent
  // Available bit can just mean "no data recorded in this range yet", which
  // is normal at one minute past midnight.
  {
    time_t start = time_start_of_today(), end = time(NULL);
    HealthServiceAccessibilityMask m =
        health_service_metric_accessible(HealthMetricStepCount, start, end);
    s_health_denied = (m & HealthServiceAccessibilityMaskNoPermission) != 0;
    if (s_health_denied) {
      APP_LOG(APP_LOG_LEVEL_WARNING, "Health permission refused; health tiles show n/a");
    }
  }

  // Cheap: single aggregate/peek queries against the health service.
  update_steps_data();
  update_sleep_data();
  update_hrm_data();
  // The two heart-rate figures are NOT primed here. Both read per-minute
  // history out of the health database, and anything on this side of
  // window_stack_push() delays the first frame -- which the user sees as lag
  // every time they return to the watchface from another app, since that
  // relaunches it. Their displayed values were just restored from persist, so
  // the first draw is already correct; the timer only tops them up.
  s_hr_prime_timer = app_timer_register(HR_PRIME_DELAY_MS, hr_prime_callback, NULL);

  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  window_set_window_handlers(s_window, (WindowHandlers){
    .load = window_load, .unload = window_unload,
  });
  window_stack_push(s_window, true);
}

static void deinit(void) {
  tick_timer_service_unsubscribe();
  health_service_events_unsubscribe();
  accel_tap_service_unsubscribe();
  if (s_hr_prime_timer)   app_timer_cancel(s_hr_prime_timer);
  window_destroy(s_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}