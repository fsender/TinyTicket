# TinyTicket 项目大纲

## 项目概述

**TinyTicket** 是一款基于 ESP32-S3 的自动化抢票终端设备，本质为带屏幕显示和 WiFi 网络的电容触摸连点器。它通过 B站（bilibili）会员购接口扫描展会票量，检测到有票时通过模拟手机屏幕触摸来实现快速抢票。

### 硬件平台

| 模块 | 规格 |
|------|------|
| 主控 | ESP32-S3 (Xtensa 双核 240MHz, 8MB PSRAM, 16MB Flash) |
| 屏幕 | ST7789 SPI 240x320 LCD (LovyanGFX 驱动) |
| 摄像头 | OV3660 (MJPEG 推流、二维码显示) |
| 触摸 | FT5x06 I2C 电容触摸屏 |
| IMU | QMI8658 加速度计/陀螺仪 |
| IO 扩展 | PCA9557 I2C GPIO 扩展器 |
| LED | WS2812 RGB 指示灯 (1颗) |
| 按钮 | Boot 按钮 (GPIO0) |

### 核心功能

1. **WiFi 配置**: 支持 STA/AP 双模，AP 模式提供 Web 配网页面，支持 IPv6
2. **票务监控**: 通过 HTTP 请求查询 B站会员购接口，监测展会票量变化
3. **屏幕连点**: 通过 FT5x06 触摸屏坐标模拟电容触摸，高频点击购票按钮
4. **风控回避**: 检测到自动化风控时自动断开 WiFi，轮换 MAC 地址后重连
5. **状态显示**: LCD 实时显示抢票状态、票数变化、WiFi/IP 信息
6. **NVS 持久化**: Preferences 库保存 WiFi 凭证、展会配置、触摸坐标等
7. **OTA 升级**: 支持固件和 LittleFS 文件系统的无线更新
8. **二维码购票辅助**: 摄像头显示购票页面二维码，手机扫码直达购票页
9. **Web 管理后台**: 端口 19198，mDNS 域名访问，提供配置、监控、摄像头画面
10. **串口推送**: 票量变化、连点状态通过串口打印通知

---

## 目录结构

```
TinyTicket/
├── CMakeLists.txt                    # 项目顶层 CMake 配置
├── custompartitions.csv              # NVS/OTA/ LittleFS 分区表
├── sdkconfig / sdkconfig.defaults    # ESP-IDF 编译配置
├── README.md                         # 项目说明
├── CHANGELOG.md                      # 更新日志
│
├── main/                             # 主程序 (Arduino 入口)
│   ├── CMakeLists.txt
│   ├── main.cpp                      # 入口: setup()/loop(), 回调注册, MJPEG 流
│   ├── app_httpd.cpp                 # 摄像头内嵌 HTML/Web 页面
│   ├── halconfig.h                   # 硬件引脚定义、版本宏、板级标志
│   ├── gfxconfig.cpp / gfxconfig.hpp # LGFX 显示实例、按钮任务、摄像头初始化
│   ├── opencode.json                 # AI 插件配置
│   │
│   ├── server/                       # 网络与 Web 服务
│   │   ├── server.cpp                # HTTP 服务器、WiFi 配网、NTP、OTA
│   │   ├── server.hpp                # serveFunc 结构体、函数声明
│   │   └── UpdateServer.hpp          # OTA 升级服务端 (含 CSRF 保护)
│   │
│   ├── timelib/                      # 时间库 (兼容 Arduino TimeLib)
│   │   ├── ctg_timelib.cpp / .hpp    # CTG_TimeLib 命名空间
│   │   └── TimeLib.h                 # 兼容头文件
│   │
│   ├── gfx/                          # 图形与显示
│   │   └── zpix.cpp                  # 像素字体 (GB2312, ~210KB)
│   │
│   └── lcszp/                        # 立创实战派板级支持
│       ├── esp32_s3_szp.h            # I2C总线、QMI8658寄存器、PCA9557定义
│       └── esp32_s3_szp.c            # QMI8658 IMU、PCA9557 GPIO、Camera BSP
│
├── components/                       # 第三方/自定义组件
│   ├── LovyanGFX/                    # 图形库 (本地副本)
│   │   └── src/lgfx_user/            # 板级面板配置
│   ├── guy_button/                   # 按键库 (去抖、单击/双击/长按)
│   ├── XIUNJDOIC/                    # WS2812 LED 驱动 (RMT)
│   └── ...                           # ESP-IDF 托管组件
│
└── extra/                            # 附加资源
    ├── artset/                       # Logo 素材
    ├── data/                         # LittleFS 文件 (boot logo)
    ├── tools/                        # 烧录/擦除脚本
    ├── oldver/                       # 历史版本备份
    └── releases/                     # 发布制品
```

---

## 模块设计

### 1. 硬件抽象层 (HAL)

**文件**: `main/halconfig.h`, `main/lcszp/`

- 引脚映射: LCD SPI、I2C、摄像头 DVP、WS2812、按钮
- 板级标志宏: `HARDWARE_LCSZP`, `BOARD_USE_ST7789`, `BOARD_USE_CAMERA`
- PCA9557 IO 控制: LCD_CS、PA_EN、DVP_PWDN
- QMI8658 IMU: 加速度计读取、倾斜角度计算
- 摄像头 BSP: OV3660 初始化、PSRAM 帧缓冲

### 2. 显示子系统 (GFX)

**文件**: `main/gfxconfig.cpp/.hpp`, `components/LovyanGFX/`

- LovyanGFX 封装: `LGFX` 类继承 `lgfx::LGFX_Device`
- ST7789 SPI 面板: 80MHz 写/16MHz 读, 3-wire SPI, DMA 自动
- PWM 背光控制: GPIO42, 8kHz
- FT5x06 电容触摸: I2C 0x38, 全屏坐标范围
- Zpix 像素字体: GB2312 全字符集 (~7626 字, ~210KB flash)
- LittleFS 启动画面: 烧录时刷入 `/spiffs/logo_small.bmp`

**UI 页面规划**:

| 页面 | 内容 |
|------|------|
| 启动页 | Logo 动画 (LittleFS BMP) |
| 待机页 | 时间日期、WiFi IP、MAC 地址、NTP 同步状态 |
| 监控页 | 展会名称、当前票数、票数变化趋势、刷新间隔 |
| 连点页 | 触摸坐标预览、点击频率、剩余票数计数器 |
| 扫码页 | 购票二维码 (摄像头画面)、手机引导提示 |
| 风控页 | 风控触发提示、MAC 轮换次数、重连倒计时 |

### 3. 网络子系统

**文件**: `main/server/server.cpp`, `main/server/server.hpp`

- **WiFi STA**: 自动连接已有网络，支持 IPv6 自动配置，8 秒超时
- **WiFi AP**: 热点 `TinyTicket` / `103613219`，IP `192.168.4.1`
- **Web 配网**: AP 模式下提供 `/wificfg` 页面，扫描可用 WiFi 列表
- **mDNS**: 本地域名 `TinyTicket.local` (实际端口 19198)
- **NTP**: 阿里云/ntp.org 时间同步，CST-8 时区
- **WebServer**: Arduino WebServer 类，端口 19198

**服务注册机制** (`serveFunc`):

```cpp
struct serveFunc {
    String linkname;                       // 显示名称
    String event;                          // URI 路径
    std::function<void(WebServer*)> func;  // 回调函数
};
```

### 4. Web 管理后台

**端点清单**:

| 端点 | 方法 | 功能 |
|------|------|------|
| `/` | GET | 设备信息主页 (WiFi 状态、IP、芯片型号、Flash ID、MAC、堆栈) |
| `/wificfg` | GET | WiFi 配网页面 (扫描下拉选择) |
| `/wifiok` | GET | 处理 WiFi 凭证提交 |
| `/update` | GET/POST | OTA 固件 + LittleFS 升级 |
| `/camera` | GET | 摄像头管理界面 |
| `/stream` | GET | MJPEG 视频流 |
| `/download` | GET | 单帧图片下载 |
| `/btn1`, `/btn2`, `/btn3` | GET | 按钮测试回调 |

**配置页面规划** (待添加):

| 端点 | 方法 | 功能 |
|------|------|------|
| `/config` | GET | 抢票配置主页 |
| `/config/save` | POST | 保存配置到 NVS |
| `/ticket` | GET | 票量监控接口 (JSON) |
| `/touch` | POST | 设置/更新触摸坐标 |
| `/notify` | GET/POST | 通知设置 |

### 5. B站会员购接口模块

**功能**: 查询展会票量、解析票务信息

**关键 API**:

- 展会列表: `https://show.bilibili.com/api/ticket/project/getV2?version=168&project_id={project_id}`
- 票档信息: 从返回 JSON 中提取 `item_list` 中的 `stock` 字段
- 解析字段: 展会名称、图片、票档名称、价格、库存、限购数量

**数据模型** (待实现):

```cpp
struct TicketItem {
    int id;            // 票档ID
    String name;       // 票档名称
    float price;       // 价格
    int stock;         // 剩余票数
    int limit;         // 限购数量
    bool isOnSale;     // 是否开售
};

struct ProjectInfo {
    String name;       // 展会名称
    String cover;      // 封面图 URL
    int project_id;    // 项目ID
    int days;          // 倒计时天数
    Vector<TicketItem> items; // 票档列表
};
```

### 6. 连点器模块

**核心机制**: 通过 FT5x06 触摸屏在指定坐标产生触摸事件

**工作流程**:

1. 获取触摸坐标 (从配置或扫码页自动获取)
2. 设置触摸模式为 "模拟点击"
3. 在目标坐标产生 DOWN → UP 事件序列
4. 按设定间隔 (50-200ms) 循环执行
5. 票量归零时自动停止

**触摸模拟**:

```cpp
// 触摸坐标结构
struct TouchPoint {
    int x;      // 屏幕 X 坐标 (0-319)
    int y;      // 屏幕 Y 坐标 (0-239)
    int pressure; // 压力值 (通常 255)
    int id;     // 触摸点 ID (通常 0)
};

// 连点器配置
struct AutoClickerConfig {
    TouchPoint target;           // 点击目标坐标
    int interval_ms;             // 点击间隔 (毫秒)
    int max_clicks;              // 最大点击次数 (0=无限)
    int fail_threshold;          // 连续无票次数阈值
    bool enable_vibration;       // 是否启用震动反馈
};
```

### 7. 风控回避模块

**触发条件**:

- HTTP 响应中出现 "频率过快"、"请刷新后再试" 等关键词
- 连续 N 次查询返回相同票量 (未变化)
- B站返回特殊验证码页面

**应对策略**:

1. 停止连点，断开 WiFi 连接
2. 从 4 个预设 MAC 地址中轮换选择下一个
3. 随机等待 (5-30 秒)
4. 使用新 MAC 重新连接 WiFi
5. 重置请求计数，重新开始抢票

**MAC 地址轮换** (ESP32-S3 gMAC 支持):

```cpp
// sdkconfig 中配置: ESP32S3_UNIVERSAL_MAC_ADDRESSES=4
// 使用 ESP_WIFI_GMAC_SUPPORT 自动轮换
esp_base_mac_addr_set(custom_mac);  // 手动设置
```

### 8. 存储子系统 (NVS)

**使用库**: Arduino `Preferences` (底层 ESP-IDF NVS)

**存储命名空间与键**:

| 命名空间 | 键 | 类型 | 说明 |
|----------|-----|------|------|
| `tt_wifi` | `ssid` | String | WiFi SSID |
| `tt_wifi` | `password` | String | WiFi 密码 |
| `tt_wifi` | `mac_idx` | Uint | MAC 地址轮换索引 |
| `tt_project` | `project_id` | Int | B站展会项目ID |
| `tt_project` | `item_id` | Int | 票档ID |
| `tt_project` | `interval_ms` | Uint | 查询间隔(毫秒) |
| `tt_touch` | `click_x` | Int | 点击X坐标 |
| `tt_touch` | `click_y` | Int | 点击Y坐标 |
| `tt_touch` | `interval_click` | Uint | 点击间隔(毫秒) |
| `tt_notify` | `serial_notify` | Bool | 串口通知开关 |
| `tt_notify` | `web_notify` | Bool | Web通知开关 |
| `tt_fangkong` | `max_retry` | Uint | 最大重试次数 |
| `tt_fangkong` | `timeout_sec` | Uint | 风控超时(秒) |

### 9. 通知推送模块

**串口推送**:

- 票量变化时打印: `[TICKET] 票量变化: 100 → 5`
- 连点状态: `[CLICK] 开始连点 | 已点击: 42 次`
- 风控触发: `[FANGKONG] 检测到风控! MAC轮换 #3`
- WiFi 状态: `[WIFI] 已连接: SSID (RSSI: -52dBm)`

**Web 推送**:

- WebSocket 或 SSE (Server-Sent Events) 实时推送
- 票量监控数据实时刷新
- 连点计数器实时更新

### 10. 二维码购票辅助

**流程**:

1. 配置页面输入展会和票档信息
2. 生成 B站购票页面 URL 的二维码
3. 通过摄像头画面或屏幕显示二维码
4. 手机打开 B站 APP 扫码 → 直达购票页
5. 连点器自动识别购票页并点击 "立即购买" 按钮

**购票链接模板**:

```
https://show.bilibili.com/platform/detail.html?id={project_id}&item_id={item_id}
```

---

## 编译与烧录

### 环境要求

- ESP-IDF v5.5.1+ 或 Arduino ESP32 3.3.5+
- 16MB Flash 分区表 (`custompartitions.csv`)
- 8MB PSRAM (Octal, 80MHz)

### 构建命令

```bash
# ESP-IDF 方式
idf.py set-target esp32s3
idf.py menuconfig        # 配置参数
idf.py build             # 编译
idf.py -p /dev/ttyUSB0 flash monitor  # 烧录并监视

# Arduino 方式 (通过 ESP-IDF 组件)
idf.py build
```

### LittleFS 文件系统镜像

```bash
# 生成 LittleFS 镜像 (含 boot logo)
../extra/tools/gen_littlefs.bat
# 或
python ../tools/mkspiffs.py -p 4096 -b 8192 -s 12582912 ../extra/data/ littlefs.bin

# 烧录 LittleFS
idf.py -p /dev/ttyUSB0 flash_littlefs
```

### 完整擦除

```bash
idf.py -p /dev/ttyUSB0 erase_flash    # 擦除整个 Flash
idf.py -p /dev/ttyUSB0 erase_parts    # 仅擦除 NVS 和 OTADATA
```

---

## 版本规划

| 版本 | 状态 | 功能 |
|------|------|------|
| v0.1.0 | ✓ | Boot 按钮测试、OLED 显示、WS2812 |
| v0.1.1 | ✓ | 串口输出、SPI LCD、I2C 初始化 |
| v0.1.2 | ✓ | WiFi AP/STA、WebServer、OTA、摄像头 |
| v0.1.3 | 开发中 | NVS 配置持久化、票务监控接口 |
| v0.2.0 | 规划 | 连点器核心、风控回避、二维码购票 |
| v0.3.0 | 规划 | Web 管理后台完善、WebSocket 实时推送 |
| v1.0.0 | 规划 | 正式发布 |

---

## 技术栈

- **框架**: Arduino (通过 ESP-IDF 组件) + ESP-IDF 底层 API
- **图形**: LovyanGFX (ST7789, FT5x06)
- **网络**: ESP32 WiFi (STA+AP), mDNS, WebServer, HTTPClient
- **存储**: Preferences (NVS), LittleFS
- **摄像头**: esp32-camera (OV3660, MJPEG)
- **LED**: ESP-IDF led_strip (RMT 驱动 WS2812)
- **时间**: CTG_TimeLib (兼容 Arduino TimeLib)
- **按键**: guy_button (去抖 + 多重点击检测)
