/*
 * Basic BACnet/IP Device Example
 *
 * Board: Arduino Opta (STM32H747)
 *
 * Description:
 * Demonstrates a basic BACnet device using BACnet/IP over Ethernet.
 * The example initializes the network, synchronizes the board clock
 * using NTP, and exposes several BACnet objects for testing with a
 * BACnet client such as YABE.
 *
 * BACnet Objects:
 * - Analog Value: Simulated temperature value, updated periodically
 * - Analog Input: Reads the Opta analog input A0
 * - Binary Input: Reflects the physical user button
 * - Binary Value: Example binary value
 * - Analog Output: Example analog output
 * - Binary Output: Example binary output
 * - Multi-State Input: Fan speed
 * - Multi-State Output: Fan mode
 * - Multi-State Value: Fan status
 *
 * Additional Features:
 * - BACnet Device Communication Control (DCC) password
 * - Device reinitialization password and cold-start callback
 * - COV testing through periodic Analog Value updates
 * - Weekly schedule support with persistent storage
 * - Board clock synchronization using NTP
 *
 * Network Configuration:
 * - BACnet/IP UDP port: 47808 (BAC0)
 * - Static IP address: 192.168.0.150
 *
 * Dependencies:
 * - BACnet-Arduino
 * - Ethernet
 * - NTPClient
 * - Opta KVStore persistent storage API
 *
 * Notes:
 * * Schedule example.
 * - Register persistence callbacks before restoring or modifying the schedule.
 * - The test schedule is created only when setupSchedule() is called.
 * 
 * - The cold-start callback uses NVIC_SystemReset(), which is specific
 *   to supported STM32 boards and should be adapted for other platforms.
 * - Change the example passwords before using this device in a real
 *   installation.
 * 
 * * Configuration:
 * - No changes to arduino_configs.h are required.
 * - BACnet/IP (BIP) is enabled by default when no data link
 *   is explicitly selected.
 * - You still can explicitly enable it.
 */


#include <Arduino.h>

// Arduino networking and time libraries
#include <Ethernet.h>
#include <EthernetUdp.h>
#include <NTPClient.h>
#include <mbed_mktime.h>
#include "time.h"

// Opta persistent storage API
#include "KVStore.h"
#include "kvstore_global_api.h"

// BACnet-Arduino Arduino port
#include "BACnet-Arduino.h"
#include "bacnet/basic/sys/debug.h"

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
// Network configuration 
// -----------------------------------------------------------------------------
constexpr uint8_t deviceIp[] = { 192, 168, 0, 150 };
constexpr uint16_t bacnetUdpPort = 47808; // BAC0

// ----------------------------------------------------------------------------- 
// BACnet configuration 
// -----------------------------------------------------------------------------
const deviceInfos_t deviceInfos {
    2,  //Instance_number
    "My Opta", //Name
    "Basic BACnet device running on Arduino",  //description
    "Mechanical room", //Location
    "Arduino", //Vendor name
    "Opta Bacnet", //Model name
    "1.0", //Firmware revision
    "0.1" //Application software version
};

#define TIME_UTC_OFF_ESTERN_ADVANCE -5
#define DCC_PASSWORD "1234"
#define REINIT_PASSWORD "4321"

// Object instance numbers used by this example
#define AV_0 0
#define AI_0 0
#define BI_0 0
#define BV_0 0
#define AO_0 0
#define BO_0 0

#define MSI_FAN_SPEED 0
#define MSO_FAN_MODE 0
#define MSV_FAN_STATUS 0

#define EXCEPTION_PRIORITY 10

//////////////////////////////////BACnetSchedule mainSchedule(0);
// -----------------------------------------------------------------------------
// BIP Network
// -----------------------------------------------------------------------------
EthernetUDP Udp;
BIP_Peripheral<arduino::EthernetClass, EthernetUDP> BIP_Periph(&Ethernet, &Udp, bacnetUdpPort);

// NTP is used only to initialize/synchronize the board clock. 
// BACnet subsequently uses the board clock through bacnet_get_time().
NTPClient timeClient(Udp, "pool.ntp.org", TIME_UTC_OFF_ESTERN_ADVANCE * 3600, 0);

// ----------------------------------------------------------------------------- 
// Forward declarations
// -----------------------------------------------------------------------------
void setupNetwork();
void setupBacnet();
void reinitColdStartCb();
void setupSchedule();
bool restoreProperty(BACNET_OBJECT_TYPE objectType, uint32_t inst, BACnetSchedule::SchedulePersistentData *data);
void saveProperty(BACNET_OBJECT_TYPE objectType, uint32_t inst, const BACnetSchedule::SchedulePersistentData &data);

// ----------------------------------------------------------------------------- 
// Network initialization 
// -----------------------------------------------------------------------------
void setupNetwork()
{
    Ethernet.begin(deviceIp);
    Udp.begin(bacnetUdpPort);
    timeClient.begin();
    timeClient.update();
    const unsigned long epoch = timeClient.getEpochTime();
    set_time(epoch);
}

// ----------------------------------------------------------------------------- 
// BACnet initialization 
// -----------------------------------------------------------------------------

// Configure the BACnet device, callbacks and example objects.
void setupBacnet()
{
    BIP_Periph.begin();
    bacnet_init(&deviceInfos);
    setTimeCallback_set(set_time);

    // Configure BACnet device control passwords.
    handler_dcc_password_set(DCC_PASSWORD);
    Device_Reinitialize_Password_Set(REINIT_PASSWORD);

    // The actual reset mechanism is platform-specific.
    bacnet_reinitialize_callback_set(BACNET_REINIT_COLDSTART, reinitColdStartCb);

    // ------------------------------------------------------------------------- 
    // Example BACnet objects 
    // -------------------------------------------------------------------------

    createAnalogValue( AV_0, "Temperature", "Temperature in Celsius", UNITS_DEGREES_CELSIUS, 42.0f);
    createBinaryValue(BV_0, "BV_0", "Binary Value 0", BINARY_INACTIVE);
    createAnalogInput(AI_0, "AI_0", "Analog Input 0", UNITS_MILLIAMPERES);
    createBinaryInput(BI_0, "BI_0", "Binary Input 0", BINARY_ACTIVE);
    createAnalogOutput(AO_0, "AO_0", "Analog Output 0", UNITS_PERCENT, 50.0f);
    createBinaryOutput(BO_0, "BO_0", "Binary Output 0", BINARY_ACTIVE);

    // Multi-state objects use a list of null-terminated strings.
    static const char fanStateList[] = {"OFF\0" "LOW\0" "MEDIUM\0" "HIGH\0" "AUTO\0"};
    createMultiStateInput(MSI_FAN_SPEED, "FAN_SPEED", "Fan Speed", fanStateList, 1);

    static const char fanModeList[] = {"OFF\0" "ON\0" "AUTO\0"}; 
    createMultiStateOutput(MSO_FAN_MODE, "FAN_MODE", "Fan Mode", fanModeList, 1);

    Multistate_Output_Present_Value_Set(MSO_FAN_MODE, 1, BACNET_PRIORITY_NORMAL);

    static const char fanStatusList[] = {"OFF\0" "MANUAL\0" "AUTO\0" "ALARM\0"};
    createMultiStateValue(MSV_FAN_STATUS, "FAN_STATUS", "Fan Status", fanStatusList, 3);

    Serial.print("Temperature");
    Serial.println(Analog_Value_Present_Value(AV_0));
}


// ----------------------------------------------------------------------------- 
// Schedule example 
// ----------------------------------------------------------------------------- 
// Create a test weekly schedule. 
// 
// The schedule is only created when BACnetSchedule::init() is explicitly called. 
constexpr uint32_t SCHEDULE_INSTANCE = 0;
BACnetSchedule mainSchedule(SCHEDULE_INSTANCE);

void setupSchedule()
{
    // Initialize the schedule with its default value.
    BACNET_APPLICATION_DATA_VALUE value = {};
    value.tag = BACNET_APPLICATION_TAG_UNSIGNED_INT;
    value.type.Enumerated = 1; //DEFAULT VALUE

    if (!mainSchedule.init(value)) {
        Serial.println("Failed to initialize schedule");
        return;
    }

    BACNET_DATE start = {2024, 1, 1, 1}; // Jan 1, 2024 (Monday)
    BACNET_DATE end = {2099, 12, 31, 5};
    Schedule_Effective_Period_Set(mainSchedule.getInstance(), &start, &end);
    
    // Link the schedule to the object it controls.
    mainSchedule.object_Property_References_Add(OBJECT_MULTI_STATE_VALUE, MSV_FAN_STATUS);

    // Register application-provided persistent storage callbacks.
    mainSchedule.setSaveCallback(saveProperty);
    mainSchedule.setRestoreCallback(restoreProperty);

//#define SET_SCHEDULE  // Uncomment to manually configure the schedule
#ifdef SET_SCHEDULE
    Schedule_Name_Set(0, "My schedule");
    BACnetDailySchedule mondaySchedule(OBJECT_MULTI_STATE_VALUE);
    BACNET_TIME monday1 = { 10, 25, 0, 0 };
    mondaySchedule.add(monday1, 1);
    BACNET_TIME monday2 = { 11, 30, 0, 0 };
    mondaySchedule.add(monday2, 2);
    BACNET_TIME monday3 = { 12, 45, 0, 0 };
    mondaySchedule.add(monday3, 3);
    //direct add time
    mondaySchedule.add({ 13, 0, 0, 0 }, 4);
    mondaySchedule.apply(mainSchedule.getInstance(), BACNET_DAYS_OF_WEEK_MONDAY);

    BACnetDailySchedule thursdaySchedule(OBJECT_MULTI_STATE_VALUE);
    thursdaySchedule.add({ 22, 11, 0, 0 }, 1);
    thursdaySchedule.apply(mainSchedule.getInstance(), BACNET_DAYS_OF_WEEK_THURSDAY);

    BACnetDailySchedule sundaySchedule(OBJECT_MULTI_STATE_VALUE);
    BACNET_TIME sunday1 = { 9, 21, 0 ,0};
    sundaySchedule.add(sunday1, 2);
    sundaySchedule.apply(mainSchedule.getInstance(), BACNET_DAYS_OF_WEEK_SUNDAY);

    // Add exception schedule configuration here.
    BACNET_SPECIAL_EVENT_ENTRY exception_chrismas = {};
    exception_chrismas.periodTag = BACNET_SPECIAL_EVENT_PERIOD_CALENDAR_ENTRY;
    BACNET_DATE chrismas = {2026, 12, 25};
    exception_chrismas.period.calendarEntry.tag = BACNET_SPECIAL_EVENT_PERIOD_CALENDAR_ENTRY;
    exception_chrismas.period.calendarEntry.type.Date = chrismas;
    exception_chrismas.period.calendarEntry.next = nullptr;
    //exception_chrismas.timeValues =  ???
    exception_chrismas.priority = EXCEPTION_PRIORITY; //10
    BACNET_TIME_VALUE tvChrismas = {};
    tvChrismas.Time = {0, 0, 0, 0,}; //midnight
    tvChrismas.Value.tag = BACNET_APPLICATION_TAG_UNSIGNED_INT;//ok
    tvChrismas.Value.type.Unsigned_Int = 1;
    BACNET_DAILY_SCHEDULE_ENTRY dseChrismas = {tvChrismas, nullptr};
    exception_chrismas.timeValues = &dseChrismas;

    Schedule_Exception_Schedule_Add(mainSchedule.getInstance(), &exception_chrismas);

    mainSchedule.save(mainSchedule.getInstance());
    Serial.println("save done");
#endif //SET_SCHEDULE

    mainSchedule.restore();
    // Arm the alarm for the next scheduled event.
    mainSchedule.scheduleNextEvent();
}


// ----------------------------------------------------------------------------- 
// Arduino setup 
// -----------------------------------------------------------------------------
void setup() {
    Serial.begin(9600);
    analogReadResolution(16);

    pinMode(BTN_USER, INPUT_PULLUP);
    // Give the serial monitor time to connect before initialization messages.
    delay(4000);
    setupNetwork();
    setupBacnet();
    setupSchedule();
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
        
        // --------------------------------------------------------------------- 
        // COV test 
        // --------------------------------------------------------------------- 
        // Change the Analog Value periodically so clients subscribed to its 
        // COV can observe value changes.
        float val = Analog_Value_Present_Value(AV_0);
        val+= 1.5;

        Analog_Value_Present_Value_Set(AV_0, val, BACNET_PRIORITY_NORMAL);

        // Update the Analog Input from the Opta analog input.
        Analog_Input_Present_Value_Set(AI_0, analogRead(A0));
    }

    // Process BACnet network traffic and protocol timers.
    bacnet_Poll();

    // Update the Binary Input from the physical user button.
    Binary_Input_Present_Value_Set(BI_0, digitalRead(BTN_USER) == LOW ? BINARY_ACTIVE : BINARY_INACTIVE);
}


// ----------------------------------------------------------------------------- 
// Platform-specific BACnet reinitialization 
// ----------------------------------------------------------------------------- 
// Called by the BACnet stack when a cold-start reinitialization is requested. 
// The actual reset mechanism is platform-specific.
void reinitColdStartCb()
{
    Serial.println("Cold reinit!!!");
    //each board should have it own reinit method
    //STM32 (Opta, GIGA, H7, F7, etc.)
    NVIC_SystemReset();

}

// ----------------------------------------------------------------------------- 
// Schedule persistence 
// ----------------------------------------------------------------------------- 
/** * @brief Restore a schedule from Opta persistent storage. 
 *
 * BACnetSchedule calls this callback during begin() for each schedule 
 * instance. The callback is responsible for loading the serialized schedule 
 * data from the board-specific persistent storage. 
 * 
 * @param[in] inst Schedule instance number. 
 * @param[out] data Buffer to receive the saved schedule. 
 * 
 * @return true when valid schedule data was restored. 
 */
bool restoreProperty(BACNET_OBJECT_TYPE objectType, uint32_t inst, BACnetSchedule::SchedulePersistentData *data)
{
    if (!data) return false;
    
    char key[20];
    snprintf(key, sizeof(key), "/kv/object%u_%lu", objectType, (unsigned long)inst);

    size_t actual_size;
    int rc = kv_get(
        key,
        data,
        sizeof(*data),
        &actual_size);

    return (rc == MBED_SUCCESS && actual_size == sizeof(*data));
}


/**
 * @brief Save a schedule to Opta persistent storage. 
 * 
 * BACnetSchedule calls this callback whenever schedule data is modified. 
 * The callback is responsible for storing the complete SchedulePersistentData 
 * structure using the board's persistent storage API. 
 * 
 * @param[in] objectType BACNET_OBJECT_TYPE identifier
 * @param[in] inst Schedule instance number. 
 * @param[in] data Complete schedule data to store. 
 */
void saveProperty(BACNET_OBJECT_TYPE objectType, uint32_t inst, const BACnetSchedule::SchedulePersistentData &data)
{
    char key[20];
    snprintf(key, sizeof(key), "/kv/object%u_%lu", objectType, (unsigned long)inst);

    kv_set(key, &data, sizeof(data), 0);
}


