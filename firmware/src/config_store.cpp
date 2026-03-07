#include "config_store.h"

#ifndef UNIT_TEST

static const char* NVS_NAMESPACE = "rschrank";

void ConfigStore::begin() {
    _prefs.begin(NVS_NAMESPACE, /*readOnly=*/false);
}

RuntimeConfig ConfigStore::load() {
    RuntimeConfig def = defaultConfig();
    return {
        _prefs.getFloat("temp",     def.targetTemperature),
        _prefs.getFloat("hum",      def.targetHumidity),
        _prefs.getFloat("hyst",     def.humidityHysteresis),
        _prefs.getULong("fan_on",   def.fanOnDurationMs),
        _prefs.getULong("fan_cyc",  def.fanCycleMs),
        _prefs.getULong("sens_int", def.sensorIntervalMs),
        -1  // fanManualOverride: nicht persistiert → immer Automatik nach Neustart
    };
}

void ConfigStore::save(const RuntimeConfig& cfg) {
    _prefs.putFloat("temp",     cfg.targetTemperature);
    _prefs.putFloat("hum",      cfg.targetHumidity);
    _prefs.putFloat("hyst",     cfg.humidityHysteresis);
    _prefs.putULong("fan_on",   cfg.fanOnDurationMs);
    _prefs.putULong("fan_cyc",  cfg.fanCycleMs);
    _prefs.putULong("sens_int", cfg.sensorIntervalMs);
    // fanManualOverride: absichtlich nicht gespeichert
}

void ConfigStore::reset() {
    _prefs.clear();
}

#endif // UNIT_TEST
