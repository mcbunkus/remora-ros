#include "remora_msgs/Ultrasonics.h"
#include "remora/i2c.h"
#include "remora_msgs/DistanceSensorData.h"
#include <bits/stdint-uintn.h>
#include <iostream>
#include <ros/ros.h>
#include <stdint.h>
#include <vector>

constexpr uint8_t SIU_ADDR = 0x45;
constexpr uint8_t JSN_1 = 0x01;
constexpr uint8_t JSN_2 = 0x02;
constexpr uint8_t JSN_3 = 0x03;
constexpr uint8_t JSN_4 = 0x04;

using remora::i2c_buffer;

std::vector<uint8_t> registers = {
	JSN_1,
	JSN_2,
	JSN_3,
	JSN_4,
};

int main(int argc, char **argv) {
	ros::init(argc, argv, "ultrasonics_publisher");
	ros::NodeHandle nh;
	ros::Rate rate(10);

	ros::Publisher publisher = nh.advertise<remora_msgs::Ultrasonics>("sensors/ultrasonics", 1);
	ROS_INFO("starting ultrasonics publisher");

	remora::I2CDevice siu("/dev/i2c-1", SIU_ADDR);

	try {
		siu.openFile();
	} catch (const remora::I2CFileError &e) {
		ROS_ERROR("%s", e.what());
		return 1;
	}

	remora_msgs::Ultrasonics sensors;
	std::vector<remora_msgs::DistanceSensorData> measurements(registers.size());

	for (int i = 0; i < measurements.size(); ++i) {
		measurements[i].id = i + 1;
	}

	while (ros::ok()) {

		for (int i = 0; i < registers.size(); i++) {
			try {
				i2c_buffer<2> data = siu.readRegister<2>(registers[i]);
				measurements[i].data = (uint16_t)data[1] << 8 | (uint16_t)data[0];
			} catch (const remora::I2CFileError &e) {
				ROS_ERROR("%s", e.what());
			}
		}
		sensors.sensors = measurements;
		publisher.publish(sensors);

		ros::spinOnce();
		rate.sleep();
	}

	return 0;
}
