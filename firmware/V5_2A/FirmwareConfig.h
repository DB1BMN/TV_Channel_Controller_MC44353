#pragma once

#include <Arduino.h>

// ============================================================
// Firmware identity
// ============================================================

constexpr char FIRMWARE_NAME[]           = "UHF Modulator";
constexpr char FIRMWARE_CONTROLLER[]     = "MC44353 Controller";
constexpr char FIRMWARE_VERSION[]        = "V5.2A";
constexpr char FIRMWARE_AUTHOR[]         = "DB1BMN";
constexpr char FIRMWARE_AI_CREDIT[]      = "AI: ChatGPT 5.6 Sol";
constexpr char FIRMWARE_CHANGED_DATE[]   = "2026-08-16";
constexpr char FIRMWARE_BUILD_DATE_RAW[] = __DATE__;
constexpr char FIRMWARE_BUILD_TIME_RAW[] = __TIME__;

constexpr uint16_t BOOT_SCREEN_TIME_MS     = 5000;
constexpr uint16_t BOOT_PROGRESS_UPDATE_MS = 100;


// ============================================================
// Serial terminal
// ============================================================

constexpr uint32_t TERMINAL_BAUD = 115200;
constexpr uint8_t TERMINAL_LINE_BUFFER_SIZE = 96;

// ============================================================
// Hardware configuration
// ============================================================

constexpr uint8_t  OLED_WIDTH          = 128;
constexpr uint8_t  OLED_HEIGHT         = 64;
constexpr uint8_t  OLED_ADDRESS        = 0x3C;
constexpr int8_t   OLED_RESET          = -1;
constexpr uint32_t OLED_I2C_CLOCK_Hz   = 400000;

constexpr uint8_t OLED_HEADING_BAR_HEIGHT = 9;
constexpr uint8_t OLED_HEADING_TEXT_Y     = 1;
constexpr uint8_t OLED_CONTENT_START_Y    = 16;
constexpr uint8_t OLED_STATUS_LINE_Y      = 56;
constexpr uint8_t OLED_BAND_COLUMN_X      = 84;
constexpr uint8_t OLED_TITLE_MAX_CHARS    = OLED_WIDTH / 6U;
constexpr uint8_t OLED_CHANNEL_NAME_MAX_CHARS =
  OLED_BAND_COLUMN_X / 6U - 9U;
constexpr uint8_t OLED_CHANNEL_PLAN_MENU_WIDTH_CHARS = 8;
constexpr uint8_t OLED_BAND_FIELD_MAX_CHARS =
  (OLED_WIDTH - OLED_BAND_COLUMN_X) / 6U;

constexpr uint8_t OLED_BOOT_CONTROLLER_Y = 10;
constexpr uint8_t OLED_BOOT_VERSION_Y    = 26;
constexpr uint8_t OLED_BOOT_DEBUG_Y      = 34;
constexpr uint8_t OLED_BOOT_COPYRIGHT_Y  = 42;
constexpr uint8_t OLED_BOOT_AI_Y         = 50;
constexpr uint8_t OLED_BOOT_PROGRESS_X      = 8;
constexpr uint8_t OLED_BOOT_PROGRESS_Y      = 58;
constexpr uint8_t OLED_BOOT_PROGRESS_WIDTH  = 112;
constexpr uint8_t OLED_BOOT_PROGRESS_HEIGHT = 6;

constexpr uint8_t I2C_SDA_PIN = D2; // GPIO4
constexpr uint8_t I2C_SCL_PIN = D1; // GPIO5

constexpr uint16_t ADC_MAX_CODE = 1023;
constexpr float WEMOS_A0_SCALE = 3.2f;

// ============================================================
// ADC / button timing
// ============================================================

constexpr uint16_t CALIBRATION_SAMPLES         = 128;
constexpr uint8_t  CALIBRATION_SAMPLE_DELAY_MS = 2;
constexpr uint8_t  RUNNING_SAMPLES             = 4;
constexpr uint8_t  RUNNING_SAMPLE_DELAY_MS     = 1;
constexpr uint8_t  START_COUNTDOWN_S                = 5;
constexpr uint8_t  CALIBRATION_CONTINUE_COUNTDOWN_S = 3;
constexpr uint16_t DEBOUNCE_TIME_MS                 = 20;

constexpr bool     DEBUG_ADC             = false;
constexpr bool     DEBUG_PLL             = true;
constexpr uint16_t ADC_DEBUG_INTERVAL_MS = 250;

constexpr uint16_t ADC_OPEN_MIN_PLAUSIBLE_CODE = 400;
constexpr uint16_t ADC_RUNTIME_MIN_PERMILLE     = 150;
constexpr uint16_t ADC_RUNTIME_FAULT_CONFIRM_MS = 100;
constexpr uint16_t ADC_RUNTIME_RECOVERY_MS      = 250;
constexpr uint16_t BUTTON_EVENT_HOLD_MS          = 200;

constexpr uint16_t AUTO_REPEAT_START_MS    = 600;
constexpr uint16_t FAST_REPEAT_START_MS    = 2500;
constexpr uint16_t AUTO_REPEAT_INTERVAL_MS = 160;
constexpr uint16_t FAST_REPEAT_INTERVAL_MS = 250;
constexpr uint8_t  FAST_REPEAT_STEP        = 10;

constexpr uint16_t CHANNEL_PLAN_MENU_HOLD_MS    = 1500;
constexpr uint16_t CHANNEL_PLAN_CONFIRM_HOLD_MS = CHANNEL_PLAN_MENU_HOLD_MS;

constexpr uint16_t THRESHOLD_NONE_DOWN_PERMILLE = 914;
constexpr uint16_t THRESHOLD_DOWN_UP_PERMILLE   = 735;
constexpr uint16_t THRESHOLD_UP_BOTH_PERMILLE   = 439;

// ============================================================
// MC44353 configuration
// ============================================================

constexpr uint8_t  MC44353_I2C_ADDRESS  = 0x65;
constexpr uint32_t MC44353_I2C_CLOCK_Hz = 100000;
constexpr bool     MC44353_I2C_WRITE_ENABLED = true;

constexpr uint32_t MC44353_CRYSTAL_FREQUENCY_Hz = 4000000;
constexpr uint16_t MC44353_REFERENCE_DIVIDER     = 128;
constexpr uint8_t  MC44353_PRESCALER             = 8;
constexpr uint32_t MC44353_REFERENCE_FREQUENCY_Hz =
  MC44353_CRYSTAL_FREQUENCY_Hz / MC44353_REFERENCE_DIVIDER;
constexpr uint32_t MC44353_PLL_STEP_Hz =
  MC44353_REFERENCE_FREQUENCY_Hz * MC44353_PRESCALER;
constexpr uint16_t MC44353_PLL_STEP_kHz =
  static_cast<uint16_t>(MC44353_PLL_STEP_Hz / 1000U);
constexpr uint16_t MC44353_PLL_DIVIDER_MIN = 17;
constexpr uint16_t MC44353_PLL_DIVIDER_MAX = 4095;

// V4.3 bring-up profile deliberately retained unchanged in V5.1.
constexpr uint8_t MC44353_VIDEO_MODULATION_DEPTH_STEP = 3;
constexpr uint8_t MC44353_AUDIO_SENSITIVITY_STEP      = 3;
constexpr uint8_t MC44353_VIDEO_SOUND_RATIO_STEP      = 3;
constexpr bool    MC44353_SYSTEM_L_ENABLED            = false;
constexpr bool    MC44353_TEST_PATTERN_ENABLED        = false;
constexpr uint8_t MC44353_TEST_MODE                    = 4;
constexpr uint8_t MC44353_FL_X_BITS                    = 0;
