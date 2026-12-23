# Changelog

All notable changes to this project. Format based on [Keep a Changelog](https://keepachangelog.com/),
versions follow [Semantic Versioning](https://semver.org/).

## [0.1.0] – 2026-12-23

First public version.

- CCU library `lib/t7ccu`: BLE connection, Just-Works pairing with a self-closing pairing window, login (0xAA),
  heartbeat (0xA6), phone emulation (0x62/0x60), decoder for 0x6B, 0x6C and 0x6A, handlebar keys
- StickS3 firmware: display with connection rows, traffic dots and pages System / Motorcycle / Keys,
  display timeout, German/English
- Web page with all data, settings (including time zone) and pairing (German/English, light/dark, `?demo`)
- JSON API `/api/status`, `/api/log` and password-protected settings endpoints
- `GET /api/screen`: the display as a BMP image, optionally with placeholders (`anon=1`) and simulated
  motorcycle data (`demo=1`)
- Setup hotspot `t7-ccu-setup` with a generated device password, OTA updates
- Documentation in English and German, demo GIF, GitHub Actions build
