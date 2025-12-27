# RCPv2 (ESP32-S3)

Rejestracja czasu pracy z RFID/PIN, zdjęciem z kamery i wysyłką na FTP + weryfikacją przez API.

## Schemat połączeń

![Schemat połączeń](docs/schemat.png)

## Sprzęt
- ESP32-S3-DevKitC-1 (8 MB Flash, 8 MB PSRAM)
- Kamera OV2640 (ESP32-S3-EYE pinout)
- Wyświetlacz ILI9341 320x240 (SPI)
- Dotyk XPT2046 (SPI)
- RFID RC522 (SPI)
- Zasilanie 5V

## Funkcje
- Konfiguracja WiFi z ekranu (lista sieci + klawiatura QWERTY)
- Odczyt RFID lub PIN (11 cyfr)
- Zdjęcie JPEG (QVGA) → upload FTP → zgłoszenie do API
- Ekrany statusu i wyników (success/error)

## Build & Upload (PlatformIO)
- Środowisko: `esp32-s3-devkitc-1`
- Kompilacja: `pio run`
- Upload + monitor: `pio run --target upload --target monitor`
- Port: ustaw w `platformio.ini` lub podaj `--upload-port COMx`

## Konfiguracja (include/config.h)
- Sekrety: skopiuj `include/config_private.h.sample` do `include/config_private.h` (ten plik jest w `.gitignore`) i uzupełnij `FTP_USER`/`FTP_PASS` oraz ewentualnie `FTP_PATH` zgodnie z root FTP.
- FTP: `FTP_HOST`, `FTP_USER`, `FTP_PASS`, `FTP_PATH` (relatywnie do root FTP, np. `faktury/RCP` albo `RCP`).
- API: `API_URL` (domyślnie `http://www.promirbud.eu/faktury/api.php`).
- Kamera: piny dla ESP32-S3-EYE.
- USB CDC: włączone przez `-DARDUINO_USB_CDC_ON_BOOT=1`.

## Przepływ
1. BOOT → sprawdzenie NVS, ew. łączenie z zapisaną siecią
2. WIFI_LIST/WIFI_KEYBOARD → zapis haseł do NVS
3. IDLE → czeka na RFID lub wejście w tryb PIN
4. PROCESSING → zdjęcie → FTP upload → API call
5. RESULT → success/error, powrót do IDLE

## API
- Wzór payload: `{ "uid": "04 AA A1 6F BA 2A 81", "pin": "", "filename": "rcp_12345_xxx.jpg" }`
- Patrz referencja: `test/API.PHP`

## FTP
- Wymagany tryb PASV, port 21
- Katalog musi istnieć lub być tworzony komendą `MKD`; upewnij się, że `FTP_PATH` zgadza się z rootem FTP

## Rozwiązywanie problemów
- PSRAM: jeśli niewykryty, sprawdź `board_build.arduino.memory_type` i flagi w `platformio.ini`
- Kamera: błąd 0x106 oznacza piny/zasilanie; sprawdź pinout ESP32-S3-EYE
- FTP 550 CWD/MKD: ścieżka `FTP_PATH` nie istnieje w root FTP → ustaw relatywną (np. `RCP`)
- WiFi: obserwuj monitor przy Reason 2/15 (AUTH/4WAY timeout) → hasło lub kanał/AP

## Licencja
MIT
# RCPv2
