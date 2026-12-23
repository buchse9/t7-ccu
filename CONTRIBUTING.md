# Contributing to t7-ccu

`t7-ccu` is a private hobby project maintained in my spare time. Bug reports, protocol observations, and pull requests are welcome – just keep in mind that responses and reviews happen on a best-effort basis.

English and German are both fine for issues and pull requests.

## Reporting Bugs or Suggesting Features

- Please use the issue templates when opening a new issue (include your **firmware version** and **Ténéré 700 model year** for bugs).
- Please **do not** post WiFi passwords, device passwords, or full private Bluetooth/WiFi MAC addresses in issues or logs.
- For security issues, see [SECURITY.md](SECURITY.md) instead of opening a public issue.

## Pull Requests

1. For larger changes or new features, please open an issue first to discuss the idea.
2. Keep pull requests focused on one topic and follow the formatting rules in [.editorconfig](.editorconfig).
3. Make sure the firmware builds cleanly with PlatformIO (same check as CI in `.github/workflows/build.yml`):

   ```bash
   pio run -e stick
   ```

4. In the PR description, briefly note how you tested the change (e.g. on the motorcycle, on a StickS3 at the desk, or in `?demo` mode).
5. Update documentation (`README.md`, `README.de.md`, `docs/`) if user-facing behavior changes.
