#include "remora/sysmode.h"
#include "remora_msgs/SysModeService.h"
#include "std_msgs/UInt64.h"
#include <ros/ros.h>

static remora::SystemMode runmode;

int main(int argc, char **argv) {
	ros::init(argc, argv, "management_service");
	ros::NodeHandle nh;
	ros::Rate pubRate(1);
	ros::Publisher modePublisher = nh.advertise<std_msgs::UInt64>("management/status", 10);

	ROS_INFO("Starting management service");

	while (ros::ok()) {
		std_msgs::UInt64 mode;
		runmode.update();
		mode.data = runmode.to_ulong();
		modePublisher.publish(mode);
		ros::spinOnce();
		pubRate.sleep();
	}
	ros::spin();
	return 0;
}