# Security Policy

`t7-ccu` is a private hobby project maintained in my spare time. There are no guaranteed response times or formal SLAs, but I take genuine security issues seriously and will address them on a best-effort basis.

## Supported Versions

Only the latest release and the `main` branch receive fixes.

## Reporting a Vulnerability

Please **do not** open a public GitHub issue for security vulnerabilities.

Instead, report them privately via GitHub's **Private Vulnerability Reporting**:

1. Open the repository's **Security** tab on GitHub.
2. Select **Advisories** → **Report a vulnerability**.

When reporting, please include:

- The affected version or commit
- Steps to reproduce the issue
- What the impact is (and, if you have one, a suggested fix)

## Scope Note

The firmware runs locally on an ESP32-S3 and communicates over Bluetooth Low Energy with the motorcycle and over a local WiFi network (or its setup hotspot). It is designed for local use on a trusted network and is **not** intended to be exposed directly to the public internet.

### Known limitation: unencrypted HTTP

The web page and the JSON API use plain HTTP. The device password (`X-Password` header) and the WiFi password entered during setup are therefore sent without HTTP-level encryption, and anyone who can read the traffic on your network can see them. The same device password also protects the setup hotspot and OTA firmware updates, so whoever knows it can install their own firmware.

- Use the stick only in a trusted, WPA2/WPA3-protected WiFi network, never in an open or shared one.
- Do not forward its ports to the internet; use a VPN for remote access.
- Use a device password that you use nowhere else, and change it if it may have been exposed.
