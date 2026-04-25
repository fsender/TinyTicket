#ifndef HAL_CONFIG_H_FILE_
#define HAL_CONFIG_H_FILE_

#define TT_VERSION_INT 102                          //软件版本, 整数形式
#define TT_VERSION_STR "0.1.2"                      //软件版本, 字符串形式
#define _GITHUB_LINK   "https://github.com/fsender" //网站 (扫码广告环节)
#define _BILIBILI_LINK "https://www.bilibili.com"   //B站 (扫码广告环节)

#define HARDWARE_LCSZP //是否使用立创实战派
//#define BOARD_USE_ST7789     //是否使用彩色屏幕
//#define BOARD_USE_CAMERA     //是否使用摄像头接口

#define BOARD_OUTPUT_COUNT  8  //最多支持的引脚个数

#define BOARD_OUTPUT_S1     6
#define BOARD_OUTPUT_S2     7
#define BOARD_OUTPUT_S3    15
#define BOARD_OUTPUT_S4    16
#define BOARD_OUTPUT_S5    17
#define BOARD_OUTPUT_S6    18
#define BOARD_OUTPUT_S7     8
#define BOARD_OUTPUT_S8     3
#define BOARD_OUTPUT_S9     9
#define BOARD_OUTPUT_S10   10
#define BOARD_OUTPUT_S11   11
#define BOARD_OUTPUT_S12   12
#define BOARD_OUTPUT_S13   13
#define BOARD_OUTPUT_S14   14
#define BOARD_OUTPUT_S15   -1
#define BOARD_OUTPUT_S16   -1




//立创实战派专属选项
#ifdef HARDWARE_LCSZP
#ifndef BOARD_USE_ST7789
#define BOARD_USE_ST7789
#endif
#ifndef BOARD_USE_CAMERA
#define BOARD_USE_CAMERA
#endif
#define BOARD_I2C_SDA            1   // SDA引脚
#define BOARD_I2C_SCL            2   // SCL引脚
#define BOARD_SPI_MISO          -1   // SPI引脚
#define BOARD_SPI_MOSI          40   // SPI引脚
#define BOARD_SPI_SCLK          41   // SPI引脚
#define BOARD_DISP_CS           -1   // 屏幕引脚
#define BOARD_DISP_DC           39   // 屏幕引脚
#define BOARD_DISP_RST          -1   // 屏幕引脚
#define BOARD_DISP_BLK          42   // 屏幕引脚
#else


//彩色屏幕选项
#ifdef BOARD_USE_ST7789
#define BOARD_SPI_MOSI 23
#define BOARD_SPI_MISO 19
#define BOARD_SPI_SCLK 18
#define BOARD_DISP_RST 14
#define BOARD_DISP_DC  27
#define BOARD_DISP_CS  33
#define BOARD_DISP_BLK 32
#endif


//I2C引脚选项 (适用于单色屏幕)
#define BOARD_I2C_SDA           5   // SDA引脚
#define BOARD_I2C_SCL           4   // SCL引脚

#endif





//摄像头配置 (如果设备支持摄像头)
#ifdef  BOARD_USE_CAMERA
#define CAMERA_PIN_PWDN    -1
#define CAMERA_PIN_RESET   -1
#define CAMERA_PIN_XCLK     5
#define CAMERA_PIN_SIOD     BOARD_I2C_SDA
#define CAMERA_PIN_SIOC     BOARD_I2C_SCL
#define CAMERA_PIN_D7       9
#define CAMERA_PIN_D6       4
#define CAMERA_PIN_D5       6
#define CAMERA_PIN_D4      15
#define CAMERA_PIN_D3      17
#define CAMERA_PIN_D2       8
#define CAMERA_PIN_D1      18
#define CAMERA_PIN_D0      16
#define CAMERA_PIN_VSYNC    3
#define CAMERA_PIN_HREF    46
#define CAMERA_PIN_PCLK     7
#define XCLK_FREQ_HZ 24000000
#endif

#endif