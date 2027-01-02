#include "bunny_face.h"
#include <cstring>
#include <cstdio>

namespace {

lv_obj_t* s_root = nullptr;
lv_obj_t* s_clock_label = nullptr;
lv_obj_t* s_battery_label = nullptr;
lv_obj_t* s_eye_left = nullptr;
lv_obj_t* s_eye_right = nullptr;
lv_obj_t* s_cheek_left = nullptr;
lv_obj_t* s_cheek_right = nullptr;
lv_obj_t* s_mouth_left = nullptr;
lv_obj_t* s_mouth_right = nullptr;
lv_obj_t* s_badge_label = nullptr;
lv_timer_t* s_anim_timer = nullptr;

bunny_face_emotion_t s_emotion = BUNNY_FACE_IDLE;
uint32_t s_frame = 0;

void style_rect_pill(lv_obj_t* obj, lv_color_t color, int radius) {
    lv_obj_set_style_bg_color(obj, color, 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_radius(obj, radius, 0);
}

void apply_emotion_layout(bunny_face_emotion_t emotion, bool blink_now) {
    if (!s_root) return;

    // Màu nền kem ấm giống mẫu companion
    lv_obj_set_style_bg_color(s_root, lv_color_hex(0xF6F1E7), 0);

    int eye_w = 22;
    int eye_h = blink_now ? 4 : 28;
    int eye_y = 96;
    lv_color_t eye_color = lv_color_hex(0x2B211E);

    const char* badge = "";
    lv_color_t badge_color = lv_color_hex(0x8C6D62);

    switch (emotion) {
        case BUNNY_FACE_LISTENING:
            eye_w = 24;
            eye_h = blink_now ? 4 : 30;
            badge = "LISTENING";
            badge_color = lv_color_hex(0x2E7D32);
            break;
        case BUNNY_FACE_SPEAKING:
            eye_h = (s_frame % 4 < 2) ? 26 : 10;
            badge = "SPEAKING";
            badge_color = lv_color_hex(0xD84315);
            break;
        case BUNNY_FACE_HAPPY:
            eye_h = 8;
            eye_y = 104;
            badge = "HAPPY";
            badge_color = lv_color_hex(0xE65100);
            break;
        case BUNNY_FACE_THINKING:
            eye_y = 88;
            badge = "THINKING";
            badge_color = lv_color_hex(0x5D4037);
            break;
        case BUNNY_FACE_SLEEPY:
            eye_h = 4;
            eye_y = 110;
            badge = "SLEEPY";
            badge_color = lv_color_hex(0x78909C);
            break;
        case BUNNY_FACE_IDLE:
        default:
            badge = "BUNNY";
            break;
    }

    lv_obj_set_size(s_eye_left, eye_w, eye_h);
    lv_obj_set_size(s_eye_right, eye_w, eye_h);
    lv_obj_set_pos(s_eye_left, 64, eye_y);
    lv_obj_set_pos(s_eye_right, 154, eye_y);
    style_rect_pill(s_eye_left, eye_color, LV_RADIUS_CIRCLE);
    style_rect_pill(s_eye_right, eye_color, LV_RADIUS_CIRCLE);

    // Má hồng đặc trưng
    lv_obj_set_size(s_cheek_left, 30, 14);
    lv_obj_set_size(s_cheek_right, 30, 14);
    lv_obj_set_pos(s_cheek_left, 36, 134);
    lv_obj_set_pos(s_cheek_right, 174, 134);
    style_rect_pill(s_cheek_left, lv_color_hex(0xF3A6A0), LV_RADIUS_CIRCLE);
    style_rect_pill(s_cheek_right, lv_color_hex(0xF3A6A0), LV_RADIUS_CIRCLE);

    // Miệng "w" đơn giản bằng 2 nét cong/bo tròn
    int mouth_y = (emotion == BUNNY_FACE_SPEAKING && (s_frame % 2 == 1)) ? 148 : 140;
    lv_obj_set_size(s_mouth_left, 20, 10);
    lv_obj_set_size(s_mouth_right, 20, 10);
    lv_obj_set_pos(s_mouth_left, 100, mouth_y);
    lv_obj_set_pos(s_mouth_right, 120, mouth_y);
    style_rect_pill(s_mouth_left, eye_color, 6);
    style_rect_pill(s_mouth_right, eye_color, 6);

    if (s_badge_label) {
        lv_label_set_text(s_badge_label, badge);
        lv_obj_set_style_text_color(s_badge_label, badge_color, 0);
    }
}

void anim_timer_cb(lv_timer_t* timer) {
    (void)timer;
    bunny_face_tick_anim();
}

}  // namespace

void bunny_face_init(lv_obj_t* parent) {
    lv_obj_t* target = parent ? parent : lv_scr_act();
    if (!target) return;

    s_root = lv_obj_create(target);
    lv_obj_set_size(s_root, 240, 240);
    lv_obj_set_pos(s_root, 0, 0);
    lv_obj_clear_flag(s_root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_border_width(s_root, 0, 0);
    lv_obj_set_style_radius(s_root, 0, 0);
    lv_obj_set_style_bg_color(s_root, lv_color_hex(0xF6F1E7), 0);
    lv_obj_set_style_bg_opa(s_root, LV_OPA_COVER, 0);

    // Thanh giờ + pin phía trên giống mẫu[span_2](start_span)[span_2](end_span)
    s_clock_label = lv_label_create(s_root);
    lv_label_set_text(s_clock_label, "17:52");
    lv_obj_set_pos(s_clock_label, 14, 10);
    lv_obj_set_style_text_color(s_clock_label, lv_color_hex(0x3E322F), 0);

    s_battery_label = lv_label_create(s_root);
    lv_label_set_text(s_battery_label, "USB");
    lv_obj_set_pos(s_battery_label, 194, 10);
    lv_obj_set_style_text_color(s_battery_label, lv_color_hex(0x3E322F), 0);

    s_eye_left = lv_obj_create(s_root);
    s_eye_right = lv_obj_create(s_root);
    s_cheek_left = lv_obj_create(s_root);
    s_cheek_right = lv_obj_create(s_root);
    s_mouth_left = lv_obj_create(s_root);
    s_mouth_right = lv_obj_create(s_root);

    s_badge_label = lv_label_create(s_root);
    lv_obj_align(s_badge_label, LV_ALIGN_BOTTOM_MID, 0, -14);

    apply_emotion_layout(BUNNY_FACE_IDLE, false);

    if (!s_anim_timer) {
        s_anim_timer = lv_timer_create(anim_timer_cb, 220, nullptr);
    }
}

void bunny_face_set_emotion(bunny_face_emotion_t emotion) {
    s_emotion = emotion;
    apply_emotion_layout(s_emotion, false);
}

void bunny_face_set_emotion_str(const char* emotion) {
    if (!emotion) return;
    if (strcmp(emotion, "listening") == 0) {
        bunny_face_set_emotion(BUNNY_FACE_LISTENING);
    } else if (strcmp(emotion, "speaking") == 0) {
        bunny_face_set_emotion(BUNNY_FACE_SPEAKING);
    } else if (strcmp(emotion, "happy") == 0) {
        bunny_face_set_emotion(BUNNY_FACE_HAPPY);
    } else if (strcmp(emotion, "thinking") == 0) {
        bunny_face_set_emotion(BUNNY_FACE_THINKING);
    } else if (strcmp(emotion, "sleepy") == 0) {
        bunny_face_set_emotion(BUNNY_FACE_SLEEPY);
    } else {
        bunny_face_set_emotion(BUNNY_FACE_IDLE);
    }
}

void bunny_face_set_status(const char* clock_text, int battery_percent, bool charging) {
    if (s_clock_label && clock_text && clock_text[0] != '\0') {
        lv_label_set_text(s_clock_label, clock_text);
    }
    if (s_battery_label) {
        char buf[16];
        if (charging) {
            snprintf(buf, sizeof(buf), "CHG %d%%", battery_percent);
        } else if (battery_percent >= 0) {
            snprintf(buf, sizeof(buf), "%d%%", battery_percent);
        } else {
            snprintf(buf, sizeof(buf), "USB");
        }
        lv_label_set_text(s_battery_label, buf);
    }
}

void bunny_face_tick_anim(void) {
    s_frame++;
    bool blink = (s_emotion == BUNNY_FACE_IDLE || s_emotion == BUNNY_FACE_LISTENING) &&
                 ((s_frame % 18) == 0);
    apply_emotion_layout(s_emotion, blink);
}
