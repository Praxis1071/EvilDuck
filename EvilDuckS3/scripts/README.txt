EvilDuck S3 script library
=========================

Folders
  demos/      Feature examples
  windows/    Windows shortcuts and applications
  linux/      Linux desktop scripts
  macos/      macOS shortcuts and applications
  advanced/   Variables, conditions, loops and SPIFFS file operations

Storage
-------
Scripts are stored in the ESP32-S3 internal flash using SPIFFS.
The web panel can upload, edit, save, list, delete and run .txt/.duck files.

To include the bundled scripts in a SPIFFS image:
  Copy the desired files from scripts/ into data/ while preserving folders.
  Build the filesystem image with:
    pio run -e esp32-s3-n16r8 -t buildfs
  Upload the filesystem image with:
    pio run -e esp32-s3-n16r8 -t uploadfs

The firmware installs its small built-in example set on first boot.

Only run scripts on devices and systems you own or are authorized to test.
