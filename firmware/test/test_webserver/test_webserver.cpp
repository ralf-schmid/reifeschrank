#include <unity.h>
#include <string.h>
#include "../../src/web_server.h"

static SystemState validState() {
    SystemState s;
    s.sensor      = {20.5f, 79.3f, true};
    s.controller  = {true, false, false};
    s.config      = defaultConfig();
    return s;
}

void setUp()    {}
void tearDown() {}

// ── buildStatusHtml ───────────────────────────────────────────

void test_html_contains_temperature() {
    char buf[4096];
    SystemState s = validState();
    buildStatusHtml(s, buf, sizeof(buf));
    TEST_ASSERT_NOT_NULL(strstr(buf, "20.5"));
}

void test_html_contains_humidity() {
    char buf[4096];
    SystemState s = validState();
    buildStatusHtml(s, buf, sizeof(buf));
    TEST_ASSERT_NOT_NULL(strstr(buf, "79.3"));
}

void test_html_fan_on_shown_green() {
    char buf[4096];
    SystemState s = validState();
    s.controller.fanOn = true;
    buildStatusHtml(s, buf, sizeof(buf));
    // Lüfter AN → grüne Farbe im inline style
    TEST_ASSERT_NOT_NULL(strstr(buf, "#2ecc71"));
}

void test_html_humidifier_off_shown_grey() {
    char buf[4096];
    SystemState s = validState();
    s.controller.humidifierOn = false;
    buildStatusHtml(s, buf, sizeof(buf));
    TEST_ASSERT_NOT_NULL(strstr(buf, "#bdc3c7"));
}

void test_html_shows_alarm_on_emergency() {
    char buf[4096];
    SystemState s       = validState();
    s.controller.emergencyShutdown = true;
    buildStatusHtml(s, buf, sizeof(buf));
    TEST_ASSERT_NOT_NULL(strstr(buf, "ALARM"));
}

void test_html_no_alarm_when_normal() {
    char buf[4096];
    SystemState s = validState();
    s.controller.emergencyShutdown = false;
    buildStatusHtml(s, buf, sizeof(buf));
    TEST_ASSERT_NULL(strstr(buf, "ALARM"));
}

void test_html_shows_dashes_on_invalid_sensor() {
    char buf[4096];
    SystemState s    = validState();
    s.sensor.valid   = false;
    buildStatusHtml(s, buf, sizeof(buf));
    TEST_ASSERT_NOT_NULL(strstr(buf, "--"));
}

void test_html_contains_config_values() {
    char buf[4096];
    SystemState s = validState();
    buildStatusHtml(s, buf, sizeof(buf));
    // Zielwert aus defaultConfig() = 80.0%
    TEST_ASSERT_NOT_NULL(strstr(buf, "80.0"));
}

void test_html_is_valid_html_structure() {
    char buf[4096];
    buildStatusHtml(validState(), buf, sizeof(buf));
    TEST_ASSERT_NOT_NULL(strstr(buf, "<!DOCTYPE html>"));
    TEST_ASSERT_NOT_NULL(strstr(buf, "</html>"));
    TEST_ASSERT_NOT_NULL(strstr(buf, "<meta http-equiv=\"refresh\""));
}

// ── buildStatusJson ───────────────────────────────────────────

void test_json_contains_temperature() {
    char buf[512];
    buildStatusJson(validState(), buf, sizeof(buf));
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"temperature\""));
    TEST_ASSERT_NOT_NULL(strstr(buf, "20.50"));
}

void test_json_valid_true_on_valid_sensor() {
    char buf[512];
    SystemState s  = validState();
    s.sensor.valid = true;
    buildStatusJson(s, buf, sizeof(buf));
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"valid\":true"));
}

void test_json_valid_false_on_invalid_sensor() {
    char buf[512];
    SystemState s  = validState();
    s.sensor.valid = false;
    buildStatusJson(s, buf, sizeof(buf));
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"valid\":false"));
}

void test_json_emergency_shutdown_reflected() {
    char buf[512];
    SystemState s              = validState();
    s.controller.emergencyShutdown = true;
    buildStatusJson(s, buf, sizeof(buf));
    TEST_ASSERT_NOT_NULL(strstr(buf, "\"emergencyShutdown\":true"));
}

void test_json_is_complete_object() {
    char buf[512];
    buildStatusJson(validState(), buf, sizeof(buf));
    TEST_ASSERT_EQUAL_CHAR('{', buf[0]);
    TEST_ASSERT_EQUAL_CHAR('}', buf[strlen(buf) - 1]);
}

// ── Test Runner ───────────────────────────────────────────────

int main(int argc, char **argv) {
    UNITY_BEGIN();

    // HTML
    RUN_TEST(test_html_contains_temperature);
    RUN_TEST(test_html_contains_humidity);
    RUN_TEST(test_html_fan_on_shown_green);
    RUN_TEST(test_html_humidifier_off_shown_grey);
    RUN_TEST(test_html_shows_alarm_on_emergency);
    RUN_TEST(test_html_no_alarm_when_normal);
    RUN_TEST(test_html_shows_dashes_on_invalid_sensor);
    RUN_TEST(test_html_contains_config_values);
    RUN_TEST(test_html_is_valid_html_structure);

    // JSON
    RUN_TEST(test_json_contains_temperature);
    RUN_TEST(test_json_valid_true_on_valid_sensor);
    RUN_TEST(test_json_valid_false_on_invalid_sensor);
    RUN_TEST(test_json_emergency_shutdown_reflected);
    RUN_TEST(test_json_is_complete_object);

    return UNITY_END();
}
