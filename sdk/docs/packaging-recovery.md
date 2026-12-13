# Delivery, integrity and recovery

```text
python SDK/cfw.py package --project PROJECT
```

It first runs check, preview and SH4 build as indicated by [the testing guide](build-preview.md).
The output `dist/<id>.zip` contains `plugins/<id>/` and is accompanied by
`dist/receipt.json`, the hash receipt. Both paths are relative to the project.
Keep the ZIP, receipt and test evidence. The SDK and the framework are distributed
separately from the plugin; do not add to the ZIP private BMW libraries, firmware,
PRG, credentials or keys.

Declare `min_framework=4` if the app uses `host->spawn_logged`. The framework
captures the output of those processes and the `host->log` messages in the same
`logs/<id>/plugin.log`. Check `struct_size` before reading the callback.

## What each manifest pins

| File | Responsibility |
|---|---|
| `SDK/sdk.json` | Inventory and hashes of the whole SDK, except the manifest itself |
| `PROJECT/sdk.lock.json` | Pins the SHA256 of the `sdk.json` used by that project |
| `SDK/lvgl-sdk.json` | Graphics inventory of LVGL headers and libraries |
| `PROJECT/plugin.ini` | Identity, metadata and plugin files according to the supplied schema |
| Package receipt | Hashes of the built delivery |

The hashes detect changes with respect to the pinned kit; also keep the
provenance of the SDK ZIP. Do not mix headers and libraries from different
exports, even if their names match. The UI contract incorporates the LVGL
contract. An incompatibility must prevent creating the UI, not be silenced.

## Common errors

| Symptom | Concrete action |
|---|---|
| `new` rejects the destination | Use a new directory; do not delete a project with work in it to regenerate it |
| Invalid ID/name | Fix the metadata with the rules the CLI reports; keep the ID across deliveries of the same plugin |
| Integrity or lock fails | Restore the exact SDK from its intact distribution; if you want to migrate, review the version change and generate a separate base |
| Python or GCC missing | Install/configure the tool for the target; do not add Python dependencies to solve it |
| Host library missing | Use an export with libraries for your platform; a Linux `.so` does not replace a Windows DLL |
| QNX/compiler not found | Check `QNX_HOST`, `QNX_TARGET`, SH4 tools and sysroot; run `check --target sh4` |
| Header compiles but contract fails | Check the set of headers/libraries/runtime; do not modify the contract or the SONAME to force loading |
| ZIP rejected for architecture/imports | Rebuild SH4, check the target and dependencies; do not package the host executable |
| Preview correct but close/focus fails | Check the infrastructure and test death/hiding; do not attribute the failure to a card's data without evidence |
| Missing data appears as zero | Propagate validity up to `cicfw_ui_card_set` or `cicfw_ui_gauge_set` |

On an error keep the command, full message, platform, pinned SDK and the minimal
change that reproduces it. Do not publish logs containing private information.
Re-run the failed step after fixing the cause and record the new
evidence; a plausible explanation does not replace a correct run.

## Reviewable delivery

Check that the ZIP contains only files intended for the plugin and that the
receipt corresponds to that build. Attach instructions to review its
content and the known limitations. Do not copy to a physical USB nor install on
HDD, flash or vehicle during `build`, `preview` or `package`. An installation
requires a separate user instruction and its specific procedure.

## Known minor limitation

If the app is reopened just as the renderer of the previous opening is finishing,
that request may be lost. Repeat the opening once the close has finished. It does not
affect the normal focus return; this window is pending a specific adapter
improvement, with its overlapping-sessions test.
