/**
 * @file main.cpp
 * @author FriendshipEnder
 * @brief 主函数
 * @version 0.1.1
 * @date 2026-02-08
 */
#include "Arduino.h"
#include "esp_flash.h"
#include "gfxconfig.hpp"
#include "server/server.hpp"
#include "xiun_ws2812.h"
#include <WiFi.h>
#include <NetworkClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include "server.hpp"
#include "TimeLib.h"

void f1(WebServer * sv); //服务器响应回调函数. 当启动AP配网服务器时, 这些函数将会被调用
void f2(WebServer * sv);
void f3(WebServer * sv);
camera_fb_t * fb = NULL;
void handleCameraRoot(WebServer * sv);
void handleDownload(WebServer * sv);
void streamJPG(WebServer * sv);

serveFunc server_event[6]={ //设置一个服务器响应回调函数的容器.
  {"按钮1","/btn1",f1}, //需要向容器的第一个元素中添加链接名称, 链接响应和链接回调函数
  {"按钮2","/btn2",f2}, //链接响应必须以斜线字符开头
  {"","/btn3",f3}, //将HTML响应的事件名改为空白字符串, 就不会显示进入此链接的按钮, 只能通过其他页面跳转
  {"打开摄像头","/camera",handleCameraRoot},
  {"","/download",handleDownload},
  {"","/stream",streamJPG}
}; //这里不太好理解, 不过看完示例应该就会了

void setup(void) {
  initSystem();
  xiun_ws2812_fill(0x010100);
  connectToWiFi();
  Serial.println("");
  Serial.print("Connected to ");
  Serial.println(WiFi.SSID());
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  Serial.print("Local IP V6 address: ");
  Serial.println(WiFi.linkLocalIPv6());
  Serial.print("Global IP V6 address: ");
  Serial.println(WiFi.globalIPv6());
  setUTCTime(getNTPTime());
  Serial.println("Time Sync finished.");

  initCamera();
  server_setup("<h3>网页测试</h3>只是测试一下网页功能是否正常罢了",server_event,6);
  Serial.println("HTTP server started");
  xiun_ws2812_fill(0);
}

void loop(void) {
  server_loop();
  delay(2);  //allow the cpu to switch to other tasks

  static int lastSecond = -1;
  if(second()!=lastSecond){
    gfx.clearDisplay();
    gfx.setCursor(0,0);
    gfx.printf("%d年%d月%d日\n%02d:%02d:%02d\n",year(), month(), day(), hour(), minute(), second());
    gfx.println(WiFi.localIP());
    gfx.println(WiFi.globalIPv6());
    gfx.display();
    lastSecond = second();
  }
}

void f1(WebServer * sv){
  sv->send_P(200, PSTR("text/html"), PSTR("<html><body><meta charset=\"utf-8\">按钮1服务函数</body></html>"));
}
void f2(WebServer * sv){
  sv->send_P(200, PSTR("text/html"), PSTR(R"EOF(<html><body><meta charset="utf-8">按钮2服务函数 <a href="/btn3">按钮3</a></body></html>)EOF"));
}
void f3(WebServer * sv){
  sv->send_P(200, PSTR("text/html"), PSTR("<html><body><meta charset=\"utf-8\">按钮3服务函数</body></html>"));
}

// ==================== 生成MJPEG流 ====================
void streamJPG(WebServer * sv) {
  WiFiClient client = sv->client();
  String response = "HTTP/1.1 200 OK\r\n";
  response += "Content-Type: multipart/x-mixed-replace; boundary=frame\r\n\r\n";
  sv->sendContent(response);

  while (client.connected()) {
    fb = esp_camera_fb_get();
    if (!fb) {
      Serial.println("获取帧缓存失败");
      break;
    }
    uint8_t *fout = NULL;
    size_t outlen = 0;
    frame2jpg(fb, 75, &fout, &outlen);
    esp_camera_fb_return(fb);

    // 发送MJPEG帧边界
    sv->sendContent("--frame\r\n");
    sv->sendContent("Content-Type: image/jpeg\r\n");
    sv->sendContent(String("Content-Length: ") + outlen + "\r\n\r\n");
    
    // 发送JPEG数据
    sv->sendContent((const char *)fout, outlen);
    sv->sendContent("\r\n");
    
    // 释放帧缓存
    free(fout);
    fb = NULL;

    // 小延迟避免卡死
    if (!client.connected()) break;
    delay(1);
  }
}

// ==================== 处理图片下载请求 ====================
void handleDownload(WebServer * sv) {
  fb = esp_camera_fb_get();
  if (!fb) {
    sv->send(500, "text/plain", "Failed to get frame");
    return;
  }
  uint8_t *fout = NULL;
  size_t outlen = 0;
  frame2jpg(fb, 90, &fout, &outlen);
  esp_camera_fb_return(fb);

  // 设置响应头，触发文件下载
  String resp = String("HTTP/1.1 200 OK\r\n"
                       "Content-Type: image/jpeg\r\n"
                       "Content-Disposition: attachment; filename=camera_capture.jpg\r\n"
                       "Content-Length: ") + outlen + "\r\n\r\n";
  sv->sendContent(resp);
  sv->sendContent((const char *)fout,outlen);
  sv->sendContent("\r\n");

  free(fout);
  fb = NULL;
}

// ==================== 网页HTML内容 ====================
void handleCameraRoot(WebServer * sv) {
  static const char * html = R"HTML(<!DOCTYPE html><html><head><meta charset="UTF-8"><meta name="viewport" 
content="width=device-width, initial-scale=1.0"><title>ESP32S3 摄像头监控</title><style>
body {font-family: Arial, sans-serif;max-width: 800px;margin: 20px auto;padding: 0 20px;
background-color: #f5f5f5;}.container {background: white;padding: 20px;border-radius: 10px;
box-shadow: 0 2px 10px rgba(0,0,0,0.1);}h1 {color: #333;text-align: center;}.camera-view {
text-align: center;margin: 20px 0;}img {max-width: 100%;border-radius: 5px;border: 2px solid #ddd;
}.btn-download {display: block;width: 200px;height: 45px;line-height: 45px;margin: 20px auto;
background-color: #007bff;color: white;text-align: center;text-decoration: none;border-radius: 5px;
font-size: 16px;cursor: pointer;border: none;}.btn-download:hover {background-color: #0056b3;}
</style></head><body><div class="container"><h1>ESP32S3 摄像头实时画面</h1><div class="camera-view">
<img src="/stream" alt="摄像头实时画面"></div><button class="btn-download" onclick="downloadImage()">
下载当前画面</button></div><script>
function downloadImage() {
window.location.href = '/download';
const btn = document.querySelector('.btn-download');
btn.disabled = true;
btn.textContent = '下载中...';
setTimeout(() => {
btn.disabled = false;
btn.textContent = '下载当前画面';
}, 2000);
}
</script></body></html>)HTML";

  sv->send(200, "text/html", html);
}
