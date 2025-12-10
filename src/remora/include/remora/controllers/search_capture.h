#pragma once

/**
 * Main control loop that handles hopping between waypoints and driving to and picking up trash
 * 1. If trash was detected, begin driving to it. If more than one bounding box is found, pick the
 *    closest one and lock onto it
 * 2. Once it is picked up, set some kind of "trash picked up" flag
 * 3. If the picked up flag is not set, and the bounding boxes disappear, try
 *    doing a 360 degree spin to find trash. If nothing detected, go back to
 *    waypoints
 */

#include "darknet_ros_msgs/BoundingBox.h"
#include "darknet_ros_msgs/BoundingBoxes.h"
#include "mavros_msgs/SetMode.h"
#include "remora/pid.h"
#include "remora/sysmode.h"
#include "remora/watchdog.h"
#include "remora_msgs/SysMode.h"
#include "remora_msgs/SysModeService.h"
#include "sensor_msgs/CameraInfo.h"
#include <boost/optional.hpp>
#include <cmath>
#include <eigen3/Eigen/Dense>
#include <exception>
#include <geometry_msgs/TwistStamped.h>
#include <random>
#include <ros/ros.h>
#include <std_msgs/Bool.h>
#include <std_msgs/Float64.h>
#include <std_msgs/Int8.h>

using namespace darknet_ros_msgs;
using namespace geometry_msgs;
using namespace sensor_msgs;
using Eigen::Vector3d;

/**
 * @brief Convenience struct for camera dimensions
 */
struct CameraDimensions {
	uint32_t width, height;
	CameraDimensions() : width(0), height(0) {}
	CameraDimensions(uint32_t w, uint32_t h) : width(w), height(h) {}
};

/**
 * @brief Take a bounding box's coordinates and the camera's viewport dimensions and modify them so
 * that 0 represents the center of the viewport instead of the left side. Any objects to the left of
 * center will have negative coordinates and vice versa.
 *
 */
class ObjectVector {
	BoundingBox _box;

  public:
	ObjectVector(BoundingBox box) : _box(box) {}

	/**
	 * @brief Average x coordinate
	 */
	int64_t x() {
		return (_box.xmin + _box.xmax) / 2;
	}

	/**
	 * @brief Average y coordinate
	 */
	int64_t y() {
		return (_box.ymin + _box.ymax) / 2;
	}

	/**
	 * @brief Return the bounding box position as a normalized vector
	 *
	 * @param camDims Camera viewport dimensions
	 * @return Vector3d The normalized vector
	 */
	Vector3d normalized(CameraDimensions camDims) {
		double xCenter = (double)(this->x() - (int64_t)(camDims.width / 2));
		double yCenter = (double)(this->y());
		Vector3d vec = {xCenter, yCenter, 0};
		return vec.normalized();
	}
};

/**
 * @brief RemoraController is a class based node that will manually control the drone when objects
 * are detected. It is event driven rather than loop driven. All manual control occurs when the
 * darknet subsciber is called, where the callback function will change the mavros mode to allow
 * manual control. It will then center the object inside the camera's viewport by controlling the
 * angular acceleration with a PID controller and drive forward at a constant speed. If/when the
 * object disappears from view, the controller will wait for some time before timing out and going
 * back to waypoints
 */
class SearchCaptureController {
	ros::NodeHandle _nh;
	CameraDimensions _cameraDim;
	remora::SystemMode _sysmode;
	ros::Publisher _trashDetectedPublisher;
	ros::Publisher _velCmdPublisher;
	ros::Subscriber _numObjsDetected;
	ros::Subscriber _cameraInfo;
	ros::ServiceClient _mavrosMode;

	// These timers are for two very different things. The ROS timer calls a function periodically.
	// The watchdog timer tracks the object detection callback and will timeout if it hasn't been
	// called in x amount of time
	ros::Timer _callbackTimer;
	remora::WatchDogTimer _darknetTimeoutTimer;

	// This is an option because the target box can disappear - when there are no
	// other boxes left the target box must be set to "none". Otherwise the last known state of the
	// last target box will be stuck in this variable and the drone will think there's a target when
	// there's not.
	boost::optional<BoundingBox> _targetBox;

	// pid controller that controls the angular velocity of the drone when targeting an object
	remora::PID _manualModeController;

	std::string _waypointMode, _captureMode;

	// forward velocity speed when picking up objects
	double _captureSpeed;

	void initializePublishers();
	void initializeSubscribers();
	void initializeServices();

	bool changeGuidanceMode(std::string mode);
	bool targetStillVisible(std::vector<BoundingBox> &boxes);
	bool targetRandomBox(std::vector<BoundingBox> &boxes);

	void doubleCheckForObjects();

	void publishTrashDetected();
	void updateTargetBox(std::vector<BoundingBox> &boxes);
	void searchCaptureMode(std::vector<BoundingBox> &boxes);

	// Callbacks
	void objectDetectionCallback(const BoundingBoxes &boxes);
	void cameraInfoCallback(const CameraInfo &info);
	void objDetectTimerCallback(const ros::TimerEvent &event);

  public:
	SearchCaptureController(ros::NodeHandle &nh, remora::PID pidController, double captureSpeed,
							std::string captureMode, std::string waypointMode, int darknetTimeout)
		: _nh(nh), _darknetTimeoutTimer(seconds(darknetTimeout)), _manualModeController(pidController),
		  _captureSpeed(captureSpeed), _waypointMode(waypointMode), _captureMode(captureMode) {

		initializePublishers();
		initializeSubscribers();
		initializeServices();

		// register a ros timer which calls a function that checks if the object detection timer
		// timed out
		_callbackTimer = _nh.createTimer(ros::Duration(0.5), &SearchCaptureController::objDetectTimerCallback, this);

		_targetBox = boost::none;
	}
};

/******************************************************************************\
				S U B S C R I B E R    C A L L B A C K S
\******************************************************************************/

/**
 * @brief Called when darknet detects an object. This is the entry point for manual control after a
 * few checks.
 *
 * @param _boxes All bounding boxes published by darknet.
 */
void SearchCaptureController::objectDetectionCallback(const BoundingBoxes &_boxes) {
	std::vector<BoundingBox> boxes = _boxes.bounding_boxes;
	publishTrashDetected();

	// let the timer know this function was called
	_darknetTimeoutTimer.ping();

	if (_targetBox == boost::none) {
		if (!targetRandomBox(boxes)) {
			ROS_WARN("unable to pick a target object");
		} else {
			ROS_INFO("targeting new box -> %s", _targetBox.value().Class.c_str());
			_sysmode.save(remora::SearchCapture);
			changeGuidanceMode(_captureMode);
		}
	}

	// check if our target box is still in frame
	if (!targetStillVisible(boxes)) {
		// if not, pick a different box
		if (targetRandomBox(boxes)) {
			ROS_WARN("lost target bounding box, selecting another");
		} else {
			// looks like there's no other objects left, drive for a bit then turn around and look
			// for missed trash
			ROS_WARN("lost target bounding box, no other objects available");
			doubleCheckForObjects();
			_sysmode.save(remora::SearchCapture, false);
			changeGuidanceMode(_waypointMode);
		}
		return;
	} else {
		updateTargetBox(boxes);
	}

	// Enter this branch if we're in seek and destroy mode
	if (_sysmode == remora::SearchCapture && _targetBox != boost::none) {
		searchCaptureMode(boxes);
	}
}

/**
 * @brief Get camera information, needed to get the width and height of the viewport.
 *
 * @param info Given by CameraInfo publisher
 */
void SearchCaptureController::cameraInfoCallback(const CameraInfo &info) {
	_cameraDim = CameraDimensions(info.width, info.height);
}

/******************************************************************************\
 * 							I N I T I A L I Z E R S
\******************************************************************************/

void SearchCaptureController::initializePublishers() {
	/* Publishers */
	_trashDetectedPublisher = _nh.advertise<std_msgs::Bool>("/remora/trash_detected", 1);
	_velCmdPublisher = _nh.advertise<geometry_msgs::Twist>("/mavros/setpoint_velocity/cmd_vel_unstamped", 1);
}

void SearchCaptureController::initializeSubscribers() {
	_numObjsDetected =
		_nh.subscribe("/darknet_ros/bounding_boxes", 1, &SearchCaptureController::objectDetectionCallback, this);

	_cameraInfo = _nh.subscribe("/webcam/camera_info", 1, &SearchCaptureController::cameraInfoCallback, this);
}

void SearchCaptureController::initializeServices() {
	_mavrosMode = _nh.serviceClient<mavros_msgs::SetMode>("/mavros/set_mode");
}

/******************************************************************************\
 * 						U T I L I T Y    M E T H O D S
\******************************************************************************/

/**
 * @brief This method is where the actual manual control takes place.
 *
 * @param boxes
 */
void SearchCaptureController::searchCaptureMode(std::vector<BoundingBox> &boxes) {

	// Take a bounding box and modify the coordinates so dead center is 0, full left is -camWidth/2,
	// etc., then normalize them. Only the x component is needed for now but I left the y component
	// in case we need it later
	ObjectVector bboxVec(_targetBox.value());
	Vector3d objectVec = bboxVec.normalized(_cameraDim);

	// The only way to both easily and manually control the drone is with a velocity setpoint, which
	// mavros listens to on /mavros/velocity_setpoint/cmd_vel_unstamped. It needs a Twist msg, which
	// has a linear velocity component and an angular one, both are vectors. In this context, y is
	// forward and back in the linear vector and the drone rotates about z in the angular vector.
	double turnVel = _manualModeController(objectVec.x());

	Twist velCmd;
	Vector3 linear, angular;
	linear.y = _captureSpeed;
	angular.z = turnVel;
	velCmd.linear = linear;
	velCmd.angular = angular;
	_velCmdPublisher.publish(velCmd);
}

/**
 * @brief Drive forward for a bit, then turn around and double check for more objects
 */
void SearchCaptureController::doubleCheckForObjects() {
	std::chrono::time_point start = std::chrono::system_clock::now();

	// keep going straight
	while ((std::chrono::system_clock::now() - start) < 3) {
		Twist velCmd;
		Vector3 linear, angular;
		linear.y = _captureSpeed;
		angular.z = 0;
		velCmd.linear = linear;
		velCmd.angular = angular;
		_velCmdPublisher.publish(velCmd);
	}

	// now spin around looking for objects
	start = std::chrono::system_clock::now();
	while ((std::chrono::system_clock::now() - start) < 3) {
		Twist velCmd;
		Vector3 linear, angular;
		linear.y = 0;
		angular.z = 1;
		velCmd.linear = linear;
		velCmd.angular = angular;
		_velCmdPublisher.publish(velCmd);
	}
}

/**
 * @brief Update the target box by looking for its id inside the bounding box vector
 */
void SearchCaptureController::updateTargetBox(std::vector<BoundingBox> &boxes) {
	for (BoundingBox box : boxes) {
		if (box.id == _targetBox.value().id) {
			_targetBox = box;
			return;
		}
	}
}

/**
 * @brief Check the the targeted box is still visible by looking for its id.
 *
 * @param boxes Darknet bounding boxes
 */
bool SearchCaptureController::targetStillVisible(std::vector<BoundingBox> &boxes) {
	if (_targetBox == boost::none)
		return false;
	for (BoundingBox box : boxes) {
		if (box.id == _targetBox.value().id)
			return true;
	}
	return false;
}

/**
 * @brief If there's not a target box yet, pick a random one and target it.
 *
 * @param boxes Darknet bounding boxes
 */
bool SearchCaptureController::targetRandomBox(std::vector<BoundingBox> &boxes) {
	if (boxes.size() == 0)
		return false;
	int index = rand() % boxes.size();
	_targetBox = boxes[index];
	return true;
}

/**
 * @brief Update the MAVROS mode to hop between manual control and waypoints. Boolean required by
 * ROS
 *
 * @param mode One of two strings given by rosparam
 */
bool SearchCaptureController::changeGuidanceMode(std::string mode) {
	mavros_msgs::SetMode setMode;
	setMode.request.base_mode = 0;
	setMode.request.custom_mode = mode;
	return _mavrosMode.call(setMode); // call returns a boolean on successful transmission
}

/**
 * @brief This method is called via a ROS timer, and checks the watchdog timer to see if it has
 * timed out. It will change the mode to waypoints if it has
 *
 * @param event Required by ROS, not needed
 */
void SearchCaptureController::objDetectTimerCallback(const ros::TimerEvent &event) {
	if (_darknetTimeoutTimer.timedOut() && _sysmode == remora::SearchCapture) {
		ROS_INFO("object detection timed out, returning to waypoints");
		changeGuidanceMode(_waypointMode);
		_sysmode.save(remora::SearchCapture, false);
		_targetBox = boost::none;
	}
}
