#include "webserver.h"
#include "debug.h"
#include "duckscript.h"
#include "settings.h"
#include "com.h"
#include "cli.h"
#include "config.h"
#include "webfiles.h"
#include "storage.h"
#include "script_log.h"
#include "script_library.h"
#include "attackmode.h"

#include <WiFi.h>
#include <SPIFFS.h>
#include <ESPAsyncWebServer.h>
#include <Update.h>

static AsyncWebServer server(80);
static AsyncWebSocket ws("/ws");
static File uploadFile;
static bool uploadRejected = false;
static bool fwUpdateOk = false;
static bool fwUpdateRejected = false;
static AsyncWebSocketClient *activeWsClient = nullptr;

static bool checkAuth(AsyncWebServerRequest *req) {
  String pw = settings::getWebPassword();
  if (!pw.length()) return true;
  if (req->hasHeader("X-Duck-Password")) {
    return req->header("X-Duck-Password") == pw;
  }
  if (req->hasParam("pw")) {
    return req->getParam("pw")->value() == pw;
  }
  return false;
}

static void sendAuthRequired(AsyncWebServerRequest *req) {
  req->send(401, "text/plain", "Yetkisiz erişim — X-Duck-Password başlığını veya ?pw= parametresini kullanın.");
}

static bool isScriptFile(const String &filename) {
  return filename.endsWith(".txt") || filename.endsWith(".duck");
}

static bool isSafeScriptName(const String &name) {
  String base = name;
  int slash = base.lastIndexOf('/');
  if (slash >= 0) base = base.substring(slash + 1);
  if (!base.length() || !isScriptFile(base)) return false;
  if (base.indexOf("..") >= 0 || base.indexOf('\\') >= 0) return false;
  for (size_t i = 0; i < base.length(); ++i) {
    char c = base[i];
    bool ok = (c >= 'a' && c <= 'z') ||
              (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') ||
              c == '_' || c == '-' || c == '.' || c == '/';
    if (!ok) return false;
  }
  return true;
}

static bool parseScriptParam(const String &name, storage::Ref &ref) {
  if (!isSafeScriptName(name)) return false;
  if (!storage::parseRef(name, ref)) return false;
  return true;
}

static String getContentType(const String &filename) {
  if (filename.endsWith(".html")) return "text/html";
  if (filename.endsWith(".css"))  return "text/css";
  if (filename.endsWith(".js"))   return "application/javascript";
  if (filename.endsWith(".png"))  return "image/png";
  if (filename.endsWith(".jpg"))  return "image/jpeg";
  if (filename.endsWith(".ico"))  return "image/x-icon";
  return "text/plain";
}

static String jsonEscape(const String &value) {
  static const char HEX_DIGITS[] = "0123456789abcdef";
  String escaped;
  escaped.reserve(value.length() + 8);
  for (size_t i = 0; i < value.length(); ++i) {
    uint8_t c = static_cast<uint8_t>(value[i]);
    if (c == 34 || c == 92) {
      escaped += static_cast<char>(92);
      escaped += static_cast<char>(c);
    } else if (c == 8 || c == 9 || c == 10 || c == 12 || c == 13) {
      escaped += static_cast<char>(92);
      escaped += (c == 8) ? "b" : (c == 9) ? "t" : (c == 10) ? "n" : (c == 12) ? "f" : "r";
    } else if (c < 0x20) {
      escaped += static_cast<char>(92);
      escaped += "u00";
      escaped += HEX_DIGITS[(c >> 4) & 0x0F];
      escaped += HEX_DIGITS[c & 0x0F];
    } else {
      escaped += static_cast<char>(c);
    }
  }
  return escaped;
}

static bool loadScriptBody(const String &filename, String &body, String &err, int &httpCode);

static void handleListScripts(AsyncWebServerRequest *req) {
  if (!checkAuth(req)) { sendAuthRequired(req); return; }
  req->send(200, "application/json", storage::listAllScriptsJson());
}

static void handleLibrary(AsyncWebServerRequest *req) {
  if (!checkAuth(req)) { sendAuthRequired(req); return; }
  if (req->hasParam("s")) {
    String body, err;
    int code = 500;
    if (!loadScriptBody(req->getParam("s")->value(), body, err, code)) {
      req->send(code, "text/plain", err);
      return;
    }
    req->send(200, "text/plain", body);
    return;
  }
  if (req->hasParam("all")) {
    req->send(200, "application/json", script_library::listCombinedJson());
    return;
  }
  req->send(200, "application/json", script_library::listJson());
}

static void handleExecLog(AsyncWebServerRequest *req) {
  if (!checkAuth(req)) { sendAuthRequired(req); return; }
  if (req->hasParam("format") && req->getParam("format")->value() == "text") {
    req->send(200, "text/plain", script_log::getText());
    return;
  }
  req->send(200, "application/json", script_log::getJson());
}

static void handleStorageInfo(AsyncWebServerRequest *req) {
  if (!checkAuth(req)) { sendAuthRequired(req); return; }
  req->send(200, "application/json", storage::infoJson());
}

static void handleDeleteScript(AsyncWebServerRequest *req) {
  if (!checkAuth(req)) { sendAuthRequired(req); return; }
  if (!req->hasParam("s")) {
    req->send(400, "text/plain", "s parametresi eksik");
    return;
  }
  String filename = req->getParam("s")->value();
  storage::Ref ref;
  if (!parseScriptParam(filename, ref)) {
    req->send(400, "text/plain", "Geçersiz betik adı");
    return;
  }
  if (!storage::exists(ref)) {
    req->send(404, "text/plain", "Bulunamadı");
    return;
  }
  if (!storage::remove(ref)) {
    req->send(500, "text/plain", "Silme başarısız");
    return;
  }
  req->send(200, "text/plain", "Silindi");
}

static void handleRunScript(AsyncWebServerRequest *req) {
  if (!checkAuth(req)) { sendAuthRequired(req); return; }
  if (req->hasParam("cmd")) {
    String cmd = req->getParam("cmd")->value();
    if (!cmd.length()) {
      req->send(400, "text/plain", "Boş komut");
      return;
    }
    if (!com::executeNow(cmd)) {
      req->send(400, "text/plain", "Komut ayrıştırılamadı");
      return;
    }
    req->send(200, "text/plain", "Çalıştırılıyor: " + cmd);
    return;
  }

  if (!req->hasParam("s")) {
    req->send(400, "text/plain", "s parametresi eksik");
    return;
  }
  String filename = req->getParam("s")->value();
  if (!isSafeScriptName(filename)) {
    req->send(400, "text/plain", "Geçersiz betik adı");
    return;
  }
  storage::Ref ref;
  if (!storage::resolveScript(filename, ref)) {
    String libraryBody;
    if (!script_library::readExample(filename, libraryBody)) {
      req->send(404, "text/plain", "Bulunamadı");
      return;
    }
    if (!storage::parseRef(filename, ref)) {
      req->send(400, "text/plain", "Geçersiz betik adı");
      return;
    }
    if (!storage::writeFile(ref, libraryBody)) {
      req->send(500, "text/plain", "Kütüphane betiği yüklenemedi");
      return;
    }
    if (!storage::resolveScript(filename, ref)) {
      req->send(500, "text/plain", "Kütüphane betiği yüklendi ancak yolu çözümlenemedi");
      return;
    }
  }
  if (!duckscript::run(ref.display)) {
    req->send(409, "text/plain", "Zaten çalışıyor veya başlatılamadı");
    return;
  }
  req->send(200, "text/plain", "Çalıştırılıyor");
}

static void handleSaveSettings(AsyncWebServerRequest *req) {
  if (!checkAuth(req)) { sendAuthRequired(req); return; }
  if (req->hasParam("ssid", true)) {
    String ssid = req->getParam("ssid", true)->value();
    if (!ssid.length() || ssid.length() > 32) {
      req->send(400, "text/plain", "Geçersiz SSID");
      return;
    }
    settings::setSSID(ssid);
  }

  if (req->hasParam("password", true)) {
    String password = req->getParam("password", true)->value();
    if (password.length() < 8 || password.length() > 63) {
      req->send(400, "text/plain", "Geçersiz parola");
      return;
    }
    settings::setPassword(password);
  }

  if (req->hasParam("channel", true)) {
    uint8_t channel = static_cast<uint8_t>(req->getParam("channel", true)->value().toInt());
    if (channel < 1 || channel > 13) {
      req->send(400, "text/plain", "Geçersiz kanal");
      return;
    }
    settings::setChannel(channel);
  }

  if (req->hasParam("autorun_script", true)) {
    String scriptName = req->getParam("autorun_script", true)->value();
    if (scriptName.length() && !isSafeScriptName(scriptName)) {
      req->send(400, "text/plain", "Geçersiz betik adı");
      return;
    }
    if (scriptName.length()) {
      storage::Ref ref;
      if (!storage::resolveScript(scriptName, ref)) {
        req->send(404, "text/plain", "Betik bulunamadı");
        return;
      }
    }
    settings::setAutorun(scriptName);
  }

  if (req->hasParam("stealth", true)) {
    settings::setStealthMode(req->getParam("stealth", true)->value() == "1");
  }
  if (req->hasParam("hidden_ap", true)) {
    settings::setHiddenAp(req->getParam("hidden_ap", true)->value() == "1");
  }
  if (req->hasParam("web_password", true)) {
    settings::setWebPassword(req->getParam("web_password", true)->value());
  }
  if (req->hasParam("autorun_delay_min", true) && req->hasParam("autorun_delay_max", true)) {
    settings::setAutorunDelay(
        static_cast<uint16_t>(req->getParam("autorun_delay_min", true)->value().toInt()),
        static_cast<uint16_t>(req->getParam("autorun_delay_max", true)->value().toInt()));
  }

  settings::save();
  req->send(200, "text/plain", "Tamam (gizli erişim noktasını uygulamak için yeniden başlatın)");
}

static void handleGetSettings(AsyncWebServerRequest *req) {
  if (!checkAuth(req)) { sendAuthRequired(req); return; }
  String json = "{";
  json += "\"ssid\":\"" + jsonEscape(settings::getSSID()) + "\",";
  json += "\"password\":\"" + jsonEscape(settings::getPassword()) + "\",";
  json += "\"channel\":" + String(settings::getChannel()) + ",";
  json += "\"autorun_script\":\"" + jsonEscape(settings::getAutorun()) + "\",";
  json += "\"stealth\":" + String(settings::getStealthMode() ? "true" : "false") + ",";
  json += "\"hidden_ap\":" + String(settings::getHiddenAp() ? "true" : "false") + ",";
  json += "\"web_password\":\"" + jsonEscape(settings::getWebPassword()) + "\",";
  json += "\"autorun_delay_min\":" + String(settings::getAutorunDelayMin()) + ",";
  json += "\"autorun_delay_max\":" + String(settings::getAutorunDelayMax());
  json += "}";
  req->send(200, "application/json", json);
}

static void onUpload(AsyncWebServerRequest *request, String filename, size_t index,
                     uint8_t *data, size_t len, bool final) {
  if (!index) {
    if (!checkAuth(request)) {
      uploadRejected = true;
      request->send(401, "text/plain", "Yetkisiz erişim");
      return;
    }
    uploadRejected = false;
    if (!isSafeScriptName(filename)) {
      uploadRejected = true;
      request->send(400, "text/plain", "Geçersiz betik adı");
      return;
    }
    storage::Ref ref;
    if (!storage::parseRef(filename, ref)) {
      uploadRejected = true;
      request->send(400, "text/plain", "Geçersiz betik adı");
      return;
    }
    uploadFile = SPIFFS.open(ref.path, FILE_WRITE);
    if (!uploadFile) {
      uploadRejected = true;
      request->send(500, "text/plain", "Dosya açılamadı");
      return;
    }
  }

  if (!uploadRejected && uploadFile) {
    size_t written = uploadFile.write(data, len);
    if (written != len) {
      uploadRejected = true;
      uploadFile.close();
      request->send(500, "text/plain", "Yazma başarısız");
    }
  }

  if (final) {
    if (uploadFile) uploadFile.close();
    if (!uploadRejected) {
      request->send(200, "text/plain", "Yüklendi");
    }
  }
}

static void onFirmwareUpload(AsyncWebServerRequest *request, String filename, size_t index,
                             uint8_t *data, size_t len, bool final) {
  (void)filename;
  if (!index) {
    fwUpdateOk = false;
    fwUpdateRejected = !checkAuth(request);
    if (fwUpdateRejected) return;
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
      fwUpdateRejected = true;
      return;
    }
  }

  if (fwUpdateRejected) return;

  if (Update.write(data, len) != len) {
    Update.abort();
    fwUpdateRejected = true;
    return;
  }

  if (final) {
    fwUpdateOk = Update.end(true);
    if (!fwUpdateOk) fwUpdateRejected = true;
  }
}

static void handleStatus(AsyncWebServerRequest *req) {
  if (!checkAuth(req)) { sendAuthRequired(req); return; }
  String json = "{";
  json += "\"running\":";
  json += duckscript::running() ? "true" : "false";
  json += ",\"autorunEnabled\":";
  json += settings::autorunEnabled() ? "true" : "false";
  json += ",\"autorunScript\":\"";
  json += jsonEscape(settings::getAutorun());
  json += "\",\"ssid\":\"";
  json += jsonEscape(settings::getSSID());
  json += "\",\"channel\":";
  json += String(settings::getChannel());
  json += ",\"script\":\"";
  json += jsonEscape(duckscript::runningScript());
  json += "\",\"line\":";
  json += String(duckscript::currentLine());
  json += ",\"lastError\":\"";
  json += jsonEscape(duckscript::lastError());
  json += "\",\"hid\":";
  json += attackmode::hidEnabled() ? "true" : "false";
  json += "}";
  req->send(200, "application/json", json);
}

static bool loadScriptBody(const String &filename, String &body, String &err, int &httpCode) {
  String name = filename;
  name.trim();
  if (!name.length()) {
    err = "Boş ad";
    httpCode = 400;
    return false;
  }
  if (!isSafeScriptName(name)) {
    err = "Geçersiz betik adı";
    httpCode = 400;
    return false;
  }
  storage::Ref ref;
  if (storage::resolveScriptForLoad(name, ref)) {
    body = storage::readFile(ref);
    httpCode = 200;
    return true;
  }
  if (script_library::readFirmware(name, body)) {
    httpCode = 200;
    return true;
  }
  err = "Bulunamadı: " + name;
  httpCode = 404;
  return false;
}

static void handleGetScript(AsyncWebServerRequest *req) {
  if (!checkAuth(req)) { sendAuthRequired(req); return; }
  if (!req->hasParam("s")) {
    req->send(400, "text/plain", "s parametresi eksik");
    return;
  }
  String body, err;
  int code = 500;
  if (!loadScriptBody(req->getParam("s")->value(), body, err, code)) {
    req->send(code, "text/plain", err);
    return;
  }
  req->send(200, "text/plain", body);
}

static void handleLoadScriptPost(AsyncWebServerRequest *req) {
  if (!checkAuth(req)) { sendAuthRequired(req); return; }
  if (!req->hasParam("name", true)) {
    req->send(400, "text/plain", "Betik adı eksik");
    return;
  }
  String body, err;
  int code = 500;
  if (!loadScriptBody(req->getParam("name", true)->value(), body, err, code)) {
    req->send(code, "text/plain", err);
    return;
  }
  req->send(200, "text/plain", body);
}

static void handleSaveScript(AsyncWebServerRequest *req) {
  if (!checkAuth(req)) { sendAuthRequired(req); return; }
  if (!req->hasParam("name", true) || !req->hasParam("content", true)) {
    req->send(400, "text/plain", "Betik adı veya içeriği eksik");
    return;
  }
  String filename = req->getParam("name", true)->value();
  filename.trim();
  if (!isSafeScriptName(filename)) {
    req->send(400, "text/plain", "Geçersiz betik adı");
    return;
  }
  storage::Ref ref;
  if (!parseScriptParam(filename, ref)) {
    req->send(400, "text/plain", "Geçersiz ad");
    return;
  }
  String content = req->getParam("content", true)->value();
  if (!storage::writeFile(ref, content)) {
    req->send(500, "text/plain", "Yazma başarısız");
    return;
  }
  req->send(200, "text/plain", "Şuraya kaydedildi: " + ref.display);
}

static void handleSendLine(AsyncWebServerRequest *req) {
  if (!checkAuth(req)) { sendAuthRequired(req); return; }
  if (!req->hasParam("line", true)) {
    req->send(400, "text/plain", "Satır eksik");
    return;
  }
  String line = req->getParam("line", true)->value();
  if (!line.length()) {
    req->send(400, "text/plain", "Boş satır");
    return;
  }
  if (!com::executeNow(line)) {
    req->send(400, "text/plain", "Komut ayrıştırılamadı");
    return;
  }
  req->send(200, "text/plain", "Tamam");
}

static void wsOut(const char *s) {
  if (activeWsClient) activeWsClient->text(s);
}

static void onWsEvent(AsyncWebSocket *serverPtr, AsyncWebSocketClient *client,
                      AwsEventType type, void *arg, uint8_t *data, size_t len) {
  (void)serverPtr;
  if (type != WS_EVT_DATA) return;
  AwsFrameInfo *info = reinterpret_cast<AwsFrameInfo *>(arg);
  if (!info || info->opcode != WS_TEXT || !info->final || info->index != 0) return;
  String cmd;
  cmd.reserve(len + 1);
  for (size_t i = 0; i < len; ++i) cmd += static_cast<char>(data[i]);
  activeWsClient = client;
  cli::parse(cmd.c_str(), wsOut, true);
  activeWsClient = nullptr;
}

static void handleStatic(AsyncWebServerRequest *req) {
  String path = req->url();
  if (path == "/" || path == "/index.html" || path == "/index.htm") {
    req->send(200, "text/html", INDEX_HTML);
    return;
  }
  if (path == "/settings.html") {
    req->send(200, "text/html", SETTINGS_HTML);
    return;
  }
  if (path == "/terminal.html") {
    req->send(200, "text/html", TERMINAL_HTML);
    return;
  }
  if (path == "/credits.html") {
    req->send(200, "text/html", CREDITS_HTML);
    return;
  }
  if (path == "/error404.html") {
    req->send(404, "text/html", ERROR404_HTML);
    return;
  }
  if (path == "/style.css") {
    req->send(200, "text/css", STYLE_CSS);
    return;
  }
  if (path == "/index.js") {
    req->send(200, "application/javascript", INDEX_JS);
    return;
  }
  if (path == "/script.js") {
    req->send(200, "application/javascript", INDEX_JS);
    return;
  }
  if (path == "/settings.js") {
    req->send(200, "application/javascript", SETTINGS_JS);
    return;
  }
  if (path == "/terminal.js") {
    req->send(200, "application/javascript", TERMINAL_JS);
    return;
  }
  if (SPIFFS.exists(path)) {
    req->send(SPIFFS, path, getContentType(path));
  } else {
    req->send(404, "text/html", ERROR404_HTML);
  }
}

namespace webserver {

void begin() {
  WiFi.mode(WIFI_AP);
  int hidden = settings::getHiddenAp() ? 1 : 0;
  WiFi.softAP(settings::getSSID().c_str(),
              settings::getPassword().c_str(),
              settings::getChannel(),
              hidden);

  debug::info("AP SSID: " + settings::getSSID());
  debug::info("AP IP: " + WiFi.softAPIP().toString());

  server.on("/list", HTTP_GET, handleListScripts);
  server.on("/library", HTTP_GET, handleLibrary);
  server.on("/exec/log", HTTP_GET, handleExecLog);
  server.on("/storage", HTTP_GET, handleStorageInfo);
  server.on("/script", HTTP_GET, handleGetScript);
  server.on("/script/load", HTTP_POST, handleLoadScriptPost);
  server.on("/script", HTTP_POST, handleSaveScript);
  server.on("/delete", HTTP_GET, handleDeleteScript);
  server.on("/run", HTTP_GET, handleRunScript);
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/settings", HTTP_GET, handleGetSettings);
  server.on("/settings", HTTP_POST, handleSaveSettings);
  server.on("/send", HTTP_POST, handleSendLine);
  server.on("/upload", HTTP_POST,
            [](AsyncWebServerRequest *request) { /* handled in onUpload */ },
            onUpload);
  server.on("/update", HTTP_POST,
            [](AsyncWebServerRequest *request) {
              if (!checkAuth(request)) {
                request->send(401, "text/plain", "Yetkisiz erişim");
                return;
              }
              if (fwUpdateOk && !fwUpdateRejected) {
                request->send(200, "text/plain", "Tamam");
                delay(100);
                ESP.restart();
              } else {
                request->send(500, "text/plain", "BAŞARISIZ");
              }
            },
            onFirmwareUpload);

  ws.handleHandshake([](AsyncWebServerRequest *request) {
    return checkAuth(request);
  });
  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  server.onNotFound(handleStatic);

  server.begin();
  debug::info("Webserver started");
}

}
