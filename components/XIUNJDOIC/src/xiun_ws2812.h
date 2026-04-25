/**
 * @file xiun_ws2812.h
 * @brief XIUNJDOI WS2812 驱动代码
 */
#ifndef _XIUNJDOIC_WS2812_H_FILE
#define _XIUNJDOIC_WS2812_H_FILE

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led_strip.h"
#include "soc/gpio_num.h"

esp_err_t xiun_ws2812_init(gpio_num_t gpio, uint32_t leds);
esp_err_t xiun_ws2812_simple(int pos, uint32_t rgb);
esp_err_t xiun_ws2812_array(const uint32_t *leds, uint32_t fill_start, uint32_t fill_num);
esp_err_t xiun_ws2812_fill(uint32_t rgb);
esp_err_t xiun_ws2812_blend(uint32_t rgb_start, uint32_t rgb_end);
esp_err_t xiun_ws2812_deinit();

#ifdef __cplusplus
}
#endif

#endif