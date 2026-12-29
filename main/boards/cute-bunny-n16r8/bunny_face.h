#pragma once
#include <lvgl.h>
#include <stdint.h>

enum class BunnyEmotion : uint8_t {
    kIdle,
    kListening,
    kThinking,
    kHappy,
    kSleep,
};

class BunnyFaceOverlay {
public:
    void Init(lv_obj_t* parent);
    void SetEmotion(BunnyEmotion emotion);
    void SetStatus(const char* text);

private:
    lv_obj_t* container_ = nullptr;
    lv_obj_t* ear_left_ = nullptr;
    lv_obj_t* ear_right_ = nullptr;
    lv_obj_t* eye_left_ = nullptr;
    lv_obj_t* eye_right_ = nullptr;
    lv_obj_t* mouth_ = nullptr;
    lv_obj_t* status_label_ = nullptr;
};
