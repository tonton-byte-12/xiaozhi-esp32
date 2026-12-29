#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>

// ================= AUDIO (INMP441 I2S RX + dự phòng loa) =================
#define AUDIO_INPUT_SAMPLE_RATE       16000
#define AUDIO_OUTPUT_SAMPLE_RATE      24000

#define AUDIO_I2S_MIC_GPIO_WS         GPIO_NUM_4   //[span_6](start_span)[span_6](end_span)
#define AUDIO_I2S_MIC_GPIO_SCK        GPIO_NUM_5   //[span_7](start_span)[span_7](end_span)
#define AUDIO_I2S_MIC_GPIO_DIN        GPIO_NUM_6   //[span_8](start_span)[span_8](end_span)

// Chưa gắn loa MAX98357A: để NC để giữ đầy đủ stack audio/Xiaozhi[span_9](start_span)[span_9](end_span)
#define AUDIO_I2S_SPK_GPIO_DOUT       GPIO_NUM_NC
#define AUDIO_I2S_SPK_GPIO_BCLK       GPIO_NUM_NC
#define AUDIO_I2S_SPK_GPIO_LRCK       GPIO_NUM_NC

// ================= BUTTONS =================
#define BOOT_BUTTON_GPIO              GPIO_NUM_0
#define TOUCH_BUTTON_GPIO             GPIO_NUM_NC
#define VOLUME_UP_BUTTON_GPIO         GPIO_NUM_NC
#define VOLUME_DOWN_BUTTON_GPIO       GPIO_NUM_NC

// ================= DISPLAY ST7789 240x240 (SPI) =================
#define DISPLAY_SPI_SCLK_PIN          GPIO_NUM_12  //[span_10](start_span)[span_10](end_span)
#define DISPLAY_SPI_MOSI_PIN          GPIO_NUM_11  //[span_11](start_span)[span_11](end_span)
#define DISPLAY_SPI_CS_PIN            GPIO_NUM_10  //[span_12](start_span)[span_12](end_span)
#define DISPLAY_SPI_DC_PIN            GPIO_NUM_13  //[span_13](start_span)[span_13](end_span)
#define DISPLAY_SPI_RESET_PIN         GPIO_NUM_14  //[span_14](start_span)[span_14](end_span)
#define DISPLAY_BACKLIGHT_PIN         GPIO_NUM_21  // Đổi từ GPIO3 -> GPIO21[span_15](start_span)[span_15](end_span)[span_16](start_span)[span_16](end_span)

#define DISPLAY_WIDTH                 240
#define DISPLAY_HEIGHT                240
#define DISPLAY_MIRROR_X              false
#define DISPLAY_MIRROR_Y              false
#define DISPLAY_SWAP_XY               false
#define DISPLAY_INVERT_COLOR          true
#define DISPLAY_RGB_ORDER             LCD_RGB_ELEMENT_ORDER_RGB
#define DISPLAY_OFFSET_X              0
#define DISPLAY_OFFSET_Y              0
#define DISPLAY_BACKLIGHT_OUTPUT_INVERT false

// ================= DỰ PHÒNG ĐỘNG CƠ / LED (TẮT BẰNG NC) =================
#define BUNNY_SERVO_LEFT_GPIO         GPIO_NUM_NC
#define BUNNY_SERVO_RIGHT_GPIO        GPIO_NUM_NC
#define BUILTIN_LED_GPIO              GPIO_NUM_NC

#endif // _BOARD_CONFIG_H_
