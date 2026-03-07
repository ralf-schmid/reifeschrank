# Mac-Quickstart: Von GitHub bis zum ESP32

## Voraussetzungen installieren

### 1. Homebrew (falls noch nicht vorhanden)
```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

### 2. Git
```bash
brew install git
```

### 3. VS Code
Herunterladen unter: https://code.visualstudio.com

Nach der Installation: VS Code starten, dann `Cmd+Shift+P` → „Shell Command: Install 'code' in PATH"

### 4. PlatformIO Extension in VS Code
1. VS Code öffnen
2. `Cmd+Shift+X` (Extensions)
3. „PlatformIO IDE" suchen → **Install**
4. VS Code neu starten — PlatformIO lädt alle Tools nach (dauert 2–3 Minuten)

---

## Code auschecken

```bash
git clone https://github.com/ralf-schmid/reifeschrank.git
cd reifeschrank
```

---

## WiFi-Zugangsdaten eintragen

```bash
cp firmware/include/wifi_config.h.example firmware/include/wifi_config.h
```

Datei `firmware/include/wifi_config.h` öffnen und anpassen:

```cpp
#define WIFI_SSID     "DeinNetzwerkName"
#define WIFI_PASSWORD "DeinPasswort"
#define WIFI_HOSTNAME "reifeschrank"   // bleibt so
```

---

## Projekt in VS Code öffnen

```bash
code firmware/
```

PlatformIO erkennt die `platformio.ini` automatisch und lädt alle Bibliotheken.

---

## ESP32 anschließen und Treiber prüfen

1. ESP32 per **USB-Datenkabel** (nicht nur Ladekabel!) anschließen
2. Prüfen, ob der Port erkannt wird:
   ```bash
   ls /dev/tty.usbserial-* /dev/tty.usbmodem-* 2>/dev/null
   ```
   → Es sollte etwas wie `/dev/tty.usbserial-0001` erscheinen

3. Falls kein Port erscheint → **Treiber installieren:**

   Welcher Chip auf deinem Board verbaut ist, steht meist aufgedruckt:

   | Chip    | Treiber |
   |---------|---------|
   | **CP2102** (häufig) | [Silicon Labs CP210x](https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers) → „CP210x VCP Mac OSX Driver" |
   | **CH340/CH341** | [CH34x Mac Treiber](https://www.wch-ic.com/downloads/CH341SER_MAC_ZIP.html) |

   Nach der Treiberinstallation: Mac neu starten, dann erneut prüfen.

4. macOS Sicherheitsabfrage beim Treiber:
   `Systemeinstellungen → Datenschutz & Sicherheit → „Trotzdem erlauben"`

---

## Firmware auf ESP32 übertragen

**Option A – VS Code (empfohlen):**

Unten in der PlatformIO-Statusleiste auf **→ Upload** klicken (Pfeil-Icon).

**Option B – Terminal:**
```bash
cd firmware
pio run --target upload
```

Falls der Port nicht automatisch erkannt wird:
```bash
pio run --target upload --upload-port /dev/tty.usbserial-0001
```
(Port aus Schritt oben einsetzen)

---

## Serial Monitor öffnen (Ausgabe prüfen)

**VS Code:** Statusleiste → Stecker-Icon (**Monitor**)

**Terminal:**
```bash
cd firmware
pio device monitor --baud 115200
```

Erwartete Ausgabe nach dem Start:
```
[Reifeschrank] Gestartet – Phase 5: Webserver aktiv
=== Aktuelle Konfiguration ===
  Ziel-Feuchte : 80.0 %
  Hysterese    : +-2.0 %
  Luefter AN   : 30 s
  Luefter Zyk. : 5 min
==============================
[WiFi] Verbinde mit "DeinNetzwerk" ...
[WiFi] Verbunden. IP: 192.168.1.42
[mDNS] Erreichbar unter http://reifeschrank.local
[Web]  HTTP-Server gestartet auf Port 80
[Sensor]  Temp: 12.4 C | Feuchte: 79.8 %
[Regler]  Luefter: AN  | Befeuchter: AUS
```

Webseite im Browser öffnen: **http://reifeschrank.local**

---

## Tests lokal ausführen (ohne ESP32)

```bash
cd firmware
pio test -e native
```

Alle Tests laufen auf dem Mac ohne Hardware.

---

## Konfiguration zur Laufzeit ändern

Im Serial Monitor (115200 Baud) Befehle eingeben:

```
GET                  → Aktuelle Konfiguration anzeigen
SET HUM 75           → Ziel-Luftfeuchtigkeit auf 75%
SET HYST 3.0         → Hysterese auf ±3%
SET FAN_ON 60        → Lüfter 60 Sekunden an
SET FAN_CYCLE 10     → Lüfter-Zyklus alle 10 Minuten
RESET                → Werkseinstellungen
```

Einstellungen werden im Flash des ESP32 gespeichert und überleben den Neustart.

---

## Häufige Probleme

| Problem | Lösung |
|---|---|
| Port nicht gefunden | Treiber installieren (siehe oben), USB-Kabel prüfen (Datenkabel!) |
| Upload schlägt fehl | ESP32 beim Upload in den Boot-Modus versetzen: BOOT-Taste gedrückt halten während Upload startet |
| Sensor liefert `--` | Verkabelung prüfen: DHT22 DATA → PIN 9, 10kΩ Pull-Up nach 3.3V |
| WiFi verbindet nicht | SSID/Passwort in `wifi_config.h` prüfen, 2.4 GHz Netz verwenden (ESP32 unterstützt kein 5 GHz) |
| `reifeschrank.local` nicht erreichbar | IP-Adresse aus Serial Monitor verwenden |
