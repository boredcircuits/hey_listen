#include <pebble.h>

//#define SCREENSHOT
//#define SCREENSHOT_SONG

#define DEFAULT_STEP_GOAL 10000
#define MIN_ACTIVE_STEPS 500
#define STEP_AVERAGE 14

static Window* s_main_window;

static Layer* s_background_layer;

static BitmapLayer* s_medallions_layer[6];
static GBitmap* s_medallions[6];

static BitmapLayer* s_hours_layer[4];
static GBitmap* s_hours[4];

static BitmapLayer* s_hearts_layer[5];
static GBitmap* s_hearts[5];
static GBitmap* s_hearts_double[5];

static TextLayer* s_date_layer;
static BitmapLayer* s_rupee_layer;
static GBitmap* s_rupee;

static Layer* s_compass_layer;
static GPath* s_compass;

static Layer* s_analog_layer;
static GBitmap* s_hour_hand_l;
static GBitmap* s_hour_hand_r;
static GBitmap* s_min_hand_l;
static GBitmap* s_min_hand_r;
static GBitmap* s_body;

static Layer* s_notes_layer;
static GBitmap* s_clef;
static GBitmap* s_notes_up[7];
static GBitmap* s_notes_down[7];
static GBitmap* s_buttons[9];
static AppTimer* s_timer;

static const GPathInfo COMPASS = {
  .num_points = 3,
  .points = (GPoint[]) {
    {0, -15},
    {7, 15},
    {-7, 15},
  }
};
static const int MEDALLION_RESOURCES[6] = {
  RESOURCE_ID_0_LIGHT,
  RESOURCE_ID_1_FOREST,
  RESOURCE_ID_2_FIRE,
  RESOURCE_ID_3_WATER,
  RESOURCE_ID_4_SPIRIT,
  RESOURCE_ID_5_SHADOW,
};

static const int HOUR_RESOURCES[4] = {
  RESOURCE_ID_TRIFORCE,
  RESOURCE_ID_KOKIRI,
  RESOURCE_ID_GORON,
  RESOURCE_ID_ZORA,
};

static const int HEART_RESOURCES[5] = {
  RESOURCE_ID_HEART_0,
  RESOURCE_ID_HEART_1,
  RESOURCE_ID_HEART_2,
  RESOURCE_ID_HEART_3,
  RESOURCE_ID_HEART_4,
};

static const int HEART_DOUBLE_RESOURCES[5] = {
  RESOURCE_ID_HEART_0_DOUBLE,
  RESOURCE_ID_HEART_1_DOUBLE,
  RESOURCE_ID_HEART_2_DOUBLE,
  RESOURCE_ID_HEART_3_DOUBLE,
  RESOURCE_ID_HEART_4_DOUBLE,
};

static const int NOTE_UP_RESOURCES[] = {
  [1] = RESOURCE_ID_NOTE_8_UP,
  [2] = RESOURCE_ID_NOTE_4_UP,
  [4] = RESOURCE_ID_NOTE_2_UP,
  [6] = RESOURCE_ID_NOTE_2D_UP,
};

static const int NOTE_DOWN_RESOURCES[] = {
  [1] = RESOURCE_ID_NOTE_8_DOWN,
  [2] = RESOURCE_ID_NOTE_4_DOWN,
  [4] = RESOURCE_ID_NOTE_2_DOWN,
  [6] = RESOURCE_ID_NOTE_2D_DOWN,
};

typedef enum {
  Pitch_C1, Pitch_D1, Pitch_E1, Pitch_F1, Pitch_G1, Pitch_A1, Pitch_B1,
  Pitch_C2, Pitch_D2, Pitch_E2, Pitch_F2, Pitch_G2, Pitch_A2,
} Pitch;

static const int BUTTON_RESOURCES[] = {
  [Pitch_D1] = RESOURCE_ID_A,
  [Pitch_F1] = RESOURCE_ID_C_DOWN,
  [Pitch_A1] = RESOURCE_ID_C_RIGHT,
  [Pitch_B1] = RESOURCE_ID_C_LEFT,
  [Pitch_D2] = RESOURCE_ID_C_RIGHT,
};

typedef struct {
  Pitch pitch;
  uint8_t duration;
  bool measure;
} Note;

typedef enum {
  Song_Sun,
  Song_Time,
  Song_Lullaby,
  Song_Sun_N64,
  Song_Time_N64,
  Song_Lullaby_N64,
} Song;

static const struct Song {
  GColor background;
  bool n64;
  uint8_t tempo;
  uint8_t spacing;
  uint8_t length;
  Note* notes;
} SONGS[] = {
  [Song_Sun] = {
    .background = GColorYellow,
    .n64 = false,
    .tempo = 150,
    .spacing = 15,
    .length = 14,
    .notes = (Note[]) {
      {Pitch_A1, 1, true},
      {Pitch_F1, 1, false},
      {Pitch_D2, 2, false},
      {Pitch_A1, 1, false},
      {Pitch_F1, 1, false},
      {Pitch_D2, 2, false},
        
      {Pitch_A1, 1, true},
      {Pitch_C2, 1, false},
      {Pitch_D2, 1, false},
      {Pitch_E2, 1, false},
      {Pitch_F2, 1, false},
      {Pitch_G2, 1, false},
      {Pitch_G2, 1, false},
      {Pitch_G2, 1, false},
    },
  },
  [Song_Time] = {
    .background = GColorElectricBlue,
    .n64 = false,
    .tempo = 85,
    .spacing = 15,
    .length = 17,
    .notes = (Note[]) {
      {Pitch_A1, 2, true},
      {Pitch_D1, 4, false},
      {Pitch_F1, 2, false},
        
      {Pitch_A1, 2, true},
      {Pitch_D1, 4, false},
      {Pitch_F1, 2, false},
        
      {Pitch_A1, 1, true},
      {Pitch_C2, 1, false},
      {Pitch_B1, 2, false},
      {Pitch_G1, 2, false},
      {Pitch_F1, 1, false},
      {Pitch_G1, 1, false},
        
      {Pitch_A1, 2, true},
      {Pitch_D1, 2, false},
      {Pitch_C1, 1, false},
      {Pitch_E1, 1, false},
      {Pitch_D1, 2, false},
    },
  },
  [Song_Lullaby] = {
    .background = GColorShockingPink,
    .n64 = false,
    .tempo = 100,
    .spacing = 10,
    .length = 11,
    .notes = (Note[]) {
      {Pitch_B1, 4, true},
      {Pitch_D2, 2, false},
      {Pitch_A1, 6, false},
        
      {Pitch_B1, 4, true},
      {Pitch_D2, 2, false},
      {Pitch_A1, 6, false},
        
      {Pitch_B1, 4, true},
      {Pitch_D2, 2, false},
      {Pitch_A2, 4, false},
      {Pitch_G2, 2, false},
        
      {Pitch_D2, 6, true},
    },
  },
  [Song_Sun_N64] = {
    .background = GColorWindsorTan,
    .n64 = true,
    .tempo = 150,
    .spacing = 15,
    .length = 12,
    .notes = (Note[]) {
      {Pitch_A1, 1, true},
      {Pitch_F1, 1, false},
      {Pitch_D2, 2, false},
      {Pitch_A1, 1, false},
      {Pitch_F1, 1, false},
      {Pitch_D2, 2, false},
        
      {Pitch_A1, 1, true},
      {Pitch_F1, 1, false},
      {Pitch_D2, 2, false},
      {Pitch_A1, 1, false},
      {Pitch_F1, 1, false},
      {Pitch_D2, 2, false},
    },
  },
  [Song_Time_N64] = {
    .background = GColorWindsorTan,
    .n64 = true,
    .tempo = 85,
    .spacing = 7,
    .length = 12,
    .notes = (Note[]) {
      {Pitch_A1, 2, true},
      {Pitch_D1, 4, false},
      {Pitch_F1, 2, false},
      {Pitch_A1, 2, false},
      {Pitch_D1, 4, false},
      {Pitch_F1, 2, false},
        
      {Pitch_A1, 2, true},
      {Pitch_D1, 4, false},
      {Pitch_F1, 2, false},
      {Pitch_A1, 2, false},
      {Pitch_D1, 4, false},
      {Pitch_F1, 2, false},
    },
  },
  [Song_Lullaby_N64] = {
    .background = GColorWindsorTan,
    .n64 = true,
    .tempo = 100,
    .spacing = 5,
    .length = 12,
    .notes = (Note[]) {
      {Pitch_B1, 4, true},
      {Pitch_D2, 2, false},
      {Pitch_A1, 6, false},
      {Pitch_B1, 4, false},
      {Pitch_D2, 2, false},
      {Pitch_A1, 6, false},
        
      {Pitch_B1, 4, true},
      {Pitch_D2, 2, false},
      {Pitch_A1, 6, false},
      {Pitch_B1, 4, false},
      {Pitch_D2, 2, false},
      {Pitch_A1, 6, false},
    },
  },
};

typedef enum {
  Keys_Weather,
} Keys;

static struct {
  uint16_t hour_angle;
  uint16_t min_angle;
  uint16_t magic;
  CompassHeadingData compass;
  bool backlight;
  const struct Song* song;
  int next_note;
  int measure_start;
} s_state;

static struct {
  int sunrise; // In minutes since midnight
  int sunset; // In minutes since midnight
  time_t received; // last time weather information was received;
} s_weather = {
  .sunrise = 6 * 60, // Default 6 am
  .sunset = 18 * 60, // Default 6 pm
  .received = 0, // Causes an initial request, repeatedly
};

#ifdef PBL_ROUND
// PI = 3? Close enough. Allow 17 pixels per heart.
const int HEART_WIDTH = TRIG_MAX_ANGLE * 17 / 260 / 3;
#endif

// Draws the analog layer
static void update_analog(Layer* layer, GContext* ctx) {
  GRect bounds = layer_get_bounds(layer);
  graphics_context_set_compositing_mode(ctx, GCompOpSet);
  
#ifndef PBL_ROUND
  // Adjust down slightly for the larger triforce
  bounds.origin.y += 45-32;
  bounds.size.h -= 45-32;
#endif
  
  GPoint center = grect_center_point(&bounds);
  GPoint hour_pivot = {23, 123};
  GPoint min_pivot = {23, 123};
  if ( (uint16_t)(s_state.min_angle - s_state.hour_angle) < DEG_TO_TRIGANGLE(180) ) {
    graphics_draw_rotated_bitmap(ctx, s_min_hand_r, min_pivot, s_state.min_angle, center);
    graphics_draw_rotated_bitmap(ctx, s_hour_hand_l, hour_pivot, s_state.hour_angle, center);
  } else {
    graphics_draw_rotated_bitmap(ctx, s_min_hand_l, min_pivot, s_state.min_angle, center);
    graphics_draw_rotated_bitmap(ctx, s_hour_hand_r, hour_pivot, s_state.hour_angle, center);
  }
  
  GRect body_box = {.size = {45, 45}};
  grect_align(&body_box, &bounds, GAlignCenter, false);
  graphics_draw_bitmap_in_rect(ctx, s_body, body_box);
}

// Draws the background
static void update_background(Layer* layer, GContext* ctx) {
  GRect bounds = layer_get_bounds(layer);
  
#ifndef PBL_ROUND
  // Adjust down slightly for the larger triforce
  bounds.origin.y += 45-32;
  bounds.size.h -= 45-32;
#endif
  
  // Medallion outlines
  for ( unsigned i = 0; i < 6; i++ ) {
#ifdef PBL_ROUND
    GRect box = grect_centered_from_polar(grect_crop(bounds, 70), GOvalScaleModeFitCircle, TRIG_MAX_ANGLE * i / 6, (GSize){32, 32});
#else
    GRect box = grect_centered_from_polar(grect_crop(bounds, 50), GOvalScaleModeFitCircle, TRIG_MAX_ANGLE * i / 6, (GSize){32, 32});
#endif
    graphics_context_set_stroke_color(ctx, GColorBlack);
    graphics_draw_circle(ctx, grect_center_point(&box), 15);
  }
  
  // Magic meter
#ifdef PBL_ROUND
  // Start at 45 degrees, +/- 2 1/2 hearts
  uint16_t start = DEG_TO_TRIGANGLE(45) - HEART_WIDTH * 2 - HEART_WIDTH / 2;
  uint16_t end = DEG_TO_TRIGANGLE(45) + HEART_WIDTH * 2 + HEART_WIDTH / 2;
  uint16_t border = 240;
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_radial(ctx, grect_crop(bounds, 6), GOvalScaleModeFitCircle, 13, start, end);
  
  uint16_t range = (end - start) - (border * 2);
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_radial(ctx, grect_crop(bounds, 9), GOvalScaleModeFitCircle, 7, start + border, start + border + range);
  
  uint16_t filled = range * s_state.magic / 100;
  graphics_context_set_fill_color(ctx, GColorGreen);
  graphics_fill_radial(ctx, grect_crop(bounds, 9), GOvalScaleModeFitCircle, 7, start + border, start + border + filled);
#else
  int16_t width = 13 + 15 * 4;
  graphics_context_set_fill_color(ctx, GColorWhite);
  GRect outline = {.origin = {5, 20}, .size = {width, 13}};
  graphics_fill_rect(ctx, outline, 0, GCornerNone);
  
  uint16_t range = width - 6;
  graphics_context_set_fill_color(ctx, GColorBlack);
  GRect empty = {.origin = {8, 23}, .size = {range, 13 - 6}};
  graphics_fill_rect(ctx, empty, 0, GCornerNone);
  
  uint16_t filled = range * s_state.magic / 100;
  graphics_context_set_fill_color(ctx, GColorGreen);
  GRect magic = {.origin = {8, 23}, .size = {filled, 13 - 6}};
  graphics_fill_rect(ctx, magic, 0, GCornerNone);
#endif
}

// Draws the compass
static void update_compass(Layer* layer, GContext* ctx) {
  if ( !s_state.backlight || 
       s_state.compass.compass_status == CompassStatusUnavailable ||
       s_state.compass.compass_status == CompassStatusDataInvalid)
    return;
  
  GRect bounds = layer_get_bounds(layer);
  GPoint center = grect_center_point(&bounds);
  graphics_context_set_stroke_color(ctx, GColorBlack);
  graphics_context_set_fill_color(ctx, GColorYellow);
  gpath_move_to(s_compass, center);
  gpath_rotate_to(s_compass, TRIG_MAX_ANGLE - s_state.compass.true_heading);
  gpath_draw_filled(ctx, s_compass);
  gpath_draw_outline(ctx, s_compass);
}

// Draws the notes layer
static void update_notes(Layer* layer, GContext* ctx) {
  GRect bounds = layer_get_bounds(layer);
  int center = bounds.origin.y + bounds.size.h / 2;
  graphics_context_set_compositing_mode(ctx, GCompOpSet);
  
  // Background
  graphics_context_set_stroke_width(ctx, 3);
  graphics_context_set_stroke_color(ctx, GColorBlack);
  graphics_context_set_fill_color(ctx, s_state.song->background);
  graphics_fill_rect(ctx, bounds, 10, GCornersAll);
  graphics_draw_round_rect(ctx, bounds, 10);
  
  // Music staff
  graphics_context_set_stroke_width(ctx, 1);
  int16_t left = bounds.origin.x + 10;
  int16_t right = left + bounds.size.w - 15;
  for ( int i = -2; i < 3; i++ ) {
    int16_t y = center + i * 6;
    graphics_draw_line(ctx, (GPoint){left, y}, (GPoint){right, y});
  }
  
  GRect clef_box = {.size = {20, 50}};
  grect_align(&clef_box, &bounds, GAlignLeft, false);
  clef_box.origin.x += 5;
  graphics_draw_bitmap_in_rect(ctx, s_clef, clef_box);
  
  // Notes
  int beat = 0;
  for ( int i = s_state.measure_start; i < s_state.next_note; i++ ) {
    Note* note = &s_state.song->notes[i];
    GRect note_box = {.size = {13, 24}};
    grect_align(&note_box, &bounds, GAlignBottomLeft, false);
    note_box.origin.x += 30;
    note_box.origin.x += s_state.song->spacing * beat;
    note_box.origin.y -= 3 * note->pitch;
    beat += note->duration;
    
    if ( s_state.song->n64 ) {
      note_box.origin.y += -3;
      graphics_draw_bitmap_in_rect(ctx, s_buttons[note->pitch], note_box);
    } else if ( note->pitch < Pitch_B1 ) {
      note_box.origin.y += -6;
      graphics_draw_bitmap_in_rect(ctx, s_notes_up[note->duration], note_box);
    }
    else {
      note_box.origin.y += 12;
      graphics_draw_bitmap_in_rect(ctx, s_notes_down[note->duration], note_box);
    }
    
    if ( note->pitch == Pitch_C1 )
      graphics_draw_line(ctx, (GPoint){note_box.origin.x - 3, center + 3 * 6}, (GPoint){note_box.origin.x + 10, center + 3 * 6});
    if ( note->pitch == Pitch_A2 )
      graphics_draw_line(ctx, (GPoint){note_box.origin.x - 3, center - 3 * 6}, (GPoint){note_box.origin.x + 10, center - 3 * 6});
  }
}

// Final timer handler to hide the notes
static void timer_handler_final(void* data) {
  s_timer = NULL;
  layer_set_hidden(s_notes_layer, true);
}

// Handles timer updates
static void timer_handler(void* data) {
  if ( s_state.next_note >= s_state.song->length ) {
    // Song done, close window after 3 more seconds
    s_timer = app_timer_register(3000, timer_handler_final, NULL);
    return;
  }
  
  if ( s_state.song->notes[s_state.next_note].measure )
    s_state.measure_start = s_state.next_note;
  
  uint32_t timeout = 60 * 1000 * s_state.song->notes[s_state.next_note].duration / s_state.song->tempo / 2;
  s_timer = app_timer_register(timeout, timer_handler, NULL);
  
  s_state.next_note++;
  layer_mark_dirty(s_notes_layer);
}

// Starts playing a song
static void play_song(Song song) {
  s_state.song = &SONGS[song];
  s_state.next_note = 0;
  s_timer = app_timer_register(0, timer_handler, NULL);
  layer_set_hidden(s_notes_layer, false);
}

// Computes a step goal from user's history
static uint32_t step_goal(void) {
  if ( !health_service_metric_accessible(HealthMetricStepCount, time(NULL), time(NULL)) )
    return DEFAULT_STEP_GOAL;

  time_t today_start = time_start_of_today();
  int total_steps = 0;
  int valid_days_count = 0;

  for (int i = 1; i <= STEP_AVERAGE; i++) {
    time_t day_start = today_start - (i * SECONDS_PER_DAY);
    time_t day_end = day_start + SECONDS_PER_DAY - 1;

    HealthValue day_steps = health_service_sum(HealthMetricStepCount, day_start, day_end);

    // Only count days where the user actively wore the watch
    if ( day_steps > MIN_ACTIVE_STEPS ) {
      total_steps += day_steps;
      valid_days_count++;
    }
  }

  if ( valid_days_count == 0 )
    return DEFAULT_STEP_GOAL;

  return total_steps / valid_days_count;
}

// Request weather update
static void request_weather() {
  DictionaryIterator *iter;
  if (app_message_outbox_begin(&iter) == APP_MSG_OK) {
    dict_write_uint8(iter, 0, 0);
    app_message_outbox_send();
  }
}

// Handles time updates
static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
#ifdef SCREENSHOT
  tick_time->tm_hour = 10;
  tick_time->tm_min = 8;
  tick_time->tm_mday = 23;
#endif
#ifdef SCREENSHOT_SONG
  play_song(Song_Time_N64);
#endif
  
  s_state.min_angle = TRIG_MAX_ANGLE * tick_time->tm_min / 60;
  s_state.hour_angle = (TRIG_MAX_ANGLE * tick_time->tm_hour + s_state.min_angle) / 12;
  layer_mark_dirty(s_analog_layer);
  
  static char date[3];
  strftime(date, sizeof(date), "%d", tick_time);
  text_layer_set_text(s_date_layer, date);
  
  // Enable visible medallions
  uint32_t steps = health_service_sum_today(HealthMetricStepCount);
  uint32_t goal = step_goal();
  uint32_t each_medallion = goal / 6;
  
#ifdef SCREENSHOT
  steps = 10000;
#endif
  
  for ( int i = 0; i < 6; i++ )
    layer_set_hidden(bitmap_layer_get_layer(s_medallions_layer[i]), steps < (i + 1) * each_medallion);
  
  // Request sunrise and sunset at least once per day
  if ( time(NULL) > s_weather.received + 24 * 60 * 60 )
    request_weather();
  
  // Set magic meter according to percent through day
  int now = tick_time->tm_hour * 60 + tick_time->tm_min;
  
  if ( s_weather.sunset == s_weather.sunrise || now < s_weather.sunrise || now > s_weather.sunset )
    s_state.magic = 0;
  else
    s_state.magic = (s_weather.sunset - now) * 100 / (s_weather.sunset - s_weather.sunrise);
  layer_mark_dirty(s_background_layer);
  
  // Play a song on the hour
  if ( tick_time->tm_min == 0 )
    play_song(Song_Time_N64);
  
  // Play a song at sunrise and sunset
  if ( now == s_weather.sunrise ) {
    play_song(Song_Sun_N64);
    if ( !quiet_time_is_active() )
      vibes_double_pulse();
  }
  
  if ( now == s_weather.sunset ) {
    play_song(Song_Lullaby_N64);
    if ( !quiet_time_is_active() )
      vibes_double_pulse();
  }
}

// Handles battery updates
static void battery_handler(BatteryChargeState state) {
  for ( int i = 0; i < 5; i++ ) {
    // Portion of the heart to show
    int portion = state.charge_percent / 5 - (i * 4);
    // Clamp to [0, 4]
    portion = (portion < 0) ? 0 : (portion > 4 ? 4 : portion);
    // Show that heart
    if ( state.is_plugged )
      bitmap_layer_set_bitmap(s_hearts_layer[i], s_hearts_double[portion]);
    else
      bitmap_layer_set_bitmap(s_hearts_layer[i], s_hearts[portion]);
  }
}

// Handles compass updates
static void compass_handler(CompassHeadingData data) {
#ifdef SCREENSHOT
  data.true_heading = DEG_TO_TRIGANGLE(337);
  data.compass_status = CompassStatusCalibrated;
#endif
  
  s_state.compass = data;
  layer_mark_dirty(s_compass_layer);
}

// Handles backlight updates
static void backlight_handler(bool on) {
  s_state.backlight = on;
  
  if ( on )
    compass_service_subscribe(compass_handler);
  else
    compass_service_unsubscribe();
  
  layer_mark_dirty(s_compass_layer);
}

// Converts a timestamp to the minutes since midnight
static int to_minutes(time_t timestamp) {
  struct tm* time = localtime(&timestamp);
  return time->tm_hour * 60 + time->tm_min;
}

// Handles messages from the phone
static void inbox_received_handler(DictionaryIterator* iter, void* context) {
  Tuple* sunrise = dict_find(iter, MESSAGE_KEY_SUNRISE);
  if ( sunrise )
    s_weather.sunrise = to_minutes(sunrise->value->uint32);
  
  Tuple* sunset = dict_find(iter, MESSAGE_KEY_SUNSET);
  if ( sunset )
    s_weather.sunset = to_minutes(sunset->value->uint32);
  
  s_weather.received = time(NULL);
  
  persist_write_data(Keys_Weather, &s_weather, sizeof(s_weather));
}

// Creates a bitmap layer
static BitmapLayer* make_bitmap_layer(Layer* parent, GRect box, GBitmap* bitmap) {
  BitmapLayer* layer = bitmap_layer_create(box);
  bitmap_layer_set_bitmap(layer, bitmap);
  bitmap_layer_set_compositing_mode(layer, GCompOpSet);
  layer_add_child(parent, bitmap_layer_get_layer(layer));
  return layer;
}

// Loads everything
static void main_window_load(Window* window) {
  Layer* window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);
#ifndef PBL_ROUND
  GRect adjusted_bounds = bounds;
#endif
  
  // Read saved data
  if ( persist_exists(Keys_Weather) )
    persist_read_data(Keys_Weather, &s_weather, sizeof(s_weather));

  // Background layer
  {
    s_background_layer = layer_create(bounds);
    layer_set_update_proc(s_background_layer, update_background);
    layer_add_child(window_layer, s_background_layer);
  }
  
  // Hour marks
  for ( unsigned i = 0; i < 4; i++ ) {
#ifdef PBL_ROUND
    GRect box = grect_centered_from_polar(grect_crop(bounds, 23), GOvalScaleModeFitCircle, TRIG_MAX_ANGLE * i / 4, (GSize){45, 45});
#else
    GAlign alignments[] = { GAlignTop, GAlignRight, GAlignBottom, GAlignLeft };
    GRect box = (GRect){.size = i == 0 ? (GSize){45, 45} : (GSize){32, 32}};
    grect_align(&box, &adjusted_bounds, alignments[i], false);
    if ( i == 0 ) {
      // Adjust down slightly for the larger triforce
      adjusted_bounds.origin.y += 45-32;
      adjusted_bounds.size.h -= 45-32;
    }
#endif
    
    s_hours[i] = gbitmap_create_with_resource(HOUR_RESOURCES[i]);
    s_hours_layer[i] = make_bitmap_layer(window_layer, box, s_hours[i]);
  }
  
  // Medallions (hidden by default)
  for ( unsigned i = 0; i < 6; i++ ) {
#ifdef PBL_ROUND
    GRect box = grect_centered_from_polar(grect_crop(bounds, 70), GOvalScaleModeFitCircle, TRIG_MAX_ANGLE * i / 6, (GSize){32, 32});
#else
    GRect box = grect_centered_from_polar(grect_crop(adjusted_bounds, 50), GOvalScaleModeFitCircle, TRIG_MAX_ANGLE * i / 6, (GSize){32, 32});
#endif
    
    s_medallions[i] = gbitmap_create_with_resource(MEDALLION_RESOURCES[i]);
    s_medallions_layer[i] = make_bitmap_layer(window_layer, box, s_medallions[i]);
    layer_set_hidden(bitmap_layer_get_layer(s_medallions_layer[i]), true);
  }
  
  // Hearts
  for ( int i = 0; i < 5; i++ ) {
#ifdef PBL_ROUND
    // Center 7/8ths around circle, back around by two hearts
    int start = DEG_TO_TRIGANGLE(315) - HEART_WIDTH * 2;
    GRect box = grect_centered_from_polar(grect_crop(bounds, 13), GOvalScaleModeFitCircle, start + HEART_WIDTH * i, (GSize){13, 13});
#else
    GRect box = {.origin = {5 + 15 * i, 5}, .size = {13, 13}};
#endif
    s_hearts[i] = gbitmap_create_with_resource(HEART_RESOURCES[i]);
    s_hearts_double[i] = gbitmap_create_with_resource(HEART_DOUBLE_RESOURCES[i]);
    s_hearts_layer[i] = make_bitmap_layer(window_layer, box, s_hearts[i]);
  }
  
  // Date
  {
#ifdef PBL_ROUND
    GRect rupee_box = grect_centered_from_polar(grect_crop(bounds, 18), GOvalScaleModeFitCircle, DEG_TO_TRIGANGLE(225+8), (GSize){21, 26});
    GRect date_box = grect_centered_from_polar(grect_crop(bounds, 18), GOvalScaleModeFitCircle, DEG_TO_TRIGANGLE(225-8), (GSize){30, 30});
#else
    GRect rupee_box = {.size = {21, 26}};
    GRect date_box = {.size = {35, 35}};
    grect_align(&rupee_box, &bounds, GAlignBottomLeft, false);
    grect_align(&date_box, &bounds, GAlignBottomLeft, false);
    rupee_box.origin.y -= 5;
    date_box.origin.x += 25;
    date_box.origin.y += 2;
#endif
  
    s_rupee = gbitmap_create_with_resource(RESOURCE_ID_RUPEE);
    s_rupee_layer = make_bitmap_layer(window_layer, rupee_box, s_rupee);

    s_date_layer = text_layer_create(date_box);
    text_layer_set_background_color(s_date_layer, GColorClear);
    text_layer_set_text_color(s_date_layer, GColorKellyGreen);
    text_layer_set_font(s_date_layer, fonts_get_system_font(FONT_KEY_ROBOTO_CONDENSED_21));
    layer_add_child(window_layer, text_layer_get_layer(s_date_layer));
  }
  
  // Compass
  {
#ifdef PBL_ROUND
    GRect compass_box = grect_centered_from_polar(grect_crop(bounds, 18), GOvalScaleModeFitCircle, DEG_TO_TRIGANGLE(135), (GSize){30, 30});
#else
    GRect compass_box = {.size = {30, 30}};
    grect_align(&compass_box, &bounds, GAlignBottomRight, false);
    compass_box.origin.x -= 5;
    compass_box.origin.y -= 5;
#endif
  
    s_compass = gpath_create(&COMPASS);

    s_compass_layer = layer_create(compass_box);
    layer_set_update_proc(s_compass_layer, update_compass);
    layer_add_child(window_layer, s_compass_layer);
  }
  
  // Hands
  {
    s_hour_hand_l = gbitmap_create_with_resource(RESOURCE_ID_HOUR_WING_L);
    s_hour_hand_r = gbitmap_create_with_resource(RESOURCE_ID_HOUR_WING_R);
    s_min_hand_l = gbitmap_create_with_resource(RESOURCE_ID_MINUTE_WING_L);
    s_min_hand_r = gbitmap_create_with_resource(RESOURCE_ID_MINUTE_WING_R);
    s_body = gbitmap_create_with_resource(RESOURCE_ID_BODY);

    s_analog_layer = layer_create(bounds);
    layer_set_update_proc(s_analog_layer, update_analog);
    layer_add_child(window_layer, s_analog_layer);

    // Notes
    GRect note_bounds = {.size = {150, 55}};
    grect_align(&note_bounds, &bounds, GAlignCenter, false);
    note_bounds.origin.y += 50;
    s_notes_layer = layer_create(note_bounds);
    layer_set_update_proc(s_notes_layer, update_notes);
    layer_set_hidden(s_notes_layer, true);
    layer_add_child(window_layer, s_notes_layer);

    s_clef = gbitmap_create_with_resource(RESOURCE_ID_CLEF);
    for ( int i = 0; i < 7; i++ ) {
      if ( NOTE_UP_RESOURCES[i] != 0 )
        s_notes_up[i] = gbitmap_create_with_resource(NOTE_UP_RESOURCES[i]);
      if ( NOTE_DOWN_RESOURCES[i] != 0 )
        s_notes_down[i] = gbitmap_create_with_resource(NOTE_DOWN_RESOURCES[i]);
    }
  
    for ( int i = 0; i < 9; i++ )
      if ( BUTTON_RESOURCES[i] != 0 )
        s_buttons[i] = gbitmap_create_with_resource(BUTTON_RESOURCES[i]);
  }
    
  // Register with services
  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  battery_state_service_subscribe(battery_handler);
  compass_service_set_heading_filter(DEG_TO_TRIGANGLE(5));
  backlight_service_subscribe(backlight_handler);
  app_message_register_inbox_received(inbox_received_handler);
  app_message_open(256, 266);
  
  // Initialize state
  time_t now = time(NULL);
  struct tm* tick_time = localtime(&now);
  tick_handler(tick_time, MINUTE_UNIT);
  battery_handler(battery_state_service_peek());
  CompassHeadingData compass_data;
  compass_service_peek(&compass_data);
  compass_handler(compass_data);
  backlight_handler(light_is_on());
}

// Unloads everything
static void main_window_unload(Window* window) {
  tick_timer_service_unsubscribe();
  battery_state_service_unsubscribe();
  compass_service_unsubscribe();
  backlight_service_unsubscribe();
  
  layer_destroy(s_background_layer);
  
  for ( unsigned i = 0; i < 4; i++ ) {
    bitmap_layer_destroy(s_hours_layer[i]);
    gbitmap_destroy(s_hours[i]);
  }
  
  for ( unsigned i = 0; i < 6; i++ ) {
    bitmap_layer_destroy(s_medallions_layer[i]);
    gbitmap_destroy(s_medallions[i]);
  }
  
  for ( int i = 0; i < 5; i++ ) {
    bitmap_layer_destroy(s_hearts_layer[i]);
    gbitmap_destroy(s_hearts[i]);
    gbitmap_destroy(s_hearts_double[i]);
  }
  
  bitmap_layer_destroy(s_rupee_layer);
  gbitmap_destroy(s_rupee);
  text_layer_destroy(s_date_layer);
  
  layer_destroy(s_compass_layer);
  gpath_destroy(s_compass);
  
  layer_destroy(s_analog_layer);
  gbitmap_destroy(s_hour_hand_l);
  gbitmap_destroy(s_hour_hand_r);
  gbitmap_destroy(s_min_hand_l);
  gbitmap_destroy(s_min_hand_r);
  gbitmap_destroy(s_body);
  
  gbitmap_destroy(s_clef);
  for ( int i = 0; i < 7; i++ ) {
    if ( s_notes_up[i] )
      gbitmap_destroy(s_notes_up[i]);
    if ( s_notes_down[i] )
      gbitmap_destroy(s_notes_down[i]);
  }
  for ( int i = 0; i < 9; i++ )
    if ( s_buttons[i] )
      gbitmap_destroy(s_buttons[i]);
  layer_destroy(s_notes_layer);
  
  if ( s_timer )
    app_timer_cancel(s_timer);
}

// Window initialization
static void init() {
  // Create main Window element and assign to pointer
  s_main_window = window_create();

  // Set the background color
  window_set_background_color(s_main_window, GColorDarkGreen);

  // Set handlers to manage the elements inside the Window
  window_set_window_handlers(s_main_window, (WindowHandlers) {
    .load = main_window_load,
    .unload = main_window_unload
  });

  // Show the Window on the watch, with animated=true
  window_stack_push(s_main_window, true);
}

// Window deinitialization
static void deinit() {
  window_destroy(s_main_window);
}

// Main loop
int main(void) {
  init();
  app_event_loop();
  deinit();
}