
#include <ros/ros.h>
#include <gazebo/common/Plugin.hh>

/**
 * This is some tutorial code for now, expect it to change.
 */
namespace gazebo {
class RemoraWorldPlugin : public WorldPlugin {
   public:
    RemoraWorldPlugin() : WorldPlugin() {}

    void Load(physics::WorldPtr _world, sdf::ElementPtr _sdf) {
        if (!ros::isInitialized()) {
            ROS_FATAL_STREAM(
                "A ROS node for Gazebo has not been initialized, unable to the "
                "Remora plugin.");
            return;
        }

        ROS_INFO("Hello world!");
    }
};
GZ_REGISTER_WORLD_PLUGIN(RemoraWorldPlugin);
}  // namespace gazebo