/**
 * @file BuildSmokeTest.ino
 * @brief Checks compilation and linkage against the real Arduino core.
 */

#include "src/PicoPulse.h"
#include "src/infrastructure/ArduinoAdapter.h"

/** @brief Links the clock adapter with the Arduino core. */
void setup()
{
    makerslln::picopulse::infrastructure::arduino::millis();
}

/** @brief Leaves the validation sketch idle. */
void loop()
{
}
