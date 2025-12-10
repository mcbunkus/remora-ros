#!/usr/bin/env bash


if [ "$EUID" -ne 0 ]; then
    echo "This script requires root privileges. Please run as sudo."
    exit
fi

# install all the necessary packages
apt-get install -y \
    git \
    build-essential \
    ros-melodic-mavros \
    ros-melodic-mavros-msgs \
    ros-melodic-mavlink \
    ros-melodic-vrx-gazebo \
    libprotobuf-dev \
    libprotoc-dev \
    protobuf-compiler \
    libeigen3-dev \
    libxml2-utils \
    python-rospkg \
    python-jinja2 \
    python3-jinja2 \
    python-numpy \
    python3-numpy \
    libgstreamer-plugins-base1.0-dev \
    gstreamer1.0-plugins-bad \
    gstreamer1.0-plugins-base \
    gstreamer1.0-plugins-good \
    gstreamer1.0-plugins-ugly
