#include "spiffs.h"
#include "debug.h"
#include <SPIFFS.h>

namespace {
File streamFile;
String streamPath;
size_t streamReadOffset = 0;

String normalizePath(const String &in) {
  if (!in.length()) return "/";
  if (in[0] == '/') return in;
  return "/" + in;
}

String normalizedFileName(const String &rawName) {
  String name = rawName;
  if (!name.startsWith("/")) name = "/" + name;
  return name;
}

void appendDirListing(File directory, const String &prefix, String &output, uint8_t depth) {
  if (!directory || depth > 8) return;
  File entry = directory.openNextFile();
  while (entry) {
    String name = normalizedFileName(String(entry.path()));
    if (entry.isDirectory()) {
      appendDirListing(entry, prefix, output, depth + 1);
    } else if (prefix == "/" || name.startsWith(prefix)) {
      output += name;
      output += " (" + String(entry.size()) + ")";
      output += static_cast<char>(10);
    }
    entry = directory.openNextFile();
  }
}
}

namespace spiffs {

bool begin() {
  if (!SPIFFS.begin(true)) {
    debug::error("SPIFFS mount failed");
    return false;
  }
  debug::info("SPIFFS mounted");
  return true;
}

size_t size() { return SPIFFS.totalBytes(); }
size_t usedBytes() { return SPIFFS.usedBytes(); }
size_t freeBytes() { return SPIFFS.totalBytes() - SPIFFS.usedBytes(); }

String listDir(const String &path) {
  String prefix = normalizePath(path);
  if (prefix != "/" && !prefix.endsWith("/")) prefix += "/";

  String output;
  File root = SPIFFS.open("/");
  if (!root) return output;
  appendDirListing(root, prefix, output, 0);
  return output;
}

bool create(const String &path) {
  File file = SPIFFS.open(normalizePath(path), FILE_WRITE);
  if (!file) return false;
  file.close();
  return true;
}

bool remove(const String &path) {
  return SPIFFS.remove(normalizePath(path));
}

bool rename(const String &from, const String &to) {
  return SPIFFS.rename(normalizePath(from), normalizePath(to));
}

bool append(const String &path, const String &content) {
  File file = SPIFFS.open(normalizePath(path), FILE_APPEND);
  if (!file) return false;
  size_t written = file.print(content);
  file.close();
  return written == content.length();
}

String readFile(const String &path) {
  File file = SPIFFS.open(normalizePath(path), FILE_READ);
  if (!file) return "";
  String out = file.readString();
  file.close();
  return out;
}

bool format() {
  return SPIFFS.format();
}

bool streamOpen(const String &path) {
  streamClose();
  streamPath = normalizePath(path);
  streamReadOffset = 0;
  streamFile = SPIFFS.open(streamPath, FILE_APPEND);
  return static_cast<bool>(streamFile);
}

void streamClose() {
  if (streamFile) streamFile.close();
  streamPath = "";
  streamReadOffset = 0;
}

bool streaming() {
  return static_cast<bool>(streamFile);
}

size_t streamWrite(const char *data, size_t len) {
  if (!streamFile) return 0;
  return streamFile.write(reinterpret_cast<const uint8_t *>(data), len);
}

size_t streamRead(char *buffer, size_t maxLen) {
  if (!streamFile || maxLen < 2 || !streamPath.length()) return 0;
  File readFileHandle = SPIFFS.open(streamPath, FILE_READ);
  if (!readFileHandle) return 0;
  readFileHandle.seek(streamReadOffset);
  size_t readLen = readFileHandle.readBytes(buffer, maxLen - 1);
  buffer[readLen] = 0;
  streamReadOffset += readLen;
  readFileHandle.close();
  return readLen;
}

bool streamAvailable() {
  if (!streamFile || !streamPath.length()) return false;
  File readFileHandle = SPIFFS.open(streamPath, FILE_READ);
  if (!readFileHandle) return false;
  bool available = readFileHandle.size() > streamReadOffset;
  readFileHandle.close();
  return available;
}

}
