## Alpha Caribe

Channel strip for **Salsa, Bachata and Merengue**: pick the genre and the instrument, and Alpha Caribe loads a recommended **compressor → EQ → saturation** chain. Its Mix Advisor then shows where the track belongs in your mix (fader level and pan).

### New in 1.0.1
- **Fixed: the plug-in could stop working after a while.** After some minutes of use it could go silent (or stop processing) until it was removed from the track and inserted again. The cause was an invalid value (NaN / Inf, for example from the host or another plug-in) getting stuck inside the processing. Invalid input is now cleaned, and if anything goes wrong inside, the plug-in resets itself within one audio block and keeps working.

### Downloads
| Platform | File | Formats |
|---|---|---|
| macOS (Apple Silicon + Intel) | `Alpha-Caribe-vX-macOS.pkg` (installer) or `.zip` | VST3 + AU |
| Windows 10/11 x64 | `Alpha-Caribe-vX-Windows-Setup.exe` (installer) or `.zip` | VST3 |

The builds are not code-signed. On **macOS**, right-click the `.pkg` and choose *Open*. On **Windows**, click *More info → Run anyway* if SmartScreen appears. See `INSTALL-*.txt` inside the zip files.

Every build passed **pluginval** (strictness 5) on macOS, Windows and Linux, plus `auval` on macOS.
