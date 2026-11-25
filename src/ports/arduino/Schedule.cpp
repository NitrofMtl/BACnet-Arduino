#include "Schedule.h"
#include "bacnet/basic/object/device.h"
#include "bacnet/basic/object/mso.h"
#include "bacnet/basic/object/msv.h"
#include "bacnet/basic/object/av.h"
#include "bacnet/basic/object/bv.h"
#include "bacnet/basic/object/ai.h"
#include "bacnet/basic/object/bi.h"
#include "bacnet/basic/object/ao.h"
#include "bacnet/basic/object/bo.h"
#include "bacnet/basic/object/ms-input.h"

void BACnetSchedule::debugPersistentData(const SchedulePersistentData &data)
{
    Serial.println();
    Serial.println(F("========== SCHEDULE PERSISTENT DATA =========="));

    Serial.print(F("Version: "));
    Serial.println(data.version);

    Serial.print(F("Instance: "));
    Serial.println(data.instance);

    Serial.print(F("Name: "));
    Serial.println(data.name);

    Serial.print(F("Description: "));
    Serial.println(data.description);

    Serial.print(F("Out Of Service: "));
    Serial.println(data.outOfService);

    Serial.println(F("Write Every Scheduled Action: "));
    //Serial.println(data.writeEveryScheduledAction);

    Serial.println(F("--- Effective Period ---"));

    Serial.print(F("Start Date: "));
    Serial.print(data.effective_period.startdate.year);
    Serial.print('/');
    Serial.print(data.effective_period.startdate.month);
    Serial.print('/');
    Serial.println(data.effective_period.startdate.day);

    Serial.print(F("End Date: "));
    Serial.print(data.effective_period.enddate.year);
    Serial.print('/');
    Serial.print(data.effective_period.enddate.month);
    Serial.print('/');
    Serial.println(data.effective_period.enddate.day);

    Serial.println(F("--- Default Value ---"));

    Serial.print(F("Tag: "));
    Serial.println(data.defaultValue.tag);

    Serial.print(F("Value: "));
    //Serial.println(data.defaultValue.value);

    Serial.println(F("--- Weekly Schedule ---"));

    for (size_t day = 0; day < BACNET_WEEKLY_SCHEDULE_SIZE; day++) {
        Serial.print(F("Day "));
        Serial.print(day);
        Serial.print(F(" Count: "));
        Serial.println(data.weeklyScheduleCount[day]);

        for (size_t i = 0; i < data.weeklyScheduleCount[day]; i++) {
            Serial.print(F("  ["));
            Serial.print(i);
            Serial.print(F("] Time: "));

            Serial.print(data.weekly_schedule[day][i].Time.hour);
            Serial.print(':');
            Serial.print(data.weekly_schedule[day][i].Time.min);
            Serial.print(':');
            Serial.print(data.weekly_schedule[day][i].Time.sec);

            Serial.print(F(" Value Tag: "));
            Serial.print(data.weekly_schedule[day][i].Value.tag);

            Serial.print(F(" Value: "));
            //Serial.println(data.weekly_schedule[day][i].Value.value);
        }
    }

    Serial.println(F("--- Object Property References ---"));

    Serial.print(F("Reference Count: "));
    Serial.println(data.reference_count);

    for (size_t i = 0; i < data.reference_count; i++) {
        Serial.print(F("  ["));
        Serial.print(i);
        Serial.print(F("] Object Type: "));
        Serial.print(data.references[i].type);

        Serial.print(F(" Instance: "));
        Serial.println(data.references[i].instance);
    }

    Serial.println(F("--- Special Events ---"));

    Serial.print(F("Special Event Count: "));
    Serial.println(data.specialEventCount);

    for (size_t i = 0; i < data.specialEventCount; i++) {
        Serial.print(F("  Event ["));
        Serial.print(i);
        Serial.println(F("]"));

        Serial.print(F("    Period Tag: "));
        Serial.println(data.specialEvent[i].periodTag);

        Serial.print(F("    Priority: "));
        Serial.println(data.specialEvent[i].priority);

        Serial.print(F("    Time Value Count: "));
        Serial.println(data.specialEvent[i].timeValueSize);

        switch (data.specialEvent[i].periodTag) {
            case BACNET_SPECIAL_EVENT_PERIOD_CALENDAR_ENTRY:
                Serial.println(F("    Calendar Entry:"));
                break;

            case BACNET_SPECIAL_EVENT_PERIOD_CALENDAR_REFERENCE:
                Serial.print(F("    Calendar Reference Instance: "));
                Serial.println(data.specialEvent[i].period.calendarReference.instance);
                break;

            default:
                Serial.println(F("    Unknown Period Type"));
                break;
        }

        for (size_t j = 0; j < data.specialEvent[i].timeValueSize; j++) {
            Serial.print(F("    ["));
            Serial.print(j);
            Serial.print(F("] Time: "));

            Serial.print(data.specialEvent[i].timeValues[j].Time.hour);
            Serial.print(':');
            Serial.print(data.specialEvent[i].timeValues[j].Time.min);
            Serial.print(':');
            Serial.print(data.specialEvent[i].timeValues[j].Time.sec);

            Serial.print(F(" Value Tag: "));
            Serial.print(data.specialEvent[i].timeValues[j].Value.tag);

            Serial.print(F(" Value: "));
            //Serial.println(data.specialEvent[i].timeValues[j].Value.value);
        }
    }

    Serial.println(F("=========================================="));
    Serial.println();
}


constexpr uint32_t secPerDay = 24*60*60;

//BACnetSchedule* BACnetSchedule::BS_Instances[BACNET_SCHEDULE_INSTANCES] = {};
void (*BACnetSchedule::saveCallback)(BACNET_OBJECT_TYPE objectType, uint32_t inst, const SchedulePersistentData &data) = nullptr;
bool (*BACnetSchedule::restoreCallback)(BACNET_OBJECT_TYPE objectType, uint32_t inst, SchedulePersistentData *data) = nullptr;


BACnetSchedule::BACnetSchedule(uint8_t inst) : alarm(), _instance(inst)
{
    ScheduleCallback sc;
    sc.schedule = this;
    alarm.add(sc);
}


BACnetSchedule::~BACnetSchedule()
{
    alarm.remove();
}


bool BACnetSchedule::init(
        const BACNET_APPLICATION_DATA_VALUE &value,
        const BACNET_WRITE_PROPERTY_DATA *customData)
{
    if (!_subsystemInitialized) {
        Schedule_Init(); //must be call only once for all instance...
        Schedule_Save_Property_Callback_Set(BACnetSchedule::save);
        _subsystemInitialized = true;
    }

    uint32_t instance = Schedule_Create(_instance);

    if (instance == BACNET_MAX_INSTANCE) {
        // Creation failed
        return false;
    }

    BACNET_WRITE_PROPERTY_DATA wp_data = {};
    if (customData) wp_data = *customData;
    else {
        wp_data.object_property = PROP_SCHEDULE_DEFAULT;
        wp_data.array_index = BACNET_ARRAY_ALL;
    }

    wp_data.object_instance = _instance;
    int len = bacapp_encode_application_data(wp_data.application_data, &value);
    wp_data.application_data_len = len;

    if (wp_data.application_data_len > 0) {
        return Schedule_Write_Property(&wp_data);
    }
    return false;
}


void BACnetSchedule::object_Property_References_Add(const BACNET_OBJECT_TYPE objectType,
        const uint32_t objectInstance, BACNET_DEVICE_OBJECT_PROPERTY_REFERENCE *ref)
{
    if (ref) {
        Schedule_List_Of_Object_Property_References_Add(_instance, ref);
        return;
    }
    BACNET_DEVICE_OBJECT_PROPERTY_REFERENCE ref1 {};
    ref1.arrayIndex = BACNET_ARRAY_ALL;
    ref1.objectIdentifier.type = objectType;
    ref1.objectIdentifier.instance = objectInstance;
    ref1.propertyIdentifier = PROP_PRESENT_VALUE;
    ref1.deviceIdentifier.type = OBJECT_DEVICE;
    ref1.deviceIdentifier.instance = Device_Object_Instance_Number();
    Schedule_List_Of_Object_Property_References_Add(_instance, &ref1);
}

/*
void BACnetSchedule::begin()
{
    for (uint8_t i = 0; i < BACNET_SCHEDULE_INSTANCES; ++i) {
        if (BS_Instances[i]) {
            BS_Instances[i]->restore();
            recalculate_PV(i);
            BS_Instances[i]->applyPresentValue(Schedule_Object(i));
            BS_Instances[i]->scheduleNextEvent();
            BS_Instances[i]->arm();
        }
    }
}


void ::BACnetSchedule::setEffectivePeriod(uint16_t startYear, uint8_t startMonth, uint8_t startDay,
                            uint16_t endYear, uint8_t endMonth, uint8_t endDay)
{

}
*/



BACNET_TIME BACnetSchedule::toBACnetTime(const tmElements_t &t)
{
    BACNET_TIME bacnetTime;
    bacnetTime.hour = t.Hour;
    bacnetTime.min = t.Minute;
    bacnetTime.sec = t.Second;
    bacnetTime.hundredths = 0;
    return bacnetTime;
}


BACNET_DATE BACnetSchedule::toBACnetDate(const tmElements_t &t)
{
    BACNET_DATE bacnetDate;
    bacnetDate.year = t.Year + 1970; // bacnet-stack year = real year
    bacnetDate.month = t.Month;
    bacnetDate.day = t.Day;
    if (t.Wday == dowInvalid) bacnetDate.wday = 0; // unspecified
    else if (t.Wday == dowSunday) bacnetDate.wday = 7;
    else bacnetDate.wday = t.Wday - 1;
    return bacnetDate;
}


tmElements_t BACnetSchedule::toTimeElements(const BACNET_DATE &date, const BACNET_TIME &time)
{
    tmElements_t t;
    t.Year = date.year - 1970; // Convert from bacnet-stack real year representation
    t.Month = date.month;
    t.Day = date.day;
    if (date.wday == 0) t.Wday = dowInvalid;
    else if (date.wday == 7) t.Wday = dowSunday;
    else t.Wday = date.wday + 1;
    t.Hour = time.hour;
    t.Minute = time.min;
    t.Second = time.sec;
    return t;
}


void BACnetSchedule::ScheduleCallback::operator()()
{
    TimeElements t = {};
    breakTime(now(), t);
    BACNET_DATE BACdate = toBACnetDate(t);
    BACNET_TIME BACtime = toBACnetTime(t);

    Schedule_Calendar_Present_Value_Update(schedule->_instance, &BACdate, &BACtime);

    schedule->scheduleNextEvent();
}


uint32_t BACnetSchedule::getInstance() const
{ 
    return _instance;
}

/*
BACnetSchedule* BACnetSchedule::getBS_Instance(uint8_t inst)
{
    if (inst >= BACNET_SCHEDULE_INSTANCES) return nullptr;
    return BS_Instances[inst];
}
*/

void BACnetSchedule::scheduleNextEvent()
{
    uint32_t tNow = now();
    tmElements_t now = {};
    breakTime(tNow, now);
    uint32_t nowClockSec = now.Hour * 3600 + now.Minute * 60 + now.Second;
//check schedules for today
    uint8_t BACWday = (now.Wday + 7 - 2) % 7; // Convert to BACnet weekday (0=Monday ... 6=Sunday)

    size_t todayNextScheduleIndex = BACNET_DAILY_SCHEDULE_TIME_VALUES_SIZE; //if index > scheduleSize --> no schedule found
    uint32_t todayScheduleClockSec = 25*3600; //set to 25 hours to be sure that no schedule is found
    
    BACNET_DAILY_SCHEDULE_ENTRY entries[BACNET_DAILY_SCHEDULE_TIME_VALUES_SIZE];
    size_t entries_count = 0;
    Schedule_Weekly_Schedule(_instance, BACWday, entries, BACNET_DAILY_SCHEDULE_TIME_VALUES_SIZE, &entries_count);

    if (entries_count != 0) {

        for (size_t i = 0; i < entries_count; i++) {
            BACNET_TIME time = entries[i].Time_Value.Time;
            uint32_t entriesClockSec = time.hour * 3600 + time.min * 60 + time.sec;
            if (entriesClockSec < todayScheduleClockSec &&
                entriesClockSec > nowClockSec) {
                todayScheduleClockSec = entriesClockSec;
                todayNextScheduleIndex = i;
            }
        }
        if (todayNextScheduleIndex < BACNET_DAILY_SCHEDULE_TIME_VALUES_SIZE) {
            //set the weeklyAlarm timer
            time_t nextTime = getNextEventTime(0, todayScheduleClockSec);
            Serial.println("arm for today");
            arm(nextTime);
            return;
        }

        //redo the today scan to fing a schedule that this time already pass 
        //but will be set if non in next 6 days is found
        for (size_t i = 0; i < entries_count; i++) {
            BACNET_TIME time = entries[i].Time_Value.Time;
            uint32_t entriesClockSec = time.hour * 3600 + time.min * 60 + time.sec;
            if (entriesClockSec < todayScheduleClockSec) {
                todayScheduleClockSec = entriesClockSec;
                todayNextScheduleIndex = i;
            }
        }
    }
//check schedules for next 6 next days
    for (uint8_t i = 0; i < 6; i++) {
        uint8_t BACNextWday = (BACWday + 1 + i) % 7; 

        BACNET_DAILY_SCHEDULE_ENTRY entries[BACNET_DAILY_SCHEDULE_TIME_VALUES_SIZE];
        size_t entries_count = 0;
        Schedule_Weekly_Schedule(_instance, BACNextWday, entries, BACNET_DAILY_SCHEDULE_TIME_VALUES_SIZE, &entries_count);
        if(entries_count == 0) continue;


        size_t nextScheduleIndex = entries_count; //if index >= scheduleSize --> no schedule found
        uint32_t scheduleClockSec = 25*3600; //set to 25 hours to be sure that no schedule is found

        for (size_t j = 0; j < entries_count; j++) {
            const BACNET_TIME time = entries[j].Time_Value.Time;
            uint32_t entriesClockSec = time.hour * 3600 + time.min * 60 + time.sec;
            if (entriesClockSec < scheduleClockSec) {
                    nextScheduleIndex = j;
                    scheduleClockSec = entriesClockSec;
            }
        }
        if (nextScheduleIndex < entries_count) { //means a schedule found
            //set the weeklyAlarm timer
            time_t nextTime = getNextEventTime(i + 1, scheduleClockSec);
            Serial.print("arm for: ");
            Serial.println();
            arm(nextTime);
            return;
        }  
    }
//no schedule found yet, check schedules for the 7th day, before time == nowClock
    if (todayNextScheduleIndex < BACNET_DAILY_SCHEDULE_TIME_VALUES_SIZE) { //if index > scheduleSize --> no schedule found
        //set the weeklyAlarm timer
        time_t nextTime = getNextEventTime(7, todayScheduleClockSec);
        Serial.println("arm for today next week");
        arm(nextTime);
        return;
    }
}


uint32_t BACnetSchedule::getNextEventTime(uint8_t dayToGo, uint32_t timeOfDay)
{
    TimeElements t = {};
    breakTime(now(), t);

    t.Hour = 0;
    t.Minute = 0;
    t.Second = 0;

    t.Day += dayToGo; //mouth overflow is only calculated
    return makeTime(t) + timeOfDay;
}


void BACnetSchedule::arm(uint32_t time)
{
    alarm.prettyPrintTime(time, Serial);
    alarm.alarmOff();
    alarm.setSingleAlarm(time);
    alarm.alarmOneshot();
}


static BACNET_PRIMITIVE_DATA_VALUE toPrimitiveDataValue(BACNET_APPLICATION_DATA_VALUE *data, size_t dataLen)
{
    if (dataLen ==0) return BACNET_PRIMITIVE_DATA_VALUE{};
    BACNET_PRIMITIVE_DATA_VALUE value = {};
    value.tag = data->tag;

    switch (data->tag) {
        case BACNET_APPLICATION_TAG_BOOLEAN:
        value.type.Boolean = data->type.Boolean; 
        break;
        case BACNET_APPLICATION_TAG_UNSIGNED_INT:
        value.type.Unsigned_Int = data->type.Unsigned_Int; 
        break;
#if BACNET_USE_SIGNED
        case BACNET_APPLICATION_TAG_SIGNED_INT:
        value.type.Signed_Int = data->type.Signed_Int; 
        break;
#endif
        case BACNET_APPLICATION_TAG_REAL:
        value.type.Real = data->type.Real; 
        break;
#if BACNET_USE_DOUBLE
        case BACNET_APPLICATION_TAG_DOUBLE:
        value.type.Double = data->type.Double; 
        break;
#endif
        case BACNET_APPLICATION_TAG_ENUMERATED:
        value.type.Enumerated = data->type.Enumerated; 
        break;
        default: return BACNET_PRIMITIVE_DATA_VALUE {};
    }
    
    return value;
}


void BACnetSchedule::save(uint32_t instance)
{
#if BACNET_EXCEPTION_SCHEDULE_SIZE
    if (!saveCallback) return;
    
    //if (scheduleSize == 0) return;
    SchedulePersistentData data;
    data.instance = instance;
    const char *name = Schedule_Name_ASCII(instance);
    if (name) strcpy(data.name, Schedule_Name_ASCII(instance));
    strcpy(data.description, Schedule_Description(instance));
    Schedule_Effective_Period(instance, &data.effective_period.startdate, &data.effective_period.enddate);
    data.outOfService = Schedule_Out_Of_Service(instance);
    
    BACNET_READ_PROPERTY_DATA propertyData = {};
    propertyData.object_instance = instance;
    propertyData.object_property = PROP_SCHEDULE_DEFAULT;
    size_t propertyLen = Schedule_Read_Property(&propertyData);

    if (propertyLen > 0) {
        BACNET_APPLICATION_DATA_VALUE appValue = {};
        size_t decodeLen = bacapp_decode_application_data(
            propertyData.application_data, propertyData.application_data_len, &appValue
        );
        data.defaultValue = toPrimitiveDataValue(&appValue, decodeLen);
    }

    for (uint8_t day = 0; day < BACNET_WEEKLY_SCHEDULE_SIZE; day++) {
        size_t tvCount = Schedule_Weekly_Schedule_Time_Value_Count(instance, day);
        if (tvCount > BACNET_SCHEDULE_DAILY_TIME_VALUES_MAX) {
            tvCount = BACNET_SCHEDULE_DAILY_TIME_VALUES_MAX;
        }
        data.weeklyScheduleCount[day] = tvCount;
        if (tvCount == 0) continue;
        for (uint8_t i = 0; i < tvCount; i++) {
            Schedule_Weekly_Schedule_Time_Value(instance, day, i, &data.weekly_schedule[day][i]);
        }
    }

    size_t orCount = Schedule_List_Of_Object_Property_References_Count(instance);
    if ( orCount > BACNET_SCHEDULE_OBJ_PROP_REF_SIZE) orCount = BACNET_SCHEDULE_OBJ_PROP_REF_SIZE;
    data.reference_count = orCount;
    for (uint8_t i = 0; i < orCount; i++) {
        BACNET_DEVICE_OBJECT_PROPERTY_REFERENCE objRef = {};
        Schedule_List_Of_Object_Property_References(instance, i, &objRef);
        data.references[i] = objRef.objectIdentifier;
    }

    size_t excCount = Schedule_Exception_Schedule_Count(instance);
    if (excCount > BACNET_EXCEPTION_SCHEDULE_SIZE)
        excCount = BACNET_EXCEPTION_SCHEDULE_SIZE;

    data.specialEventCount = excCount;

    for (size_t i = 0; i < excCount; i++) {
        BACNET_SPECIAL_EVENT_ENTRY value = {};
        BACNET_DAILY_SCHEDULE_ENTRY entries[BACNET_SCHEDULE_DAILY_TIME_VALUES_MAX] = {};
        size_t entryCount = 0;

        if (!Schedule_Exception_Schedule(
                instance, i, &value, entries, BACNET_SCHEDULE_DAILY_TIME_VALUES_MAX, &entryCount)
        ) continue;

        data.specialEvent[i].periodTag = value.periodTag;

        switch (value.periodTag) {
        case BACNET_SPECIAL_EVENT_PERIOD_CALENDAR_ENTRY:
            data.specialEvent[i].period.calendarEntry = value.period.calendarEntry;
            break;

        case BACNET_SPECIAL_EVENT_PERIOD_CALENDAR_REFERENCE:
            data.specialEvent[i].period.calendarReference = value.period.calendarReference;
            break;

        default:
            break;
        }

        size_t count = entryCount;
        if (count > BACNET_SCHEDULE_DAILY_TIME_VALUES_MAX)
            count = BACNET_SCHEDULE_DAILY_TIME_VALUES_MAX;

        data.specialEvent[i].priority = value.priority;
        data.specialEvent[i].timeValueSize = count;

        for (size_t j = 0; j < count; j++) {
            data.specialEvent[i].timeValues[j] = entries[j].Time_Value;
        }
    }
    Serial.println("SAVE checkup");
    debugPersistentData(data);
    saveCallback(OBJECT_SCHEDULE, instance, data);
    Serial.println();
    Serial.println();
    Serial.println();
#endif
}


void BACnetSchedule::restore()
{
    if (!restoreCallback) return;
    SchedulePersistentData data = {};
    
    if (!restoreCallback(OBJECT_SCHEDULE, _instance, &data)) return;
    debugPersistentData(data);
    if(BACNET_SCHEDULE_SAVE_VERSION != data.version) return;
    if(data.instance != _instance) return;

    if (data.name[0] != '\0') Schedule_Name_Set(_instance, data.name);
    Schedule_Description_Set(_instance, data.description);
    Schedule_Out_Of_Service_Set(_instance, data.outOfService);
    Schedule_Effective_Period_Set(_instance, &data.effective_period.startdate, &data.effective_period.enddate);

    size_t refCount = data.reference_count;
    if (refCount > BACNET_SCHEDULE_OBJ_PROP_REF_SIZE) refCount = BACNET_SCHEDULE_OBJ_PROP_REF_SIZE;
    for (size_t i = 0; i < refCount; i++) {
        object_Property_References_Add(data.references[i].type, data.references[i].instance);
    }

    for (size_t day = 0; day < BACNET_WEEKLY_SCHEDULE_SIZE; day++) {
        BACNET_DAILY_SCHEDULE_ENTRY entries[BACNET_SCHEDULE_DAILY_TIME_VALUES_MAX] = {};
        size_t tvCount = data.weeklyScheduleCount[day];
        if (tvCount > BACNET_SCHEDULE_DAILY_TIME_VALUES_MAX) tvCount = BACNET_SCHEDULE_DAILY_TIME_VALUES_MAX;
        for (size_t count = 0; count < tvCount; count++) {
            entries[count].Time_Value.Time = data.weekly_schedule[day][count].Time;
            entries[count].Time_Value.Value = data.weekly_schedule[day][count].Value;
            if (count > 0) entries[count-1].next = &entries[count];
        }
        if (tvCount > 0) Schedule_Weekly_Schedule_Set(_instance, day, entries);
    }

    size_t specialEventCount = data.specialEventCount;
    if (specialEventCount > BACNET_EXCEPTION_SCHEDULE_SIZE) specialEventCount = BACNET_EXCEPTION_SCHEDULE_SIZE;
    for (size_t specialEvent = 0; specialEvent < specialEventCount; specialEvent++) {
        BACNET_SPECIAL_EVENT_ENTRY excep = {};
        excep.periodTag = data.specialEvent[specialEvent].periodTag;
        switch (excep.periodTag) {
            case BACNET_SPECIAL_EVENT_PERIOD_CALENDAR_ENTRY:
                excep.period.calendarEntry = data.specialEvent[specialEvent].period.calendarEntry;
            break;
            case BACNET_SPECIAL_EVENT_PERIOD_CALENDAR_REFERENCE:
                excep.period.calendarReference = data.specialEvent[specialEvent].period.calendarReference;
            break;
            default:
            break;
        }
        excep.priority = data.specialEvent[specialEvent].priority;
        BACNET_DAILY_SCHEDULE_ENTRY tvEntries[BACNET_SCHEDULE_DAILY_TIME_VALUES_MAX] = {};
        size_t specialEventTvSize = data.specialEvent[specialEvent].timeValueSize;
        if (specialEventTvSize > BACNET_SCHEDULE_DAILY_TIME_VALUES_MAX) {
            specialEventTvSize = BACNET_SCHEDULE_DAILY_TIME_VALUES_MAX;
        }
        for (size_t tvExcCount = 0; tvExcCount < specialEventTvSize; tvExcCount++) {
            tvEntries[tvExcCount].Time_Value = data.specialEvent[specialEvent].timeValues[tvExcCount];
            if (tvExcCount > 0) tvEntries[tvExcCount-1].next = &tvEntries[tvExcCount];
        }
        excep.timeValues = tvEntries;
        Schedule_Exception_Schedule_Add(_instance, &excep);
    }
}


void BACnetSchedule::setSaveCallback(void (*callback)(BACNET_OBJECT_TYPE objectType, uint32_t inst, const SchedulePersistentData &data))
{
    saveCallback = callback;
}


void BACnetSchedule::setRestoreCallback(bool (*callback)(BACNET_OBJECT_TYPE objectType, uint32_t inst, SchedulePersistentData *data))
{
    restoreCallback = callback;
}
