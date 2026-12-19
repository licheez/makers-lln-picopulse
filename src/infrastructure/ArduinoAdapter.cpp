/**
 * @file ArduinoAdapter.cpp
 * @brief Reads the clock from the Arduino core.
 */

#include "ArduinoAdapter.h"
#include <Arduino.h>

namespace makerslln
{
    namespace picopulse
    {
        namespace infrastructure
        {
            namespace arduino
            {
                uint32_t millis()
                {
                    return static_cast<uint32_t>(::millis());
                }
            } // arduino
        } // infrastructure
    } // picopulse
} // makerslln
