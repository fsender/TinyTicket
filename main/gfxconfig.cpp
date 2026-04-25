/**
 * @file gfxconfig.cpp
 * @author your name (you@domain.com)
 * @brief 
 * @version 0.1
 * @date 2026-02-06
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include "halconfig.h"
#include "gfxconfig.hpp"
#include "guy_button.hpp"
#include "xiun_ws2812.h"
#include "Arduino.h"
#include "esp32-hal.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/idf_additions.h"
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include "LittleFS.h"
#include "guy_button.hpp"
#include "xiun_ws2812.h"
#include "esp_flash.h"
LGFX gfx;
guy_button   btn;
uint8_t btnTaskStack[1536];
StaticTask_t btnTaskStatic;
TaskHandle_t btnTaskHandle;

void btnTaskFunc(void * param){
    btn.begin(BOOT_PIN);
    for(;;){
        btn.loop();
        delay(5);
    }
}
void initSystem(){
    Serial.begin(115200);
#ifdef HARDWARE_LCSZP
    bsp_i2c_init();  // I2C初始化
    pca9557_init();  // IO扩展芯片初始化
    lcd_cs(0);
#endif
    gfx.begin();
    gfx.setFont(&zpixFont);
#ifndef BOARD_USE_ST7789
    gfx.setRotation(2);
    gfx.setAutoDisplay(false);
#endif
    LittleFS.begin(false, "/spiffs");
    gfx.drawBmpFile("/spiffs/logo_small.bmp");
    gfx.display();
    delay(1500);
    gfx.clearDisplay();
    gfx.setCursor(0,0);
    gfx.setTextColor(0xffff);
    gfx.display();
    xiun_ws2812_init(GPIO_NUM_48, 1);
    xiun_ws2812_fill(0x101010);
    btnTaskHandle = xTaskCreateStaticPinnedToCore(btnTaskFunc, "btnTask", 1536, NULL, 2, btnTaskStack, &btnTaskStatic, 0);
}
uint64_t getFlashChipID(char *strbuf){
    uint64_t gotID;
    esp_flash_read_unique_chip_id(esp_flash_default_chip,&gotID);
    if(strbuf!= nullptr) sprintf(strbuf, "%08x%08x", (uint32_t)(gotID >> 32), (uint32_t)gotID);
    return gotID;
}

#ifdef  BOARD_USE_CAMERA
sensor_t *initCamera(){
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_1;
  config.ledc_timer =   LEDC_TIMER_1;
  config.pin_d0 =       CAMERA_PIN_D0;
  config.pin_d1 =       CAMERA_PIN_D1;
  config.pin_d2 =       CAMERA_PIN_D2;
  config.pin_d3 =       CAMERA_PIN_D3;
  config.pin_d4 =       CAMERA_PIN_D4;
  config.pin_d5 =       CAMERA_PIN_D5;
  config.pin_d6 =       CAMERA_PIN_D6;
  config.pin_d7 =       CAMERA_PIN_D7;
  config.pin_xclk =     CAMERA_PIN_XCLK;
  config.pin_pclk =     CAMERA_PIN_PCLK;
  config.pin_vsync =    CAMERA_PIN_VSYNC;
  config.pin_href =     CAMERA_PIN_HREF;
  config.pin_sccb_sda = -1;
  config.pin_sccb_scl = CAMERA_PIN_SIOC;
  config.sccb_i2c_port = 0;
  config.pin_pwdn =     CAMERA_PIN_PWDN;
  config.pin_reset =    CAMERA_PIN_RESET;
  config.xclk_freq_hz = 40000000;
  config.frame_size =   FRAMESIZE_VGA;
  config.pixel_format = PIXFORMAT_RGB565;  // for streaming
  //config.pixel_format = PIXFORMAT_RGB565; // for face detection/recognition
  config.grab_mode =    CAMERA_GRAB_LATEST;
  config.fb_location =  CAMERA_FB_IN_PSRAM;
  config.jpeg_quality = 12;
  config.fb_count = 2;

#ifdef HARDWARE_LCSZP
  dvp_pwdn(0);
#endif
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    return NULL;
  }

  sensor_t *s = esp_camera_sensor_get();
  // initial sensors are flipped vertically and colors are a bit saturated
  if (s->id.PID == OV3660_PID) {
    s->set_vflip(s, 1);        // flip it back
    s->set_brightness(s, 1);   // up the brightness just a bit
    s->set_saturation(s, -2);  // lower the saturation
  }
  // drop down frame size for higher initial frame rate
  if (config.pixel_format == PIXFORMAT_JPEG) {
    s->set_framesize(s, FRAMESIZE_QVGA);
  }
  return s;
}
#endif