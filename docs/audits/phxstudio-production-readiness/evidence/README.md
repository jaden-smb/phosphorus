# Evidence guide

The report entry point is [the executive summary](../01-executive-summary.md). [The test ledger](../04-end-to-end-game-test.md) explains the scope of every result.

## Authoring and project artifacts

- `*.gui`: exact Studio pointer/keyboard automation. These scripts authored through dialogs/panels; they are not project configuration files.
- `phosphorus-adventure-author-project.zip`: final saved author project, excluding build/dist. `src/main.cpp` is unchanged generated code; `template-identity.txt` records its equality to a same-name fresh template.
- `phosphorus-adventure-linux.zip`: final GUI export, inspected and run independently. The archive contains an executable and a `.phxp` bundle; these are expected player artifacts, not repository source changes.
- `phosphorus-adventure-gba.zip`: GUI export used for the native mGBA test, before the final speed/jump overrides. Its font was unchanged and fails native text rendering.
- Numbered PNG files: Studio screenshots. `01-startup.png` and `02-new-project-dialog.png` are preliminary startup captures from a missed coordinate; the actual dialog is `02-new-project-dialog-actual.png`. Do not interpret that preliminary miss as a product defect.

## Build/runtime results

- `build-studio.txt`: successful editor build.
- `check.txt`: original cold parallel failure, retained.
- `check-sequential.txt`: full successful check, including editors/pipeline/project-check.
- `determinism.txt`: alternate BUILD-root failure; `determinism-default.txt`: successful normal-root determinism.
- `sanitize.txt`: full successful ASan/UBSan gate; leak detection follows repository policy and is disabled.
- `depcheck.txt`: actual dependency-gate result.
- `authored-game-{desktop,gba,psp}.txt`, `budget-*.json`: runs of the actual GUI-authored data through host profiles, not native console executables.
- `play-runtime/`: initial live Studio Play captures; `standalone-runtime/`: first independent export probe. Input/readback timing limits apply.
- `final-standalone/`, `final-standalone-input.txt`: final Linux player run, explicit SDL software presentation, loaded gameplay, motion/jump and exit 0. Not every intended pause/debug input is a separately verified state transition.
- `export-inspection.txt`: initial package; `final-export-inspection.txt`: final saved-project package and dependencies.
- `gba-size.txt`: native ROM/static memory checks. Dynamic arena qualification is separate.
- `gba-runtime/native/`: authoritative mGBA-native F12 frames showing blank title and visible world/player without HUD text. `gba-runtime/boot-*.png` are desktop/child-window captures and may show stale GPU surfaces. Hidden-window `import` failures remain in the probe logs.

## Separate diagnostics

- `save-failure.cpp` / `.txt`: process-local file-size limit reproduces ignored close failure, without filling the disk.
- `component-defaults.cpp` / `.txt`: existing prefab defaults change when another prefab materializes fields.
- `ecs-exhaustion.cpp` / `.txt`: UBSan null store after bounded arena exhaustion. This expected failing diagnostic is not a failing normal check suite.
- `title-template.txt`, `title-build.txt`: generated quoted-title compile failure in its own diagnostic project.
- `boundary-setup.txt`, `gui-boundary.txt`, screenshot 24: external schema marker read through a symlink. Ordinary document opening is refused, but the secondary schema path reads it.
- `dirty-launch-before.txt`, `dirty-launch-after.txt`: identical saved PNG hashes while Studio retained an unsaved edit across Bake. The deliberate temporary edit was discarded through the tab-close prompt.
- Python scripts control only explicitly titled audit windows or processes they launch themselves. mGBA configuration was isolated under `/tmp`. No unrelated processes were terminated.

The repository ignores `*.log`, so equivalent completed outputs were copied to `*.txt` for retention. Both may exist locally. No logs were edited to remove failures. `manifest.json` records hashes of retained non-log evidence files; it excludes itself.

External comparison claims in the roadmap cite official documentation and are not hands-on competitor testing. None of the connected plugins/skills were used to send messages, modify external applications, or publish artifacts.
