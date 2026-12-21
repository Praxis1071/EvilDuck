#pragma once
#include <Arduino.h>
#include <FS.h>

namespace storage {
struct Ref {
  String path;
  String display;
};
bool begin();
bool parseRef(const String &input, Ref &out);
String toDisplay(const Ref &ref);
bool exists(const Ref &ref);
bool remove(const Ref &ref);
String readFile(const Ref &ref);
bool writeFile(const Ref &ref, const String &content);
bool appendFile(const Ref &ref, const String &content);
File openRead(const Ref &ref);
bool resolveScript(const String &name, Ref &out);
bool resolveScriptForLoad(const String &name, Ref &out);
String listSpiffsScriptsJson();
String listAllScriptsJson();
String infoJson();
}
