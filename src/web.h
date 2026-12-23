#pragma once
// Web page and JSON API (port 80).
//   GET  /             page (status, data, settings; ?demo shows simulated data)
//   GET  /api/status   all data as JSON (open)
//   GET  /api/log      last events (open)
//   everything else needs the header "X-Password: <device password>":
//   POST /api/login, GET /api/scan, POST /api/pair, POST /api/pair/stop, POST /api/forget,
//   POST /api/settings, POST /api/wifi, POST /api/password, POST /api/reboot
void webBegin();
void webLoop();
