/*

Credentials file

*/

#pragma once

// Only one of these settings must be defined
//#define USE_ABP
#define USE_OTAA

#ifdef USE_ABP

    // LoRaWAN NwkSKey, network session key
    static const u1_t PROGMEM NWKSKEY[16] = { 0x5E, 0x82, 0xC6, 0x8A, 0xAE, 0xCE, 0x26, 0xA9, 0xA6, 0x62, 0x25, 0x7B, 0x77, 0x2A, 0x48, 0x8F };
    // LoRaWAN AppSKey, application session key
    static const u1_t PROGMEM APPSKEY[16] = { 0xDB, 0x03, 0x49, 0x90, 0x31, 0xFB, 0x97, 0x81, 0xBF, 0xE4, 0xBD, 0x19, 0xF4, 0xE8, 0x9E, 0x15 };
    // LoRaWAN end-device address (DevAddr)
    // This has to be unique for every node
    static const u4_t DEVADDR = 0x260BCD55;

#endif

#ifdef USE_OTAA

    // This EUI must be in little-endian format, so least-significant-byte (lsb)
    // first. When copying an EUI from ttnctl output, this means to reverse
    // the bytes. For TTN issued EUIs the last bytes should be 0x00, 0x00,
    // 0x00.
    static const u1_t PROGMEM APPEUI[8]  = { 0x9f, 0x80, 0xc6, 0x25, 0xae, 0xaf, 0xc2, 0x78 };

    // This should also be in little endian format (lsb), see above.
    // Note: You do not need to set this field, if unset it will be generated automatically based on the device macaddr
    static u1_t DEVEUI[8]  = { 0x4b, 0xa2, 0x5d, 0xbf, 0x84, 0x15, 0x05, 0xee };

    // This key should be in big endian format (msb) (or, since it is not really a
    // number but a block of memory, endianness does not really apply). In
    // practice, a key taken from ttnctl can be copied as-is.
    // The key shown here is the semtech default key.
    static const u1_t PROGMEM APPKEY[16] = { 0x19, 0x5e, 0x02, 0x3a, 0xe8, 0x8f, 0x99, 0x62, 0x2c, 0x3a, 0x60, 0xf3, 0x8e, 0x4a, 0xb2, 0x78 };

#endif
