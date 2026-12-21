#include "storage.h"
#include "spiffs.h"
#include "config.h"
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
bool ensureParents(const String &path) {
  int slash = path.lastIndexOf('/');
  if (slash <= 0) return true;
  String dir = path.substring(0, slash);
  if (SPIFFS.exists(dir)) return true;
  return ensureParents(dir) && SPIFFS.mkdir(dir);
}
void appendDir(const String &dirPath, String &json, bool &first) {
  File dir = SPIFFS.open(dirPath);
  if (!dir || !dir.isDirectory()) return;
  File entry = dir.openNextFile();
  while (entry) {
    String path = String(entry.name());
    if (path.startsWith("/")) path.remove(0, 1);
    if (entry.isDirectory()) {
      appendDir(String("/") + path, json, first);
    } else if (isScriptFile(path)) {
      if (!first) json += ",";
      first = false;
      json += "\"" + path + "\"";
    }
    entry = dir.openNextFile();
  }
}
}

bool begin() { return spiffs::begin(); }
bool parseRef(const String &input, Ref &out) {
  String name = cleanName(input);
  if (!isScriptFile(name) || name.indexOf(':') >= 0 ||
      name.indexOf("..") >= 0 || name.indexOf('\\') >= 0) return false;
  out.path = String("/") + name;
  out.display = name;
  return true;
}
String toDisplay(const Ref &ref) { return ref.display; }
bool exists(const Ref &ref) { return SPIFFS.exists(ref.path); }
bool remove(const Ref &ref) { return SPIFFS.remove(ref.path); }
String readFile(const Ref &ref) { return spiffs::readFile(ref.path); }
bool writeFile(const Ref &ref, const String &content) {
  if (!ensureParents(ref.path)) return false;
  File file = SPIFFS.open(ref.path, FILE_WRITE);
  if (!file) return false;
  size_t written = file.print(content);
  file.close();
  return written == content.length();
}
bool appendFile(const Ref &ref, const String &content) {
  return spiffs::append(ref.path, content);
}
File openRead(const Ref &ref) { return SPIFFS.open(ref.path, FILE_READ); }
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
String listSpiffsScriptsJson() { return listAllScriptsJson(); }
String listAllScriptsJson() {
  String json = "[";
  bool first = true;
  File root = SPIFFS.open("/");
  if (root && root.isDirectory()) {
    File entry = root.openNextFile();
    while (entry) {
      String name = String(entry.name());
      if (name.startsWith("/")) name.remove(0, 1);
      if (!entry.isDirectory() && isScriptFile(name) && name.indexOf('/') < 0) {
        if (!first) json += ",";
        first = false;
        json += "\"" + name + "\"";
      }
      entry = root.openNextFile();
    }
  }
  static const char *DIRS[] = {
    "/examples", "/demos", "/windows", "/linux",
    "/macos", "/advanced", "/scripts", nullptr
  };
  for (int i = 0; DIRS[i]; ++i) appendDir(DIRS[i], json, first);
  json += "]";
  return json;
}
String infoJson() {
  String json = "{\"spiffs\":{\"total\":" + String(spiffs::size());
  json += ",\"used\":" + String(spiffs::usedBytes());
  json += ",\"free\":" + String(spiffs::freeBytes()) + "}}";
  return json;
}
}
