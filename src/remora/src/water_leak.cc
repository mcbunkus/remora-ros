#include "ros/ros.h"
#include "std_msgs/Bool.h"

int main(int argc, char **argv) {
	ros::init(argc, argv, "water_leak");

	ros::NodeHandle nh;
	ros::Publisher leakPublisher = nh.advertise<std_msgs::Bool>("water_leak", 1000);
	ros::Rate loopRate(1.0 / 60.0); // run once per minute

	while (ros::ok()) {
		std_msgs::Bool leaking;

		/**
		 * Punch in leaking sensor code here
		 */

		leakPublisher.publish(leaking);
		ros::spinOnce();
		loopRate.sleep();
	}

	return 0;
}