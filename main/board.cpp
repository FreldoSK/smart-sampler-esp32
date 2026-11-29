#include "board.h"

#include "config.h"
#include "esp_err.h"

void init_button() {
    gpio_config_t config = {};
    config.pin_bit_mask = 1ULL << pins::BOOT_BUTTON;
    config.mode = GPIO_MODE_INPUT;
    config.pull_up_en = GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&config));
}

led_strip_handle_t init_led() {
    led_strip_config_t strip_config = {};
    strip_config.strip_gpio_num = pins::RGB_LED;
    strip_config.max_leds = 1;
    strip_config.led_model = LED_MODEL_WS2812;

    led_strip_rmt_config_t rmt_config = {};
    rmt_config.resolution_hz = 10 * 1000 * 1000;

    led_strip_handle_t led = nullptr;
    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_config, &rmt_config, &led));
    return led;
}

void show_status(led_strip_handle_t led, bool active, bool rl_measured) {
    const uint32_t red = active ? 8 : 0;
    const uint32_t blue = rl_measured ? 40 : 0;
    led_strip_set_pixel(led, 0, red, 0, blue);
    led_strip_refresh(led);
}

// The BOOT button is active low.
bool ButtonPressDetector::pressed_now() {
    const bool level = gpio_get_level(pins::BOOT_BUTTON);
    const bool pressed = was_high_ && !level;
    was_high_ = level;
    return pressed;
}
