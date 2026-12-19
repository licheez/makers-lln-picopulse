/**
 * @file FakeArduino.h
 * @brief Controls the simulated clock in native tests.
 */

#ifndef MAKERSLLN_PICOPULSE_TESTS_SUPPORT_FAKEARDUINO_H
#define MAKERSLLN_PICOPULSE_TESTS_SUPPORT_FAKEARDUINO_H

#include <stdint.h>

namespace makerslln
{
    namespace picopulse
    {
        namespace fakeArduino
        {
            /** @brief Clears the simulated uptime and clock read count. */
            void reset();

            /**
             * @brief Reports calls to the simulated Arduino clock.
             * @return Number of millis() reads since the last reset.
             */
            uint32_t millisReadCount();

            /**
             * @brief Sets the simulated Arduino uptime.
             * @param timeMs Clock value in milliseconds.
             */
            void setMillis(uint32_t timeMs);
        } // fakeArduino
    } // picopulse
} // makerslln

#endif // MAKERSLLN_PICOPULSE_TESTS_SUPPORT_FAKEARDUINO_H
