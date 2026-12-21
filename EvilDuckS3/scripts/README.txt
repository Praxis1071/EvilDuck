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

From the repository root, synchronize script sources into the PlatformIO filesystem image:
  bash EvilDuckS3/scripts/sync_to_data.sh
  pio run -e esp32-s3-n16r8 -t buildfs
  pio run -e esp32-s3-n16r8 -t uploadfs

The firmware installs its small built-in example set on first boot.

SPIFFS has a short filename limit. Keep each path at 30 characters or fewer,
including folder names and the file extension.

Only run scripts on devices and systems you own or are authorized to test.
