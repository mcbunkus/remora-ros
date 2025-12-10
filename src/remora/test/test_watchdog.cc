#include <chrono>
#include <gtest/gtest.h>
#include <remora/watchdog.h>
#include <thread>

TEST(Watchdog, NoTimeOutReturnsFalse) {
	remora::WatchDogTimer timer(std::chrono::seconds(1));
	std::this_thread::sleep_for(std::chrono::milliseconds(10));
	ASSERT_FALSE(timer.timedOut());
}

TEST(Watchdog, TimeOutReturnsTrue) {
	remora::WatchDogTimer timer(std::chrono::seconds(1));
	std::this_thread::sleep_for(std::chrono::milliseconds(1100));
	ASSERT_TRUE(timer.timedOut());
}

int main(int argc, char **argv) {
	testing::InitGoogleTest(&argc, argv);
	return RUN_ALL_TESTS();
}