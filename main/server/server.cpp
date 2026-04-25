#include "server.hpp"
#include "NetworkEvents.h"
#include "NetworkUdp.h"
#include "WiFi.h"
#include "UpdateServer.hpp"
#include "ESPmDNS.h"
#include "../gfxconfig.hpp"
#include "sdkconfig.h"

static const char serverIndex[] PROGMEM =
R"(<!DOCTYPE html><html lang='zh-cn'><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,
initial-scale=1'/></head><body><form method='POST' action='' enctype='multipart/form-data'>固件:<br><input 
type='file' accept='.bin,.bin.gz' name='firmware'><input type='submit' value='更新固件'></form><form 
method='POST' action='' enctype='multipart/form-data'>LittleFS文件系统镜像:<br><input type='file' accept=
'.bin,.bin.gz,.image' name='filesystem'><input type='submit' value='更新镜像'></form></body></html>)";
static const char successResponse[] PROGMEM =
"<META charset='utf-8' http-equiv=\"refresh\" content=\"15;URL=/\">更新成功! 重启中...";
static const char *csrfHeaders[2] = {"Origin", "Host"};


int conf_status = 0;  //标记WiFi配网状态: 当此值为1时, 说明配网程序收到了WiFi SSID和密码信息, 尝试连接.
                      //此变量为2 说明配网成功了. 连接到了WiFi并显示当前时间.
int scanres = 0;      //WiFi扫描结果数量
String recv_ssid = "";//接收到的WiFi SSID
String recv_psk = ""; //接收到的WiFi 密码

bool connectToWiFi(bool startApIfFail){
  WiFi.mode(WIFI_STA);
  WiFi.enableIPv6();
  WiFi.begin();
  Serial.print("Connceting to: ");
  Serial.println(WiFi.SSID());
  WiFi.onEvent([](arduino_event_id_t e){
    if(e == ARDUINO_EVENT_WIFI_STA_GOT_IP6){
      Serial.print("EVENT STA IPv6: ");
      Serial.println(WiFi.globalIPv6());
      Serial.print("EVENT Gateway IP: ");
      Serial.println(WiFi.gatewayIP());
      Serial.print("EVENT DNS Server IP: ");
      Serial.println(WiFi.dnsIP());
    }});  // Will call WiFiEvent() from another thread.
  Serial.println("");

  // Wait for connection
  uint32_t timeout = millis()+8000;
  while (millis() < timeout) {
    delay(10);
    if(WiFi.status() == WL_CONNECTED) timeout = 0;
  }
  if(timeout && startApIfFail){
    server_setup("网络配置, 请<a href=\"/wificfg\">点击配置WiFi连接</a>");

    do{ //没有连接到目标SSID时 一直循环连接.

      conf_status=0; //重置配置状态变量

      scanres = WiFi.scanNetworks(); //开始扫描网络
      
      Serial.printf("[WiFi] WiFi Scan %d OK.\n",scanres); //关闭服务器, 尝试连接, 连接成功之后将会在屏幕上显示
      IPAddress local_IP(192,168,4,1); //设置本地AP的IP地址, 网关和子网掩码.
      IPAddress gateway(192,168,4,1);
      IPAddress subnet(255,255,255,0);
      WiFi.softAPConfig(local_IP, gateway, subnet); //注册一个WiFi AP(类比无线路由器), 可以被手机等设备连接
      WiFi.softAP("TinyTicket","103613219"); //初始化WiFi AP模式 (可以理解为路由器模式)

      while(conf_status==0){
        server_loop(); //让服务器一直运行 此函数总是返回true. 因此配网何时完成, 应在程序里设定, 适可而止
        delay(1);
      }

      //guy.server_end(); //看来是接收到啊WiFi名称和密码消息了, 现在关闭服务器, 尝试连接到WiFi...

      Serial.println("[WiFi] received SSID and PSK info"); //关闭服务器, 尝试连接, 连接成功之后将会在屏幕上显示

      WiFi.scanDelete(); //删除WiFi扫描数据
      scanres = 0; //设置扫描到的网络个数为0

      if(recv_ssid != "-"){ //检测SSID是否为空. 一般的网络SSID应该不会是这个名称吧...
        //WiFi.mode(WIFI_STA);
        WiFi.begin(recv_ssid,recv_psk); //启动STA模式, 然后尝试连接网络(当前维WIFI_AP_STA模式, 可以连接到网络)

        for(int i=0;i<1500;i++){ //等待15秒, 没连上就退出.
          if(WiFi.status() == WL_CONNECTED){ //一旦连接成功就退出循环
            conf_status=2; //标记为连接成功
            Serial.print("[WiFi] Connected!IP:"); //连接成功! 显示消息然后退出循环
            Serial.println(WiFi.localIP());
            break;
          }
          delay(10);
        }
      }
      if(conf_status!=2){ //经过循环之后发现wifi并没连接上 显示连接失败的信息.
        Serial.println("[WiFi] WiFi failed! AP and server restarted."); //连接成功! 显示消息然后退出循环
      }

    }while(conf_status!=2); // conf_status==2说明连接上了
    
  }
  return WiFi.status() == WL_CONNECTED;
}

void HTTPUpdateServer::setup(WebServer *server, const String &path, const String &username, const String &password) {

  _server = server;
  _username = username;
  _password = password;

  // collect headers for CSRF verification
  _server->collectHeaders(csrfHeaders, 2);

  // handler for the /update form page
  _server->on(path.c_str(), HTTP_GET, [&]() {
    if (_username != emptyString && _password != emptyString && !_server->authenticate(_username.c_str(), _password.c_str())) {
      return _server->requestAuthentication();
    }
    _server->send_P(200, PSTR("text/html"), serverIndex);
  });

  // handler for the /update form POST (once file upload finishes)
  _server->on(
    path.c_str(), HTTP_POST,
    [&]() {
      if (!_authenticated) {
        if (_username == emptyString || _password == emptyString) {
          _server->send(200, F("text/html"), String(F("Update error: Wrong origin received!")));
          return;
        }
        return _server->requestAuthentication();
      }
      if (Update.hasError()) {
        _server->send(200, F("text/html"), String(F("Update error: ")) + _updaterError);
      } else {
        _server->client().setNoDelay(true);
        _server->send_P(200, PSTR("text/html"), successResponse);
        delay(100);
        _server->client().stop();
        ESP.restart();
      }
    },
    [&]() {
      // handler for the file upload, gets the sketch bytes, and writes
      // them through the Update object
      HTTPUpload &upload = _server->upload();

      if (upload.status == UPLOAD_FILE_START) {
        _updaterError.clear();
        if (_serial_output) {
          Serial.setDebugOutput(true);
        }

        _authenticated = (_username == emptyString || _password == emptyString || _server->authenticate(_username.c_str(), _password.c_str()));
        if (!_authenticated) {
          if (_serial_output) {
            Serial.printf("Unauthenticated Update\n");
          }
          return;
        }

        String origin = _server->header(String(csrfHeaders[0]));
        String host = _server->header(String(csrfHeaders[1]));
        String expectedOrigin = String("http://") + host;
        if (origin != expectedOrigin) {
          if (_serial_output) {
            Serial.printf("Wrong origin received! Expected: %s, Received: %s\n", expectedOrigin.c_str(), origin.c_str());
          }
          _authenticated = false;
          return;
        }

        if (_serial_output) {
          Serial.printf("Update: %s\n", upload.filename.c_str());
        }
        if (upload.name == "filesystem") {
          if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASHFS)) {  //Instead of SPIFFS.totalBytes(). Fix https://github.com/espressif/arduino-esp32/issues/9967
            if (_serial_output) {
              Update.printError(Serial);
            }
          }
        } else {
          uint32_t maxSketchSpace = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
          if (!Update.begin(maxSketchSpace, U_FLASH)) {  //start with max available size
            _setUpdaterError();
          }
        }
      } else if (_authenticated && upload.status == UPLOAD_FILE_WRITE && !_updaterError.length()) {
        if (_serial_output) {
          Serial.printf(".");
        }
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
          _setUpdaterError();
        }
      } else if (_authenticated && upload.status == UPLOAD_FILE_END && !_updaterError.length()) {
        if (Update.end(true)) {  //true to set the size to the current progress
          if (_serial_output) {
            Serial.printf("Update Success: %u\nRebooting...\n", upload.totalSize);
          }
        } else {
          _setUpdaterError();
        }
        if (_serial_output) {
          Serial.setDebugOutput(false);
        }
      } else if (_authenticated && upload.status == UPLOAD_FILE_ABORTED) {
        Update.end();
        if (_serial_output) {
          Serial.println("Update was aborted");
        }
      }
      delay(0);
    }
  );
}



// ---------------------------------- SERVER CODE ----------------------------------
static WebServer sv(19198);
static HTTPUpdateServer httpUpdater;
static String guy_notify=emptyString; //嵌入在网页中的自定义标语
static int sfuncs=-1;
static String* sfnames=nullptr;
static String* sfevents=nullptr;
static const PROGMEM char TEXT_HTML[] = "text/html";
//static const PROGMEM char TEXT_PLAIN [] = "text/plain";
static const PROGMEM char text_http_methods[8][8]={
  "UPLOAD", "404", "HEAD", "POST", "PUT", "PATCH", "DELETE", "OPTIONS"
};
static const HTTPMethod val_http_methods[6]={
  HTTP_HEAD, HTTP_POST, HTTP_PUT, HTTP_PATCH, HTTP_DELETE, HTTP_OPTIONS
};

//JS技术不行见谅
static const PROGMEM char html_header[] = 
"<!DOCTYPE html><html lang=\"zh-cn\"><head><meta charset=\"utf-8\"><title>";
//static const PROGMEM char final_html[] ="";
static const PROGMEM char home_html[]=
"欢迎使用 TinyTicket</title></head><body><h1>TinyTicket 欢迎页面</h1>";
static const PROGMEM char end_html[] = 
"<p>TinyTicket on device " CONFIG_IDF_TARGET
" <a href=\"/update\">固件更新</a>"
"<br/>Copyright © FriendshipEnder <a href=\"" _GITHUB_LINK "\">GitHub</a> <a href=\"" _BILIBILI_LINK "\">"
"Bilibili</a><br/>版本: " TT_VERSION_STR " ,编译日期: " __DATE__ " " __TIME__ "</p></body></html>";


static void wificfg_func(){ //使用PSTR来减少对内存的消耗(不加PSTR()或者F()则字符串会存到.rodata,占用宝贵的内存)
  if(WiFi.status() == WL_CONNECTED) { 
    sv.send_P(200, PSTR("text/html"),PSTR(
      "<html><body><meta charset=\"utf-8\">已连接, 不需要再配网了。</body></html>"));
    return;
  }
  String webpage_html = F(
  "<!DOCTYPE html>"
  "<html lang='zh-cn'>"
  "<head>"
    "<meta charset='UTF-8'>"
    "<title>配置WiFi连接</title>"
  "</head>"
  "<body>"
    "<form name='input' action='/wifiok' method='GET'>"
      "<h2>wifi配置页面</h2>"
      "如需刷新WiFi列表, 请选择选项``重新扫描WiFi``并点击保存, 而不是刷新此页, 刷新此页不会刷新WiFi列表<hr/>"
      "wifi名称:<br/>"
  //    "<input type='text' name='ssid'>"
      "<select name='ssid'>"
  //      "<option value='0'>测试WiFi名称</option>" //在此放置你扫描到的所有WiFi名称
  //      "<option value='1'>1.54寸Lilygo</option>"
  );
  String webpage_html2 = F(
      "</select>"
      "<br/>"
      "wifi密码:<br/>"
      "<input type='text' name='psk'><br/>"
      "<input type='submit' value='保存'>"
    "</form>"
  "</body>"
  "</html>");
  
  for(int i=0;i<=scanres;i++){
    webpage_html += "<option value='";
    webpage_html += i;
    webpage_html += "'>";
    if(i<scanres) webpage_html += WiFi.SSID(i);
    else webpage_html += "重新扫描WiFi";
    webpage_html += "</option>";
  }
  sv.send_P(200, PSTR("text/html"), (webpage_html+webpage_html2).c_str());
} //于此相应, 使用send_P函数而不是send函数来发送数据

static void wifiok_func(){
  if(sv.hasArg("ssid")) {
    if((sv.arg("ssid")).toInt() == scanres){
      recv_ssid = "-"; //空白字符串 退出 重新扫描
    }
    else recv_ssid=WiFi.SSID((sv.arg("ssid")).toInt());
    if(sv.hasArg("psk")) {
      recv_psk=sv.arg("psk");
      if(recv_ssid!="") conf_status=1; //接收到了WiFi SSID信息和密码信息
    }
  }
  if(recv_ssid == "-"){
    sv.send_P(200, PSTR("text/html"), PSTR("<html><body><meta charset=\"utf-8\" http-equiv=\"refresh\""
    " content=\"8;url=/wificfg\">正在扫描WiFi, 8秒后自动跳转.</body></html>"));
  }
  else if(conf_status>=1){
    String s=F("<html><body><meta charset=\"utf-8\">配置成功,正在连接...<br/>WiFi名称:");
    s += recv_ssid;
    s += F("<br/>WiFi密码:");
    s += recv_psk;
    s += F("<br/>连接成功的消息会显示在墨水屏上.</body></html>");
    sv.send_P(200, PSTR("text/html"), s.c_str());
  }
  else sv.send_P(200, PSTR("text/html"), //没有给定SSID, 无法连接到WiFi.
    PSTR("<html><body><meta charset=\"utf-8\">配置失败,缺少信息</body></html>"));
}

void handleFinal(){
  Serial.print("[server] visitor IP: ");
  Serial.println(sv.client().remoteIP());
  String s = FPSTR(html_header);
  //s += FPSTR(final_html);
  s += FPSTR(home_html); //正常应当显示后面这个home_html
  s += guy_notify;
  s += F("<hr/>");
  if(sfuncs>0){
    s+=F("以下链接为<b>控制台功能</b><br/>"); //换行
    for(int i=0;i<sfuncs;i++){
      int spec = -1;
      for(int ij=0;ij<8;ij++){
        if(!strcmp_P(sfnames[i].c_str(),text_http_methods[ij])) spec = ij;
      }
      if(spec != -1 || sfnames[i]==emptyString) continue;
      s+=F("<a href=\"");
      s+=sfevents[i];
      s+=F("\">");
      s+=sfnames[i];
      s+=F("</a> ");
    }
    s+=F("<br/><hr/>"); //换行
  }
#ifdef READGUY_ENABLE_SD
  if(!READGUY_sd_ok)  s+=F("SD卡不可用!!!<br/>");
#if (defined(ESP8266)) //此函数速度太慢了, 因此删掉不用了
  /*else{
    fs::FSInfo64 *sdInfo = new fs::FSInfo64; //获取SD数据大小
    //Serial.println("start get_info");
    SDFS.info64(*sdInfo);
    //Serial.println("end get_info");
    s+=F("SD card size: ");
    s+=(uint32_t)(sdInfo->totalBytes/1024);
    s+=F("KB, used size: ");
    s+=(uint32_t)(sdInfo->usedBytes/1024);
    s+=F("KB.<br/>");
    delete sdInfo;
  }*/
  else s+=F("SD卡已插入.<br/>"); //对于大容量(>2GB)卡, SDFS.info64(*sdInfo)函数调用速度太慢(17秒)
#else
  else{
    uint32_t sz;
    uint32_t usesz;
    sdcard_type_t cardType;
#if (defined(READGUY_IDF_TARGET_MATRIX_SDIO))
    if(READGUY_shareSpi){
#endif
      sz=(uint32_t)(SD.cardSize()/1024);
      usesz=(uint32_t)(SD.usedBytes()/1024);
      cardType=SD.cardType();
#if (defined(READGUY_IDF_TARGET_MATRIX_SDIO))
    }
    else{
      sz=(uint32_t)(SD_MMC.cardSize()/1024);
      usesz=(uint32_t)(SD_MMC.usedBytes()/1024);
      cardType=SD_MMC.cardType();
    }
#endif
    s+=F("SD Card Type: ");
         if(cardType == CARD_MMC)  s+=F("MMC");
    else if(cardType == CARD_SD)   s+=F("SDSC");
    else if(cardType == CARD_SDHC) s+=F("SDHC");
    else s+=F("UNKNOWN");
    s+=F(", SD card size: ");
    s+=sz;
    s+=F(", used size: ");
    s+=usesz;
    s+=F("KB.<br/>");
  }
#endif
#endif
  s+=F("当前WiFi模式: ");
  switch(WiFi.getMode()){
    case WIFI_AP_STA:
    s+=F("热点+");
    [[fallthrough]];
    case WIFI_STA:
    s+=F("正常联网模式, 已连接WiFi名称: ");
    s+=WiFi.SSID();
    s+=F(",<br/>IP地址: ");
    s+=WiFi.localIP().toString();
    s+=F(", IPV6地址: ");
    s+=WiFi.globalIPv6().toString();
    break;
    case WIFI_AP:
    s+=F("热点配置模式, <a href=\"/wificfg\">点击配置WiFi连接</a>");
    break;
    default: break;
  }
  s+=F("<br/>芯片型号: ");
#if (defined(ESP8266))
  s+=F("ESP-12E or 12F");
#else
  s+=ESP.getChipModel();
  s+=F(" Rev");
  s+=ESP.getChipRevision();
#endif
  s+=F(", 芯片闪存ID: ");
  char cbuf[20]="";
#if (ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(4, 3, 0))
  //uint64_t gotID;
  //esp_flash_read_unique_chip_id(esp_flash_default_chip,&gotID);
  ////sprintf(cbuf, "%016llx", gotID);
  //sprintf(cbuf, "%08x%08x",(unsigned int)(gotID>>32),(unsigned int)(gotID&0xffffffffu));
  getFlashChipID(cbuf);
#else
  uint32_t chipId = 0;
  for(int i=0; i<17; i=i+8) {
    chipId |= ((ESP.getEfuseMac() >> (40 - i)) & 0xff) << i;
  }
  sprintf(cbuf, "0x%08x",chipId);
#endif
  s+=cbuf;
  s+=F("<br/>闪存容量: ");
  s+=ESP.getFlashChipSize()/1024;
  s+=F("KB, MAC地址: ");
  s+=WiFi.macAddress();
  s+=F(", 当前可用内存: ");
  s+=esp_get_free_heap_size();
  s+=F("<br/>ESP-IDF版本: ");
  s+=esp_get_idf_version();
  //s+=F("<br/>"); //换行 
  sv.send_P(200, TEXT_HTML, (s+FPSTR(end_html)).c_str());
}
void handleNotFound(){
  String message = "File Not Found\n\n";
  message += "URI: ";
  message += sv.uri();
  message += "\nMethod: ";
  message += (sv.method() == HTTP_GET) ? "GET" : "POST";
  message += "\nArguments: ";
  message += sv.args();
  message += "\n";
  for (uint8_t i = 0; i < sv.args(); i++) {
    message += " " + sv.argName(i) + ": " + sv.arg(i) + "\n";
  }
  sv.send(404, "text/plain", message);
}
void server_setup(const String &notify, const serveFunc *serveFuncs, int funcs){
  //启动WiFi服务器端, 这样就可以进行配网工作
  if(sfuncs!=-1) server_end(); //避免重复服务器setup
  httpUpdater.setup(&sv);
  sv.on("/",HTTP_GET,handleFinal);
  sv.on("/wificfg",HTTP_GET,wificfg_func);
  sv.on("/wifiok",HTTP_GET,wifiok_func);
  sv.onNotFound(handleNotFound); //处理404的情况
  guy_notify=notify;
  sfuncs=funcs; //设置服务函数列表
  if(sfnames!=nullptr) { delete [] sfnames; delete [] sfevents; } //严防内存泄露
  if(sfuncs>0){
    sfnames=new String[sfuncs];
    sfevents=new String[sfuncs];
    for(int i=0;i<sfuncs;i++){   //set-up 第三方库内容, 初始化后即可使用
      int spec = -1;
      for(int ij=0;ij<8;ij++){   //处理一些HTTP不同类型请求.
        if(!strcmp_P(serveFuncs[i].linkname.c_str(),text_http_methods[ij])) spec = ij;
      }
      if(spec>1) sv.on(serveFuncs[i].event,val_http_methods[spec-2],std::bind(serveFuncs[i].func,&sv));
      else if(spec==1) sv.onNotFound(std::bind(serveFuncs[i].func,&sv)); //404
      else if(spec==0) sv.onFileUpload(std::bind(serveFuncs[i].func,&sv)); //文件上传
      else sv.on(serveFuncs[i].event,HTTP_GET,std::bind(serveFuncs[i].func,&sv));
      sfnames[i]  = serveFuncs[i].linkname;
      sfevents[i] = serveFuncs[i].event;
    }
  }
  else { sfnames=nullptr; sfevents=nullptr; }

  sv.begin();   
  MDNS.begin("TinyTicket");
  MDNS.addService("http","tcp",80);
  Serial.print(F("[Guy server] Done! visit "));
  if(WiFi.getMode() == WIFI_AP) Serial.println(F("192.168.4.1"));
  else Serial.println(WiFi.localIP());
}
void server_loop(){ //此时等待网页操作完成响应...
  sv.handleClient();
}
void server_end(){
  sv.stop();
  MDNS.end();
  sfuncs=-1;
  delete [] sfnames;
  delete [] sfevents;
  sfnames=nullptr;
  sfevents=nullptr;
}

#define NTP_SERVERS 3
NetworkUDP udp;
uint8_t packetBuffer[48];
//const int16_t timeZone = 8; //Beijing
const int16_t localPort = 1337;
time_t getNTPTime(){
  const char * ntpServerName[NTP_SERVERS] = {
    "ntp1.aliyun.com","cn.ntp.org.cn","cn.pool.ntp.org"
  };
  time_t _now = 0;
  if(!WiFi.isConnected()) return 0;
  udp.begin(localPort);
  Serial.print("Local port: ");
  Serial.println(localPort);
  for(int i=0;i<NTP_SERVERS;i++){//最多尝试10次对时请求
      _now=0;
      char ntpHost[32];
      IPAddress ntpServerIP; // NTP server's ip address
      
      while (udp.parsePacket() > 0) ; // discard any previously received packets
      Serial.println(F("Transmit NTP Request"));
      // get a random server from the pool
      strncpy_P(ntpHost,ntpServerName[i],31);
      ntpHost[31] = '\0';
      WiFi.hostByName(ntpHost, ntpServerIP);
      Serial.print(FPSTR(ntpServerName[i]));
      Serial.write(':');
      Serial.println(ntpServerIP);

      // set all bytes in the buffer to 0
      memset(packetBuffer, 0, 48);
      // Initialize values needed to form NTP request
      // (see URL above for details on the packets)
      packetBuffer[0] = 0b11100011;   // LI, Version, Mode
      packetBuffer[1] = 0;     // Stratum, or type of clock
      packetBuffer[2] = 6;     // Polling Interval
      packetBuffer[3] = 0xEC;  // Peer Clock Precision
      // 8 bytes of zero for Root Delay & Root Dispersion
      packetBuffer[12] = 49;
      packetBuffer[13] = 0x4E;
      packetBuffer[14] = 49;
      packetBuffer[15] = 52;
      // all NTP fields have been given values, now
      // you can send a packet requesting a timestamp:
      udp.beginPacket(ntpServerIP, 123); //NTP requests are to port 123
      udp.write(packetBuffer, 48);
      udp.endPacket();

      uint32_t beginWait = millis();
      while (millis() - beginWait < 1500) {
        int size = udp.parsePacket();
        if (size >= 48) {
          Serial.println("Receive NTP Response");
          udp.read(packetBuffer, 48);  // read packet into the buffer
          unsigned long secsSince1900;
          // convert four bytes starting at location 40 to a long integer
          secsSince1900 =  (unsigned long)packetBuffer[40] << 24;
          secsSince1900 |= (unsigned long)packetBuffer[41] << 16;
          secsSince1900 |= (unsigned long)packetBuffer[42] << 8;
          secsSince1900 |= (unsigned long)packetBuffer[43];
          _now = secsSince1900 - 2208988800UL; // + timeZone * 3600;
          break;
        }
      }// return 0 if unable to get the time
      if(_now) break; //成功后立即退出
      else Serial.println("No NTP Response :-(");
      yield();
  }
  if(_now){
    if(time(nullptr) < 1577836800){ //时区未设置 (比较时间为2020年1月1日 00:00:00)
      setenv("TZ", "CST-8", 1); //设置时区变量 (当前设置为北京时间)
      tzset();
    }
    timeval tm_now={_now, 0};
    settimeofday(&tm_now,nullptr);
  }
  return _now;
}