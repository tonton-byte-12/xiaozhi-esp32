#include "wifi_board.h"
#include "audio/codecs/no_audio_codec.h"
#include "display/lcd_display.h"
#include "application.h"
#include "button.h"
#include "config.h"
#include "bunny_portal_ext.h"

#include <esp_log.h>
#include <esp_system.h>
#include <esp_timer.h>
#include <driver/spi_common.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_vendor.h>

#define TAG "CuteBunnyN16R8"

class CuteBunnyBoard : public WifiBoard {
private:
    Button boot_button_;
    LcdDisplay* display_ = nullptr;
    esp_timer_handle_t auto_listen_timer_ = nullptr;
    bool auto_listen_enabled_ = true;
    bool auto_listen_triggered_ = false;

    void InitializeSpi() {
        spi_bus_config_t buscfg = {};
        buscfg.sclk_io_num = DISPLAY_SPI_SCLK_PIN;
        buscfg.mosi_io_num = DISPLAY_SPI_MOSI_PIN;
        buscfg.miso_io_num = GPIO_NUM_NC;
        buscfg.quadwp_io_num = GPIO_NUM_NC;
        buscfg.quadhd_io_num = GPIO_NUM_NC;
        buscfg.max_transfer_sz = DISPLAY_WIDTH * DISPLAY_HEIGHT * sizeof(uint16_t);
        ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO));
    }

    void InitializeSt7789Display() {
        esp_lcd_panel_io_handle_t panel_io = nullptr;
        esp_lcd_panel_handle_t panel = nullptr;

        esp_lcd_panel_io_spi_config_t io_config = {};
        io_config.cs_gpio_num = DISPLAY_SPI_CS_PIN;
        io_config.dc_gpio_num = DISPLAY_SPI_DC_PIN;
        io_config.spi_mode = 3;
        io_config.pclk_hz = 40 * 1000 * 1000;
        io_config.trans_queue_depth = 10;
        io_config.lcd_cmd_bits = 8;
        io_config.lcd_param_bits = 8;
        ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI2_HOST, &io_config, &panel_io));

        esp_lcd_panel_dev_config_t panel_config = {};
        panel_config.reset_gpio_num = DISPLAY_SPI_RESET_PIN;
        panel_config.rgb_ele_order = DISPLAY_RGB_ORDER;
        panel_config.bits_per_pixel = 16;
        ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(panel_io, &panel_config, &panel));

        ESP_ERROR_CHECK(esp_lcd_panel_reset(panel));
        ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
        ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel, DISPLAY_INVERT_COLOR));
        ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(panel, DISPLAY_SWAP_XY));
        ESP_ERROR_CHECK(esp_lcd_panel_mirror(panel, DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y));
        ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));

        display_ = new SpiLcdDisplay(
            panel_io, panel,
            DISPLAY_WIDTH, DISPLAY_HEIGHT,
            DISPLAY_OFFSET_X, DISPLAY_OFFSET_Y,
            DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y, DISPLAY_SWAP_XY);
    }

    void InitializeButtons() {
        boot_button_.OnClick([this]() {
            auto& app = Application::GetInstance();
            app.ToggleChatState();
        });
    }

    void ScheduleAutoListen(uint32_t delay_ms = CUTE_BUNNY_AUTO_LISTEN_COOLDOWN_MS) {
        if (!auto_listen_enabled_ || auto_listen_triggered_) {
            return;
        }
        if (auto_listen_timer_ == nullptr) {
            esp_timer_create_args_t args = {
                .callback = [](void* arg) {
                    auto* self = static_cast<CuteBunnyBoard*>(arg);
                    self->auto_listen_triggered_ = true;
                    auto& app = Application::GetInstance();
                    if (app.GetDeviceState() == kDeviceStateIdle) {
                        app.ToggleChatState();
                    }
                },
                .arg = this,
                .dispatch_method = ESP_TIMER_TASK,
                .name = "bunny_auto_listen",
                .skip_unhandled_events = true,
            };
            if (esp_timer_create(&args, &auto_listen_timer_) != ESP_OK) {
                return;
            }
        }
        esp_timer_stop(auto_listen_timer_);
        esp_timer_start_once(auto_listen_timer_, static_cast<uint64_t>(delay_ms) * 1000ULL);
    }

public:
    CuteBunnyBoard() : boot_button_(BOOT_BUTTON_GPIO) {
        InitializeSpi();
        InitializeSt7789Display();
        InitializeButtons();

        if (DISPLAY_BACKLIGHT_PIN != GPIO_NUM_NC) {
            auto* backlight = GetBacklight();
            if (backlight != nullptr) {
                backlight->RestoreBrightness();
            }
        }

        BunnyPortalConfig cfg = LoadBunnyPortalConfig();
        auto_listen_enabled_ = cfg.auto_listen;
        ScheduleAutoListen(3500);

        ESP_LOGI(TAG, "Cute Bunny N16R8 initialized (auto_listen=%d)", auto_listen_enabled_ ? 1 : 0);
    }

    void SetupPortalExtensions(httpd_handle_t server) {
        RegisterBunnyPortalEndpoints(
            server,
            [](const std::string& text) -> std::string {
                ESP_LOGW(TAG, "Portal chat text queued (no direct text API): %s", text.c_str());
                auto& app = Application::GetInstance();
                if (app.GetDeviceState() == kDeviceStateIdle) {
                    app.ToggleChatState();
                }
                return "unsupported_text_api_switched_to_listen";
            },
            [this](const std::string& cmd, const std::string& value) {
                auto& app = Application::GetInstance();
                if (cmd == "listen_start" || cmd == "abort") {
                    app.ToggleChatState();
                } else if (cmd == "auto_listen_set") {
                    auto_listen_enabled_ = (value == "1" || value == "true");
                    auto_listen_triggered_ = false;
                    if (auto_listen_enabled_) {
                        ScheduleAutoListen(500);
                    }
                } else if (cmd == "reboot") {
                    esp_restart();
                } else if (cmd == "emotion") {
                    if (display_ != nullptr && !value.empty()) {
                        display_->SetEmotion(value.c_str());
                    }
                }
            },
            []() -> std::string {
                return "ota_check_triggered";
            });
    }

    virtual AudioCodec* GetAudioCodec() override {
        static NoAudioCodecSimplex audio_codec(
            AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
            AUDIO_I2S_SPK_GPIO_BCLK, AUDIO_I2S_SPK_GPIO_LRCK, AUDIO_I2S_SPK_GPIO_DOUT,
            AUDIO_I2S_MIC_GPIO_SCK, AUDIO_I2S_MIC_GPIO_WS, AUDIO_I2S_MIC_GPIO_DIN);
        return &audio_codec;
    }

    virtual Display* GetDisplay() override {
        return display_;
    }

    virtual Backlight* GetBacklight() override {
        if (DISPLAY_BACKLIGHT_PIN != GPIO_NUM_NC) {
            static PwmBacklight backlight(DISPLAY_BACKLIGHT_PIN, DISPLAY_BACKLIGHT_OUTPUT_INVERT);
            return &backlight;
        }
        return nullptr;
    }
};

DECLARE_BOARD(CuteBunnyBoard);
