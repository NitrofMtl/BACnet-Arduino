#include "dailySchedule.h"

BACnetDailySchedule::BACnetDailySchedule(BACnetObjectType tag)
: _valueType(tagFromObjectType(tag))
{}


const BACNET_DAILY_SCHEDULE_ENTRY *BACnetDailySchedule::getEntries()
{
    return &_entries[0];
}


bool BACnetDailySchedule::apply(uint32_t instance, BACnetDaysOfWeek day)
{
    return Schedule_Weekly_Schedule_Set(instance, day, getEntries());
}

