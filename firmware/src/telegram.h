#pragma once

#include <stdint.h>

/**
 * Alert-Typen – Index in das alertSentAt[]-Array in main.cpp.
 */
enum AlertType : uint8_t {
    ALERT_EMERGENCY  = 0,  // Sensor-Timeout / Notabschaltung
    ALERT_HUM_LOW    = 1,  // Feuchte zu niedrig
    ALERT_HUM_HIGH   = 2,  // Feuchte zu hoch
    ALERT_TEMP_LOW   = 3,  // Temperatur zu niedrig
    ALERT_TEMP_HIGH  = 4,  // Temperatur zu hoch
    ALERT_COUNT      = 5
};

#if defined(TELEGRAM_ENABLED) && !defined(UNIT_TEST)
/**
 * Sendet eine Textnachricht über den konfigurierten Telegram-Bot.
 * TELEGRAM_BOT_TOKEN und TELEGRAM_CHAT_ID müssen in
 * include/telegram_config.h definiert sein.
 * Gibt true zurück, wenn der Server HTTP 200 geantwortet hat.
 */
bool telegramSendMessage(const char* text);

#else
// Stub: kein Telegram-Support kompiliert
inline bool telegramSendMessage(const char*) { return false; }
#endif
