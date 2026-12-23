#include <memory>

#include "nav_msgs/msg/odometry.hpp"
#include "rclcpp/rclcpp.hpp"
#include "tf2/LinearMath/Quaternion.hpp"
#include "uav_interfaces/msg/uav_state.hpp"

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<rclcpp::Node>("x3_odom_sub");
  auto publisher = node->create_publisher<uav_interfaces::msg::UAVState>(
    "/x3/uav_state", rclcpp::QoS(10));

  auto subscription = node->create_subscription<nav_msgs::msg::Odometry>(
    "/x3/odom",
    rclcpp::QoS(10).best_effort(),
    [publisher, logger = node->get_logger(), clock = node->get_clock()](
      const nav_msgs::msg::Odometry & msg) {
      uav_interfaces::msg::UAVState state;
      state.header = msg.header;
      state.drone_id = 1;
      state.position = msg.pose.pose.position;
      state.orientation = msg.pose.pose.orientation;

      const auto & q = state.orientation;
      const auto & v_body = msg.twist.twist.linear;
      const tf2::Quaternion body_to_odom(q.x, q.y, q.z, q.w);
      const tf2::Vector3 v_odom = tf2::quatRotate(
        body_to_odom, tf2::Vector3(v_body.x, v_body.y, v_body.z));

      state.velocity.x = v_odom.x();
      state.velocity.y = v_odom.y();
      state.velocity.z = v_odom.z();
      publisher->publish(state);

      const auto & position = state.position;
      RCLCPP_INFO_THROTTLE(
        logger, *clock, 1000,
        "frame=%s | x=%.3f m | y=%.3f m | z=%.3f m | v_odom=(%.3f, %.3f, %.3f) m/s",
        state.header.frame_id.c_str(),
        position.x, position.y, position.z,
        state.velocity.x, state.velocity.y, state.velocity.z);
    });

  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}