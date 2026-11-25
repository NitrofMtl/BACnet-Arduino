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
    /**
     * @brief Create a BACnet Schedule wrapper.
     *
     * @param inst BACnet Schedule instance number (0 to
     * BACNET_SCHEDULE_INSTANCES - 1).
     */
    explicit BACnetSchedule(uint8_t inst);

    ~BACnetSchedule();

    bool init(
        const BACNET_APPLICATION_DATA_VALUE &value,
        const BACNET_WRITE_PROPERTY_DATA *customData = nullptr);

    void object_Property_References_Add(const BACNET_OBJECT_TYPE objectType,
        const uint32_t objectInstance, BACNET_DEVICE_OBJECT_PROPERTY_REFERENCE *ref = nullptr);

    /**
     * @brief Restore this schedule from persistent storage.
     *
     * Invokes the registered restore callback. If valid schedule data is
     * returned, the schedule descriptor is restored.
     */
    //static void begin();

    /**
     * @brief Convert Arduino time elements to a BACnet time.
     *
     * @param t Arduino-style time elements.
     * @return Equivalent BACnet time.
     */
    static BACNET_TIME toBACnetTime(const tmElements_t &t);

    /**
     * @brief Convert Arduino time elements to a BACnet date.
     *
     * Converts the weekday convention (Sunday=1 ... Saturday=7)
     * to the BACnet convention (Monday=1 ... Sunday=7).
     *
     * @param t Arduino-style time elements.
     * @return Equivalent BACnet date.
     */
    static BACNET_DATE toBACnetDate(const tmElements_t &t);

    /**
     * @brief Convert a BACnet date and time to Arduino time elements.
     *
     * Converts the BACnet weekday convention to the Arduino convention.
     *
     * @param date BACnet date.
     * @param time BACnet time.
     * @return Arduino-compatible time elements.
     */
    static tmElements_t toTimeElements(const BACNET_DATE &date, const BACNET_TIME &time = {0, 0, 0, 0});

    /**
     * @brief Convert an Arduino weekday to a BACnet weekly schedule index.
     *
     * @param day Arduino weekday (Sunday=1 ... Saturday=7).
     * @return BACnet weekday index (Monday=1 ... Sunday=7).
     */
    //static uint8_t toBACnetScheduleDayIndex(timeDayOfWeek_t day);

    /**
     * @brief Set the schedule effective period.
     *
     * Outside this date range, the schedule uses its default value.
     *
     * @param startYear Start year.
     * @param startMonth Start month (1-12).
     * @param startDay Start day (1-31).
     * @param endYear End year.
     * @param endMonth End month (1-12).
     * @param endDay End day (1-31).
     */
    //void setEffectivePeriod(uint16_t startYear, uint8_t startMonth, uint8_t startDay,
    //                        uint16_t endYear, uint8_t endMonth, uint8_t endDay);
    


    /**
     * @brief Set the BACnet object referenced by this schedule.
     *
     * The scheduled Present_Value will be applied to the referenced object
     * when the schedule value changes.
     *
     * @param type BACnet object type to reference.
     * @param objectInstance BACnet object instance number.
     */
    //void set_Object_Property_Reference(BACnetObjectType type, uint32_t objectInstance);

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

    /**
     * @brief Get the BACnet Schedule object instance number.
     *
     * @return BACnet Schedule instance associated with this object.
     */
    uint32_t getInstance() const;
    /**
     * @brief Set the BACnet write priority used when applying scheduled values.
     *
     * Valid priorities are 1-16 as defined by the BACnet standard.
     *
     * @param priority BACnet write priority.
     * @return true on success.
     * @return false if the priority is invalid.
     */
    //bool setWritePriority(uint8_t priority);

    /**
     * @brief Get the BACnet priority used when applying scheduled values.
     *
     * The returned priority is used when the schedule writes its Present_Value
     * to referenced BACnet objects.
     *
     * @return BACnet write priority (1-16).
     */
    //uint8_t getWritePriority() const;
    
    void scheduleNextEvent();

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
static void debugPersistentData(const SchedulePersistentData &data);
    /**
     * @brief Register the callback used to save schedule data.
     *
     * The callback is called whenever a schedule configuration must be
     * persisted. The application is responsible for storing the provided
     * SchedulePersistentData using its preferred storage method.
     *
     * @param callback Function called with the schedule instance number and
     *                 persistent schedule data.
     *
     * @note The library does not perform storage directly. The application
     *       must provide the storage implementation.
     */
    static void setSaveCallback(void (*callback)(BACNET_OBJECT_TYPE objectType, uint32_t inst, const SchedulePersistentData &data));

    /**
     * @brief Register the callback used to restore schedule data.
     *
     * The callback is called during schedule initialization to retrieve
     * previously saved schedule configuration.
     *
     * The callback should fill the provided SchedulePersistentData structure
     * and return true when valid data is available.
     *
     * @param callback Function called with the schedule instance number and
     *                 destination data structure.
     *
     * @return The callback should return true if restoration succeeds,
     *         false if no valid stored data exists.
     *
     * @note The library does not perform storage directly. The application
     *       must provide the storage implementation.
     */
    static void setRestoreCallback(bool (*callback)(BACNET_OBJECT_TYPE objectType, uint32_t inst, SchedulePersistentData *data));
    static void save(uint32_t instance);
    void restore();
private:
    //static BACnetSchedule *BS_Instances[BACNET_SCHEDULE_INSTANCES];
    static void (*saveCallback)(BACNET_OBJECT_TYPE objectType, uint32_t inst, const SchedulePersistentData &data);
    static bool (*restoreCallback)(BACNET_OBJECT_TYPE objectType, uint32_t inst, SchedulePersistentData *data);
    WeeklyAlarm alarm;
    uint8_t _instance; //Schedule_Object(instance)
    bool _subsystemInitialized = false;
    
    
    //static BACnetSchedule *getBS_Instance(uint8_t inst);
    struct ScheduleCallback {
        BACnetSchedule *schedule = nullptr;
        void operator()();
    };
    friend struct BACnetSchedule::ScheduleCallback;
    
    //static void schedulePropertyWriteCallback(uint32_t instance);
    uint32_t getNextEventTime(uint8_t dayToGo, uint32_t timeOfDay);
    void arm(uint32_t time);
    
    
};


#ifdef __cplusplus
extern "C" {
#endif
    void Schedule_Save_Property_Callback_Set(void (*callback)(uint32_t instance));
    //void set_Schedule_Write_Callback( ///<<<<<<<<<<<<<<<<< may be removed
    //    void (*callback)(uint32_t PROP_INSTANCE_OF));
#ifdef __cplusplus
}
#endif


#endif //SCHEDULE_H

