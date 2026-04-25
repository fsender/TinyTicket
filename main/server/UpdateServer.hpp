#ifndef __HTTP_UPDATE_SERVER_H
#define __HTTP_UPDATE_SERVER_H

#include <Arduino.h>
#include <StreamString.h>
#include <Update.h>
#include <WebServer.h>

class HTTPUpdateServer {
public:
  HTTPUpdateServer(bool serial_debug = false) {
    _serial_output = serial_debug;
    _server = NULL;
    _username = emptyString;
    _password = emptyString;
    _authenticated = false;
  }

  void setup(WebServer *server) {
    setup(server, emptyString, emptyString);
  }

  void setup(WebServer *server, const String &path) {
    setup(server, path, emptyString, emptyString);
  }

  void setup(WebServer *server, const String &username, const String &password) {
    setup(server, "/update", username, password);
  }

  void setup(WebServer *server, const String &path, const String &username, const String &password) ;

  void updateCredentials(const String &username, const String &password) {
    _username = username;
    _password = password;
  }

protected:
  void _setUpdaterError() {
    if (_serial_output) {
      Update.printError(Serial);
    }
    StreamString str;
    Update.printError(str);
    _updaterError = str.c_str();
  }

private:
  bool _serial_output;
  WebServer *_server;
  String _username;
  String _password;
  bool _authenticated;
  String _updaterError;
};

#endif
