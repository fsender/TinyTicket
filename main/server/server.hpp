/**
 * @file server.hpp
 * @author FriendshipEnder
 * @brief 图形引擎
 * @date 2026-02-06
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#ifndef _SERVER_HPP_FILE
#define _SERVER_HPP_FILE


#include <Arduino.h>
#include <time.h>
#include "WebServer.h"
#include "UpdateServer.hpp"

typedef struct {
  String linkname; 
  String event;    //链接名称 事件URI
  std::function<void(WebServer*)> func; //触发时执行的函数
} serveFunc;

bool connectToWiFi(bool startApIfFail = 1);
void server_setup(const String &notify=emptyString, const serveFunc *serveFuncs = nullptr, int funcs = 0);
void server_loop();
void server_end();
time_t getNTPTime();

#endif
