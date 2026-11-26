/**
 * @file BACnetSchedule.h
 * @brief Arduino wrapper for the bacnet-stack Schedule object.
 *
 * This class provides an Arduino-friendly API for configuring BACnet
 * Schedule objects while preserving compatibility with bacnet-stack.
 *
 * Features:
 *  - Weekly schedules
 *  - Automatic value application
 *  - BACnet write priority support
 *  - Persistent storage callbacks
 *  - Arduino TimeLib compatible API
 */


#ifndef SCHEDULE_H
#define SCHEDULE_H

#include <Arduino.h>

#include "bacnet/bacdef.h"
#include "bacnet/basic/object/schedule.h"
#include "dailySchedule.h"

#include "WeeklyAlarm.h"

// Schedule.h - completely independent of stack's MAX_SCHEDULES:
#ifndef BACNET_SCHEDULE_INSTANCES
#define BACNET_SCHEDULE_INSTANCES 1
#endif

#define SCHEDULE_NAME_SAVE_MAX_LEN 32
#define SCHEDULE_DESCRIPTION_SAVE_MAX_LEN 128
#define BACNET_SCHEDULE_SAVE_VERSION 1


class BACnetSchedule
{
public:
    explicit BACnetSchedule(uint8_t inst);
    ~BACnetSchedule();
    bool init(
        const BACNET_APPLICATION_DATA_VALUE &value,
        const BACNET_WRITE_PROPERTY_DATA *customData = nullptr);
    void object_Property_References_Add(const BACNET_OBJECT_TYPE objectType,
        const uint32_t objectInstance, BACNET_DEVICE_OBJECT_PROPERTY_REFERENCE *ref = nullptr);
    static BACNET_TIME toBACnetTime(const tmElements_t &t);   
    static BACNET_DATE toBACnetDate(const tmElements_t &t);
    static tmElements_t toTimeElements(const BACNET_DATE &date, const BACNET_TIME &time = {0, 0, 0, 0});
    /**
     * @brief Process pending schedule events.
     *
     * This function is called internally by the port timer implementation.
     * Users normally do not need to call this function directly.
     *
     * The handler dispatches pending WeeklyAlarm events and executes the
     * associated schedule callbacks.
     */
    static inline void handler(){ WeeklyAlarm::handler(); }
    void scheduleNextEvent();
    uint32_t getInstance() const;

    /**
     * @brief Persistent data representation of a BACnet Schedule object.
     *
     * This structure contains the schedule configuration required to restore
     * a Schedule object after a device restart.
     *
     * It is intended to be used by the user-provided save and restore callbacks.
     */
    struct SchedulePersistentData
    {
        uint16_t version = BACNET_SCHEDULE_SAVE_VERSION; 
        uint8_t reference_count = 0; //ok
        bool outOfService = false; //ok
        BACNET_PRIMITIVE_DATA_VALUE defaultValue = {}; //ok
        uint32_t instance = BACNET_MAX_INSTANCE +1; //ok
        char name[SCHEDULE_NAME_SAVE_MAX_LEN] = {}; //ok
        char description[SCHEDULE_DESCRIPTION_SAVE_MAX_LEN] = {}; //ok
        BACNET_DATE_RANGE effective_period = {}; //ok

        BACNET_TIME_VALUE weekly_schedule[BACNET_WEEKLY_SCHEDULE_SIZE][BACNET_SCHEDULE_DAILY_TIME_VALUES_MAX] {{}}; //ok
        uint8_t weeklyScheduleCount[BACNET_WEEKLY_SCHEDULE_SIZE] = {}; //ok
        uint8_t specialEventCount = 0; //ok
        BACNET_OBJECT_ID references[BACNET_SCHEDULE_OBJ_PROP_REF_SIZE] = {}; //ok
#if BACNET_EXCEPTION_SCHEDULE_SIZE
        struct {
            BACNET_SPECIAL_EVENT_PERIOD_TAG periodTag; //ok
            union {
                BACNET_CALENDAR_ENTRY calendarEntry = {}; //ok
                BACNET_OBJECT_ID calendarReference; //ok
            } period;
            BACNET_TIME_VALUE timeValues[BACNET_SCHEDULE_DAILY_TIME_VALUES_MAX] = {};
            uint8_t timeValueSize = 0; //ok
            uint8_t priority = 16; //ok
        }specialEvent[BACNET_EXCEPTION_SCHEDULE_SIZE];
#endif
        //checksum
    };
    friend struct SchedulePersistentData;

    static void setSaveCallback(void (*callback)(BACNET_OBJECT_TYPE objectType, uint32_t inst, const SchedulePersistentData &data));
    static void setRestoreCallback(bool (*callback)(BACNET_OBJECT_TYPE objectType, uint32_t inst, SchedulePersistentData *data));
    static void save(uint32_t instance);
    void restore();
private:
    static void (*saveCallback)(BACNET_OBJECT_TYPE objectType, uint32_t inst, const SchedulePersistentData &data);
    static bool (*restoreCallback)(BACNET_OBJECT_TYPE objectType, uint32_t inst, SchedulePersistentData *data);
    WeeklyAlarm alarm;
    uint8_t _instance; //Schedule_Object(instance)
    bool _subsystemInitialized = false;
    
    struct ScheduleCallback {
        BACnetSchedule *schedule = nullptr;
        void operator()();
    };
    friend struct BACnetSchedule::ScheduleCallback;

    uint32_t getNextEventTime(uint8_t dayToGo, uint32_t timeOfDay);
    void arm(uint32_t time);    
};


#ifdef __cplusplus
extern "C" {
#endif
    void Schedule_Save_Property_Callback_Set(void (*callback)(uint32_t instance));
#ifdef __cplusplus
}
#endif

#endif //SCHEDULE_H

