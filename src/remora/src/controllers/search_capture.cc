/**
 * Main controller that handles hopping between waypoints and driving to and picking up trash
 * 1. If trash was detected, begin driving to it. If more than one bounding box is found, pick the
 * 	  closest one and lock onto it
 * 2. Once it is picked up, set some kind of "trash picked up" flag
 * 3. If the picked up flag is not set, and the bounding boxes disappear, try
 *    doing a 360 degree spin to find trash. If nothing detected, go back to
 *    waypoints
 */

#include "remora/controllers/search_capture.h"

int main(int argc, char **argv) {
	ros::init(argc, argv, "controller");
	ros::NodeHandle nh;

	std::map<std::string, double> pidParms;
	std::string waypointMode, captureMode;
	double captureSpeed, darknetTimeout;

	nh.getParam("/remora/controllers/search_capture/waypoint_mode", waypointMode);
	nh.getParam("/remora/controllers/search_capture/capture_mode", captureMode);
	nh.getParam("/remora/controllers/search_capture/capture_speed", captureSpeed);
	nh.getParam("/remora/controllers/search_capture/darknet_timeout", darknetTimeout);
	nh.getParam("/remora/controllers/search_capture/pid", pidParms);

	try {
		remora::PID pid(pidParms);
		SearchCaptureController controller(nh, pid, captureSpeed, captureMode, waypointMode,
										   darknetTimeout);

		ros::spin();
	} catch (const std::out_of_range &e) {
		ROS_ERROR("parameters given to PID controller are invalid: %s", e.what());
	}
}
