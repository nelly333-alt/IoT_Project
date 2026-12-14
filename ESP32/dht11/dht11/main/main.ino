
/*
 * LilyGO TTGO T-Beam V1.1
 * DHT11 + LoRaWAN OTAA
 * ChirpStack EU868
 *
 * DHT11 DATA: GPIO 13
 *
 * Payload: 4 bytes
 * Temperature x10 (signed 16-bit, big-endian)
 * Humidity x10 (unsigned 16-bit, big-endian)
 */

#include "configuration.h"

#include <Wire.h>
#include <DHT.h>
#include <math.h>
#include "axp20x.h"

// --------------------------------------------------
// HARDWARE
// --------------------------------------------------

AXP20X_Class axp;

#define DHTPIN 13
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

// --------------------------------------------------
// SENSOR DATA
// --------------------------------------------------

float temperature = NAN;
float humidity = NAN;

// --------------------------------------------------
// LORAWAN
// --------------------------------------------------

static uint8_t txBuffer[4] = {0, 0, 0, 0};

static bool packetQueued = false;
static bool joined = false;

static uint32_t lastSend = 0;

// --------------------------------------------------
// AXP192 POWER MANAGEMENT
// --------------------------------------------------

void axp192Init() {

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

// --------------------------------------------------
// DHT11 AND UPLINK
// --------------------------------------------------

bool trySend() {

    if (packetQueued) {
        Serial.println("Previous uplink still pending");
        return false;
    }

    temperature = dht.readTemperature();
    humidity = dht.readHumidity();

    Serial.println();
    Serial.println("--- DHT11 measurement ---");

    if (isnan(temperature) || isnan(humidity) ||
        humidity < 0 || humidity > 100 ||
        temperature < -20 || temperature > 60) {

        Serial.println("ERROR: invalid DHT11 reading");
        return false;
    }

    Serial.printf(
        "Temperature: %.1f C\n",
        temperature
    );

    Serial.printf(
        "Humidity: %.1f %%\n",
        humidity
    );

    // Encode temperature and humidity
    const int16_t temp10 =
        (int16_t)lroundf(temperature * 10.0f);

    const uint16_t hum10 =
        (uint16_t)lroundf(humidity * 10.0f);

    txBuffer[0] = (uint8_t)((temp10 >> 8) & 0xFF);
    txBuffer[1] = (uint8_t)(temp10 & 0xFF);

    txBuffer[2] = (uint8_t)((hum10 >> 8) & 0xFF);
    txBuffer[3] = (uint8_t)(hum10 & 0xFF);

    Serial.print("Payload: ");

    for (uint8_t i = 0; i < sizeof(txBuffer); i++) {
        Serial.printf("%02X ", txBuffer[i]);
    }

    Serial.println();

#if LORAWAN_CONFIRMED_EVERY > 0
    const bool confirmed =
        (ttn_get_count() % LORAWAN_CONFIRMED_EVERY == 0);
#else
    const bool confirmed = false;
#endif

    packetQueued = true;

    ttn_send(
        txBuffer,
        sizeof(txBuffer),
        LORAWAN_PORT,
        confirmed
    );

    Serial.println("DHT11 uplink queued");

    return true;
}

// --------------------------------------------------
// LORAWAN CALLBACK
// --------------------------------------------------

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
            Serial.println("ChirpStack: JOIN FAILED");
            break;

        case EV_REJOIN_FAILED:
            joined = false;
            Serial.println("ChirpStack: rejoin failed");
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

                Serial.println("Uplink TX/RX complete");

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

// --------------------------------------------------
// SETUP
// --------------------------------------------------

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
    Serial.println("DHT11 SENSOR");
    Serial.println("ChirpStack EU868 OTAA");
    Serial.println("==============================");

    // I2C voor AXP192
    Wire.begin(I2C_SDA, I2C_SCL);

    axp192Init();

    // DHT11
    dht.begin();

    Serial.println("DHT11 initialized");

    // LoRa radio
    Serial.println("Initializing LoRa radio...");

    if (!ttn_setup()) {

        Serial.println("ERROR: LoRa radio setup failed");

        if (REQUIRE_RADIO) {
            sleep_forever();
        }

        return;
    }

    // Register callback before joining
    ttn_register(callback);

    // ADR
    ttn_adr(LORAWAN_ADR);

    // Start OTAA
    Serial.println("Starting OTAA join...");

    ttn_erase_prefs();
    ttn_join();
}

// --------------------------------------------------
// LOOP
// --------------------------------------------------

void loop() {

    // Process LoRaWAN events continuously
    ttn_loop();

    // Wait until OTAA succeeds
    if (!joined) {
        return;
    }

    // Send sensor data at configured interval
    if (lastSend == 0 ||
        millis() - lastSend >= SEND_INTERVAL) {

        if (trySend()) {
            lastSend = millis();
        } else {
            delay(1000);
        }
    }
}
