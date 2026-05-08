/**
 * FES-Slug Configuration
 *
 * Pin definitions and configuration constants for the FES-Slug ESP32 module.
 */

#ifndef CONFIG_H
#define CONFIG_H

// Serial for debugging (optional)
#define SERIAL_BAUD_RATE 115200

// ADC Configuration
// The ESP32 ADC has 12-bit resolution (0-4095) with 3.3V reference
#define ADC_VREF            3.3
#define ADC_MAX             4095

// Sensor ADC inputs (0-3.3V)
#define PIN_ADC_SENSOR_1    34  // ADC1_CH6 - Environmental sensor 1
#define PIN_ADC_SENSOR_2    35  // ADC1_CH7 - Environmental sensor 2
#define PIN_ADC_SENSOR_3    32  // ADC1_CH4 - Environmental sensor 3
#define PIN_ADC_SENSOR_4    33  // ADC1_CH5 - Environmental sensor 4

#define NUM_ADC_CHANNELS    4

// Digital inputs
#define PIN_DIGITAL_1       25  // Digital input 1
#define PIN_DIGITAL_2       26  // Digital input 2

#define NUM_DIGITAL_INPUTS  2

// LED indicator
#define PIN_LED             2   // Built-in LED

// ESP-NOW Configuration
#define ESPNOW_CHANNEL      1

// Timing configuration
#define SENSOR_READ_INTERVAL_MS     1000  // Read sensors every 1 second
#define ESPNOW_SEND_INTERVAL_MS     1000  // Send data every 1 second
#define LED_BLINK_INTERVAL_MS       500   // LED blink interval

// JSON buffer size
#define JSON_BUFFER_SIZE    256

// Slug identification (can be changed per device)
#define SLUG_ID             1

#endif // CONFIG_H
