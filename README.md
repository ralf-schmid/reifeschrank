# Reifeschrank

![Tests](https://github.com/ralf-schmid/reifeschrank/actions/workflows/ci.yml/badge.svg)

ESP32-basierter Reifeschrank zur automatischen Steuerung von Temperatur und Luftfeuchtigkeit.

**Neu hier?** → [Mac-Quickstart: Von GitHub bis zum ESP32](docs/mac-quickstart.md)

## Hardware

| Komponente       | PIN | Beschreibung                      |
|------------------|-----|-----------------------------------|
| Lüfter           | 7   | Digitaler Ausgang (PWM-fähig)     |
| DHT22 Sensor     | 9   | Temperatur & Luftfeuchtigkeit     |
| Luftbefeuchter   | 11  | Digitaler Ausgang (Relais)        |

## Projektstruktur

```
reifeschrank/
├── firmware/
│   ├── src/
│   │   ├── main.cpp
│   │   ├── sensor.cpp / sensor.h
│   │   ├── actuator.cpp / actuator.h
│   │   └── controller.cpp / controller.h
│   ├── test/
│   │   ├── test_sensor/
│   │   ├── test_actuator/
│   │   └── test_controller/
│   ├── include/
│   │   └── config.h
│   └── platformio.ini
└── docs/
    └── wiring.md
```

---

## Phasenplan

### Phase 1 — Hardware-Grundlage & Sensor auslesen ✅
**Ziel:** DHT22 zuverlässig auslesen, Werte über Serial ausgeben

- [x] Pinbelegung dokumentieren
- [x] DHT-Bibliothek einbinden
- [x] Temperatur & Luftfeuchtigkeit zyklisch messen
- [x] Fehlerbehandlung bei Sensor-Ausfall
- [x] Unit-Teststruktur aufgebaut (PlatformIO + Unity)

---

### Phase 2 — Aktorsteuerung (Lüfter & Befeuchter) ✅
**Ziel:** Lüfter und Befeuchter ansteuerbar machen

- [x] Lüfter via PIN 7 ein/ausschalten
- [x] Befeuchter via PIN 11 ein/ausschalten
- [x] IActuator-Interface mit DigitalActuator-Implementierung
- [x] MockActuator + 8 Unit-Tests (Zustände, Unabhängigkeit der Aktoren)

---

### Phase 3 — Regellogik (Kern des Projekts) ✅
**Ziel:** Automatische Steuerung nach Zielwerten

- [x] Hysterese-Regler für Luftfeuchtigkeit (Band: Ziel ± Hysterese)
- [x] Lüfter läuft periodisch zur Luftzirkulation (konfigurierbar)
- [x] Notabschaltung bei Sensor-Timeout (beide Aktoren AUS)
- [x] Automatische Erholung sobald Sensor wieder gültige Werte liefert
- [x] 10 Unit-Tests: Hysterese-Band, Lüfterzyklus, Timeout, Recovery

---

### Phase 4 — Konfiguration & Persistenz ✅
**Ziel:** Einstellungen ohne Neuprogrammierung ändern

- [x] Sollwerte in NVS (Non-Volatile Storage) gespeichert, überleben Neustart
- [x] Konfiguration live per Serial änderbar (GET / SET / RESET)
- [x] Regler übernimmt neue Werte sofort ohne Neustart
- [x] 19 Unit-Tests: Parser, Validierung, Grenzwerte

#### Serial-Befehle (115200 Baud)
| Befehl | Beschreibung |
|---|---|
| `GET` | Aktuelle Konfiguration anzeigen |
| `SET HUM 82.5` | Ziel-Luftfeuchtigkeit auf 82.5% setzen |
| `SET HYST 3.0` | Hysterese-Band auf ±3.0% setzen |
| `SET FAN_ON 60` | Lüfter-Einschaltdauer auf 60 Sekunden |
| `SET FAN_CYCLE 10` | Lüfter-Zyklus auf 10 Minuten |
| `RESET` | Werkseinstellungen wiederherstellen |

---

### Phase 5 — Monitoring & Visualisierung ✅
**Ziel:** Zustände beobachten und Daten aufzeichnen

- [x] ESP32 Webserver auf Port 80 (Auto-Refresh alle 5s)
- [x] mDNS: erreichbar unter `http://reifeschrank.local`
- [x] JSON-API unter `/api/state` (für Home Assistant, Grafana etc.)
- [x] WiFi-Zugangsdaten in `wifi_config.h` (via `.gitignore` ausgeschlossen)
- [x] 14 Unit-Tests: HTML-Inhalte, Alarm-Anzeige, JSON-Struktur

#### Einrichtung WiFi
```bash
cp firmware/include/wifi_config.h.example firmware/include/wifi_config.h
# SSID und Passwort in wifi_config.h eintragen
```

---

### Phase 6 — Verfeinerung & Ausbau (optional)
- [ ] Mehrere Reifeprofile (Käse, Salami, etc.)
- [ ] Alarmierung bei Abweichungen (MQTT / Telegram)
- [ ] OTA-Updates

---

## Entwicklung

### Voraussetzungen
- [PlatformIO](https://platformio.org/) (VS Code Extension oder CLI)

### Build & Flash
```bash
cd firmware
pio run --target upload
```

### Tests ausführen (native, kein ESP32 nötig)
```bash
cd firmware
pio test -e native
```
