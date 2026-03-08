# Grafana-Dashboard auf Synology NAS einrichten

Dieses Dokument beschreibt, wie du Prometheus und Grafana auf einer Synology NAS
installierst und die Messwerte des Reifeschranks dort visualisierst.

---

## Voraussetzungen

- Synology NAS mit **DSM 7.x**
- **Container Manager** (ehemals Docker) aus dem Synology Package Center installiert
- ESP32 läuft und ist per WLAN erreichbar (z. B. `http://reifeschrank.local/metrics`)
- SSH-Zugang zur NAS oder Kenntnisse mit dem Container Manager

---

## Schritt 1 – Projektstruktur vorbereiten

Erstelle auf der NAS einen Ordner für die Konfigurationsdateien, z. B. über den
File Station:

```
/volume1/docker/reifeschrank/
├── prometheus/
│   └── prometheus.yml
└── grafana/          ← wird von Grafana selbst befüllt
```

---

## Schritt 2 – Prometheus konfigurieren

Erstelle die Datei `/volume1/docker/reifeschrank/prometheus/prometheus.yml`:

```yaml
global:
  scrape_interval: 30s      # Abfrageintervall (passend zum sensorIntervalMs des ESP32)

scrape_configs:
  - job_name: reifeschrank
    static_configs:
      - targets:
          - reifeschrank.local:80   # Hostname oder IP des ESP32 anpassen
```

> **Tipp:** Wenn mDNS auf deiner NAS nicht funktioniert, trage stattdessen die
> feste IP-Adresse des ESP32 ein, z. B. `192.168.1.42:80`.

---

## Schritt 3 – Container starten (Container Manager)

Öffne den **Container Manager** und wähle **Projekt → Erstellen**.
Wähle als Quelle „YAML erstellen" und füge folgendes ein:

```yaml
version: "3.8"

services:
  prometheus:
    image: prom/prometheus:latest
    container_name: reifeschrank-prometheus
    restart: unless-stopped
    ports:
      - "9090:9090"
    volumes:
      - /volume1/docker/reifeschrank/prometheus:/etc/prometheus:ro
    command:
      - --config.file=/etc/prometheus/prometheus.yml
      - --storage.tsdb.retention.time=90d   # 90 Tage Verlauf

  grafana:
    image: grafana/grafana-oss:latest
    container_name: reifeschrank-grafana
    restart: unless-stopped
    ports:
      - "3000:3000"
    volumes:
      - /volume1/docker/reifeschrank/grafana:/var/lib/grafana
    environment:
      - GF_SECURITY_ADMIN_PASSWORD=admin   # beim ersten Login ändern!
```

Klicke auf **Erstellen und ausführen**. Beide Container starten automatisch.

---

## Schritt 4 – Prometheus als Datenquelle in Grafana einbinden

1. Öffne Grafana im Browser: `http://<NAS-IP>:3000`
2. Melde dich mit `admin` / `admin` an und vergib ein neues Passwort.
3. Navigiere zu **Connections → Data sources → Add new data source**.
4. Wähle **Prometheus**.
5. Trage als URL ein:
   ```
   http://reifeschrank-prometheus:9090
   ```
   (Container-Name funktioniert direkt, da beide im selben Docker-Netz laufen.)
6. Klicke auf **Save & test** – es erscheint „Successfully queried the Prometheus API".

---

## Schritt 5 – Dashboard importieren

### Option A – Vorgefertigtes JSON importieren (empfohlen)

1. Navigiere zu **Dashboards → New → Import**.
2. Lade die Datei [`docs/grafana-dashboard.json`](grafana-dashboard.json) aus
   diesem Repository hoch.
3. Wähle als Datenquelle die soeben angelegte Prometheus-Quelle.
4. Klicke auf **Import**.

### Option B – Dashboard manuell erstellen

1. Navigiere zu **Dashboards → New → New dashboard → Add visualization**.
2. Wähle als Datenquelle **Prometheus**.

Füge für jede Metrik ein eigenes Panel hinzu:

| Panel-Titel           | PromQL-Ausdruck                          | Einheit          |
|-----------------------|------------------------------------------|------------------|
| Temperatur (Ist)      | `reifeschrank_temperature_celsius`       | Celsius (°C)     |
| Temperatur (Ziel)     | `reifeschrank_target_temperature_celsius`| Celsius (°C)     |
| Luftfeuchtigkeit (Ist)| `reifeschrank_humidity_percent`          | Prozent (%)      |
| Luftfeuchtigkeit (Ziel)| `reifeschrank_target_humidity_percent`  | Prozent (%)      |
| Lüfter aktiv          | `reifeschrank_fan_on`                    | Boolean (0/1)    |
| Befeuchter aktiv      | `reifeschrank_humidifier_on`             | Boolean (0/1)    |
| Notabschaltung        | `reifeschrank_emergency_shutdown`        | Boolean (0/1)    |
| Sensor gültig         | `reifeschrank_sensor_valid`              | Boolean (0/1)    |

**Empfohlene Visualisierungen:**
- Temperatur & Luftfeuchtigkeit → **Time series** (Verlauf)
- Lüfter, Befeuchter, Notabschaltung → **Stat** (aktueller Zustand)
- Sensor gültig → **Stat** mit Schwellenwert: 0 = Rot, 1 = Grün

---

## Schritt 6 – Autostart nach NAS-Neustart sicherstellen

Im Container Manager ist `restart: unless-stopped` bereits gesetzt.
Damit starten beide Container nach einem NAS-Neustart automatisch.

Prüfe zusätzlich: **Systemsteuerung → Aufgabenplaner** – dort ist kein manueller
Eintrag nötig.

---

## Troubleshooting

| Problem | Lösung |
|---|---|
| Prometheus zeigt `reifeschrank` als DOWN | IP/Hostname in `prometheus.yml` prüfen; mDNS evtl. durch feste IP ersetzen |
| Grafana zeigt „No data" | Scrape-Intervall abwarten (30 s); in Prometheus unter `http://<NAS-IP>:9090/targets` prüfen |
| Container startet nicht | Portkonflikt? `9090` oder `3000` evtl. schon belegt – Ports in der YAML anpassen |
| Grafana-Login vergessen | Grafana-Volume löschen und Container neu starten (Achtung: löscht alle Dashboards) |
