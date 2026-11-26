/**
 * BACnet Persistent Storage Factory Reset
 *
 * WARNING: Running this sketch erases all BACnet persistent storage.
 * All saved configuration and schedule data will be lost.
 *
 * Supported boards:
 * - Arduino Opta (Mbed OS)
 * - STM32 boards using the STM32duino core
 *
 * Other boards are not yet supported. Contributions adding support
 * for additional boards are welcome through pull requests.
 */

#include "Arduino.h"

#if defined(ARDUINO_OPTA) || defined(ARDUINO_ARCH_STM32)
// Opta persistent storage API
#include "kvstore_global_api.h"
#include "platform/mbed_error.h"

void listKVKeys()
{
    kv_iterator_t it = {};
    char key[KV_MAX_KEY_LENGTH ];

    if (kv_iterator_open(&it, "/kv/") != MBED_SUCCESS) {
        Serial.println("Failed to open KVStore iterator");
        return;
    }

    bool found = false;

    while (kv_iterator_next(it, key, sizeof(key)) == MBED_SUCCESS) {
        found = true;
        Serial.print(key);
        Serial.print(" - ");
    }

    kv_iterator_close(it);

    Serial.println(found ? "Keys remain." : "No keys found.");
}

void factoryReset()
{
    Serial.println("Erasing persistent memory !!!");

    int result = kv_reset("/kv/");

    if (result == 0) {
        Serial.println("Storage erased.");
        delay(500);
    } else {
        Serial.print("KVStore reset failed: ");
        Serial.println(result);
    }
}
#else
#error board not yet supported
#endif

void setup()
{
    Serial.begin(9600);
    delay(5000);
    //list key saved
    listKVKeys();

    //reset persistent memory
    Serial.println("WARNING: BACnet persistent storage will be erased!");
    Serial.println("Unplug the board now to cancel.");

    for (int i = 5; i >= 0; i--) {
        Serial.print('[');
        Serial.print(i);
        Serial.println(']');
        delay(1000);
    }
    factoryReset();

    delay(2000);
    //validate no keys left
    listKVKeys();

}

void loop()
{
}

