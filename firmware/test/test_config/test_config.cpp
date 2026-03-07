#include <unity.h>
#include "../../src/serial_handler.h"

static RuntimeConfig cfg;

void setUp() {
    cfg = defaultConfig();
}

void tearDown() {}

// ── parseCommand: GET ─────────────────────────────────────────

void test_parse_get() {
    ParsedCommand cmd = parseCommand("GET");
    TEST_ASSERT_EQUAL_INT((int)CommandType::GET, (int)cmd.type);
    TEST_ASSERT_TRUE(cmd.valid);
}

void test_parse_get_with_leading_spaces() {
    ParsedCommand cmd = parseCommand("  GET");
    TEST_ASSERT_EQUAL_INT((int)CommandType::GET, (int)cmd.type);
    TEST_ASSERT_TRUE(cmd.valid);
}

// ── parseCommand: RESET ───────────────────────────────────────

void test_parse_reset() {
    ParsedCommand cmd = parseCommand("RESET");
    TEST_ASSERT_EQUAL_INT((int)CommandType::RESET, (int)cmd.type);
    TEST_ASSERT_TRUE(cmd.valid);
}

// ── parseCommand: SET-Befehle ─────────────────────────────────

void test_parse_set_hum() {
    ParsedCommand cmd = parseCommand("SET HUM 82.5");
    TEST_ASSERT_EQUAL_INT((int)CommandType::SET_HUM, (int)cmd.type);
    TEST_ASSERT_TRUE(cmd.valid);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 82.5f, cmd.value);
}

void test_parse_set_hyst() {
    ParsedCommand cmd = parseCommand("SET HYST 3.0");
    TEST_ASSERT_EQUAL_INT((int)CommandType::SET_HYST, (int)cmd.type);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 3.0f, cmd.value);
}

void test_parse_set_fan_on() {
    ParsedCommand cmd = parseCommand("SET FAN_ON 60");
    TEST_ASSERT_EQUAL_INT((int)CommandType::SET_FAN_ON, (int)cmd.type);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 60.0f, cmd.value);
}

void test_parse_set_fan_cycle() {
    ParsedCommand cmd = parseCommand("SET FAN_CYCLE 10");
    TEST_ASSERT_EQUAL_INT((int)CommandType::SET_FAN_CYCLE, (int)cmd.type);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 10.0f, cmd.value);
}

void test_parse_unknown_command() {
    ParsedCommand cmd = parseCommand("FOOBAR");
    TEST_ASSERT_EQUAL_INT((int)CommandType::UNKNOWN, (int)cmd.type);
    TEST_ASSERT_FALSE(cmd.valid);
}

void test_parse_set_missing_value() {
    ParsedCommand cmd = parseCommand("SET HUM");
    TEST_ASSERT_FALSE(cmd.valid);
}

void test_parse_set_unknown_key() {
    ParsedCommand cmd = parseCommand("SET TEMP 20.0");
    TEST_ASSERT_FALSE(cmd.valid);
}

// ── applyCommand: Gültige Werte ───────────────────────────────

void test_apply_set_hum_valid() {
    ParsedCommand cmd = {CommandType::SET_HUM, 75.0f, true};
    TEST_ASSERT_TRUE(applyCommand(cmd, cfg));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 75.0f, cfg.targetHumidity);
}

void test_apply_set_hyst_valid() {
    ParsedCommand cmd = {CommandType::SET_HYST, 5.0f, true};
    TEST_ASSERT_TRUE(applyCommand(cmd, cfg));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 5.0f, cfg.humidityHysteresis);
}

void test_apply_set_fan_on_valid() {
    // 45 Sekunden < fanCycleMs → gültig
    ParsedCommand cmd = {CommandType::SET_FAN_ON, 45.0f, true};
    TEST_ASSERT_TRUE(applyCommand(cmd, cfg));
    TEST_ASSERT_EQUAL_UINT32(45000UL, cfg.fanOnDurationMs);
}

void test_apply_set_fan_cycle_valid() {
    // 10 Minuten = 600s > fanOnDurationMs=30s → gültig
    ParsedCommand cmd = {CommandType::SET_FAN_CYCLE, 10.0f, true};
    TEST_ASSERT_TRUE(applyCommand(cmd, cfg));
    TEST_ASSERT_EQUAL_UINT32(600000UL, cfg.fanCycleMs);
}

// ── applyCommand: Ungültige Werte ─────────────────────────────

void test_apply_hum_out_of_range() {
    ParsedCommand cmd = {CommandType::SET_HUM, 101.0f, true};
    TEST_ASSERT_FALSE(applyCommand(cmd, cfg));
    TEST_ASSERT_FLOAT_WITHIN(0.01f, TARGET_HUMIDITY_PCT, cfg.targetHumidity); // unverändert
}

void test_apply_hum_negative() {
    ParsedCommand cmd = {CommandType::SET_HUM, -1.0f, true};
    TEST_ASSERT_FALSE(applyCommand(cmd, cfg));
}

void test_apply_fan_on_exceeds_cycle() {
    // fanOnDurationMs darf nicht größer als fanCycleMs sein
    ParsedCommand cmd = {CommandType::SET_FAN_ON, 400.0f, true}; // 400s > 300s Zyklus
    TEST_ASSERT_FALSE(applyCommand(cmd, cfg));
    TEST_ASSERT_EQUAL_UINT32(FAN_ON_DURATION_MS, cfg.fanOnDurationMs); // unverändert
}

void test_apply_fan_cycle_smaller_than_on() {
    // Zyklus darf nicht kürzer als Einschaltdauer sein
    ParsedCommand cmd = {CommandType::SET_FAN_CYCLE, 0.4f, true}; // 24s < 30s
    TEST_ASSERT_FALSE(applyCommand(cmd, cfg));
}

// ── formatConfig ──────────────────────────────────────────────

void test_format_config_contains_values() {
    char buf[256];
    formatConfig(cfg, buf, sizeof(buf));
    // Sollte Zielwert und Hysterese enthalten
    TEST_ASSERT_NOT_NULL(strstr(buf, "80"));
    TEST_ASSERT_NOT_NULL(strstr(buf, "2"));
}

// ── Test Runner ───────────────────────────────────────────────

int main(int argc, char **argv) {
    UNITY_BEGIN();

    // Parser
    RUN_TEST(test_parse_get);
    RUN_TEST(test_parse_get_with_leading_spaces);
    RUN_TEST(test_parse_reset);
    RUN_TEST(test_parse_set_hum);
    RUN_TEST(test_parse_set_hyst);
    RUN_TEST(test_parse_set_fan_on);
    RUN_TEST(test_parse_set_fan_cycle);
    RUN_TEST(test_parse_unknown_command);
    RUN_TEST(test_parse_set_missing_value);
    RUN_TEST(test_parse_set_unknown_key);

    // Apply
    RUN_TEST(test_apply_set_hum_valid);
    RUN_TEST(test_apply_set_hyst_valid);
    RUN_TEST(test_apply_set_fan_on_valid);
    RUN_TEST(test_apply_set_fan_cycle_valid);
    RUN_TEST(test_apply_hum_out_of_range);
    RUN_TEST(test_apply_hum_negative);
    RUN_TEST(test_apply_fan_on_exceeds_cycle);
    RUN_TEST(test_apply_fan_cycle_smaller_than_on);

    // Format
    RUN_TEST(test_format_config_contains_values);

    return UNITY_END();
}
