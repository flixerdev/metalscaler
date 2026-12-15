# MetalScaler Trace (`mstrace`)

A local, standard-library Python CLI for recording CrossOver graphics tests. It watches relevant logs without modifying CrossOver, ReShade, or rendering code. Each test has a timestamped session under `~/.local/state/mstrace/sessions/` with raw log copies, structured events, capture inventory, and a private manifest. The state directory is created with user-only permissions.

## Install

```sh
mkdir -p ~/.local/bin
ln -s /absolute/path/to/MetalScaler/tools/mstrace/mstrace.py ~/.local/bin/mstrace
chmod +x /absolute/path/to/MetalScaler/tools/mstrace/mstrace.py
```

The installer is a symlink, so edits to this script take effect immediately. Ensure `~/.local/bin` is on `PATH`.

## Use

```sh
mstrace doctor
mstrace start --backend d3dmetal --dlss on --bottle Steam
mstrace status
mstrace live --component reshade
mstrace errors
mstrace summary
mstrace stop
```

`start` begins at the end of existing logs; `--from-start` includes their old contents. Add `--root /path/to/other/logs` for an external test directory. `live --once` prints available events and exits. `summary`, `errors`, and `live` accept `--session ID`, `--component`, and `--severity`. The default session is the active session, then the latest session.

The summary groups duplicate warnings and errors, counts NGX return codes and loaded library names, and reports GPU capture counts. Summary text redacts home paths, external paths, URLs, email addresses, and common credential fields. Raw logs and the full source manifest remain local and may contain private information; do not publish them.

Log discovery favors filenames containing ReShade, NGX, NVAPI, DXMT, D3DMetal, CrossOver, Wine, FEX, or MetalScaler. Capture discovery recognizes `.gputrace`, `.rdc`, `.wpix`, `.pix3`, and `.mtltrace`. To keep overhead low, the monitor checks known files every half-second and rediscovers files every 15 seconds, skipping game libraries and browser caches.
