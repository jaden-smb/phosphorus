# Revised audit evidence

Acceptance permits project-owned C++ and prohibits engine/tool/build-infrastructure edits. Read `../../04-end-to-end-game-test.md` for the exact ledger and limitations. All sources and scripts here are audit inputs/evidence, not engine implementations.

- `main.cpp`, `gameplay.cpp`, `gameplay.h`: prepared C++ pasted through Studio. `lantern-relay-author-project.zip` contains exact final saved author files; Studio adds a trailing newline to pasted files.
- `components.json`, `authored-prefabs.json`: read-only copies of generated schema and GUI-saved prefab data.
- `custom-*-runtime.txt`: 13 checks on desktop/GBA-fixed/PSP host profiles. `exported-runtime.txt` and `final-export-validation.txt`: independent exported Linux tests. These inject game-owned inputs/positions/state and are not full manual playthroughs.
- `live-new`, `live-continue`: separate normal exported processes; logs verify save coins=2/health=3 then Continue. Some X11 images are stale; do not infer pause/motion from capture filenames alone.
- `gba-fixed-font/native`: native mGBA F12 title/game images. The custom project uses a public fixed-grid font choice; default proportional-font failure evidence remains in the parent directory.
- `07-compiler-error.png`, `08b-error-navigation.png`, `09b-build-recovered.png`, `10b-debug.png`: deliberate compiler error, navigation, recovery and normal gdb run.
- `12-crash-debug.png`: intentional project abort, useful gdb source backtrace, erroneous green PASS (F19). Probe removed through Studio before final snapshot/GBA export.
- First `diagnostic-recover.gui` clicked the wrong row. Its failed follow-on operations are retained. Corrected `diagnostic-recover-corrected.gui` and images suffixed `b` establish the successful observations.
- `lantern-relay-linux.zip`, `lantern-relay-gba.zip`: actual Studio exports. Linux still requires installed runtime libraries. Console full play/save/audio and physical hardware were not qualified.
- `source-integrity.txt`: final project includes and empty production source diff. `check.txt`: fresh execution of the full required gate, with existing warm fixtures.
- `manifest.json`: hashes of revised evidence, excluding itself. `report-manifest.json`: hashes of revised seven reports. Original seven-report hashes and original 136 evidence files were independently checked unchanged.

Original reports are verbatim under `../original-no-code-reports`. Their relative `evidence/` links retain their historical root-report context; use the updated reports for active evidence navigation. The original evidence manifest is unchanged.
