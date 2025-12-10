#include <exception>
#include <gtest/gtest.h>
#include <map>
#include <remora/pid.h>

TEST(PID, NoExceptionOnValidMapConstruction) {
	std::map<std::string, double> parms;
	parms.emplace("setpoint", 0.0);
	parms.emplace("kp", 1);
	parms.emplace("ki", 0.1);
	parms.emplace("kd", 0.01);
	parms.emplace("min_output", 0.0);
	parms.emplace("max_output", 1.0);

	ASSERT_NO_THROW(remora::PID pid(parms));
}

TEST(PID, ExceptionOnBadMapConstruction) {
	std::map<std::string, double> parms;
	ASSERT_THROW(remora::PID pid(parms), std::out_of_range);
}

TEST(PID, ZeroErrorProducesCorrectOutput) {
	std::map<std::string, double> parms;
	parms.emplace("setpoint", 0.0);
	parms.emplace("kp", 1);
	parms.emplace("ki", 0.1);
	parms.emplace("kd", 0.01);
	parms.emplace("min_output", 0.0);
	parms.emplace("max_output", 1.0);

	remora::PID pid(parms);
	double output = pid(0.0);
	ASSERT_NEAR(output, 0.0, 1e-300);
}

int main(int argc, char **argv) {
	testing::InitGoogleTest(&argc, argv);
	return RUN_ALL_TESTS();
}
