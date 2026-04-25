#include "xiun_ws2812.h"
#include "led_strip.h"
#include "led_strip_types.h"
#include "soc/gpio_num.h"

static led_strip_handle_t led_strip;
static uint32_t _leds = 0;

esp_err_t xiun_ws2812_init(gpio_num_t gpio, uint32_t leds){
    if(_leds) xiun_ws2812_deinit();
    _leds = leds < 1024 ? leds : 1024;
    led_strip_config_t strip_config = {
        .strip_gpio_num = gpio,
        .max_leds = _leds, // at least one LED on board
        .led_model = LED_MODEL_WS2812,
    };
    led_strip_rmt_config_t rmt_config = {
        .resolution_hz = 10 * 1000 * 1000, // 10MHz
        .flags.with_dma = false,
    };
    return led_strip_new_rmt_device(&strip_config, &rmt_config, &led_strip);
    //led_strip_clear(led_strip);
    //return ESP_OK;
}

esp_err_t xiun_ws2812_simple(int pos, uint32_t rgb){
    if(pos >= _leds) return ESP_OK;
    /* Set the LED pixel using RGB from 0 (0%) to 255 (100%) for each color */
    led_strip_set_pixel(led_strip, pos, (rgb>>16) & 0xff, (rgb>>8) & 0xff, rgb & 0xff);
    /* Refresh the strip to send data */
    return led_strip_refresh(led_strip);
}

esp_err_t xiun_ws2812_array(const uint32_t *leds, uint32_t fill_start, uint32_t fill_num){
    if(_leds == 0) return ESP_OK;
    for(int i=0;i<fill_num;i++){
        if(i+fill_start < _leds && leds[i]<0x1000000u)
            led_strip_set_pixel(led_strip, i+fill_start, (leds[i]>>16) & 0xff, (leds[i]>>8) & 0xff, leds[i] & 0xff);
    }
    return led_strip_refresh(led_strip);
}
esp_err_t xiun_ws2812_fill(uint32_t rgb){
    if(_leds == 0 || rgb >= 0x1000000u) return ESP_OK;
    for(int i=0;i<_leds;i++){
        led_strip_set_pixel(led_strip, i, (rgb>>16) & 0xff, (rgb>>8) & 0xff, rgb & 0xff);
    }
    return led_strip_refresh(led_strip);
}
esp_err_t xiun_ws2812_blend(uint32_t rgb_start, uint32_t rgb_end){
    if(_leds == 0 || rgb_start >= 0x1000000u || rgb_end >= 0x1000000u) return ESP_OK;
    if(_leds == 1) {
        uint32_t r = (((rgb_start>>16) & 0xff) + ((rgb_end>>16) & 0xff)) >> 1;
        uint32_t g = (((rgb_start>> 8) & 0xff) + ((rgb_end>> 8) & 0xff)) >> 1;
        uint32_t b = (((rgb_start    ) & 0xff) + ((rgb_end    ) & 0xff)) >> 1;
        led_strip_set_pixel(led_strip, 0, r & 0xff, g & 0xff, b & 0xff);
    }
    else{
        for(int i=0;i<_leds;i++){
            uint32_t r = (((rgb_start>>16) & 0xff) * (_leds - i - 1) + ((rgb_end>>16) & 0xff) * i) / (_leds - 1);
            uint32_t g = (((rgb_start>> 8) & 0xff) * (_leds - i - 1) + ((rgb_end>> 8) & 0xff) * i) / (_leds - 1);
            uint32_t b = (((rgb_start    ) & 0xff) * (_leds - i - 1) + ((rgb_end    ) & 0xff) * i) / (_leds - 1);
            led_strip_set_pixel(led_strip, i, r & 0xff, g & 0xff, b & 0xff);
        }
    }
    return led_strip_refresh(led_strip);
}
esp_err_t xiun_ws2812_deinit(){
    if(_leds == 0) return ESP_OK;
    esp_err_t er = led_strip_del(led_strip);
    _leds = 0;
    return er;
}