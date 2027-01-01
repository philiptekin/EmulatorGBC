#include <gtest/gtest.h>

#include "core/memory/InterruptController.h"
#include "core/memory/TimerDMG.h"

using namespace core;
using namespace memory;

class TimerDMGFixture : public ::testing::Test {
 protected:
  InterruptController interrupts;
  TimerDMG timerDMG{interrupts};
};

TEST_F(TimerDMGFixture, TestTimerDMGConstruction) {
  EXPECT_EQ(0, timerDMG.Read(TimerDMG::kDivAddress));
}

TEST_F(TimerDMGFixture, TestTimerDMGCheckDivValueCorrectlyUpdated) {
  timerDMG.Advance(4);  // 1 M cycle or 4 T cycles
  EXPECT_EQ(0, timerDMG.Read(TimerDMG::kDivAddress));
  timerDMG.Advance(252);  // 2^8 - 4 = 252 T cycles or 63 M cycles
  EXPECT_EQ(1, timerDMG.Read(TimerDMG::kDivAddress));
}

TEST_F(TimerDMGFixture, TestTimerDMGWritingDivResetsSystemCounter) {
  uint8_t divRegisterValue = timerDMG.Read(TimerDMG::kDivAddress);
  EXPECT_EQ(0, divRegisterValue);
  timerDMG.Advance(256);  // 64 M cycles or 256 T cycles
  EXPECT_EQ(1, timerDMG.Read(TimerDMG::kDivAddress));
  timerDMG.Write(TimerDMG::kDivAddress, 1);
  EXPECT_EQ(0, timerDMG.Read(TimerDMG::kDivAddress));
}

TEST_F(TimerDMGFixture, ReloadsTimaAndRequestsTimerInterruptAfterOverflow) {
  timerDMG.Write(TimerDMG::kTimaAddress, 0xFF);
  timerDMG.Write(TimerDMG::kTmaAddress, 0x23);
  timerDMG.Write(TimerDMG::kTacAddress, 0x05);

  timerDMG.Advance(8);
  EXPECT_EQ(0xFF, timerDMG.Read(TimerDMG::kTimaAddress));

  timerDMG.Advance(8);
  EXPECT_EQ(0, timerDMG.Read(TimerDMG::kTimaAddress));
  EXPECT_EQ(0, interrupts.Read(InterruptController::kInterruptFlagAddress));

  timerDMG.Advance(3);
  EXPECT_EQ(0, timerDMG.Read(TimerDMG::kTimaAddress));

  timerDMG.Advance(1);
  EXPECT_EQ(0x23, timerDMG.Read(TimerDMG::kTimaAddress));
  EXPECT_EQ(0x04, interrupts.Read(InterruptController::kInterruptFlagAddress));
}

TEST_F(TimerDMGFixture, DivContinuesAdvancingDuringOverflowPending) {
  timerDMG.Write(TimerDMG::kTimaAddress, 0xFF);
  timerDMG.Write(TimerDMG::kTmaAddress, 0x23);
  timerDMG.Write(TimerDMG::kTacAddress, 0x05);

  timerDMG.Advance(16);
  EXPECT_EQ(0, timerDMG.Read(TimerDMG::kTimaAddress));

  timerDMG.Advance(256);
  EXPECT_EQ(1, timerDMG.Read(TimerDMG::kDivAddress));
  EXPECT_NE(0, timerDMG.Read(TimerDMG::kTimaAddress));
  EXPECT_EQ(0x04, interrupts.Read(InterruptController::kInterruptFlagAddress));
}

TEST_F(TimerDMGFixture, TmaWriteDuringOverflowUsesOldReloadValue) {
  timerDMG.Write(TimerDMG::kTimaAddress, 0xFF);
  timerDMG.Write(TimerDMG::kTmaAddress, 0x23);
  timerDMG.Write(TimerDMG::kTacAddress, 0x05);

  timerDMG.Advance(16);
  EXPECT_EQ(0, timerDMG.Read(TimerDMG::kTimaAddress));

  timerDMG.Write(TimerDMG::kTmaAddress, 0x42);
  timerDMG.Advance(4);

  EXPECT_EQ(0x23, timerDMG.Read(TimerDMG::kTimaAddress));
  EXPECT_EQ(0x42, timerDMG.Read(TimerDMG::kTmaAddress));
}
