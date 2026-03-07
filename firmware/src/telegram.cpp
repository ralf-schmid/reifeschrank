#include "telegram.h"

#if defined(TELEGRAM_ENABLED) && !defined(UNIT_TEST)

#include "../include/telegram_config.h"
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

bool telegramSendMessage(const char* text) {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[Telegram] Kein WiFi – Nachricht nicht gesendet");
        return false;
    }

    WiFiClientSecure client;
    // Kein CA-Bundle nötig für persönliches Heimgerät im lokalen Netzwerk
    client.setInsecure();

    HTTPClient http;
    String url = String("https://api.telegram.org/bot")
                 + TELEGRAM_BOT_TOKEN
                 + "/sendMessage";

    if (!http.begin(client, url)) return false;

    http.addHeader("Content-Type", "application/json");

    // JSON-Body: Text wird als String eingebettet.
    // Anführungszeichen und Backslashes im Text werden escaped.
    char escaped[512];
    size_t j = 0;
    for (size_t i = 0; text[i] && j < sizeof(escaped) - 2; i++) {
        if (text[i] == '"' || text[i] == '\\') escaped[j++] = '\\';
        escaped[j++] = text[i];
    }
    escaped[j] = '\0';

    char body[640];
    snprintf(body, sizeof(body),
             "{\"chat_id\":\"%s\",\"text\":\"%s\"}",
             TELEGRAM_CHAT_ID, escaped);

    int code = http.POST(body);
    if (code != 200) {
        Serial.printf("[Telegram] HTTP %d – Senden fehlgeschlagen\n", code);
    }
    http.end();
    return (code == 200);
}

#endif // TELEGRAM_ENABLED && !UNIT_TEST
