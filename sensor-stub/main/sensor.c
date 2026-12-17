#include "sensor.h"

#define STUB_MIN_DEGREES   17 /* reached while the fan runs */
#define STUB_MAX_DEGREES   26 /* reached while the fan is off */
#define STUB_START_DEGREES 21 /* so the first poll can go either way */

int16_t Sensor_temperature(bool fan_on)
{
    static int16_t degrees = STUB_START_DEGREES;

    if (fan_on)
    {
        if (degrees > STUB_MIN_DEGREES)
        {
            degrees--;
        }
    }
    else if (degrees < STUB_MAX_DEGREES)
    {
        degrees++;
    }
    return degrees;
}
