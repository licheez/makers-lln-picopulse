#include "FakeArduino.h"
#include "Arduino.h"

namespace
{
    uint32_t currentTimeMs = 0; ///< Simulated Arduino uptime in milliseconds.
    uint32_t clockReads = 0; ///< Number of simulated core clock reads since reset.
}

namespace makerslln
{
    namespace picopulse
    {
        namespace fakeArduino
        {
            void reset()
            {
                currentTimeMs = 0;
                clockReads = 0;
            }

            uint32_t millisReadCount()
            {
                return clockReads;
            }

            void setMillis(const uint32_t timeMs)
            {
                currentTimeMs = timeMs;
            }
        } // fakeArduino
    } // picopulse
} // makerslln

unsigned long millis(void)
{
    ++clockReads;
    return currentTimeMs;
}
