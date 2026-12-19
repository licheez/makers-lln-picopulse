/**
 * @file PicoPulseTests.cpp
 * @brief Verifies envelope behavior through the public API with a simulated clock.
 */

#include <PicoPulse.h>
#include <gtest/gtest.h>

#include "support/FakeArduino.h"

namespace
{
    namespace fakeArduino = makerslln::picopulse::fakeArduino;
    using fakeArduino::setMillis;

    /** @brief Starts each scenario at time zero with no clock reads. */
    class PicoPulseTests : public ::testing::Test
    {
    protected:
        /** @brief Resets only the simulated Arduino core. */
        void SetUp() override
        {
            fakeArduino::reset();
        }
    };
}

TEST_F(PicoPulseTests, HalvesExactlyAtEachDefaultDeadline)
{
    PicoPulse pulse;
    ASSERT_EQ(255, pulse.sync(255));

    /** @brief Expected transition at an absolute time since the attack. */
    struct Transition
    {
        uint32_t timeMs; ///< Scheduled time in milliseconds.
        uint8_t before;  ///< Level one millisecond before the deadline.
        uint8_t after;   ///< Level at and one millisecond after the deadline.
    };

    const Transition transitions[] = {
        {7, 255, 127}, {21, 127, 63}, {42, 63, 31}, {77, 31, 15},
        {133, 15, 7}, {224, 7, 3}, {371, 3, 1}, {609, 1, 0}
    };

    for (const auto& step : transitions)
    {
        SCOPED_TRACE(step.timeMs);
        setMillis(step.timeMs - 1);
        EXPECT_EQ(step.before, pulse.sync());
        setMillis(step.timeMs);
        EXPECT_EQ(step.after, pulse.sync());
        setMillis(step.timeMs + 1);
        EXPECT_EQ(step.after, pulse.sync());
    }
}

TEST_F(PicoPulseTests, ExplicitFiveMillisecondUnitPreservesTheOriginalTiming)
{
    PicoPulse pulse(5);
    ASSERT_EQ(255, pulse.sync(255));
    setMillis(4);
    EXPECT_EQ(255, pulse.sync());
    setMillis(5);
    EXPECT_EQ(127, pulse.sync());
    setMillis(434);
    EXPECT_EQ(1, pulse.sync());
    setMillis(435);
    EXPECT_EQ(0, pulse.sync());
}

TEST_F(PicoPulseTests, AppliesDefaultToleranceToFirstSampleAndAfterReset)
{
    const uint8_t samples[] = {0, 5, 10, 11};
    for (const uint8_t sample : samples)
    {
        SCOPED_TRACE(static_cast<int>(sample));
        PicoPulse pulse;
        const uint8_t expected = sample == 11 ? 11 : 0;
        EXPECT_EQ(expected, pulse.sync(sample));
        EXPECT_EQ(255, pulse.sync(255));
        pulse.reset();
        EXPECT_EQ(expected, pulse.sync(sample));
    }
}

TEST_F(PicoPulseTests, AccumulatesSmallRisesAgainstTheLastReference)
{
    PicoPulse pulse;
    EXPECT_EQ(100, pulse.sync(100));
    EXPECT_EQ(100, pulse.sync(106));
    EXPECT_EQ(112, pulse.sync(112));
    EXPECT_EQ(112, pulse.sync(118));
    EXPECT_EQ(124, pulse.sync(124));
}

TEST_F(PicoPulseTests, FallingInputLowersTheReferenceAndAllowsANewAttack)
{
    PicoPulse pulse;
    EXPECT_EQ(200, pulse.sync(200));
    setMillis(1);
    EXPECT_EQ(200, pulse.sync(80));
    setMillis(7);
    EXPECT_EQ(150, pulse.sync(150));
    setMillis(13);
    EXPECT_EQ(150, pulse.sync());
    setMillis(14);
    EXPECT_EQ(75, pulse.sync());
}

TEST_F(PicoPulseTests, MaskedRiseUpdatesTheReferenceWithoutPostponingDecay)
{
    PicoPulse pulse;
    EXPECT_EQ(255, pulse.sync(255));
    setMillis(1);
    EXPECT_EQ(255, pulse.sync(20));
    setMillis(8);
    EXPECT_EQ(127, pulse.sync(60));
    setMillis(21);
    EXPECT_EQ(63, pulse.sync());
    setMillis(22);
    EXPECT_EQ(63, pulse.sync(65));
    setMillis(23);
    EXPECT_EQ(71, pulse.sync(71));
}

TEST_F(PicoPulseTests, RiseEqualToTheOutputPreservesTheNextDeadline)
{
    PicoPulse pulse;
    EXPECT_EQ(255, pulse.sync(255));
    setMillis(1);
    EXPECT_EQ(255, pulse.sync(0));
    setMillis(8);
    EXPECT_EQ(127, pulse.sync(127));
    setMillis(21);
    EXPECT_EQ(63, pulse.sync());
    EXPECT_EQ(63, pulse.sync(127));
}

TEST_F(PicoPulseTests, LateUpdatesKeepTheOriginalDeadlines)
{
    PicoPulse pulse;
    EXPECT_EQ(255, pulse.sync(255));
    setMillis(44);
    EXPECT_EQ(31, pulse.sync());
    setMillis(76);
    EXPECT_EQ(31, pulse.sync());
    setMillis(77);
    EXPECT_EQ(15, pulse.sync());
}

TEST_F(PicoPulseTests, CatchesUpAllEightHalvingsInOneCall)
{
    PicoPulse pulse;
    EXPECT_EQ(255, pulse.sync(255));
    setMillis(609);
    EXPECT_EQ(0, pulse.sync());
    EXPECT_EQ(0, pulse.sync(255));
}

TEST_F(PicoPulseTests, AppliesAllDueDecayBeforeComparingTheNewSample)
{
    PicoPulse pulse;
    EXPECT_EQ(255, pulse.sync(255));
    setMillis(1);
    EXPECT_EQ(255, pulse.sync(0));
    setMillis(44);
    EXPECT_EQ(60, pulse.sync(60));
    setMillis(50);
    EXPECT_EQ(60, pulse.sync());
    setMillis(51);
    EXPECT_EQ(30, pulse.sync());
}

TEST_F(PicoPulseTests, PreservesTheReferenceAfterExtinctionUntilInputFalls)
{
    PicoPulse pulse;
    EXPECT_EQ(200, pulse.sync(200));
    setMillis(609);
    EXPECT_EQ(0, pulse.sync(200));
    setMillis(700);
    EXPECT_EQ(0, pulse.sync(200));
    setMillis(701);
    EXPECT_EQ(0, pulse.sync(100));
    setMillis(702);
    EXPECT_EQ(150, pulse.sync(150));
}

TEST_F(PicoPulseTests, DistinguishesMissingSamplesFromMeasuredSilence)
{
    PicoPulse pulse;
    EXPECT_EQ(200, pulse.sync(200));
    setMillis(7);
    EXPECT_EQ(100, pulse.sync());
    setMillis(8);
    EXPECT_EQ(100, pulse.sync(200));
    setMillis(9);
    EXPECT_EQ(100, pulse.sync(0));
    setMillis(10);
    EXPECT_EQ(200, pulse.sync(200));
}

TEST_F(PicoPulseTests, RepeatedSilenceAllowsDecayToFinishAndRearm)
{
    PicoPulse pulse;
    EXPECT_EQ(255, pulse.sync(255));
    setMillis(1);
    EXPECT_EQ(255, pulse.sync(0));
    setMillis(21);
    EXPECT_EQ(63, pulse.sync(0));
    setMillis(608);
    EXPECT_EQ(1, pulse.sync(0));
    setMillis(609);
    EXPECT_EQ(0, pulse.sync(0));
    EXPECT_EQ(255, pulse.sync(255));
}

TEST_F(PicoPulseTests, ZeroAndOneMillisecondUnitsShareTheShortestCurve)
{
    PicoPulse zero(0);
    PicoPulse one(1);
    for (PicoPulse* pulse : {&zero, &one})
    {
        setMillis(0);
        EXPECT_EQ(0, pulse->sync(10));
        EXPECT_EQ(255, pulse->sync(255));
        EXPECT_EQ(255, pulse->sync());
        setMillis(1);
        EXPECT_EQ(127, pulse->sync());
        setMillis(86);
        EXPECT_EQ(1, pulse->sync());
        setMillis(87);
        EXPECT_EQ(0, pulse->sync());
    }
}

TEST_F(PicoPulseTests, MaximumUnitPreservesTheLongestInterval)
{
    PicoPulse pulse(255);
    EXPECT_EQ(255, pulse.sync(255));
    setMillis(254);
    EXPECT_EQ(255, pulse.sync());
    setMillis(255);
    EXPECT_EQ(127, pulse.sync());
    setMillis(13514);
    EXPECT_EQ(3, pulse.sync());
    setMillis(13515);
    EXPECT_EQ(1, pulse.sync());
    setMillis(22184);
    EXPECT_EQ(1, pulse.sync());
    setMillis(22185);
    EXPECT_EQ(0, pulse.sync());
}

TEST_F(PicoPulseTests, ZeroToleranceAcceptsASingleUnitRise)
{
    PicoPulse pulse(5, 0);
    EXPECT_EQ(1, pulse.sync(1));
    EXPECT_EQ(2, pulse.sync(2));
    setMillis(5);
    EXPECT_EQ(1, pulse.sync(2));
    setMillis(15);
    EXPECT_EQ(0, pulse.sync());
}

TEST_F(PicoPulseTests, ToleranceOf254AcceptsOnlyAFullScaleRiseFromZero)
{
    PicoPulse pulse(5, 254);
    EXPECT_EQ(0, pulse.sync(254));
    EXPECT_EQ(255, pulse.sync(255));
    setMillis(435);
    EXPECT_EQ(0, pulse.sync(1));
    EXPECT_EQ(0, pulse.sync(255));
    EXPECT_EQ(0, pulse.sync(0));
    EXPECT_EQ(255, pulse.sync(255));
}

TEST_F(PicoPulseTests, MaximumToleranceRejectsEveryInput)
{
    PicoPulse pulse(5, 255);
    for (uint16_t sample = 0; sample <= 255; ++sample)
        EXPECT_EQ(0, pulse.sync(static_cast<uint8_t>(sample)));
}

TEST_F(PicoPulseTests, ReferenceNearFullScaleDoesNotWrapTheThreshold)
{
    PicoPulse pulse;
    EXPECT_EQ(250, pulse.sync(250));
    setMillis(7);
    EXPECT_EQ(125, pulse.sync(255));
    EXPECT_EQ(125, pulse.sync(245));
    EXPECT_EQ(125, pulse.sync(255));
    EXPECT_EQ(125, pulse.sync(244));
    EXPECT_EQ(255, pulse.sync(255));
}

TEST_F(PicoPulseTests, PreservesDeadlinesAcrossClockRollover)
{
    PicoPulse pulse;
    setMillis(UINT32_MAX - 2);
    EXPECT_EQ(255, pulse.sync(255));
    setMillis(3);
    EXPECT_EQ(255, pulse.sync());
    setMillis(4);
    EXPECT_EQ(127, pulse.sync());
    setMillis(18);
    EXPECT_EQ(63, pulse.sync());
}

TEST_F(PicoPulseTests, ResetDuringDecayMatchesAFreshCustomInstance)
{
    PicoPulse pulse(10, 15);
    EXPECT_EQ(240, pulse.sync(240));
    setMillis(35);
    EXPECT_EQ(60, pulse.sync());
    pulse.reset();
    PicoPulse fresh(10, 15);
    EXPECT_EQ(0, pulse.sync());
    EXPECT_EQ(fresh.sync(15), pulse.sync(15));
    EXPECT_EQ(0, pulse.sync());
    EXPECT_EQ(fresh.sync(16), pulse.sync(16));
    EXPECT_EQ(16, pulse.sync());
    setMillis(44);
    EXPECT_EQ(fresh.sync(), pulse.sync());
    EXPECT_EQ(16, pulse.sync());
    setMillis(45);
    EXPECT_EQ(fresh.sync(), pulse.sync());
    EXPECT_EQ(8, pulse.sync());
    setMillis(65);
    EXPECT_EQ(fresh.sync(), pulse.sync());
    EXPECT_EQ(4, pulse.sync());
}

TEST_F(PicoPulseTests, InterleavedEnvelopesKeepIndependentReferencesAndDeadlines)
{
    PicoPulse red;
    PicoPulse green(3, 0);
    PicoPulse blue(10, 15);
    EXPECT_EQ(200, red.sync(200));
    setMillis(1);
    EXPECT_EQ(80, green.sync(80));
    setMillis(2);
    EXPECT_EQ(120, blue.sync(120));
    setMillis(4);
    EXPECT_EQ(40, green.sync());
    EXPECT_EQ(200, red.sync());
    setMillis(7);
    EXPECT_EQ(100, red.sync());
    setMillis(8);
    green.reset();
    EXPECT_EQ(0, green.sync());
    EXPECT_EQ(100, red.sync(200));
    EXPECT_EQ(120, blue.sync(130));
    setMillis(11);
    EXPECT_EQ(120, blue.sync());
    EXPECT_EQ(1, green.sync(1));
    setMillis(12);
    EXPECT_EQ(60, blue.sync());
    setMillis(14);
    EXPECT_EQ(0, green.sync());
    EXPECT_EQ(100, red.sync());
    setMillis(20);
    EXPECT_EQ(100, red.sync());
    setMillis(21);
    EXPECT_EQ(50, red.sync());
    setMillis(32);
    EXPECT_EQ(30, blue.sync());
}

TEST_F(PicoPulseTests, ReadsTheClockExactlyOncePerSyncAndNeverForConstructionOrReset)
{
    PicoPulse pulse;
    EXPECT_EQ(0u, fakeArduino::millisReadCount());
    EXPECT_EQ(0, pulse.sync());
    EXPECT_EQ(1u, fakeArduino::millisReadCount());
    EXPECT_EQ(0, pulse.sync(0));
    EXPECT_EQ(2u, fakeArduino::millisReadCount());
    EXPECT_EQ(255, pulse.sync(255));
    EXPECT_EQ(3u, fakeArduino::millisReadCount());
    setMillis(44);
    EXPECT_EQ(31, pulse.sync());
    EXPECT_EQ(4u, fakeArduino::millisReadCount());
    setMillis(224);
    EXPECT_EQ(3, pulse.sync(0));
    EXPECT_EQ(5u, fakeArduino::millisReadCount());
    pulse.reset();
    EXPECT_EQ(5u, fakeArduino::millisReadCount());
}
