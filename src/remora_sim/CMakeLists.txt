cmake_minimum_required(VERSION 3.0.2)
project(remora_sim)

## Compile as C++11, supported in ROS Kinetic and newer
# add_compile_options(-std=c++11)

## Find catkin macros and libraries
## if COMPONENTS list like find_package(catkin REQUIRED COMPONENTS xyz)
## is used, also find other catkin packages
find_package(catkin REQUIRED COMPONENTS
    gazebo_ros
)

## Specify additional locations of header files
## Your package locations should be listed before other locations
include_directories(
${catkin_INCLUDE_DIRS} ${GAZEBO_INCLUDE_DIRS}
)

catkin_package(
    DEPENDS
        gazebo_ros
    CATKIN_DEPENDS
    INCLUDE_DIRS
    LIBRARIES
)

install(PROGRAMS scripts/ardupilot_sitl.sh DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION})