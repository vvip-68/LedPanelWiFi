# Git hooks

To enable these hooks in another clone, run:

```sh
git config core.hooksPath .githooks
chmod +x .githooks/pre-commit
```

The `chmod` is required only on POSIX systems (Linux/macOS): git silently skips
hooks that are not executable. If the hook is stored in git without the
executable bit, run `git update-index --chmod=+x .githooks/pre-commit`.

The `pre-commit` hook checks the `FIRMWARE_VER` date in the main firmware
sketch on every commit. If the date is not today in `YYYY.MMDD` format, it
updates both the working file and the staged version, so the new date is part
of the commit being created. Unstaged edits to the firmware file remain
unstaged.

The main sketch file is detected automatically, so no path is hardcoded in the
hook. The rules are: the firmware sources live in the single folder under
`firmware/`, the folder name equals the name of the main sketch file, and the
`FIRMWARE_VER` definition is in that file:

```
firmware/<name>/<name>.ino        e.g. firmware/LedPanelWiFi_v1.14/LedPanelWiFi_v1.14.ino
```

The commit is stopped when no such file is found in the index, when more than
one matches (for example an old firmware folder is still tracked), or when the
file is missing in the working tree.

Only the trailing `YYYY.MMDD` part is replaced; the product name and the
version prefix in front of it may be anything, e.g.

```c
#define FIRMWARE_VER F("WiFiPanel v.1.14.2026.1107")   // -> ...2026.1224
#define FIRMWARE_VER F("WiFiPanel v.1.15.2020.0101")   // -> ...2026.1224
```

If the date is already today's, the hook changes nothing at all (no file
rewrite, no index update, no message).

The commit is stopped when the `FIRMWARE_VER` line is missing, appears more
than once, or has no trailing `YYYY.MMDD` right before the closing `")`, so
the version can never silently go stale because of a format change.

Line endings of the firmware file are preserved: CRLF stays CRLF (relevant for
Git for Windows, where `sed`/`grep`/`awk` drop CR), so the commit contains only
the changed date and not a full-file rewrite.
