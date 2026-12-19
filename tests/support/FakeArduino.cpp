#include "FakeArduino.h"
#include "Arduino.h"

namespace
{
    uint32_t currentTimeMs = 0; ///< Simulated Arduino uptime in milliseconds.
}

namespace makerslln
{
    namespace picopulse
    {
        namespace fakeArduino
        {
            void setMillis(const uint32_t timeMs)
            {
                currentTimeMs = timeMs;
            }
        } // fakeArduino
    } // picopulse
} // makerslln

unsigned long millis(void)
{
    return currentTimeMs;
}
