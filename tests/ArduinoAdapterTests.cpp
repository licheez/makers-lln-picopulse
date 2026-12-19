#include <gtest/gtest.h>

#include "infrastructure/ArduinoAdapter.h"
#include "support/FakeArduino.h"

namespace arduino = makerslln::picopulse::infrastructure::arduino;
namespace fakeArduino = makerslln::picopulse::fakeArduino;

TEST(ArduinoAdapterTests, ReadsTheCurrentClockAcrossRollover)
{
    fakeArduino::setMillis(1234);
    EXPECT_EQ(1234u, arduino::millis());

    fakeArduino::setMillis(UINT32_MAX);
    EXPECT_EQ(UINT32_MAX, arduino::millis());

    fakeArduino::setMillis(0);
    EXPECT_EQ(0u, arduino::millis());
}
