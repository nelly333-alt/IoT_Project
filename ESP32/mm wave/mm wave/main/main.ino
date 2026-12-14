
/*
 * LilyGO TTGO T-Beam V1.1
 * HLK-LD2410C Radar + LDR module
 * LoRaWAN OTAA - ChirpStack EU868
 *
 * RADAR UART:
 * TX -> GPIO13 (ESP32 RX)
 * RX -> GPIO14 (ESP32 TX)
 *
 * LDR MODULE:
 * AO  -> GPIO36
 * VCC -> 3.3V
 * GND -> GND
 * DO  -> Niet aangesloten
 *
 * PAYLOAD: 11 bytes
 *
 * Byte 0:    Target status
 * Byte 1-2:  Moving distance (cm)
 * Byte 3:    Moving energy
 * Byte 4-5:  Stationary distance (cm)
 * Byte 6:    Stationary energy
 * Byte 7-8:  Detection distance (cm)
 * Byte 9-10: LDR value (0-4095)
 */

#include "configuration.h"
#include <Wire.h>
#include "axp20x.h"

// ---------------- HARDWARE ----------------

AXP20X_Class axp;
bool axp192_found = false;

#define RADAR_RX 13
#define RADAR_TX 14
#define RADAR_BAUD 256000

#define LDR_PIN 36

// ---------------- RADAR DATA ----------------

struct RadarData {
    uint8_t status = 0;
    uint16_t movingDistance = 0;
    uint8_t movingEnergy = 0;
    uint16_t stationaryDistance = 0;
    uint8_t stationaryEnergy = 0;
    uint16_t detectionDistance = 0;
};

RadarData radar;

bool radarDataValid = false;

static uint8_t radarFrame[64];
static size_t radarIndex = 0;
static uint16_t expectedLength = 0;

// ---------------- LORAWAN ----------------

static uint8_t txBuffer[11];

static bool packetQueued = false;
static bool joined = false;

static uint32_t lastSend = 0;

// ---------------- I2C SCAN ----------------

void scanI2Cdevice() {

    for (uint8_t addr = 1; addr < 127; ++addr) {

        Wire.beginTransmission(addr);

        if (Wire.endTransmission() == 0) {

            Serial.print("I2C device found at 0x");

            if (addr < 16) {
                Serial.print('0');
            }

            Serial.println(addr, HEX);

            if (addr == AXP192_SLAVE_ADDRESS) {
                axp192_found = true;
            }
        }
    }
}

// ---------------- AXP192 ----------------

void axp192Init() {

    if (!axp192_found) {
        Serial.println("AXP192 not found");
        return;
    }

    if (axp.begin(Wire, AXP192_SLAVE_ADDRESS)) {

        Serial.println("AXP192 initialization failed");
        return;
    }

    Serial.println("AXP192 initialized");

    axp.setPowerOutPut(AXP192_LDO2, AXP202_ON);
    axp.setPowerOutPut(AXP192_DCDC2, AXP202_ON);
    axp.setPowerOutPut(AXP192_EXTEN, AXP202_ON);
    axp.setPowerOutPut(AXP192_DCDC1, AXP202_ON);

    axp.setDCDC1Voltage(3300);
}

// ---------------- LDR SENSOR ----------------

uint16_t readLDR() {

    uint32_t total = 0;

    // 10 metingen nemen voor een stabielere waarde
    for (int i = 0; i < 10; i++) {

        total += analogRead(LDR_PIN);

        delay(5);
    }

    uint16_t ldrValue = total / 10;

    Serial.printf("LDR value: %u\n", ldrValue);

    return ldrValue;
}

// ---------------- RADAR PARSER ----------------

void processRadarFrame() {

    if (expectedLength < 13) {
        return;
    }

    if (radarFrame[6] != 0x02 ||
        radarFrame[7] != 0xAA) {
        return;
    }

    radar.status = radarFrame[8];

    radar.movingDistance =
        radarFrame[9] |
        ((uint16_t)radarFrame[10] << 8);

    radar.movingEnergy = radarFrame[11];

    radar.stationaryDistance =
        radarFrame[12] |
        ((uint16_t)radarFrame[13] << 8);

    radar.stationaryEnergy = radarFrame[14];

    radar.detectionDistance =
        radarFrame[15] |
        ((uint16_t)radarFrame[16] << 8);

    radarDataValid = true;

    Serial.println();
    Serial.println("--- LD2410C RADAR ---");

    Serial.printf("Target status: %u\n", radar.status);

    Serial.printf("Moving distance: %u cm\n",
                  radar.movingDistance);

    Serial.printf("Moving energy: %u\n",
                  radar.movingEnergy);

    Serial.printf("Stationary distance: %u cm\n",
                  radar.stationaryDistance);

    Serial.printf("Stationary energy: %u\n",
                  radar.stationaryEnergy);

    Serial.printf("Detection distance: %u cm\n",
                  radar.detectionDistance);
}

// ---------------- READ RADAR ----------------

void readRadar() {

    while (Serial2.available()) {

        uint8_t b = Serial2.read();

        // Frame header F4 F3 F2 F1
        if (radarIndex < 4) {

            const uint8_t header[4] = {
                0xF4, 0xF3, 0xF2, 0xF1
            };

            if (b == header[radarIndex]) {

                radarFrame[radarIndex++] = b;

            } else {

                radarIndex = (b == 0xF4) ? 1 : 0;

                if (radarIndex == 1) {
                    radarFrame[0] = 0xF4;
                }
            }

            continue;
        }

        if (radarIndex >= sizeof(radarFrame)) {

            radarIndex = 0;
            expectedLength = 0;

            continue;
        }

        radarFrame[radarIndex++] = b;

        // Frame length uitlezen
        if (radarIndex == 6) {

            expectedLength =
                radarFrame[4] |
                ((uint16_t)radarFrame[5] << 8);

            if (expectedLength < 13 ||
                expectedLength > 50) {

                radarIndex = 0;
                expectedLength = 0;
            }

            continue;
        }

        // Volledige frame ontvangen
        if (expectedLength > 0 &&
            radarIndex == 6 + expectedLength + 4) {

            size_t n = radarIndex;

            bool validEnd =
                radarFrame[n - 4] == 0xF8 &&
                radarFrame[n - 3] == 0xF7 &&
                radarFrame[n - 2] == 0xF6 &&
                radarFrame[n - 1] == 0xF5;

            if (validEnd) {
                processRadarFrame();
            }

            radarIndex = 0;
            expectedLength = 0;
        }
    }
}

// ---------------- LORAWAN UPLINK ----------------

bool trySend() {

    if (!radarDataValid) {

        Serial.println("Waiting for radar data...");

        return false;
    }

    // RADAR DATA

    txBuffer[0] = radar.status;

    txBuffer[1] =
        radar.movingDistance & 0xFF;

    txBuffer[2] =
        (radar.movingDistance >> 8) & 0xFF;

    txBuffer[3] = radar.movingEnergy;

    txBuffer[4] =
        radar.stationaryDistance & 0xFF;

    txBuffer[5] =
        (radar.stationaryDistance >> 8) & 0xFF;

    txBuffer[6] = radar.stationaryEnergy;

    txBuffer[7] =
        radar.detectionDistance & 0xFF;

    txBuffer[8] =
        (radar.detectionDistance >> 8) & 0xFF;

    // LDR DATA

    uint16_t ldrValue = readLDR();

    txBuffer[9] = ldrValue & 0xFF;

    txBuffer[10] =
        (ldrValue >> 8) & 0xFF;

    // CONFIRMED UPLINK

#if LORAWAN_CONFIRMED_EVERY > 0

    const bool confirmed =
        (ttn_get_count() % LORAWAN_CONFIRMED_EVERY == 0);

#else

    const bool confirmed = false;

#endif

    // SEND UPLINK

    packetQueued = true;

    ttn_send(
        txBuffer,
        sizeof(txBuffer),
        LORAWAN_PORT,
        confirmed
    );

    Serial.println("Radar + LDR uplink queued");

    Serial.printf("Payload size: %u bytes\n",
                  sizeof(txBuffer));

    return true;
}

// ---------------- CALLBACK ----------------

void callback(uint8_t message) {

    switch (message) {

        case EV_JOINING:

            joined = false;

            Serial.println("ChirpStack: joining...");

            break;

        case EV_JOINED:

            joined = true;
            lastSend = 0;

            Serial.println("ChirpStack: JOINED!");

            break;

        case EV_JOIN_FAILED:

            joined = false;

            Serial.println("JOIN FAILED");

            break;

        case EV_REJOIN_FAILED:

            joined = false;

            Serial.println("Rejoin failed");

            break;

        case EV_RESET:

            joined = false;
            packetQueued = false;

            Serial.println("LoRaWAN reset");

            break;

        case EV_LINK_DEAD:

            joined = false;

            Serial.println("LoRaWAN link dead");

            break;

        case EV_ACK:

            Serial.println("ACK received");

            break;

        case EV_PENDING:

            Serial.println("Message pending");

            break;

        case EV_QUEUED:

            Serial.println("Message queued");

            break;

        case EV_TXCOMPLETE:

            if (packetQueued) {

                Serial.println("Radar + LDR uplink complete");

                packetQueued = false;
            }

            break;

        case EV_RESPONSE: {

            const size_t len = ttn_response_len();

            uint8_t data[len];

            ttn_response(data, len);

            Serial.print("Response:");

            for (size_t i = 0; i < len; ++i) {

                Serial.printf(" %02X", data[i]);
            }

            Serial.println();

            break;
        }

        default:

            break;
    }
}

// ---------------- SETUP ----------------

void setup() {

#ifdef DEBUG_PORT

    DEBUG_PORT.begin(SERIAL_BAUD);

#else

    Serial.begin(115200);

#endif

    delay(1000);

    Serial.println();

    Serial.println("==============================");
    Serial.println("LILYGO T-BEAM V1.1");
    Serial.println("HLK-LD2410C RADAR + LDR");
    Serial.println("ChirpStack EU868 OTAA");
    Serial.println("==============================");

    // I2C AND POWER MANAGEMENT

    Wire.begin(I2C_SDA, I2C_SCL);

    scanI2Cdevice();

    axp192Init();

    // LDR INITIALIZATION

    analogReadResolution(12);

    analogSetPinAttenuation(
        LDR_PIN,
        ADC_11db
    );

    pinMode(LDR_PIN, INPUT);

    Serial.println("LDR initialized");

    Serial.printf("LDR GPIO: %d\n", LDR_PIN);

    // RADAR UART

    Serial2.begin(
        RADAR_BAUD,
        SERIAL_8N1,
        RADAR_RX,
        RADAR_TX
    );

    Serial.println("LD2410C UART initialized");

    // LORAWAN RADIO

    Serial.println("Initializing LoRa radio...");

    if (!ttn_setup()) {

        Serial.println("ERROR: LoRa radio setup failed");

        if (REQUIRE_RADIO) {
            sleep_forever();
        }

        return;
    }

    ttn_register(callback);

    ttn_adr(LORAWAN_ADR);

    Serial.println("Starting OTAA join...");

    ttn_erase_prefs();

    ttn_join();
}

// ---------------- LOOP ----------------

void loop() {

    // Radar continu uitlezen
    readRadar();

    // LoRaWAN events verwerken
    ttn_loop();

    if (!joined) {
        return;
    }

    // Elke 5 seconden versturen
    if (lastSend == 0 ||
        millis() - lastSend >= 5000) {

        if (trySend()) {

            lastSend = millis();

        } else {

            delay(100);
        }
    }
}
