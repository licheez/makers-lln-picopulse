/**
 * @file ArduinoAdapter.h
 * @brief Declares the Arduino clock used by PicoPulse.
 */

#ifndef MAKERSLLN_PICOPULSE_ARDUINOADAPTER_H
#define MAKERSLLN_PICOPULSE_ARDUINOADAPTER_H

#include <stdint.h>

namespace makerslln
{
    namespace picopulse
    {
        namespace infrastructure
        {
            namespace arduino
            {
                /**
                 * @brief Reads the Arduino uptime counter.
                 * @return Elapsed milliseconds, wrapping at the 32-bit boundary.
                 */
                uint32_t millis();
            } // arduino
        } // infrastructure
    } // picopulse
} // makerslln

#endif // MAKERSLLN_PICOPULSE_ARDUINOADAPTER_H
