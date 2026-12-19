#include <PicoPulse.h>
#include <gtest/gtest.h>
#include <type_traits>

static_assert(!std::is_convertible<uint8_t, PicoPulse>::value, "PicoPulse construction must be explicit");

TEST(BuildSmokeTest, IncludesPublicHeader)
{
    PicoPulse red;
    PicoPulse green(5);
    PicoPulse blue(10, 15);
    red.reset();
    green.reset();
    blue.reset();
}
