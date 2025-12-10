#include "ros/ros.h"
#include "std_srvs/SetBool.h"

static bool isBeeping = false;

static bool update_beeper(std_srvs::SetBool::Request &req, std_srvs::SetBool::Response &res) {
	isBeeping = req.data;
	ROS_INFO("Beeping -> %s", isBeeping ? "true" : "false");
	res.success = true;
	res.message = isBeeping ? "Beeper is beeping" : "Beeper is not beeping";
	return true;
}

int main(int argc, char **argv) {
	ros::init(argc, argv, "beeper_server");
	ros::NodeHandle nh;

	ros::ServiceServer service = nh.advertiseService("beeper", update_beeper);
	ROS_INFO("Starting beeper service");
	ros::spin();
	return 0;
}