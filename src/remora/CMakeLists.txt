cmake_minimum_required(VERSION 3.0.2)
project(remora)

## Compile as C++11, supported in ROS Kinetic and newer
# add_compile_options(-std=c++11)

## Find catkin macros and libraries
## if COMPONENTS list like find_package(catkin REQUIRED COMPONENTS xyz)
## is used, also find other catkin packages
find_package(catkin REQUIRED COMPONENTS
  rospy
  roscpp
  roslaunch
  std_msgs
  mavros_msgs
  message_generation
  message_runtime
  tf2
  tf2_ros
  remora_msgs
  darknet_ros_msgs
)

# Check launch files are ok
roslaunch_add_file_check(launch)

## System dependencies are found with CMake's conventions
find_package(Boost REQUIRED COMPONENTS system)

# For tests
find_package(GTest REQUIRED)


## Uncomment this if the package has a setup.py. This macro ensures
## modules and global scripts declared therein get installed
## See http://ros.org/doc/api/catkin/html/user_guide/setup_dot_py.html
catkin_python_setup()

catkin_package(
#  INCLUDE_DIRS include
#  LIBRARIES remora
  CATKIN_DEPENDS mavros_msgs rospy roscpp std_msgs remora_msgs darknet_ros_msgs
#  DEPENDS system_lib message_runtime
)

###########
## Build ##
###########

## Specify additional locations of header files
## Your package locations should be listed before other locations
include_directories(
include
  ${catkin_INCLUDE_DIRS}
)

## Declare a C++ library
# add_library(${PROJECT_NAME}
#   src/${PROJECT_NAME}/remora_system.cpp
# )

## Add cmake target dependencies of the library
## as an example, code may need to be generated before libraries
## either from message generation or dynamic reconfigure
# add_dependencies(${PROJECT_NAME} ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})


# Add C++ nodes here
set(CPP_NODES 
  src/water_leak.cc 
  src/lidar.cc 
  src/beeper.cc 
  src/trash_door.cc 
  src/sysmode.cc
  src/waypoints.cc
  src/ultrasonics.cc
  src/controllers/search_capture.cc
)

# Loops through the nodes and compiles them as needed
foreach(NODE ${CPP_NODES})

  # get the name of the node by removing the full path and extension
  get_filename_component(NODE_NAME ${NODE} NAME_WE)

  ## Declare a C++ executable
  ## With catkin_make all packages are built within a single CMake context
  ## The recommended prefix ensures that target names across packages don't collide
  add_executable(${PROJECT_NAME}_${NODE_NAME} ${NODE})

  ## Rename C++ executable without prefix
  ## The above recommended prefix causes long target names, the following renames the
  ## target back to the shorter version for ease of user use
  ## e.g. "rosrun someones_pkg node" instead of "rosrun someones_pkg someones_pkg_node"
  set_target_properties(${PROJECT_NAME}_${NODE_NAME} PROPERTIES OUTPUT_NAME ${NODE_NAME} PREFIX "")

  ## Add cmake target dependencies of the executable
  ## same as for the library above
  add_dependencies(${PROJECT_NAME}_${NODE_NAME} ${${PROJECT_NAME}_EXPORTED_TARGETS} ${catkin_EXPORTED_TARGETS})

  ## Specify libraries to link a library or executable target against
  target_link_libraries(${PROJECT_NAME}_${NODE_NAME} ${catkin_LIBRARIES})
endforeach(NODE)


#############
## Install ##
#############

# all install targets should use catkin DESTINATION variables
# See http://ros.org/doc/api/catkin/html/adv_user_guide/variables.html

# Glob remora nodes
file(GLOB nodes ${CMAKE_CURRENT_LIST_DIR}/nodes/*)

#############
## Testing ##
#############

set (CPP_TESTS
  test/test_sysmode.cc
  test/test_i2c.cc
  test/test_pid.cc
  test/test_watchdog.cc
)

if (CATKIN_ENABLE_TESTING)

  foreach(TEST ${CPP_TESTS})

    get_filename_component(TEST_NAME ${TEST} NAME_WE)    
    catkin_add_gtest(${TEST_NAME} ${TEST})
    target_link_libraries(${TEST_NAME} ${catkin_LIBRARIES})

  endforeach(TEST)

endif()


# if (CATKIN_ENABLE_TESTING)
#   find_package(rostest REQUIRED)
#   add_rostest_gtest(test_management test/launch/sysmode.test test/sysmode.cc)
#   target_link_libraries(test_management ${catkin_LIBRARIES})
# endif()

## Add folders to be run by python nosetests
# catkin_add_nosetests(test)
