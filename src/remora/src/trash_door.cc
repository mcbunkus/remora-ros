#include "ros/ros.h"
#include "std_srvs/SetBool.h"

static bool isOpen = false;

static bool update_door(std_srvs::SetBool::Request &req, std_srvs::SetBool::Response &res) {
	isOpen = req.data;
	ROS_INFO("Trash door open -> %s", isOpen ? "true" : "false");
	res.success = true;
	res.message = isOpen ? "Door is open" : "Door is closed";
	return true;
}

int main(int argc, char **argv) {
	ros::init(argc, argv, "trash_door_server");
	ros::NodeHandle nh;

	ros::ServiceServer service = nh.advertiseService("trash_door", update_door);
	ROS_INFO("Starting trash door service");
	ros::spin();
	return 0;
}