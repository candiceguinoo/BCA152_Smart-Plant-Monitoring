\### Step 1 â€“ Flash Size Verification



\- Used `esptool.py flash\_id` to identify the ESP32 flash capacity.

\- Initial detection reported 4 MB, while the firmware configuration was initially set to 2 MB.

\- Performed a flash read comparison at addresses `0x1000` and `0x201000`. The SHA-256 hashes were different, supporting a 4 MB physical flash capacity.

\- Updated `platformio.ini` and `sdkconfig.defaults` to configure 4 MB.

\- Regenerated `sdkconfig.esp32dev` and successfully rebuilt the firmware.

\- Verified the ESP32 boot log displayed `SPI Flash Size : 4MB`.



\*\*Result: PASS.\*\* The physical flash evidence and ESP-IDF firmware configuration now consistently support 4 MB.



\### Step 2 â€“ Cppcheck Static Analysis



\- Tool: Cppcheck 2.11.

\- Scanned 21 C source files across `src/` and `components/`.

\- Enabled checks: warning, style, performance, and portability.

\- Direct Cppcheck result: No findings.

\- An additional PlatformIO Cppcheck run reported 7 low-severity `unusedFunction` findings, with no medium- or high-severity findings.

\- Reviewed all seven findings. Six functions have identifiable application call sites, while `app\_main()` is the ESP-IDF framework entry point.

\- No source-code changes were made solely to suppress these findings.



\*\*Result: PASS.\*\* The direct scan reported no findings, and all seven additional PlatformIO findings were reviewed and documented.

### Step 3 â€“ Compiler Warnings



\- Compiler flags: `-Wall -Wextra`.

\- Framework: ESP-IDF 6.0.1.

\- Platform: `espressif32@7.0.1`.

\- Performed a clean firmware build.

\- Searched the captured build output for lines containing `warning`.

\- Result: No matching warning lines were found.

\- Firmware build completed successfully.



\*\*Result: PASS.\*\* No compiler warning lines were detected in the captured build output.
