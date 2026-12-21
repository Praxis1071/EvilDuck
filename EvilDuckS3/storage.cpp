#include "storage.h"
#include "spiffs.h"
#include <SPIFFS.h>

namespace storage {
namespace {

bool isScriptFile(const String &name) {
  return name.endsWith(".txt") || name.endsWith(".duck");
}

String cleanName(const String &input) {
  String name = input;
  name.trim();
  while (name.startsWith("/")) name.remove(0, 1);
  return name;
}

bool isSafePath(const String &name) {
  if (!name.length() || name.length() > 30 ||
      name.indexOf(':') >= 0 || name.indexOf(static_cast<char>(92)) >= 0 ||
      name.indexOf("//") >= 0) return false;

  int segmentStart = 0;
  for (int i = 0; i <= name.length(); ++i) {
    if (i == name.length() || name[i] == '/') {
      String segment = name.substring(segmentStart, i);
      if (!segment.length() || segment == "." || segment == "..") return false;
      segmentStart = i + 1;
      continue;
    }
    char c = name[i];
    bool ok = (c >= 'a' && c <= 'z') ||
              (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') ||
              c == '_' || c == '-' || c == '.';
    if (!ok) return false;
  }
  return true;
}

String normalizedFileName(const String &rawName) {
  String name = rawName;
  if (!name.startsWith("/")) name = "/" + name;
  return name;
}

void appendJsonString(String &json, const String &value) {
  static const char HEX_DIGITS[] = "0123456789abcdef";
  json += '"';
  for (size_t i = 0; i < value.length(); ++i) {
    uint8_t c = static_cast<uint8_t>(value[i]);
    if (c == '"' || c == 92) {
      json += static_cast<char>(92);
      json += static_cast<char>(c);
    } else if (c < 0x20) {
      json += "\\u00";
      json += HEX_DIGITS[(c >> 4) & 0x0F];
      json += HEX_DIGITS[c & 0x0F];
    } else {
      json += static_cast<char>(c);
    }
  }
  json += '"';
}

void appendScriptsFromDir(File directory, String &json, bool &first, uint8_t depth) {
  if (!directory || depth > 8) return;
  File entry = directory.openNextFile();
  while (entry) {
    String path = normalizedFileName(String(entry.path()));
    if (entry.isDirectory()) {
      appendScriptsFromDir(entry, json, first, depth + 1);
    } else if (isScriptFile(path)) {
      if (!first) json += ",";
      first = false;
      appendJsonString(json, path.substring(1));
    }
    entry = directory.openNextFile();
  }
}

}

bool begin() {
  return spiffs::begin();
}

bool parseRef(const String &input, Ref &out) {
  String name = cleanName(input);
  if (!isScriptFile(name) || !isSafePath(name)) return false;
  out.path = "/" + name;
  out.display = name;
  return true;
}

String toDisplay(const Ref &ref) {
  return ref.display;
}

bool exists(const Ref &ref) {
  return SPIFFS.exists(ref.path);
}

bool remove(const Ref &ref) {
  return SPIFFS.remove(ref.path);
}

String readFile(const Ref &ref) {
  return spiffs::readFile(ref.path);
}

bool writeFile(const Ref &ref, const String &content) {
  // SPIFFS is a flat filesystem: slash-separated paths are names, not
  // real directories. Do not call mkdir() for parent paths.
  File file = SPIFFS.open(ref.path, FILE_WRITE);
  if (!file) return false;
  size_t written = file.print(content);
  file.close();
  return written == content.length();
}

bool appendFile(const Ref &ref, const String &content) {
  return spiffs::append(ref.path, content);
}

File openRead(const Ref &ref) {
  return SPIFFS.open(ref.path, FILE_READ);
}

bool resolveScript(const String &name, Ref &out) {
  return parseRef(name, out) && exists(out);
}

bool resolveScriptForLoad(const String &name, Ref &out) {
  if (parseRef(name, out) && exists(out)) return true;
  if (name.indexOf('/') >= 0 || name.indexOf(':') >= 0) return false;

  static const char *DIRS[] = {
    "demos/", "windows/", "linux/", "macos/", "advanced/",
    "examples/", "scripts/", nullptr
  };
  for (int i = 0; DIRS[i]; ++i) {
    if (parseRef(String(DIRS[i]) + name, out) && exists(out)) return true;
  }
  return false;
}

String listSpiffsScriptsJson() {
  return listAllScriptsJson();
}

String listAllScriptsJson() {
  String json = "[";
  bool first = true;
  File root = SPIFFS.open("/");
  if (!root) return "[]";
  appendScriptsFromDir(root, json, first, 0);
  json += "]";
  return json;
}

String infoJson() {
  String json = "{";
  json += static_cast<char>(34);
  json += "spiffs";
  json += static_cast<char>(34);
  json += ":{";
  json += static_cast<char>(34);
  json += "total";
  json += static_cast<char>(34);
  json += ":";
  json += String(spiffs::size());
  json += ",";
  json += static_cast<char>(34);
  json += "used";
  json += static_cast<char>(34);
  json += ":";
  json += String(spiffs::usedBytes());
  json += ",";
  json += static_cast<char>(34);
  json += "free";
  json += static_cast<char>(34);
  json += ":";
  json += String(spiffs::freeBytes());
  json += "}}";
  return json;
}

}
