#pragma once

#include "bacnet/dailyschedule.h"
#include "bacnet/basic/object/schedule.h"

class BACnetDailySchedule
{
public:
    BACnetDailySchedule(BACnetObjectType tag);
private:
    BACNET_DAILY_SCHEDULE_ENTRY _entries[BACNET_DAILY_SCHEDULE_TIME_VALUES_SIZE];
    size_t _entries_count = 0;
    BACNET_APPLICATION_TAG _valueType;

public:
    template<typename T>
    bool set(size_t index, BACNET_TIME time, T value)
    {
        if (index >= BACNET_DAILY_SCHEDULE_TIME_VALUES_SIZE) {
            return false;
        }
        
        BACnet_Primitive_Data_Value *pdv = &_entries[index].Time_Value.Value;
        switch (_valueType) {
            case BACNET_APPLICATION_TAG_BOOLEAN:
                pdv->tag = BACNET_APPLICATION_TAG_BOOLEAN;
                pdv->type.Boolean = value;
                break;
            case BACNET_APPLICATION_TAG_UNSIGNED_INT:
                pdv->tag = BACNET_APPLICATION_TAG_UNSIGNED_INT;
                pdv->type.Unsigned_Int = value;
                break;
#ifdef BACNET_USE_SIGNED
            case BACNET_APPLICATION_TAG_SIGNED_INT:
                pdv->tag = BACNET_APPLICATION_TAG_SIGNED_INT;
                pdv->type.Signed_Int = value;
                break;
#endif
            case BACNET_APPLICATION_TAG_REAL:
                pdv->tag = BACNET_APPLICATION_TAG_REAL;
                pdv->type.Real = value;
                break;
#ifdef BACNET_USE_DOUBLE
            case BACNET_APPLICATION_TAG_DOUBLE:
                pdv->tag = BACNET_APPLICATION_TAG_DOUBLE;
                pdv->type.Double = value;
                break;
#endif
            case BACNET_APPLICATION_TAG_ENUMERATED:
                pdv->tag = BACNET_APPLICATION_TAG_DOUBLE;
                pdv->type.Enumerated = value;
                break;
            default: return false;
        }
        
        _entries[index].Time_Value.Time = time;

        return true;       
    }

    template<typename T>
    bool add(BACNET_TIME time, T value)
    {
        bool setted = set(_entries_count, time, value);
        if (!setted) return false;

        BACNET_DAILY_SCHEDULE_ENTRY& entry = _entries[_entries_count];
        if (_entries_count != 0) {
            _entries[_entries_count -1].next = &entry;
        }
        _entries_count++;
        entry.next = nullptr;
        return true;
    };

    template<typename T>
    struct Value
    {
        static bool set(BACnet_Primitive_Data_Value *pdv, T value) {
            return false;
        }
    };

    const BACNET_DAILY_SCHEDULE_ENTRY *getEntries();

    bool apply(uint32_t instance, BACnetDaysOfWeek day);

    private:
    constexpr BACNET_APPLICATION_TAG tagFromObjectType(BACNET_OBJECT_TYPE obj_type) {
        switch (obj_type) {
            case OBJECT_ANALOG_INPUT:
            case OBJECT_ANALOG_OUTPUT:
            case OBJECT_ANALOG_VALUE:
                return BACNET_APPLICATION_TAG_REAL;

            // Binary objects use Enumerated (BACnetBinaryPV: INACTIVE=0, ACTIVE=1)
            case OBJECT_BINARY_INPUT:
            case OBJECT_BINARY_OUTPUT:
            case OBJECT_BINARY_VALUE:
                return BACNET_APPLICATION_TAG_ENUMERATED;

            // Multi-State objects use Unsigned Integer (1..Number_Of_States)
            case OBJECT_MULTI_STATE_INPUT:
            case OBJECT_MULTI_STATE_OUTPUT:
            case OBJECT_MULTI_STATE_VALUE:
            case OBJECT_POSITIVE_INTEGER_VALUE:
                return BACNET_APPLICATION_TAG_UNSIGNED_INT;

            case OBJECT_INTEGER_VALUE:
                return BACNET_APPLICATION_TAG_SIGNED_INT;

            default:
                return BACNET_APPLICATION_TAG_NULL;
        }
    }
};
