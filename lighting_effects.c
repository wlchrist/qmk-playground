#include QMK_KEYBOARD_H

#include <math.h>

#include "lighting_effects.h"

// ─── RGB color definitions ───────────────────────────────────────────────────
#define BASE_R  13
#define BASE_G  71
#define BASE_B  161

#define WAKE_PEAK_R  255
#define WAKE_PEAK_G  255
#define WAKE_PEAK_B  255

#define HIGH_R  255
#define HIGH_G  138
#define HIGH_B  101

#define REACT_R 255
#define REACT_G 255
#define REACT_B 255

// ─── LED counts ──────────────────────────────────────────────────────────────
#define KEY_COUNT   67
#define SIDE_FIRST  67
#define SIDE_COUNT  38

// ─── Timing constants ────────────────────────────────────────────────────────
#define REACT_FADE_MS     450

#define IDLE_TIMEOUT_MS   60000
#define IDLE_PERIOD_MS    15000
#define IDLE_MIN          0.08f
#define IDLE_MAX          1.00f

// Easter egg timing — intervals are randomized within these ranges
// All in milliseconds, measured from when idle breathing began
#define EGG_PERIM_MIN     30000
#define EGG_PERIM_MAX     60000

#define EGG_TWOPULSE_MIN  45000
#define EGG_TWOPULSE_MAX  90000

#define EGG_RIPPLE_MIN    20000
#define EGG_RIPPLE_MAX    40000

#define EGG_BOUNCE_MIN    60000
#define EGG_BOUNCE_MAX    120000

// Easter egg durations
#define EGG_PERIM_MS      3000
#define EGG_TWOPULSE_MS   3500
#define EGG_BOUNCE_MAX_MS 12000
#define BALL_DAMPING      0.9992f
#define BALL_STOP_THRESH  0.0003f
#define BALL_STOP_FADE_MS 600
#define BALL_STEP_MS      16

// ─── State ───────────────────────────────────────────────────────────────────
static uint32_t key_press_time[KEY_COUNT] = {0};
static uint32_t last_activity_ms = 0;

static int8_t led_to_row[KEY_COUNT];
static int8_t led_to_col[KEY_COUNT];

static bool anim_active = false;
static uint32_t anim_start_ms = 0;

static bool wake_active = false;
static uint32_t wake_start_ms = 0;

static bool fn_locked = false;
static bool fn_active = false;

static float key_dist_center[KEY_COUNT];

typedef enum {
    EGG_NONE = 0,
    EGG_PERIM,
    EGG_TWOPULSE,
    EGG_RIPPLE,
    EGG_BOUNCE,
} egg_type_t;

static egg_type_t egg_active = EGG_NONE;
static uint32_t egg_start_ms = 0;

static float ball_x = 0.5f;
static float ball_y = 0.5f;
static float ball_vx = 0.0f;
static float ball_vy = 0.0f;
static uint32_t ball_last_ms = 0;
static float ball_trail_x[3] = {0};
static float ball_trail_y[3] = {0};
static float ball_speed = 0.0f;
static bool ball_stopping = false;
static uint32_t ball_stop_ms = 0;

static uint32_t egg_perim_next = 0;
static uint32_t egg_twopulse_next = 0;
static uint32_t egg_ripple_next = 0;
static uint32_t egg_bounce_next = 0;
static bool egg_timers_set = false;

static float wave_curr[5][15];
static float wave_prev[5][15];
static uint32_t wave_last_step_ms = 0;

#define WAVE_STEP_MS 16
#define WAVE_DAMPING 0.88f

static const int8_t led_map[5][15] = {
    { 0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14},
    {15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29},
    {30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, -1, 42, 43},
    {44, -1, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57},
    {58, 59, 60, -1, -1, -1, 61, -1, -1, -1, 62, 63, 64, 65, 66},
};

static const float key_x[KEY_COUNT] = {
    0.000f, 0.067f, 0.133f, 0.200f, 0.267f, 0.333f, 0.400f, 0.467f,
    0.533f, 0.600f, 0.667f, 0.733f, 0.800f, 0.900f, 1.000f,
    0.017f, 0.100f, 0.167f, 0.233f, 0.300f, 0.367f, 0.433f, 0.500f,
    0.567f, 0.633f, 0.700f, 0.767f, 0.833f, 0.917f, 1.000f,
    0.025f, 0.117f, 0.183f, 0.250f, 0.317f, 0.383f, 0.450f, 0.517f,
    0.583f, 0.650f, 0.717f, 0.783f, 0.892f, 1.000f,
    0.042f, 0.150f, 0.217f, 0.283f, 0.350f, 0.417f, 0.483f, 0.550f,
    0.617f, 0.683f, 0.750f, 0.858f, 0.942f, 1.000f,
    0.008f, 0.092f, 0.175f, 0.425f, 0.675f, 0.758f, 0.867f, 0.933f, 1.000f,
};

static const float key_y[KEY_COUNT] = {
    0.000f,0.000f,0.000f,0.000f,0.000f,0.000f,0.000f,0.000f,
    0.000f,0.000f,0.000f,0.000f,0.000f,0.000f,0.000f,
    0.250f,0.250f,0.250f,0.250f,0.250f,0.250f,0.250f,0.250f,
    0.250f,0.250f,0.250f,0.250f,0.250f,0.250f,0.250f,
    0.500f,0.500f,0.500f,0.500f,0.500f,0.500f,0.500f,0.500f,
    0.500f,0.500f,0.500f,0.500f,0.500f,0.500f,
    0.750f,0.750f,0.750f,0.750f,0.750f,0.750f,0.750f,0.750f,
    0.750f,0.750f,0.750f,0.750f,0.750f,0.750f,
    1.000f,1.000f,1.000f,1.000f,1.000f,1.000f,1.000f,1.000f,1.000f,
};

#define SIDE_HALF_PERIM  15.628f
#define SIDE_START_IDX   26

static const float side_fwd_dist[SIDE_COUNT] = {
    0.000f, 0.873f, 1.745f, 2.618f, 3.490f, 4.363f, 5.099f, 5.821f,
    6.571f, 7.321f, 8.071f, 8.790f,10.257f,11.007f,11.757f,12.507f,
   13.257f,14.007f,14.757f,15.507f,16.257f,17.007f,17.757f,18.507f,
   19.257f,20.007f,20.630f,21.380f,22.130f,22.830f,23.602f,24.375f,
   25.147f,25.869f,26.591f,27.341f,28.091f,28.841f
};

static const float side_bwd_dist[SIDE_COUNT] = {
    0.000f, 0.872f, 1.744f, 2.617f, 3.489f, 4.362f, 5.234f, 6.107f,
    6.843f, 7.565f, 8.315f, 9.065f, 9.815f,10.534f,12.217f,12.837f,
   13.500f,14.250f,15.000f,15.750f,16.500f,17.250f,17.922f,18.644f,
   19.394f,20.144f,20.894f,21.766f,22.639f,23.511f,24.384f,25.119f,
   25.841f,26.591f,27.341f,28.091f,28.841f,29.581f
};

#define ANIM_DURATION_MS  1800
#define ANIM_TRAIL_MS     350
#define ANIM_FADE_MS      400
#define ANIM_TOTAL_MS     (ANIM_DURATION_MS + ANIM_FADE_MS)

#define WAKE_RISE_MS  250
#define WAKE_FALL_MS  550
#define WAKE_TOTAL_MS (WAKE_RISE_MS + WAKE_FALL_MS)

#define ORIGIN_X 0.433f
#define ORIGIN_Y 0.000f
#define MAX_DIST 1.150f

static uint32_t rng_state = 12345;
static uint32_t prng_next(void) {
    rng_state = rng_state * 1664525 + 1013904223;
    return rng_state;
}

static uint32_t prng_range(uint32_t min, uint32_t max) {
    return min + (prng_next() % (max - min));
}

static inline uint8_t lerp8(uint8_t a, uint8_t b, uint8_t t) {
    return (uint8_t)(((uint16_t)a * (255 - t) + (uint16_t)b * t) / 255);
}

static inline uint8_t scale8(uint8_t v, float brightness) {
    return (uint8_t)(v * brightness);
}

static inline void set_egg_color(uint8_t led, float strength,
                                 uint8_t base_r, uint8_t base_g, uint8_t base_b) {
    uint8_t t = (uint8_t)(strength * 255.0f);
    uint8_t r = lerp8(base_r, HIGH_R, t);
    uint8_t g = lerp8(base_g, HIGH_G, t);
    uint8_t b = lerp8(base_b, HIGH_B, t);
    rgb_matrix_set_color(led, r, g, b);
}

static void wave_grid_clear(void) {
    for (uint8_t i = 0; i < 5; i++) {
        for (uint8_t j = 0; j < 15; j++) {
            wave_curr[i][j] = 0.0f;
            wave_prev[i][j] = 0.0f;
        }
    }
}

static void wave_inject(uint8_t row, uint8_t col) {
    if (row < 5 && col < 15) {
        wave_curr[row][col] = 1.0f;
    }
}

static void wave_step(void) {
    for (uint8_t i = 0; i < 5; i++) {
        for (uint8_t j = 0; j < 15; j++) {
            float sum = 0.0f;
            if (i > 0) sum += wave_prev[i - 1][j];
            if (i < 4) sum += wave_prev[i + 1][j];
            if (j > 0) sum += wave_prev[i][j - 1];
            if (j < 14) sum += wave_prev[i][j + 1];
            wave_curr[i][j] = (sum / 2.0f) - wave_curr[i][j];
            wave_curr[i][j] *= WAVE_DAMPING;
            if (wave_curr[i][j] > 1.0f) wave_curr[i][j] = 1.0f;
            if (wave_curr[i][j] < -0.1f) wave_curr[i][j] = -0.1f;
        }
    }

    for (uint8_t i = 0; i < 5; i++) {
        for (uint8_t j = 0; j < 15; j++) {
            float tmp = wave_prev[i][j];
            wave_prev[i][j] = wave_curr[i][j];
            wave_curr[i][j] = tmp;
        }
    }
}

void lighting_handle_keypress(uint8_t row, uint8_t col) {
    if (anim_active) {
        anim_active = false;
    }

    last_activity_ms = timer_read32();
    egg_active = EGG_NONE;
    egg_timers_set = false;

    if (row < 5 && col < 15) {
        int8_t led = led_map[row][col];
        if (led >= 0 && led < (int8_t)KEY_COUNT) {
            key_press_time[(uint8_t)led] = timer_read32();
        }
    }
}

void lighting_set_fn_active(bool active) {
    fn_active = active;
}

void lighting_set_fn_locked(bool locked) {
    fn_locked = locked;
}

void lighting_post_init(void) {
    wait_ms(500);

    for (uint8_t i = 0; i < KEY_COUNT; i++) {
        led_to_row[i] = -1;
        led_to_col[i] = -1;
        for (uint8_t r = 0; r < 5; r++) {
            for (uint8_t c = 0; c < 15; c++) {
                if (led_map[r][c] == (int8_t)i) {
                    led_to_row[i] = r;
                    led_to_col[i] = c;
                }
            }
        }
    }

    for (uint8_t i = 0; i < KEY_COUNT; i++) {
        float dx = key_x[i] - ORIGIN_X;
        float dy = (key_y[i] - ORIGIN_Y) * 0.75f;
        key_dist_center[i] = sqrtf(dx * dx + dy * dy);
    }

    rgb_matrix_mode_noeeprom(RGB_MATRIX_SOLID_COLOR);
    rgb_matrix_sethsv_noeeprom(213, 236, 161);
    anim_active = true;
    anim_start_ms = timer_read32();
    last_activity_ms = timer_read32();
    rng_state = timer_read32();
    wave_grid_clear();
}

void lighting_wakeup_init(void) {
    rgb_matrix_mode_noeeprom(RGB_MATRIX_SOLID_COLOR);
    rgb_matrix_sethsv_noeeprom(213, 236, 161);
    wake_active = true;
    wake_start_ms = timer_read32();
    last_activity_ms = timer_read32();
    egg_active = EGG_NONE;
    egg_timers_set = false;
    wave_grid_clear();
}

bool lighting_rgb_matrix_indicators(void) {
    uint32_t now = timer_read32();

    if (anim_active) {
        uint32_t elapsed = timer_elapsed32(anim_start_ms);
        if (elapsed >= ANIM_TOTAL_MS) {
            anim_active = false;
        } else if (elapsed >= ANIM_DURATION_MS) {
            rgb_matrix_set_color_all(BASE_R, BASE_G, BASE_B);
            return false;
        } else {
            float progress = (float)elapsed / (float)ANIM_DURATION_MS;
            float wave_radius = progress * MAX_DIST;
            float trail_dist = ((float)ANIM_TRAIL_MS / (float)ANIM_DURATION_MS) * MAX_DIST;

            for (uint8_t i = 0; i < KEY_COUNT; i++) {
                float dist = key_dist_center[i];
                float behind = wave_radius - dist;
                uint8_t r, g, b;
                if (behind < 0.0f) {
                    r = 0; g = 0; b = 0;
                } else if (behind < trail_dist) {
                    uint8_t t = (uint8_t)((behind / trail_dist) * 255.0f);
                    r = lerp8(HIGH_R, BASE_R, t);
                    g = lerp8(HIGH_G, BASE_G, t);
                    b = lerp8(HIGH_B, BASE_B, t);
                } else {
                    r = BASE_R; g = BASE_G; b = BASE_B;
                }
                rgb_matrix_set_color(i, r, g, b);
            }

            float wave_dist = progress * SIDE_HALF_PERIM;
            float trail_perim = 2.5f;
            for (uint8_t i = 0; i < SIDE_COUNT; i++) {
                uint8_t fwd_j = (SIDE_START_IDX >= i) ? (SIDE_START_IDX - i) : (SIDE_START_IDX + SIDE_COUNT - i);
                uint8_t bwd_j = (i >= SIDE_START_IDX) ? (i - SIDE_START_IDX) : (i + SIDE_COUNT - SIDE_START_IDX);
                float df = side_fwd_dist[fwd_j < SIDE_COUNT ? fwd_j : SIDE_COUNT - 1];
                float db = side_bwd_dist[bwd_j < SIDE_COUNT ? bwd_j : SIDE_COUNT - 1];
                float behind = wave_dist - (df < db ? df : db);
                uint8_t r, g, b;
                if (behind < 0.0f) {
                    r = 0; g = 0; b = 0;
                } else if (behind < trail_perim) {
                    uint8_t t = (uint8_t)((behind / trail_perim) * 255.0f);
                    r = lerp8(HIGH_R, BASE_R, t);
                    g = lerp8(HIGH_G, BASE_G, t);
                    b = lerp8(HIGH_B, BASE_B, t);
                } else {
                    r = BASE_R; g = BASE_G; b = BASE_B;
                }
                rgb_matrix_set_color(SIDE_FIRST + i, r, g, b);
            }
            return false;
        }
    }

    if (wake_active) {
        uint32_t elapsed = timer_elapsed32(wake_start_ms);
        if (elapsed >= WAKE_TOTAL_MS) {
            wake_active = false;
        } else {
            uint8_t r, g, b;
            if (elapsed < WAKE_RISE_MS) {
                uint8_t t = (uint8_t)((elapsed * 255) / WAKE_RISE_MS);
                r = lerp8(0, WAKE_PEAK_R, t);
                g = lerp8(0, WAKE_PEAK_G, t);
                b = lerp8(0, WAKE_PEAK_B, t);
            } else {
                uint32_t fe = elapsed - WAKE_RISE_MS;
                uint8_t t = (uint8_t)((fe * 255) / WAKE_FALL_MS);
                r = lerp8(WAKE_PEAK_R, BASE_R, t);
                g = lerp8(WAKE_PEAK_G, BASE_G, t);
                b = lerp8(WAKE_PEAK_B, BASE_B, t);
            }
            rgb_matrix_set_color_all(r, g, b);
            return false;
        }
    }

    uint32_t idle_elapsed = timer_elapsed32(last_activity_ms);
    float base_brightness = 1.0f;
    bool in_idle = (idle_elapsed > IDLE_TIMEOUT_MS);

    if (in_idle) {
        uint32_t breath_elapsed = idle_elapsed - IDLE_TIMEOUT_MS;
        uint32_t offset_elapsed = breath_elapsed + (IDLE_PERIOD_MS / 4);
        uint32_t cycle_elapsed = offset_elapsed % IDLE_PERIOD_MS;
        float t = (float)cycle_elapsed / (float)IDLE_PERIOD_MS;

        float shaped;
        if (t < 0.25f) {
            float rise_t = t / 0.25f;
            shaped = sinf(rise_t * 1.5708f);
        } else {
            float fall_t = (t - 0.25f) / 0.75f;
            float cos_val = cosf(fall_t * 3.14159f);
            shaped = (cos_val + 1.0f) / 2.0f;
            shaped = shaped * shaped;
        }
        base_brightness = IDLE_MIN + (shaped * (IDLE_MAX - IDLE_MIN));

        if (!egg_timers_set) {
            egg_timers_set = true;
            rng_state ^= idle_elapsed;
            egg_perim_next = prng_range(EGG_PERIM_MIN, EGG_PERIM_MAX);
            egg_twopulse_next = prng_range(EGG_TWOPULSE_MIN, EGG_TWOPULSE_MAX);
            egg_ripple_next = prng_range(EGG_RIPPLE_MIN, EGG_RIPPLE_MAX);
            egg_bounce_next = prng_range(EGG_BOUNCE_MIN, EGG_BOUNCE_MAX);
        }

        if (egg_active == EGG_NONE) {
            uint32_t idle_since_breath = idle_elapsed - IDLE_TIMEOUT_MS;
            if (idle_since_breath >= egg_perim_next) {
                egg_active = EGG_PERIM;
                egg_start_ms = now;
                egg_perim_next = idle_since_breath + prng_range(EGG_PERIM_MIN, EGG_PERIM_MAX);
            } else if (idle_since_breath >= egg_twopulse_next) {
                egg_active = EGG_TWOPULSE;
                egg_start_ms = now;
                egg_twopulse_next = idle_since_breath + prng_range(EGG_TWOPULSE_MIN, EGG_TWOPULSE_MAX);
            } else if (idle_since_breath >= egg_ripple_next) {
                egg_active = EGG_RIPPLE;
                egg_start_ms = now;
                wave_last_step_ms = now;
                uint8_t rrow = (uint8_t)prng_range(1, 4);
                uint8_t rcol = (uint8_t)prng_range(2, 12);
                wave_grid_clear();
                wave_inject(rrow, rcol);
                egg_ripple_next = idle_since_breath + prng_range(EGG_RIPPLE_MIN, EGG_RIPPLE_MAX);
            } else if (idle_since_breath >= egg_bounce_next) {
                egg_active = EGG_BOUNCE;
                egg_start_ms = now;
                ball_last_ms = now;
                ball_stopping = false;
                uint32_t edge = prng_range(0, 4);
                float rnd = (float)(prng_range(0, 1000)) / 1000.0f;
                float spd = 0.00035f + (float)(prng_range(0, 200)) / 1000000.0f;
                float ang = 0.3f + (float)(prng_range(0, 785)) / 1000.0f;
                if (edge == 0) {
                    ball_x = rnd; ball_y = 0.0f;
                    ball_vx = (rnd > 0.5f ? -1.0f : 1.0f) * spd * cosf(ang);
                    ball_vy = spd * sinf(ang);
                } else if (edge == 1) {
                    ball_x = rnd; ball_y = 1.0f;
                    ball_vx = (rnd > 0.5f ? -1.0f : 1.0f) * spd * cosf(ang);
                    ball_vy = -spd * sinf(ang);
                } else if (edge == 2) {
                    ball_x = 0.0f; ball_y = rnd;
                    ball_vx = spd * sinf(ang);
                    ball_vy = (rnd > 0.5f ? -1.0f : 1.0f) * spd * cosf(ang);
                } else {
                    ball_x = 1.0f; ball_y = rnd;
                    ball_vx = -spd * sinf(ang);
                    ball_vy = (rnd > 0.5f ? -1.0f : 1.0f) * spd * cosf(ang);
                }
                for (uint8_t t = 0; t < 3; t++) {
                    ball_trail_x[t] = ball_x;
                    ball_trail_y[t] = ball_y;
                }
                egg_bounce_next = idle_since_breath + prng_range(EGG_BOUNCE_MIN, EGG_BOUNCE_MAX);
            }
        }
    } else {
        egg_active = EGG_NONE;
        egg_timers_set = false;
    }

    uint8_t base_r = scale8(BASE_R, base_brightness);
    uint8_t base_g = scale8(BASE_G, base_brightness);
    uint8_t base_b = scale8(BASE_B, base_brightness);

    rgb_matrix_set_color_all(base_r, base_g, base_b);

    if (egg_active != EGG_NONE) {
        uint32_t egg_elapsed = timer_elapsed32(egg_start_ms);

        switch (egg_active) {
            case EGG_PERIM: {
                if (egg_elapsed >= EGG_PERIM_MS) {
                    egg_active = EGG_NONE;
                    break;
                }
                float progress = (float)egg_elapsed / (float)EGG_PERIM_MS;
                float total_perim = SIDE_HALF_PERIM * 2.0f;
                float wave_dist = progress * total_perim;
                float trail_perim = 3.5f;

                for (uint8_t i = 0; i < SIDE_COUNT; i++) {
                    uint8_t fwd_j = (i >= 6) ? (i - 6) : (i + SIDE_COUNT - 6);
                    float dist_from_start = side_bwd_dist[fwd_j < SIDE_COUNT ? fwd_j : SIDE_COUNT - 1];
                    float behind = wave_dist - dist_from_start;
                    float strength = (behind >= 0.0f && behind < trail_perim) ? (1.0f - behind / trail_perim) : 0.0f;
                    if (strength > 0.0f) {
                        set_egg_color(SIDE_FIRST + i, strength * strength, base_r, base_g, base_b);
                    }
                }
                break;
            }

            case EGG_TWOPULSE: {
                if (egg_elapsed >= EGG_TWOPULSE_MS) {
                    egg_active = EGG_NONE;
                    break;
                }
                float progress = (float)egg_elapsed / (float)EGG_TWOPULSE_MS;
                float wave_steps = progress * (SIDE_COUNT / 2.0f);
                float trail_steps = 3.0f;

                for (uint8_t i = 0; i < SIDE_COUNT; i++) {
                    uint8_t right = (i >= 6) ? (i - 6) : (i + SIDE_COUNT - 6);
                    uint8_t left = (6 >= i) ? (6 - i) : (6 + SIDE_COUNT - i);
                    float min_steps_from_origin = (float)((right < left) ? right : left);
                    float behind = wave_steps - min_steps_from_origin;
                    float strength = 0.0f;

                    if (behind >= 0.0f && behind < trail_steps) {
                        float t = behind / trail_steps;
                        strength = (1.0f - t) * (1.0f - t);
                        if (behind < 0.5f) {
                            strength *= (behind / 0.5f);
                        }
                    }

                    if (strength > 0.0f) {
                        set_egg_color(SIDE_FIRST + i, strength, base_r, base_g, base_b);
                    }
                }
                break;
            }

            case EGG_RIPPLE: {
                if (timer_elapsed32(wave_last_step_ms) >= WAVE_STEP_MS) {
                    wave_step();
                    wave_last_step_ms = now;
                }

                for (uint8_t i = 0; i < KEY_COUNT; i++) {
                    int8_t r = led_to_row[i];
                    int8_t c = led_to_col[i];
                    if (r >= 0) {
                        float val = wave_curr[r][c];
                        if (val > 0.01f) {
                            set_egg_color(i, val > 1.0f ? 1.0f : val, base_r, base_g, base_b);
                        }
                    }
                }
                break;
            }

            case EGG_BOUNCE: {
                if (egg_elapsed >= EGG_BOUNCE_MAX_MS) {
                    egg_active = EGG_NONE;
                    break;
                }

                if (!ball_stopping && timer_elapsed32(ball_last_ms) >= BALL_STEP_MS) {
                    uint32_t dt = timer_elapsed32(ball_last_ms);
                    ball_last_ms = now;

                    ball_trail_x[2] = ball_trail_x[1]; ball_trail_y[2] = ball_trail_y[1];
                    ball_trail_x[1] = ball_trail_x[0]; ball_trail_y[1] = ball_trail_y[0];
                    ball_trail_x[0] = ball_x; ball_trail_y[0] = ball_y;

                    ball_x += ball_vx * dt;
                    ball_y += ball_vy * dt;

                    if (ball_x <= 0.0f) { ball_x = 0.0f; ball_vx = fabsf(ball_vx); }
                    if (ball_x >= 1.0f) { ball_x = 1.0f; ball_vx = -fabsf(ball_vx); }
                    if (ball_y <= 0.0f) { ball_y = 0.0f; ball_vy = fabsf(ball_vy); }
                    if (ball_y >= 1.0f) { ball_y = 1.0f; ball_vy = -fabsf(ball_vy); }

                    float damp = 1.0f;
                    for (uint32_t i = 0; i < dt; i++) {
                        damp *= BALL_DAMPING;
                    }
                    ball_vx *= damp;
                    ball_vy *= damp;

                    ball_speed = sqrtf(ball_vx * ball_vx + ball_vy * ball_vy);
                    if (ball_speed < BALL_STOP_THRESH) {
                        ball_stopping = true;
                        ball_stop_ms = now;
                    }
                }

                if (ball_stopping) {
                    uint32_t stop_elapsed = timer_elapsed32(ball_stop_ms);
                    if (stop_elapsed >= BALL_STOP_FADE_MS) {
                        egg_active = EGG_NONE;
                        break;
                    }

                    float fade = 1.0f - ((float)stop_elapsed / (float)BALL_STOP_FADE_MS);
                    fade = fade * fade;
                    uint8_t nearest = 0;
                    float min_dist = 999.0f;
                    for (uint8_t i = 0; i < KEY_COUNT; i++) {
                        float dx = key_x[i] - ball_x;
                        float dy = (key_y[i] - ball_y) * 0.75f;
                        float d = dx * dx + dy * dy;
                        if (d < min_dist) {
                            min_dist = d;
                            nearest = i;
                        }
                    }
                    set_egg_color(nearest, fade, base_r, base_g, base_b);
                    break;
                }

                float ball_fade = 1.0f;
                if (ball_stopping) {
                    uint32_t stop_elapsed = timer_elapsed32(ball_stop_ms);
                    if (stop_elapsed >= BALL_STOP_FADE_MS) {
                        egg_active = EGG_NONE;
                        break;
                    }
                    ball_fade = 1.0f - ((float)stop_elapsed / BALL_STOP_FADE_MS);
                }

                for (uint8_t i = 0; i < KEY_COUNT; i++) {
                    float dx = key_x[i] - ball_x;
                    float dy = key_y[i] - ball_y;
                    float dist_sq = dx * dx + dy * dy;
                    if (dist_sq < 0.015f) {
                        float strength = (1.0f - (dist_sq / 0.015f)) * ball_fade;
                        set_egg_color(i, strength, base_r, base_g, base_b);
                    }
                }
                break;
            }

            case EGG_NONE:
            default:
                break;
        }
    }

    for (uint8_t i = 0; i < KEY_COUNT; i++) {
        if (key_press_time[i] > 0) {
            uint32_t elapsed = timer_elapsed32(key_press_time[i]);
            if (elapsed < REACT_FADE_MS) {
                uint8_t t = (uint8_t)((elapsed * 255) / REACT_FADE_MS);
                uint8_t r = lerp8(REACT_R, base_r, t);
                uint8_t g = lerp8(REACT_G, base_g, t);
                uint8_t b = lerp8(REACT_B, base_b, t);
                rgb_matrix_set_color(i, r, g, b);
            } else {
                key_press_time[i] = 0;
            }
        }
    }

    if (host_keyboard_led_state().caps_lock) {
        rgb_matrix_set_color(58, HIGH_R, HIGH_G, HIGH_B);
    }

    bool ctrl_held = get_mods() & MOD_MASK_CTRL;
    bool alt_held = get_mods() & MOD_MASK_ALT;
    bool shift_held = get_mods() & MOD_MASK_SHIFT;

    uint32_t t_ms = now % 1500;
    float angle = ((float)t_ms / 1500.0f) * 6.28318f;
    float sine_val = (sinf(angle) + 1.0f) / 2.0f;
    float brightness = 0.15f + (sine_val * 0.85f);

    uint8_t pr = (uint8_t)(HIGH_R * brightness);
    uint8_t pg = (uint8_t)(HIGH_G * brightness);
    uint8_t pb = (uint8_t)(HIGH_B * brightness);

    if (ctrl_held) {
        rgb_matrix_set_color(30, HIGH_R, HIGH_G, HIGH_B);
        rgb_matrix_set_color(31, pr, pg, pb);
        rgb_matrix_set_color(32, pr, pg, pb);
        rgb_matrix_set_color(34, pr, pg, pb);
        rgb_matrix_set_color(17, pr, pg, pb);
        rgb_matrix_set_color(19, pr, pg, pb);
        rgb_matrix_set_color(20, pr, pg, pb);
        rgb_matrix_set_color(21, pr, pg, pb);
        rgb_matrix_set_color(25, pr, pg, pb);
        rgb_matrix_set_color(45, pr, pg, pb);
        rgb_matrix_set_color(46, pr, pg, pb);
        rgb_matrix_set_color(47, pr, pg, pb);
        rgb_matrix_set_color(48, pr, pg, pb);
        rgb_matrix_set_color(50, pr, pg, pb);
        rgb_matrix_set_color(29, pr, pg, pb);
        rgb_matrix_set_color(43, pr, pg, pb);
    }

    if (alt_held) {
        rgb_matrix_set_color(59, HIGH_R, HIGH_G, HIGH_B);
        rgb_matrix_set_color(15, pr, pg, pb);
        rgb_matrix_set_color(4, pr, pg, pb);
        rgb_matrix_set_color(64, pr, pg, pb);
        rgb_matrix_set_color(66, pr, pg, pb);
    }

    if (shift_held) {
        rgb_matrix_set_color(44, HIGH_R, HIGH_G, HIGH_B);
        rgb_matrix_set_color(55, HIGH_R, HIGH_G, HIGH_B);
        rgb_matrix_set_color(1, pr, pg, pb);
        rgb_matrix_set_color(2, pr, pg, pb);
        rgb_matrix_set_color(3, pr, pg, pb);
        rgb_matrix_set_color(4, pr, pg, pb);
        rgb_matrix_set_color(5, pr, pg, pb);
        rgb_matrix_set_color(6, pr, pg, pb);
        rgb_matrix_set_color(7, pr, pg, pb);
        rgb_matrix_set_color(8, pr, pg, pb);
        rgb_matrix_set_color(9, pr, pg, pb);
        rgb_matrix_set_color(10, pr, pg, pb);
        rgb_matrix_set_color(11, pr, pg, pb);
        rgb_matrix_set_color(12, pr, pg, pb);
        rgb_matrix_set_color(26, pr, pg, pb);
        rgb_matrix_set_color(27, pr, pg, pb);
        rgb_matrix_set_color(13, pr, pg, pb);
        rgb_matrix_set_color(40, pr, pg, pb);
        rgb_matrix_set_color(41, pr, pg, pb);
        rgb_matrix_set_color(52, pr, pg, pb);
        rgb_matrix_set_color(53, pr, pg, pb);
        rgb_matrix_set_color(54, pr, pg, pb);
        rgb_matrix_set_color(0, pr, pg, pb);
    }

    if (fn_active) {
        rgb_matrix_set_color(63, HIGH_R, HIGH_G, HIGH_B);
        rgb_matrix_set_color(1, pr, pg, pb);
        rgb_matrix_set_color(2, pr, pg, pb);
        rgb_matrix_set_color(3, pr, pg, pb);
        rgb_matrix_set_color(4, pr, pg, pb);
        rgb_matrix_set_color(5, pr, pg, pb);
        rgb_matrix_set_color(6, pr, pg, pb);
        rgb_matrix_set_color(7, pr, pg, pb);
        rgb_matrix_set_color(8, pr, pg, pb);
        rgb_matrix_set_color(9, pr, pg, pb);
        rgb_matrix_set_color(10, pr, pg, pb);
        rgb_matrix_set_color(11, pr, pg, pb);
        rgb_matrix_set_color(12, pr, pg, pb);

        if (!fn_locked) {
            uint32_t b_ms = now % 600;
            float b_angle = ((float)b_ms / 600.0f) * 6.28318f;
            float b_sine = (sinf(b_angle) + 1.0f) / 2.0f;
            float b_brightness = 0.15f + (b_sine * 0.85f);
            rgb_matrix_set_color(49,
                scale8(HIGH_R, b_brightness),
                scale8(HIGH_G, b_brightness),
                scale8(HIGH_B, b_brightness));
        }
    }

    return false;
}
