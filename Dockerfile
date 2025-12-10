
FROM ros:noetic-ros-base-focal

SHELL ["/bin/bash", "-c"]

# Set the working directory and copy all the contents of this workspace into it
WORKDIR /ws/

COPY . .

RUN apt-get update && apt-get upgrade -y && apt-get install -y \
    wget \
    python3-pip \
    ros-${ROS_DISTRO}-mavros \
    ros-${ROS_DISTRO}-mavros-extras \
    ros-${ROS_DISTRO}-mavros-msgs \
    ros-${ROS_DISTRO}-geographic-msgs \
    geographiclib-tools

RUN geographiclib-get-geoids egm96-5

RUN pip3 install peewee

# # # Required by mavros
# RUN wget https://raw.githubusercontent.com/mavlink/mavros/master/mavros/scripts/install_geographiclib_datasets.sh && \
#     chmod +x ./install_geographiclib_datasets.sh && \
#     ./install_geographiclib_datasets.sh


RUN source /opt/ros/noetic/setup.bash && \
    catkin_make -DPYTHON_EXECUTABLE=/usr/bin/python3 && \
    source devel/setup.bash && \
    source /opt/ros/noetic/setup.bash 
#&& \
    # roscore & \
    # sleep 5 && \
    # roslaunch apm.launch

# # Now run mavros and connect to the Pixhawk
CMD ["roslaunch", "apm.launch"]
