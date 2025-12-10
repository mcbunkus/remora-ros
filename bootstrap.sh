#!/usr/bin/env bash

WORK_DIR=$HOME/dev
BASHRC=$HOME/.bashrc

GAZEBO_PLUGIN_PATH_EXPORT="export GAZEBO_PLUGIN_PATH=${GAZEBO_PLUGIN_PATH}:$HOME/dev/sitl_gazebo/build"
SITL_GAZEBO_PATH_EXPORT='export SITL_GAZEBO_PATH=$HOME/dev/sitl_gazebo'
GAZEBO_MODEL_PATH_EXPORT='export GAZEBO_MODEL_PATH=$HOME/dev/ardupilot_gazebo/models'
REMORA_MODEL_PATH_EXPORT='export GAZEBO_MODEL_PATH=${GAZEBO_MODEL_PATH}:$HOME/dev/remora-ros/src/remora_sim/models'
GAZEBO_SETUP_SOURCE='source /usr/share/gazebo/setup.sh'


# Check that a string doesn't exist in file before writing to it
function safeAppendToFile {
    if [ $# -ne 2 ]; then
        echo "incorrect number of args given to safeAppendToFile"
        exit
    fi 
    if ! grep -Fxq "$1" $2; then
        echo $1 >> $2
    fi
}

function cloneArdupilot {
    cd $WORK_DIR

    git clone https://github.com/ArduPilot/ardupilot.git
    cd ardupilot
    git submodule update --init --recursive
    ./Tools/environment_install/install-prereqs-ubuntu.sh -y
    . ~/.profile
    ./waf clean
}

function cloneAndBuildArdupilotGazebo {
    cd $WORK_DIR

    git clone https://github.com/khancyr/ardupilot_gazebo.git
    cd ardupilot_gazebo
    git checkout dev
    mkdir build
    cd build
    cmake ..
    make -j$(nproc)
    sudo make install
}

function cloneAndBuildSITLGazebo {
    cd $WORK_DIR

    git clone --recursive https://github.com/PX4/sitl_gazebo.git
    cd sitl_gazebo
    mkdir build && cd build
    cmake .. 
    make -j$(nproc) -l$(nproc)
    make install
}


if [ "$EUID" -eq 0 ]; then
    echo "Please do NOT run this script as sudo."
    exit
fi

echo "Please run pkgs-install.sh as sudo before running this script."

if [ ! -d $WORK_DIR ]; then
    mkdir $WORK_DIR
fi


if [ ! -d $WORK_DIR/ardupilot ]; then
    cloneArdupilot &
fi

if [ ! -d $WORK_DIR/ardupilot_gazebo ]; then
    cloneAndBuildArdupilotGazebo &
fi

if [ ! -d $WORK_DIR/sitl_gazebo ]; then
    cloneAndBuildSITLGazebo &
fi



safeAppendToFile "$GAZEBO_SETUP_SOURCE" $BASHRC
safeAppendToFile "$GAZEBO_MODEL_PATH_EXPORT" $BASHRC
safeAppendToFile "$GAZEBO_PLUGIN_PATH_EXPORT" $BASHRC
safeAppendToFile "$SITL_GAZEBO_PATH_EXPORT" $BASHRC
safeAppendToFile "$REMORA_MODEL_PATH_EXPORT" $BASHRC

echo -e "\nFinished bootstrapping dev environment. Please run "
echo -e "  . ~/.bashrc"
echo -e "  . ~/.profile"
echo -e "to update all the paths.\n"
