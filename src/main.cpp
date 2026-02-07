#include <Arduino.h>

// Leonardo USB stability with WS2812
#define FASTLED_ALLOW_INTERRUPTS 1
#define FASTLED_INTERRUPT_RETRY_COUNT 1

#include "Joystick.h"
#include <FastLED.h>

// =====================
// CONFIG
// =====================
#define LED_DATA_PIN    A2     
#define NUM_LEDS        5      
#define DEBUG_LED_IDX   4  

static const uint8_t buttonPins[] = {6, 7, 8, 9};
#define NUM_BUTTONS (sizeof(buttonPins) / sizeof(buttonPins[0]))

CRGB leds[NUM_LEDS];
Joystick_ joystick;

// Buffers and Timing
uint8_t outBytes[4] = {0, 0, 0, 0};
bool lastButtonStates[NUM_BUTTONS];
uint32_t lastHexPrintTime = 0;
uint32_t dataReceivedTime = 0;

void setup() {
    Serial.begin(115200); 
    
    joystick.begin();
    
    // Prepare the HID report buffer
    DynamicHID().prepareOutput(outBytes, sizeof(outBytes));
    
    // Setup LEDs
    FastLED.addLeds<WS2812B, LED_DATA_PIN, GRB>(leds, NUM_LEDS);
    FastLED.setBrightness(50);
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    FastLED.show();

    // Setup Buttons and initialize states
    for (int i = 0; i < NUM_BUTTONS; i++) {
        pinMode(buttonPins[i], INPUT_PULLUP);
        lastButtonStates[i] = digitalRead(buttonPins[i]);
    }

    Serial.println("--- System Initialized ---");
}

// Helper to map 3-bit color values to FastLED CRGB
CRGB getHIDColor(uint8_t colorVal) {
    switch (colorVal) {
        case 1: return CRGB::Red;
        case 2: return CRGB::Green;
        case 3: return CRGB::Blue;
        case 4: return CRGB::Yellow;
        case 5: return CRGB::Cyan;
        case 6: return CRGB::Magenta;
        case 7: return CRGB::White;
        default: return CRGB::Black;
    }
}

void loop() {
    // 1. Capture HID Data
    if (DynamicHID().available() > 0) {
        dataReceivedTime = millis();
        for (int i = 0; i < 4; i++) {
            if (DynamicHID().available()) {
                outBytes[i] = DynamicHID().read();
            }
        }
    }

    // 2. Periodic Hex Output (Every 1 Second)
    if (millis() - lastHexPrintTime >= 1000) {
        lastHexPrintTime = millis();
        Serial.print("Current HID State: ");
        for (int i = 0; i < 4; i++) {
            if (outBytes[i] < 0x10) Serial.print("0");
            Serial.print(outBytes[i], HEX);
            Serial.print(" ");
        }
        Serial.println("");
    }

    // 3. Input Debugging (Prints on change)
    for (int i = 0; i < NUM_BUTTONS; i++) {
        bool currentState = digitalRead(buttonPins[i]);
        if (currentState != lastButtonStates[i]) {
            lastButtonStates[i] = currentState;
            
            Serial.print("INPUT CHANGE: Pin ");
            Serial.print(buttonPins[i]);
            Serial.println(currentState == LOW ? " -> [PRESSED]" : " -> [RELEASED]");
            
            // Send to Joystick library (inverted because INPUT_PULLUP)
            joystick.setButton(i, !currentState); 
        }
    }

    // 4. LED Processing (4 bits per LED)
    for (int i = 0; i < 4; i++) {
        // Extract 4-bit nibble: LED0=byte0_low, LED1=byte0_high, LED2=byte1_low, LED3=byte1_high
        uint8_t nibble = (i < 2) ? (outBytes[0] >> (i * 4)) : (outBytes[1] >> ((i - 2) * 4));
        nibble &= 0x0F;

        uint8_t colorBits = nibble & 0x07;      // Bits 0,1,2 = Color
        bool isFlashing = (nibble >> 3) & 0x01; // Bit 3 = Flash

        CRGB targetColor = getHIDColor(colorBits);

        // Flash logic: toggle every 125ms (~4Hz)
        if (isFlashing && (millis() % 250 < 125)) {
            leds[i] = CRGB::Black;
        } else {
            leds[i] = targetColor;
        }
    }

    // Visual heartbeat on LED 4 (Purple flash when data arrives)
    if (millis() - dataReceivedTime < 150) {
        leds[DEBUG_LED_IDX] = CRGB::Purple;
    } else {
        leds[DEBUG_LED_IDX] = CRGB::Black;
    }

    FastLED.show();
}