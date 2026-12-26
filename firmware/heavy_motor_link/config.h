// Settings built into this unit. The parts marked SAME must match the receiver's config.h.
// What differs from unit to unit (its number, its key) is made or set on the unit and kept there.
#pragma once
#include <stdint.h>

#include "sensor_link.h"

// Not used by this kind of unit: it makes a key of its own at its first start (type "key" over USB).
constexpr uint8_t LINK_KEY[16] = {0x31, 0x9C, 0x47, 0xE0, 0x5B, 0x12, 0xAA, 0x6D,
                                  0x84, 0x3F, 0xC1, 0x70, 0x2E, 0xD9, 0x56, 0x0B};
// SAME: radio settings for the home receiver, inside India's licence-exempt 865-868 MHz band.
constexpr uint32_t LORA_HZ = 865402500;
constexpr uint32_t LORA_BANDWIDTH_HZ = 125000;
constexpr uint8_t LORA_SPREADING = 9;
constexpr uint8_t LORA_CODING = 7;
constexpr uint8_t LORA_SYNC = 0x12;
constexpr uint16_t LORA_PREAMBLE = 12;

constexpr uint32_t ANSWER_WAIT_MS = 1200;  // how long to listen for the receiver's answer

constexpr int8_t POWER_START_DBM = 14;
constexpr int8_t POWER_MIN_DBM = 2;
constexpr int8_t POWER_MAX_DBM = 20;

// LoRaWAN region: IN865, EU868, US915, AU915, AS923, AS923_2, AS923_3, AS923_4, KR920 or CN470.
// US915 and AU915 usually need sub-band 2, CN470 sub-band 1, the others 0.
#define LORAWAN_REGION IN865
constexpr uint8_t LORAWAN_SUB_BAND = 0;
constexpr uint8_t LORAWAN_PORT = 1;
// The Things Network allows 30 s of sending a day, which is 1250 ms an hour.
constexpr uint32_t LORAWAN_AIRTIME_MS_PER_HOUR = 1250;

// What this product is, and its settings with their first values. They can be changed on the
// receiver's web page, from the LoRaWAN gateway and over USB. Codes are in sensor_link.h.
constexpr sensorlink::ProductCode PRODUCT = sensorlink::kHeavyMotorProduct;
constexpr const char* PRODUCT_NAME = "Heavy motor";
static const sensorlink::Item PRODUCT_SETTINGS[] = {
    {sensorlink::kPeriodS, 60},
    {sensorlink::kRestS, 1800},      // least rest between a stop and the next request to start
    {sensorlink::kMostStarts, 4},    // in 24 hours. The motor's maker says how many are allowed
    {sensorlink::kLinkLossMin, 15},  // takes its request back after this long without the receiver, 0 = never
    {sensorlink::kProofS, 45},       // the plant has to start or stop within this time, its warning signal included
    {sensorlink::kMotorMa, 0},       // current on the motor's plate, 0 = no clamp fitted
    {sensorlink::kClampAmps, 5},     // amperes in the motor's cable for 1 V from the clamp
};

// panel.h then counts in volts at the clamp's output, and the setting clamp_amps does the rest: heavy
// motors are measured on their current transformers, and the ratio differs from motor to motor.
constexpr float CLAMP_AMPS_PER_VOLT = 1.0f;

// After a trip, a stop by the plant, or a start or stop that was not obeyed, the page can't ask for a
// start before somebody at the plant has taken the contact R away for a moment. Keep this on.
constexpr bool RESET_AT_MOTOR = true;

// It listens between its reports, so it looks for an order this often.
#define SLEEP_STEP_MS 10

// Battery limits for a 3.7 V lithium cell
constexpr uint16_t BATTERY_SAVE_MV = 3550;    // below this, report hourly
constexpr uint16_t BATTERY_STOP_MV = 3300;    // below this, stop measuring and wait for sun
constexpr uint16_t BATTERY_SAVE_PERIOD_S = 3600;
