/*
 * Browservice-Viewer Core Native prototype.
 *
 * This is intentionally a Screen/BPS skeleton, not a Cascades WebView port.
 * The first job is to prove which Q20 trackpad/pointer events reach a Core
 * Native app so Browservice wheel injection can be built on real event data.
 */

#include <bps/bps.h>
#include <bps/event.h>
#include <bps/navigator.h>
#include <bps/screen.h>
#include <screen/screen.h>

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define TOP_BAR_HEIGHT 30
#define ACTIVE_TAB_WIDTH 96
#define ACTIVE_TAB_HEIGHT 30
#define TEXT_SCALE 3
#define TRACKPAD_POINTER_SCALE 4
#define FRAME_INTERVAL_MS 16

typedef enum {
    CHROME_COLLAPSED = 0,
    CHROME_ACTIVE = 1,
    CHROME_EXPANDED = 2
} chrome_mode_t;

typedef struct {
    screen_context_t ctx;
    screen_window_t win;
    screen_buffer_t buf;
    int width;
    int height;
    bool shutdown;
    chrome_mode_t chrome_mode;
    bool pointer_seen;
    int last_x;
    int last_y;
    int source_x;
    int source_y;
    int displacement_x;
    int displacement_y;
    int buttons;
    int sequence;
    int last_event_type;
    int event_count;
    int ignored_screen_count;
    int raw_input_count;
    int pointer_count;
    int touch_count;
    int jog_count;
    int generic_input_count;
    int gesture_count;
    int gamepad_count;
    int joystick_count;
    int key_count;
    int navigator_count;
    int input_value;
    int jog_value;
    int mouse_wheel;
    int mouse_hwheel;
    int key_flags;
    int key_modifiers;
    int key_scan;
    int key_sym;
    int key_cap;
    long long last_draw_ms;
} app_t;

static const char *
get_window_group_id(void)
{
    static char window_group_id[32] = "";

    if (window_group_id[0] == '\0') {
        snprintf(window_group_id, sizeof(window_group_id), "%d", getpid());
    }

    return window_group_id;
}

static const char *
screen_event_name(int type)
{
    switch (type) {
    case SCREEN_EVENT_NONE:
        return "NONE";
    case SCREEN_EVENT_CREATE:
        return "CREATE";
    case SCREEN_EVENT_CLOSE:
        return "CLOSE";
    case SCREEN_EVENT_PROPERTY:
        return "PROPERTY";
    case SCREEN_EVENT_INPUT:
        return "INPUT";
    case SCREEN_EVENT_JOG:
        return "JOG";
    case SCREEN_EVENT_POINTER:
        return "POINTER";
    case SCREEN_EVENT_KEYBOARD:
        return "KEYBOARD";
    case SCREEN_EVENT_GAMEPAD:
        return "GAMEPAD";
    case SCREEN_EVENT_JOYSTICK:
        return "JOYSTICK";
    case SCREEN_EVENT_DEVICE:
        return "DEVICE";
    case SCREEN_EVENT_INPUT_CONTROL:
        return "INPUT_CONTROL";
    case SCREEN_EVENT_GESTURE:
        return "GESTURE";
    case SCREEN_EVENT_MTOUCH_PRETOUCH:
        return "MTOUCH_PRE";
    case SCREEN_EVENT_MTOUCH_TOUCH:
        return "MTOUCH_TOUCH";
    case SCREEN_EVENT_MTOUCH_MOVE:
        return "MTOUCH_MOVE";
    case SCREEN_EVENT_MTOUCH_RELEASE:
        return "MTOUCH_RELEASE";
    default:
        return "OTHER";
    }
}

static void
fill_rect(app_t *app, int x, int y, int w, int h, int color)
{
    if (w <= 0 || h <= 0) {
        return;
    }

    if (x < 0) {
        w += x;
        x = 0;
    }
    if (y < 0) {
        h += y;
        y = 0;
    }
    if (x + w > app->width) {
        w = app->width - x;
    }
    if (y + h > app->height) {
        h = app->height - y;
    }
    if (w <= 0 || h <= 0) {
        return;
    }

    int attrs[] = {
        SCREEN_BLIT_DESTINATION_X, x,
        SCREEN_BLIT_DESTINATION_Y, y,
        SCREEN_BLIT_DESTINATION_WIDTH, w,
        SCREEN_BLIT_DESTINATION_HEIGHT, h,
        SCREEN_BLIT_COLOR, color,
        SCREEN_BLIT_END
    };

    screen_fill(app->ctx, app->buf, attrs);
}

static void
font_rows(char ch, unsigned char rows[7])
{
    static const unsigned char blank[7] = { 0, 0, 0, 0, 0, 0, 0 };
    const unsigned char *src = blank;

    static const unsigned char A[7] = { 14, 17, 17, 31, 17, 17, 17 };
    static const unsigned char B[7] = { 30, 17, 17, 30, 17, 17, 30 };
    static const unsigned char C[7] = { 14, 17, 16, 16, 16, 17, 14 };
    static const unsigned char D[7] = { 30, 17, 17, 17, 17, 17, 30 };
    static const unsigned char E[7] = { 31, 16, 16, 30, 16, 16, 31 };
    static const unsigned char F[7] = { 31, 16, 16, 30, 16, 16, 16 };
    static const unsigned char G[7] = { 14, 17, 16, 23, 17, 17, 14 };
    static const unsigned char H[7] = { 17, 17, 17, 31, 17, 17, 17 };
    static const unsigned char I[7] = { 14, 4, 4, 4, 4, 4, 14 };
    static const unsigned char J[7] = { 7, 2, 2, 2, 18, 18, 12 };
    static const unsigned char K[7] = { 17, 18, 20, 24, 20, 18, 17 };
    static const unsigned char L[7] = { 16, 16, 16, 16, 16, 16, 31 };
    static const unsigned char M[7] = { 17, 27, 21, 21, 17, 17, 17 };
    static const unsigned char N[7] = { 17, 25, 21, 19, 17, 17, 17 };
    static const unsigned char O[7] = { 14, 17, 17, 17, 17, 17, 14 };
    static const unsigned char P[7] = { 30, 17, 17, 30, 16, 16, 16 };
    static const unsigned char Q[7] = { 14, 17, 17, 17, 21, 18, 13 };
    static const unsigned char R[7] = { 30, 17, 17, 30, 20, 18, 17 };
    static const unsigned char S[7] = { 15, 16, 16, 14, 1, 1, 30 };
    static const unsigned char T[7] = { 31, 4, 4, 4, 4, 4, 4 };
    static const unsigned char U[7] = { 17, 17, 17, 17, 17, 17, 14 };
    static const unsigned char V[7] = { 17, 17, 17, 17, 17, 10, 4 };
    static const unsigned char W[7] = { 17, 17, 17, 21, 21, 21, 10 };
    static const unsigned char X[7] = { 17, 17, 10, 4, 10, 17, 17 };
    static const unsigned char Y[7] = { 17, 17, 10, 4, 4, 4, 4 };
    static const unsigned char Z[7] = { 31, 1, 2, 4, 8, 16, 31 };
    static const unsigned char n0[7] = { 14, 17, 19, 21, 25, 17, 14 };
    static const unsigned char n1[7] = { 4, 12, 4, 4, 4, 4, 14 };
    static const unsigned char n2[7] = { 14, 17, 1, 2, 4, 8, 31 };
    static const unsigned char n3[7] = { 30, 1, 1, 14, 1, 1, 30 };
    static const unsigned char n4[7] = { 2, 6, 10, 18, 31, 2, 2 };
    static const unsigned char n5[7] = { 31, 16, 16, 30, 1, 1, 30 };
    static const unsigned char n6[7] = { 14, 16, 16, 30, 17, 17, 14 };
    static const unsigned char n7[7] = { 31, 1, 2, 4, 8, 8, 8 };
    static const unsigned char n8[7] = { 14, 17, 17, 14, 17, 17, 14 };
    static const unsigned char n9[7] = { 14, 17, 17, 15, 1, 1, 14 };
    static const unsigned char minus[7] = { 0, 0, 0, 31, 0, 0, 0 };
    static const unsigned char colon[7] = { 0, 4, 4, 0, 4, 4, 0 };
    static const unsigned char slash[7] = { 1, 1, 2, 4, 8, 16, 16 };
    static const unsigned char dot[7] = { 0, 0, 0, 0, 0, 12, 12 };

    if (ch >= 'a' && ch <= 'z') {
        ch = (char)(ch - 'a' + 'A');
    }

    switch (ch) {
    case 'A': src = A; break;
    case 'B': src = B; break;
    case 'C': src = C; break;
    case 'D': src = D; break;
    case 'E': src = E; break;
    case 'F': src = F; break;
    case 'G': src = G; break;
    case 'H': src = H; break;
    case 'I': src = I; break;
    case 'J': src = J; break;
    case 'K': src = K; break;
    case 'L': src = L; break;
    case 'M': src = M; break;
    case 'N': src = N; break;
    case 'O': src = O; break;
    case 'P': src = P; break;
    case 'Q': src = Q; break;
    case 'R': src = R; break;
    case 'S': src = S; break;
    case 'T': src = T; break;
    case 'U': src = U; break;
    case 'V': src = V; break;
    case 'W': src = W; break;
    case 'X': src = X; break;
    case 'Y': src = Y; break;
    case 'Z': src = Z; break;
    case '0': src = n0; break;
    case '1': src = n1; break;
    case '2': src = n2; break;
    case '3': src = n3; break;
    case '4': src = n4; break;
    case '5': src = n5; break;
    case '6': src = n6; break;
    case '7': src = n7; break;
    case '8': src = n8; break;
    case '9': src = n9; break;
    case '-': src = minus; break;
    case ':': src = colon; break;
    case '/': src = slash; break;
    case '.': src = dot; break;
    default: src = blank; break;
    }

    memcpy(rows, src, 7);
}

static void
draw_char(app_t *app, int x, int y, char ch, int color, int scale)
{
    unsigned char rows[7];
    font_rows(ch, rows);

    for (int row = 0; row < 7; ++row) {
        for (int col = 0; col < 5; ++col) {
            if (rows[row] & (1 << (4 - col))) {
                fill_rect(app, x + col * scale, y + row * scale, scale, scale, color);
            }
        }
    }
}

static void
draw_text(app_t *app, int x, int y, const char *text, int color, int scale)
{
    int cursor_x = x;

    for (const char *p = text; *p; ++p) {
        if (*p == ' ') {
            cursor_x += 4 * scale;
            continue;
        }

        draw_char(app, cursor_x, y, *p, color, scale);
        cursor_x += 6 * scale;
    }
}

static void
draw_status_text(app_t *app)
{
    char line[128];
    int y = TOP_BAR_HEIGHT + 18;

    draw_text(app, 14, y, "BROWSERVICE VIEWER", 0xff111111, TEXT_SCALE);
    y += 36;

    if (!app->pointer_seen &&
            app->key_count == 0 &&
            app->navigator_count == 0 &&
            app->raw_input_count == 0) {
        draw_text(app, 14, y, "NO INPUT EVENTS YET", 0xffc00000, TEXT_SCALE);
        y += 36;
        draw_text(app, 14, y, "MOVE TRACKPAD OR TOUCH SCREEN", 0xff333333, 2);
        y += 26;
        draw_text(app, 14, y, "BACKGROUND SCREEN EVENTS IGNORED", 0xff666666, 2);
        return;
    }

    snprintf(line, sizeof(line), "INPUT %d PTR %d TOUCH %d KEY %d",
             app->event_count, app->pointer_count, app->touch_count, app->key_count);
    draw_text(app, 14, y, line, 0xff111111, 2);
    y += 26;

    snprintf(line, sizeof(line), "RAW %d INPUT %d JOG %d GEST %d",
             app->raw_input_count, app->generic_input_count, app->jog_count, app->gesture_count);
    draw_text(app, 14, y, line, 0xff111111, 2);
    y += 26;

    snprintf(line, sizeof(line), "LAST %s", screen_event_name(app->last_event_type));
    draw_text(app, 14, y, line, 0xff111111, 2);
    y += 26;

    snprintf(line, sizeof(line), "POS %d %d SRC %d %d",
             app->last_x, app->last_y, app->source_x, app->source_y);
    draw_text(app, 14, y, line, 0xff111111, 2);
    y += 26;

    snprintf(line, sizeof(line), "DISP %d %d BTN %d SEQ %d",
             app->displacement_x, app->displacement_y, app->buttons, app->sequence);
    draw_text(app, 14, y, line, 0xff111111, 2);
    y += 26;

    snprintf(line, sizeof(line), "VAL %d JOGVAL %d WH %d HWH %d",
             app->input_value, app->jog_value, app->mouse_wheel, app->mouse_hwheel);
    draw_text(app, 14, y, line, 0xff111111, 2);
    y += 26;

    snprintf(line, sizeof(line), "KEY SYM %d SCAN %d MOD %d",
             app->key_sym, app->key_scan, app->key_modifiers);
    draw_text(app, 14, y, line, 0xff111111, 2);
}

static void
draw_pointer_marker(app_t *app)
{
    if (!app->pointer_seen) {
        return;
    }

    int x = app->last_x;
    int y = app->last_y;

    fill_rect(app, x - 14, y - 2, 29, 5, 0xffe00000);
    fill_rect(app, x - 2, y - 14, 5, 29, 0xffe00000);
    fill_rect(app, x - 6, y - 6, 13, 13, 0xff0096d6);
}

static long long
now_ms(void)
{
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0;
    }

    return ((long long)ts.tv_sec * 1000) + ((long long)ts.tv_nsec / 1000000);
}

static void
draw_scene(app_t *app)
{
    int dirty[4] = { 0, 0, app->width, app->height };
    int center_x = app->width / 2;
    int tab_x = center_x - (ACTIVE_TAB_WIDTH / 2);

    fill_rect(app, 0, 0, app->width, app->height, 0xffffffff);
    fill_rect(app, 0, TOP_BAR_HEIGHT - 1, app->width, 1, 0xff000000);
    draw_text(app, 8, 6, "ABOUT:BLANK", 0xff111111, 2);

    if (app->chrome_mode == CHROME_ACTIVE) {
        fill_rect(app, tab_x, 0, ACTIVE_TAB_WIDTH, ACTIVE_TAB_HEIGHT, 0xff0096d6);
        fill_rect(app, center_x - 18, 10, 36, 8, 0xffffffff);
        fill_rect(app, center_x - 12, 18, 24, 6, 0xffffffff);
    } else if (app->chrome_mode == CHROME_EXPANDED) {
        fill_rect(app, 0, 0, app->width, 76, 0xff202020);
        fill_rect(app, 8, 6, app->width - 16, 64, 0xff0096d6);
        fill_rect(app, 12, 10, app->width - 24, 56, 0xfff5f5f5);
    }

    draw_status_text(app);
    draw_pointer_marker(app);

    screen_post_window(app->win, app->buf, 1, dirty, 0);
    app->last_draw_ms = now_ms();
}

static void
draw_scene_limited(app_t *app)
{
    long long current_ms = now_ms();

    if (app->last_draw_ms == 0 ||
            current_ms == 0 ||
            current_ms - app->last_draw_ms >= FRAME_INTERVAL_MS) {
        draw_scene(app);
    }
}

static int
get_event_iv(screen_event_t event, int property, int *value, int count)
{
    memset(value, 0, sizeof(int) * count);
    return screen_get_event_property_iv(event, property, value);
}

static int
clamp_int(int value, int min_value, int max_value)
{
    if (value < min_value) {
        return min_value;
    }
    if (value > max_value) {
        return max_value;
    }
    return value;
}

static bool
has_xy(const int xy[2])
{
    return xy[0] != 0 || xy[1] != 0;
}

static void
store_position_event(app_t *app, screen_event_t event, int type)
{
    int pos[2];
    int source_pos[2];
    int displacement[2];
    int buttons = 0;
    int sequence = 0;
    int mouse_wheel = 0;
    int mouse_hwheel = 0;

    get_event_iv(event, SCREEN_PROPERTY_POSITION, pos, 2);
    get_event_iv(event, SCREEN_PROPERTY_SOURCE_POSITION, source_pos, 2);
    get_event_iv(event, SCREEN_PROPERTY_DISPLACEMENT, displacement, 2);
    get_event_iv(event, SCREEN_PROPERTY_BUTTONS, &buttons, 1);
    get_event_iv(event, SCREEN_PROPERTY_SEQUENCE_ID, &sequence, 1);
    get_event_iv(event, SCREEN_PROPERTY_MOUSE_WHEEL, &mouse_wheel, 1);
    get_event_iv(event, SCREEN_PROPERTY_MOUSE_HORIZONTAL_WHEEL, &mouse_hwheel, 1);

    app->event_count += 1;
    app->last_event_type = type;
    app->last_x = pos[0];
    app->last_y = pos[1];
    app->source_x = source_pos[0];
    app->source_y = source_pos[1];
    app->displacement_x = displacement[0];
    app->displacement_y = displacement[1];
    app->buttons = buttons;
    app->sequence = sequence;
    app->mouse_wheel = mouse_wheel;
    app->mouse_hwheel = mouse_hwheel;
    app->pointer_seen = true;

    if (type == SCREEN_EVENT_POINTER) {
        app->pointer_count += 1;
    } else {
        app->touch_count += 1;
    }
}

static bool
is_raw_input_event(int type)
{
    return type == SCREEN_EVENT_INPUT ||
            type == SCREEN_EVENT_JOG ||
            type == SCREEN_EVENT_GESTURE ||
            type == SCREEN_EVENT_GAMEPAD ||
            type == SCREEN_EVENT_JOYSTICK ||
            type == SCREEN_EVENT_INPUT_CONTROL;
}

static void
store_raw_input_event(app_t *app, screen_event_t event, int type)
{
    int input_value = 0;
    int jog_value = 0;
    int pos[2];
    int source_pos[2];
    int displacement[2];
    int buttons = 0;
    int sequence = 0;
    int mouse_wheel = 0;
    int mouse_hwheel = 0;

    get_event_iv(event, SCREEN_PROPERTY_INPUT_VALUE, &input_value, 1);
    get_event_iv(event, SCREEN_PROPERTY_JOG_COUNT, &jog_value, 1);
    get_event_iv(event, SCREEN_PROPERTY_POSITION, pos, 2);
    get_event_iv(event, SCREEN_PROPERTY_SOURCE_POSITION, source_pos, 2);
    get_event_iv(event, SCREEN_PROPERTY_DISPLACEMENT, displacement, 2);
    get_event_iv(event, SCREEN_PROPERTY_BUTTONS, &buttons, 1);
    get_event_iv(event, SCREEN_PROPERTY_SEQUENCE_ID, &sequence, 1);
    get_event_iv(event, SCREEN_PROPERTY_MOUSE_WHEEL, &mouse_wheel, 1);
    get_event_iv(event, SCREEN_PROPERTY_MOUSE_HORIZONTAL_WHEEL, &mouse_hwheel, 1);

    app->event_count += 1;
    app->raw_input_count += 1;
    app->last_event_type = type;
    app->input_value = input_value;
    app->jog_value = jog_value;
    app->source_x = source_pos[0];
    app->source_y = source_pos[1];
    app->displacement_x = displacement[0];
    app->displacement_y = displacement[1];
    app->buttons = buttons;
    app->sequence = sequence;
    app->mouse_wheel = mouse_wheel;
    app->mouse_hwheel = mouse_hwheel;

    if (has_xy(pos)) {
        app->last_x = pos[0];
        app->last_y = pos[1];
        app->pointer_seen = true;
    } else if (has_xy(source_pos)) {
        app->last_x = source_pos[0];
        app->last_y = source_pos[1];
        app->pointer_seen = true;
    } else if (has_xy(displacement)) {
        if (!app->pointer_seen) {
            app->last_x = app->width / 2;
            app->last_y = app->height / 2;
            app->pointer_seen = true;
        }

        app->last_x = clamp_int(app->last_x + displacement[0] * TRACKPAD_POINTER_SCALE, 0, app->width - 1);
        app->last_y = clamp_int(app->last_y + displacement[1] * TRACKPAD_POINTER_SCALE, 0, app->height - 1);
    }

    if (type == SCREEN_EVENT_INPUT) {
        app->generic_input_count += 1;
    } else if (type == SCREEN_EVENT_JOG) {
        app->jog_count += 1;
    } else if (type == SCREEN_EVENT_GESTURE) {
        app->gesture_count += 1;
    } else if (type == SCREEN_EVENT_GAMEPAD) {
        app->gamepad_count += 1;
    } else if (type == SCREEN_EVENT_JOYSTICK) {
        app->joystick_count += 1;
    }
}

static void
store_key_event(app_t *app, screen_event_t event)
{
    app->event_count += 1;
    app->key_count += 1;
    app->last_event_type = SCREEN_EVENT_KEYBOARD;

    get_event_iv(event, SCREEN_PROPERTY_KEY_FLAGS, &app->key_flags, 1);
    get_event_iv(event, SCREEN_PROPERTY_KEY_MODIFIERS, &app->key_modifiers, 1);
    get_event_iv(event, SCREEN_PROPERTY_KEY_SCAN, &app->key_scan, 1);
    get_event_iv(event, SCREEN_PROPERTY_KEY_SYM, &app->key_sym, 1);
    get_event_iv(event, SCREEN_PROPERTY_KEY_CAP, &app->key_cap, 1);
}

static void
update_chrome_from_pointer(app_t *app, int x, int y)
{
    chrome_mode_t next_mode = app->chrome_mode;

    if (y <= TOP_BAR_HEIGHT - 1) {
        next_mode = CHROME_ACTIVE;
    } else if (app->chrome_mode == CHROME_ACTIVE && y > TOP_BAR_HEIGHT + 2) {
        next_mode = CHROME_COLLAPSED;
    }

    app->chrome_mode = next_mode;
    (void)x;
}

static void
handle_screen_event(app_t *app, bps_event_t *event)
{
    screen_event_t screen_event = screen_event_get_event(event);
    int type = 0;

    screen_get_event_property_iv(screen_event, SCREEN_PROPERTY_TYPE, &type);

    if (type == SCREEN_EVENT_POINTER ||
            type == SCREEN_EVENT_MTOUCH_PRETOUCH ||
            type == SCREEN_EVENT_MTOUCH_TOUCH ||
            type == SCREEN_EVENT_MTOUCH_MOVE ||
            type == SCREEN_EVENT_MTOUCH_RELEASE) {
        store_position_event(app, screen_event, type);
        update_chrome_from_pointer(app, app->last_x, app->last_y);
        draw_scene_limited(app);
        return;
    }

    if (is_raw_input_event(type)) {
        store_raw_input_event(app, screen_event, type);
        if (app->pointer_seen) {
            update_chrome_from_pointer(app, app->last_x, app->last_y);
        }
        draw_scene_limited(app);
        return;
    }

    if (type == SCREEN_EVENT_KEYBOARD) {
        store_key_event(app, screen_event);
        draw_scene_limited(app);
        return;
    }

    app->ignored_screen_count += 1;
}

static void
handle_navigator_event(app_t *app, bps_event_t *event)
{
    int code = bps_event_get_code(event);
    bool counted = false;

    switch (code) {
    case NAVIGATOR_EXIT:
        app->shutdown = true;
        counted = true;
        break;
    case NAVIGATOR_SWIPE_DOWN:
        counted = true;
        break;
    default:
        break;
    }

    if (counted) {
        app->navigator_count += 1;
        app->event_count += 1;
        draw_scene(app);
    }
}

static void
handle_event(app_t *app)
{
    bps_event_t *event = NULL;
    int domain = 0;

    if (bps_get_event(&event, -1) != BPS_SUCCESS || event == NULL) {
        return;
    }

    domain = bps_event_get_domain(event);
    if (domain == navigator_get_domain()) {
        handle_navigator_event(app, event);
    } else if (domain == screen_get_domain()) {
        handle_screen_event(app, event);
    }
}

static bool
init_screen(app_t *app)
{
    const int usage = SCREEN_USAGE_NATIVE;
    int rect[4] = { 0, 0, 0, 0 };

    if (screen_create_context(&app->ctx, 0) != 0) {
        return false;
    }

    if (screen_create_window(&app->win, app->ctx) != 0) {
        return false;
    }

    screen_create_window_group(app->win, get_window_group_id());
    screen_set_window_property_iv(app->win, SCREEN_PROPERTY_USAGE, &usage);

    if (screen_create_window_buffers(app->win, 1) != 0) {
        return false;
    }

    screen_get_window_property_pv(app->win, SCREEN_PROPERTY_RENDER_BUFFERS, (void **)&app->buf);
    screen_get_window_property_iv(app->win, SCREEN_PROPERTY_BUFFER_SIZE, rect + 2);
    app->width = rect[2];
    app->height = rect[3];

    return true;
}

static void
destroy_screen(app_t *app)
{
    if (app->win) {
        screen_destroy_window(app->win);
    }
    if (app->ctx) {
        screen_destroy_context(app->ctx);
    }
}

int
main(int argc, char **argv)
{
    app_t app;
    (void)argc;
    (void)argv;

    memset(&app, 0, sizeof(app));
    app.chrome_mode = CHROME_COLLAPSED;
    app.last_event_type = SCREEN_EVENT_NONE;

    if (!init_screen(&app)) {
        destroy_screen(&app);
        return EXIT_FAILURE;
    }

    bps_initialize();
    screen_request_events(app.ctx);
    navigator_request_events(0);

    draw_scene(&app);

    while (!app.shutdown) {
        handle_event(&app);
    }

    screen_stop_events(app.ctx);
    bps_shutdown();
    destroy_screen(&app);

    return EXIT_SUCCESS;
}
