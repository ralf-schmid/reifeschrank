# Verdrahtung

## Pinbelegung ESP32

| PIN | Komponente     | Typ            | Anmerkung                          |
|-----|----------------|----------------|------------------------------------|
| 7   | Lüfter         | Digitaler Ausgang | PWM-fähig, ggf. über Transistor/MOSFET |
| 9   | DHT22 Sensor   | Digitaler Eingang | 10kΩ Pull-Up zwischen DATA und 3.3V |
| 11  | Luftbefeuchter | Digitaler Ausgang | Über Relaismodul schalten          |

## DHT22 Anschluss

```
DHT22 Pin 1 (VCC)  → 3.3V
DHT22 Pin 2 (DATA) → ESP32 PIN 9 + 10kΩ Pull-Up nach 3.3V
DHT22 Pin 3 (NC)   → nicht belegt
DHT22 Pin 4 (GND)  → GND
```

## Hinweise

- Lüfter und Befeuchter **nicht direkt** an ESP32-Pins anschließen → Transistor oder Relais zwischenschalten
- ESP32 GPIO-Pins liefern max. 40mA — für induktive Lasten (Lüfter) immer eine Freilaufdiode verwenden
