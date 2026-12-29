#include "bunny_face.h"
#include <string.h>

void BunnyFaceOverlay::Init(lv_obj_t* parent) {
    if (parent == nullptr || container_ != nullptr) {
        return;
    }

    container_ = lv_obj_t_create(parent);
    lv_obj_set_size(container_, 240, 170);
    lv_obj_align(container_, LV_ALIGN_TOP_MID, 0, 20);
    lv_obj_set_style_bg_opa(container_, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(container_, 0, 0);
    lv_obj_clear_flag(container_, LV_OBJ_FLAG_SCROLLABLE);

    // Tai thỏ trái / phải
    ear_left_ = lv_obj_t_create(container_);
    lv_obj_set_size(ear_left_, 34, 70);
    lv_obj_set_pos(ear_left_, 58, 0);
    lv_obj_set_style_radius(ear_left_, 17, 0);
    lv_obj_set_style_bg_color(ear_left_, lv_color_hex(0xFFE5EC), 0);

    ear_right_ = lv_obj_t_create(container_);
    lv_obj_set_size(ear_right_, 34, 70);
    lv_obj_set_pos(ear_right_, 148, 0);
    lv_obj_set_style_radius(ear_right_, 17, 0);
    lv_obj_set_style_bg_color(ear_right_, lv_color_hex(0xFFE5EC), 0);

    // Mắt trái / phải
    eye_left_ = lv_obj_t_create(container_);
    lv_obj_set_size(eye_left_, 22, 22);
    lv_obj_set_pos(eye_left_, 72, 86);
    lv_obj_set_style_radius(eye_left_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(eye_left_, lv_color_hex(0x2B2D42), 0);

    eye_right_ = lv_obj_t_create(container_);
    lv_obj_set_size(eye_right_, 22, 22);
    lv_obj_set_pos(eye_right_, 146, 86);
    lv_obj_set_style_radius(eye_right_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(eye_right_, lv_color_hex(0x2B2D42), 0);

    // Miệng thỏ
    mouth_ = lv_obj_t_create(container_);
    lv_obj_set_size(mouth_, 28, 10);
    lv_obj_set_pos(mouth_, 106, 118);
    lv_obj_set_style_radius(mouth_, 6, 0);
    lv_obj_set_style_bg_color(mouth_, lv_color_hex(0xFF8FAB), 0);

    // Nhãn trạng thái nhỏ
    status_label_ = lv_label_create(container_);
    lv_label_set_text(status_label_, "BUNNY READY");
    lv_obj_align(status_label_, LV_ALIGN_BOTTOM_MID, 0, -4);
    lv_obj_set_style_text_color(status_label_, lv_color_hex(0xFF8FAB), 0);
}

void BunnyFaceOverlay::SetEmotion(BunnyEmotion emotion) {
    if (container_ == nullptr) {
        return;
    }
    switch (emotion) {
        case BunnyEmotion::kListening:
            lv_obj_set_height(eye_left_, 28);
            lv_obj_set_height(eye_right_, 28);
            lv_obj_set_style_bg_color(mouth_, lv_color_hex(0x72EFDD), 0);
            break;
        case BunnyEmotion::kThinking:
            lv_obj_set_height(eye_left_, 10);
            lv_obj_set_height(eye_right_, 22);
            lv_obj_set_style_bg_color(mouth_, lv_color_hex(0xFFD166), 0);
            break;
        case BunnyEmotion::kHappy:
            lv_obj_set_height(eye_left_, 8);
            lv_obj_set_height(eye_right_, 8);
            lv_obj_set_style_bg_color(mouth_, lv_color_hex(0xFF5D8F), 0);
            break;
        case BunnyEmotion::kSleep:
            lv_obj_set_height(eye_left_, 4);
            lv_obj_set_height(eye_right_, 4);
            lv_obj_set_style_bg_color(mouth_, lv_color_hex(0x8D99AE), 0);
            break;
        case BunnyEmotion::kIdle:
        default:
            lv_obj_set_height(eye_left_, 22);
            lv_obj_set_height(eye_right_, 22);
            lv_obj_set_style_bg_color(mouth_, lv_color_hex(0xFF8FAB), 0);
            break;
    }
}

void BunnyFaceOverlay::SetStatus(const char* text) {
    if (status_label_ != nullptr && text != nullptr) {
        lv_label_set_text(status_label_, text);
    }
}
