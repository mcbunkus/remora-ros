#include "remora/i2c.h"
#include "std_msgs/UInt16.h"
#include <bits/stdint-uintn.h>
#include <ros/ros.h>
#include <stdint.h>

constexpr uint8_t SIU_ADDR = 0x45;
constexpr uint8_t TERARANGER_CMD = 0x00;

using remora::i2c_buffer;

int main(int argc, char **argv) {
	ros::init(argc, argv, "teraranger_publisher");
	ros::NodeHandle nh;
	ros::Rate rate(10);

	ros::Publisher publisher = nh.advertise<std_msgs::UInt16>("sensors/lidar", 1);
	ROS_INFO("starting teraranger lidar publisher");

	remora::I2CDevice siu("/dev/i2c-1", SIU_ADDR);

	try {
		siu.openFile();
	} catch (const remora::I2CFileError &e) {
		ROS_ERROR("%s", e.what());
	}

	std_msgs::UInt16 meas;

	while (ros::ok()) {

		try {

			i2c_buffer<2> data = siu.readRegister<2>(TERARANGER_CMD);
			uint16_t parsedMeas = (uint16_t)data[1] << 8 | (uint16_t)data[0];

			meas.data = parsedMeas;
			publisher.publish(meas);

		} catch (const remora::I2CFileError &e) {
			ROS_ERROR("%s", e.what());
		}

		ros::spinOnce();
		rate.sleep();
	}
	return 0;
}
