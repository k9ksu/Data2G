# How this fork differs from Data2G

This repository (k9ksu/Data2G) is a Modified Version of [Data2G](https://github.com/arodland/Data2G)
by KC2G, distributed under the Artistic License 2.0 (`LICENSE`, `LICENSE_exception`). Section 4 of that
license asks a Modified Version to document how it differs from the Standard Version. This file does.
The changes are made available to the Copyright Holder, under the Original License, as a pull request
to the upstream project (section 4(a)).

Base: Data2G v1.0.0-beta3 (`5bd22dd`), merged with upstream master `57b05f5` (2026-12-16).

Version: this fork reports `1.0.0-beta3+k9ksu.1` (the upstream version it is based on, then
`+k9ksu.N`), in the GUI's About box and in the host's answer to `VERSION`, so it can't be mistaken
for the Standard Version. The tag is fork-only: it is never part of a change offered upstream.

## App data in the control (2026-12)

Spec: [docs/broadcast.md section 3a](docs/broadcast.md#3a-app-data-in-the-control-k9ksu-fork).

- **On air:** a new ignorable control TLV, type 127 (`T_APP`, the top of the ignorable range, so upstream keeps 4 and up), carries an application's bytes in the
  spare room of a broadcast burst's control codewords. A burst that carries only app bytes goes as the
  control alone, with no data codewords. No protocol or format version changes: a Standard Version
  station reads these bursts as before (the group, the sender, `HEARD`, no frames) and skips the TLV.
- **Host, command port:** `BCAST ROOM n` (new).
- **Host, KISS port (SetHardware text):** `APP [FILL] [TAG tttt] hex`, `FILL [TAG tttt] hex`,
  `APP CLEAR`, `APPDATA ON|OFF` (new). Host to app: SetHardware subcommand `0x13` (APP), new.
- **Code:** `data2g/kisslink.py`, `data2g/tnc.py`, `data2g/host.py`, `data2g/arq/engine.py` (a queue
  of riders alone doesn't contend for the channel), and their native counterparts in
  `native/core/kisslink`, `native/core/tnc`, `native/core/host`, `native/core/arq/engine.cpp`,
  `native/app/tcp_servers.*`, `native/app/station.cpp` and `native/bindings/`.
- **Executables:** the same names as the Standard Version's (`data2g-host`, `data2g-gui`); nothing
  is added or removed.

## Sender reports on the KISS port (2026-12)

Spec: [docs/broadcast.md section 5](docs/broadcast.md#5-host-interface), `RXFROM`.

- **Host, KISS port (SetHardware text):** `RXFROM ON|OFF` (new). Host to app: SetHardware subcommand
  `0x14` (RXFROM), the text `RXFROM call` ahead of each burst's app bytes and frames, so an app can tell
  whose each frame is and need not repeat the sender's call inside its frames. Nothing changes on air.
- **Code:** `data2g/kisslink.py` (`KissLink.senders`, the `FROM` item from `on_burst`), `data2g/tnc.py`,
  `data2g/host.py`, and their native counterparts in `native/core/kisslink`, `native/core/tnc`,
  `native/app/tcp_servers.*`, `native/app/station.cpp` and `native/bindings/`. Independent of App data:
  it works for any broadcast group.

Nothing else differs.
