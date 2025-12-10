#include "mavros_msgs/Waypoint.h"
#include "mavros_msgs/WaypointPull.h"
#include "mavros_msgs/WaypointPush.h"
#include "ros/ros.h"
#include <boost/algorithm/string.hpp>
#include <boost/regex.hpp>

// Regex pattern that matches on waypoint pairs
const static boost::regex rgx{"{([.0-9,\\s]+)}"};
constexpr const char *WAYPOINT_PUSH_TOPIC = "/mavros/mission/push";
constexpr const char *WAYPOINT_PULL_TOPIC = "/mavros/mission/pull";

/**
 * Container class that inherits from vector. It's really just a list of
 * waypoints and that's it.
 */
class WaypointList : public std::vector<mavros_msgs::Waypoint> {
  private:
	/* data */
  public:
	WaypointList(std::string wpStr);
};

/**
 * Parse the waypoint list string and create a list of waypoints
 */
WaypointList::WaypointList(std::string wpStr) {

	try {
		boost::sregex_token_iterator iter(wpStr.begin(), wpStr.end(), rgx, 1);
		boost::sregex_token_iterator end;
		int wpCtr = 0;

		// iterate through all matches
		for (; iter != end; ++iter) {

			// For splitting the match into lat, long
			std::vector<std::string> coords;
			boost::split(coords, *iter, boost::is_any_of(","));

			// Convert from strings to doubles
			double _lat = std::stod(coords[0]);
			double _long = std::stod(coords[1]);

			// Create a Waypoint and add it to the list
			mavros_msgs::Waypoint wp;
			wp.x_lat = _lat;
			wp.y_long = _long;
			this->push_back(wp);
			wpCtr++;
		}

		// Catch and print any errors
	} catch (const std::exception &e) {
		std::cout << e.what() << std::endl;
		exit(EXIT_FAILURE);
	}
}

// This string will have to be parsed and converted to a list of waypoint
// structs
std::string waypointString;

int main(int argc, char **argv) {
	ros::init(argc, argv, "waypoints");
	ros::NodeHandle nh("~");

	nh.getParam("waypoint_list", waypointString);

	mavros_msgs::WaypointPush wpSrv;

	ros::ServiceClient waypointsPusher =
		nh.serviceClient<mavros_msgs::WaypointPush>(WAYPOINT_PUSH_TOPIC);

	WaypointList waypoints(waypointString);
	wpSrv.request.waypoints = waypoints;
	wpSrv.request.start_index = 0;

	if (waypointsPusher.call(wpSrv)) {
		if (wpSrv.response.success)
			ROS_INFO("successfully updated waypoints");
		else
			ROS_ERROR("failed to update waypoints");
	} else {
		ROS_ERROR("Oh no what a surprise");
		return 1;
	}

	return 0;
}