# Mac-Quickstart: Von GitHub bis zum ESP32

Alles läuft im Terminal — kein VS Code nötig.

---

## Übersicht: einmalig vs. regelmäßig

| Aufgabe | Häufigkeit |
|---|---|
| Tools installieren (Homebrew, Git, PlatformIO) | **Einmalig** |
| Repository klonen | **Einmalig** |
| WiFi-Zugangsdaten eintragen | **Einmalig** |
| USB-Treiber installieren | **Einmalig** |
| Update holen und Firmware flashen | **Bei jedem neuen Release** |
| Serial Monitor / Webseite öffnen | **Bei Bedarf** |

---

## Einmalige Einrichtung

### 1. Tools installieren

```bash
# Homebrew (falls noch nicht vorhanden)
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"

# Git und Python
brew install git python3

# PlatformIO CLI
pip3 install platformio
```

Danach den PATH dauerhaft setzen (einmalig):
```bash
echo 'export PATH="$HOME/Library/Python/3.13/bin:$HOME/.local/bin:$PATH"' >> ~/.zshrc
source ~/.zshrc
```

> Die Python-Version (hier `3.13`) ggf. anpassen: `ls ~/Library/Python/` zeigt welche vorhanden ist.

Prüfen ob alles funktioniert:
```bash
pio --version   # z.B. PlatformIO Core, version 6.x.x
```

---

### 2. Repository klonen

```bash
git clone https://github.com/ralf-schmid/reifeschrank.git
cd reifeschrank
```

---

### 3. WiFi-Zugangsdaten eintragen

```bash
cp firmware/include/wifi_config.h.example firmware/include/wifi_config.h
nano firmware/include/wifi_config.h
```

Die zwei Zeilen anpassen:
```cpp
#define WIFI_SSID     "DeinNetzwerkName"
#define WIFI_PASSWORD "DeinPasswort"
```

Speichern: `Ctrl+O` → `Enter` → `Ctrl+X`

> Diese Datei ist in `.gitignore` eingetragen — sie wird nie versehentlich hochgeladen.

---

### 3b. Telegram-Alarmierung einrichten (optional)

**Bot erstellen:**
1. Telegram → `@BotFather` anschreiben → `/newbot` → Name vergeben → **Token kopieren**
2. Telegram → `@userinfobot` anschreiben → **Chat-ID kopieren**

```bash
cp firmware/include/telegram_config.h.example firmware/include/telegram_config.h
nano firmware/include/telegram_config.h
```

Token und Chat-ID eintragen:
```cpp
#define TELEGRAM_BOT_TOKEN  "123456789:ABCdefGHIjkl..."
#define TELEGRAM_CHAT_ID    "123456789"
```

Danach in `firmware/platformio.ini` die build_flags-Zeile anpassen:
```ini
build_flags = -DUNIT_TEST=0 -DTELEGRAM_ENABLED=1
```

**Alarm-Schwellwerte** (in `firmware/include/config.h` anpassbar):
| Parameter | Default | Bedeutung |
|---|---|---|
| `ALERT_HUMIDITY_DEVIATION_PCT` | 5 % | Abweichung über Hysterese hinaus |
| `ALERT_TEMP_DEVIATION_C` | 2 °C | Temperaturabweichung vom Sollwert |
| `ALERT_COOLDOWN_MS` | 30 min | Mindestabstand zwischen Wiederholungs-Alarmen |

---

### 4. ESP32 anschließen und USB-Port ermitteln

ESP32 per **USB-Datenkabel** (nicht nur Ladekabel!) anschließen, dann:

```bash
ls /dev/tty.usbserial-* /dev/tty.usbmodem-* 2>/dev/null
```

Erwartete Ausgabe: `/dev/tty.usbserial-0001` o.ä. — diesen Wert merken.

**Kein Port erscheint? → Treiber installieren:**

Welcher Chip verbaut ist, steht meist auf dem Board aufgedruckt:

| Chip | Download |
|---|---|
| **CP2102** (häufig) | https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers → „CP210x VCP Mac OSX Driver" |
| **CH340 / CH341** | https://www.wch-ic.com/downloads/CH341SER_MAC_ZIP.html |

Nach der Installation: Mac neu starten, dann erneut `ls /dev/tty.usb*` prüfen.

> macOS blockiert Drittanbieter-Treiber: `Systemeinstellungen → Datenschutz & Sicherheit → „Trotzdem erlauben"`

---

### 5. Erstmalig flashen

```bash
cd firmware

# Bibliotheken laden, kompilieren und auf den ESP32 übertragen
pio run --target upload --environment esp32
```

Falls der Port nicht automatisch erkannt wird:
```bash
pio run --target upload --environment esp32 --upload-port /dev/tty.usbserial-0001
```

Die erste Ausführung dauert länger, da PlatformIO alle Bibliotheken herunterlädt.

---

## Bei jedem Update

### Variante A – USB-Kabel (klassisch)

Befehle **einzeln** ausführen:

```bash
cd reifeschrank
```
```bash
git pull origin main
```
```bash
cd firmware
```
```bash
pio run --target upload --environment esp32
```

Falls der Port nicht automatisch erkannt wird:
```bash
pio run --target upload --environment esp32 --upload-port /dev/tty.usbserial-0001
```

> **Wichtig:** Nicht mehrere Zeilen auf einmal kopieren — die `#`-Kommentare können dabei als Git-Argumente interpretiert werden.

> WiFi-Zugangsdaten und Telegram-Konfiguration bleiben beim Update erhalten,
> da diese Dateien lokal liegen und nicht im Repository sind.

---

### Variante B – OTA (Over-The-Air, kein USB nötig)

Voraussetzung: ESP32 ist im WLAN und der Webserver läuft.

**1. Firmware-Datei erzeugen** (ohne Upload):
```bash
cd reifeschrank
```
```bash
git pull origin main
```
```bash
cd firmware
```
```bash
pio run --environment esp32
```

Die fertige Datei liegt danach unter:
```
firmware/.pio/build/esp32/firmware.bin
```

**2. Im Browser hochladen:**
```bash
open http://reifeschrank.local/update
```

Datei auswählen → „Firmware hochladen" → ESP32 startet automatisch neu.

---

## Bei Bedarf

### Serial Monitor öffnen

```bash
pio device monitor --port /dev/tty.usbserial-0001 --baud 115200
```

Erwartete Ausgabe nach dem Start:
```
[Reifeschrank] Gestartet – Phase 5: Webserver aktiv
=== Aktuelle Konfiguration ===
  Ziel-Temp.    : 12.0 C
  Ziel-Feuchte  : 80.0 %
  Hysterese     : +/-2.0 %
  Luefter AN    : 30 s
  Luefter Zyk.  : 5 min
  Messintervall : 2 s
==============================
[WiFi] Verbinde mit "DeinNetzwerk" ...
[WiFi] Verbunden. IP: 192.168.1.42
[mDNS] Erreichbar unter http://reifeschrank.local
[Web]  HTTP-Server gestartet auf Port 80
[Sensor]  Temp: 12.4 C | Feuchte: 79.8 %
[Regler]  Luefter: AN  | Befeuchter: AUS
```

Monitor beenden: `Ctrl+C`

### Webseite aufrufen

```bash
open http://reifeschrank.local
```

Alternativ die IP-Adresse aus dem Serial Monitor direkt im Browser öffnen.

### Tests lokal ausführen (ohne ESP32)

```bash
cd firmware
pio test --environment native
```

### Konfiguration per Serial ändern

Im Serial Monitor Befehle eingeben und mit `Enter` bestätigen:

```
GET              → Aktuelle Konfiguration anzeigen
SET HUM 75       → Ziel-Luftfeuchtigkeit auf 75 %
SET HYST 3.0     → Hysterese auf ±3 %
SET FAN_ON 60    → Lüfter 60 Sekunden an
SET FAN_CYCLE 10 → Lüfter-Zyklus alle 10 Minuten
RESET            → Werkseinstellungen
```

Einstellungen überleben den Neustart (gespeichert im ESP32-Flash).
Alternativ alle Einstellungen direkt über die **Webseite** ändern.

---

## Häufige Probleme

| Problem | Lösung |
|---|---|
| `pio: command not found` | PATH setzen (siehe Schritt 1) und Terminal neu öffnen; dauerhafter Fix: `echo 'export PATH="$HOME/Library/Python/3.13/bin:$PATH"' >> ~/.zshrc && source ~/.zshrc` |
| Port nicht gefunden | Treiber installieren (Schritt 4), anderes USB-Kabel testen |
| Upload schlägt fehl | BOOT-Taste am ESP32 gedrückt halten, während der Upload startet |
| Sensor zeigt `--` | Verkabelung prüfen: DHT22 DATA → PIN 9, 10 kΩ Pull-Up nach 3.3 V |
| WiFi verbindet nicht | SSID/Passwort in `wifi_config.h` prüfen; ESP32 unterstützt nur **2.4 GHz** |
| `reifeschrank.local` nicht erreichbar | IP-Adresse aus Serial Monitor direkt im Browser nutzen |
| Nach `git pull` Kompilierfehler | `cd firmware && pio run --target clean` dann erneut flashen |
