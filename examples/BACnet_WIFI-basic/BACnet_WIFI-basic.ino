/**
 * Basic BACnet/IP over Wi-Fi Example
 *
 * Demonstrates how to configure a Wi-Fi connection and use it as a
 * BACnet/IP datalink.
 *
 * Before uploading:
 * - Set your Wi-Fi SSID and password.
 * - Configure the desired static IP address, gateway and subnet.
 * - Select a unique BACnet network number.
 *
 * Wi-Fi setup:
 * Create and initialize the Wi-Fi library objects using the parameters
 * required by your board and Wi-Fi library version. The connection and
 * UDP socket must be initialized before starting BACnet.
 *
 * The initialized Wi-Fi and UDP objects are then passed to BIP_Peripheral,
 * which provides the interface between the Wi-Fi library and BACnet/IP.
 *
 * Note: Wi-Fi library APIs and initialization procedures may vary between
 * board platforms and library versions. Adapt setupWifiPort() accordingly.
 *
 * BACnet setup:
 * Configure the device information and call WiFiPort.begin() before
 * bacnet_init(). The example uses BACnet/IP on UDP port 47808 (BAC0).
 *
 * The main loop continuously processes BACnet traffic and protocol timers.
 */
#include "Arduino.h"
#include "BACnet-Arduino.h"
#include "WiFi.h"
#include <SPI.h>

// Verify that the shared configuration is compatible with this example.
#if !defined(BACDL_BIP)
#error "This example requires BIP datalink to be enable in arduino_configs.h"
#endif
#if defined(BACDL_MULTIPLE)
#error "This example requires only BIP as datalink to be enable in arduino_configs.h"
#endif
#if defined(BACNET_ROUTER)
#error "This example requires BACNET_ROUTER to be disabled in arduino_configs.h"
#endif


// -----------------------------------------------------------------------------
//BIP WIFI configs
// -----------------------------------------------------------------------------
#define ROUTER_NETWORK_BIP_WIFI 300
IPAddress WiFiIp = {192,168,0,152};
IPAddress WiFiGateway = {192,168,0,1};
IPAddress WiFiSubnet = {255,255,255,0};
const char* ssid     = "MY_SSID"; // Change this to your WiFi SSID
const char* WiFiPassword = "MY_PASSWORD"; // Change this to your WiFi password
constexpr uint16_t bacnetWiFiUdpPort = 0xBAC0;
WiFiUDP WiFiUdp;

BIP_Peripheral<WiFiClass, WiFiUDP> WiFiPort(&WiFi, &WiFiUdp, bacnetWiFiUdpPort);

// ----------------------------------------------------------------------------- 
// BACnet configuration 
// -----------------------------------------------------------------------------
const deviceInfos_t deviceInfos {
    0,  //Instance_number
    "My WIFI device", //Name
    "Basic BACnet WIFI device running on Arduino",  //description
    "Main room", //Location
    "Arduino", //Vendor name
    "ESP32 Bacnet", //Model name
    "1.0", //Firmware revision
    "0.1" //Application software version
};


void setupWifiPort()
{
  if (!WiFi.config(WiFiIp, WiFiGateway, WiFiSubnet)) {
        Serial.println("WiFi static IP configuration failed");
  }
  WiFi.begin(ssid, WiFiPassword);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.print("WiFi IP: ");
  Serial.println(WiFi.localIP());

  WiFiUdp.begin(bacnetWiFiUdpPort);
}

void setupBacnet()
{
    WiFiPort.begin();
    bacnet_init(&deviceInfos);
}



// ----------------------------------------------------------------------------- 
// Arduino setup 
// -----------------------------------------------------------------------------
void setup() {
    Serial.begin(9600);

    delay(4000);
    setupWifiPort();
    setupBacnet();
}


// ----------------------------------------------------------------------------- 
// Main loop 
// -----------------------------------------------------------------------------
void loop() {
    // Device_Timer() expects the elapsed time since its previous call.
    static uint32_t last_ms = 0;
    uint32_t now = millis();

    Device_Timer(now - last_ms);  // elapsed since last call
    last_ms = now;

    // Run periodic one-second tasks without blocking the BACnet loop.
    static uint32_t lastTimer = 0;

    if (millis() - lastTimer >= 1000) {
        lastTimer += 1000;

        // Maintain BACnet DCC timing.
        dcc_timer_seconds(1);
    }

    // Process BACnet network traffic and protocol timers.
    bacnet_Poll();

}