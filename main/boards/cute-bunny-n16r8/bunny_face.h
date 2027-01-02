#pragma once

#include <lvgl.h>
#include <cstdint>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BUNNY_FACE_IDLE = 0,
    BUNNY_FACE_LISTENING,
    BUNNY_FACE_SPEAKING,
    BUNNY_FACE_HAPPY,
    BUNNY_FACE_THINKING,
    BUNNY_FACE_SLEEPY
} bunny_face_emotion_t;

void bunny_face_init(lv_obj_t* parent);
void bunny_face_set_emotion(bunny_face_emotion_t emotion);
void bunny_face_set_emotion_str(const char* emotion);
void bunny_face_set_status(const char* clock_text, int battery_percent, bool charging);
void bunny_face_tick_anim(void);

#ifdef __cplusplus
}
#endif
