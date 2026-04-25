/**
 * @file gfxconfig.hpp
 * @author FriendshipEnder
 * @brief 图形引擎
 * @date 2026-02-06
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#ifndef _GFXCONFIG_HPP_FILE
#define _GFXCONFIG_HPP_FILE



#include "halconfig.h"
#include "lcszp/esp32_s3_szp.h"
#include <Arduino.h>
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "guy_button.hpp"

#ifdef  BOARD_USE_CAMERA
#include "esp_camera.h"
#include "sensor.h"
#endif

#ifdef BOARD_USE_ST7789

/// 独自の設定を行うクラスを、LGFX_Deviceから派生して作成します。
class LGFX : public lgfx::LGFX_Device
{
  lgfx::Panel_ST7789  _panel_instance;
  lgfx::Bus_SPI       _bus_instance;
  lgfx::Light_PWM     _light_instance;
  lgfx::Touch_FT5x06  _touch_instance;
public:
  LGFX(void)
  {
    {
      auto cfg = _bus_instance.config();
      cfg.spi_host = SPI2_HOST; 
      cfg.spi_mode = 0;         
      cfg.freq_write = 80000000;
      cfg.freq_read  = 16000000;
      cfg.spi_3wire  = true;    
      cfg.use_lock   = true;    
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk = BOARD_SPI_SCLK;
      cfg.pin_mosi = BOARD_SPI_MOSI;
      cfg.pin_miso = BOARD_SPI_MISO;
      cfg.pin_dc   = BOARD_DISP_DC;
      _bus_instance.config(cfg);
      _panel_instance.setBus(&_bus_instance);
    }
    {
      auto cfg = _panel_instance.config();
      cfg.pin_cs           =BOARD_DISP_CS;
      cfg.pin_rst          =BOARD_DISP_RST;
      cfg.pin_busy         =    -1;
      cfg.panel_width      =   240;
      cfg.panel_height     =   320;
      cfg.offset_x         =     0;
      cfg.offset_y         =     0;
      cfg.offset_rotation  =     1;
      cfg.dummy_read_pixel =     8;
      cfg.dummy_read_bits  =     1;
      cfg.readable         =  true;
      cfg.invert           =  true;
      cfg.rgb_order        = false;
      cfg.dlen_16bit       = false;
      cfg.bus_shared       = false;
      _panel_instance.config(cfg);
    }
    {
      auto cfg = _light_instance.config(); 
      cfg.pin_bl = BOARD_DISP_BLK;   
      cfg.invert = false;
      cfg.freq   = 8000;
      cfg.pwm_channel = 7;
      _light_instance.config(cfg);
      _panel_instance.setLight(&_light_instance);
    }
#ifdef HARDWARE_LCSZP
    {
      auto cfg = _touch_instance.config();
      cfg.x_min      = 0;
      cfg.x_max      = 239;
      cfg.y_min      = 0;
      cfg.y_max      = 319;
      cfg.pin_int    = -1;
      cfg.bus_shared = true;
      cfg.offset_rotation = 0;
      cfg.i2c_port = 0;
      cfg.i2c_addr = 0x38;
      cfg.pin_sda  = BOARD_I2C_SDA;
      cfg.pin_scl  = BOARD_I2C_SCL;
      cfg.freq = 400000;
      _touch_instance.config(cfg);
      _panel_instance.setTouch(&_touch_instance);
    }
#endif
    setPanel(&_panel_instance);
  }
};

#else
class LGFX : public lgfx::LGFX_Device
{
  lgfx::Panel_SSD1306  _panel_instance;
  lgfx::Bus_I2C        _bus_instance;
public:

  LGFX(void)
  {
    {
      auto buscfg = _bus_instance.config();
      buscfg.i2c_port    = 0;       
      buscfg.freq_write  = 1000000; 
      buscfg.freq_read   = 1000000; 
      buscfg.pin_scl = BOARD_I2C_SCL;
      buscfg.pin_sda = BOARD_I2C_SDA;
      buscfg.i2c_addr    = 0x3C;    
      _bus_instance.config(buscfg); 
      _panel_instance.setBus(&_bus_instance);
    }
    setPanel(&_panel_instance);
  }
};
#endif

extern LGFX gfx;

//#define ZPIX_USE_ALL_CHARS //21766 chars, 632552 byte flash
#define ZPIX_USE_GB2312_CHARS //7626 chars, 210698 byte flash. Only a third needed

extern const uint8_t zpix_font[];
extern const lgfx::U8g2font zpixFont; // 中文字体

extern guy_button btn; //按钮句柄
extern TaskHandle_t btnTaskHandle; //按钮任务句柄
void initSystem(); //初始化系统
inline buttonStatus getBtn() { return btn.read(); }
uint64_t getFlashChipID(char *strbuf = nullptr);

#ifdef  BOARD_USE_CAMERA
sensor_t *initCamera();
#endif


#endif
