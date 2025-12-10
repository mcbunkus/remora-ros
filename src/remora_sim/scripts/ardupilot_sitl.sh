#!/usr/bin/env bash

WORK_DIR=$HOME/dev/ardupilot/Rover

if [ ! -d $HOME/dev/ardupilot/Rover ]; then
    mkdir -p $WORK_DIR
fi

cd $WORK_DIR
sim_vehicle.py -v APMrover2 -f gazebo-rover -m --mav10 --location=HomeBase