#include <memory>

#include "geometry_msgs/msg/point.hpp"
#include "rclcpp/rclcpp.hpp"
#include "uav_interfaces/msg/uav_state.hpp"
#include "uav_interfaces/srv/get_uav_position.hpp"

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<rclcpp::Node>("uav_state_sub");

  double prev_x = 0.0;
  rclcpp::Time prev_stamp(0, 0, RCL_ROS_TIME);
  bool has_previous = false;
  geometry_msgs::msg::Point latest_position{};

  auto subscription = node->create_subscription<uav_interfaces::msg::UAVState>(
    "/uav_state",
    rclcpp::QoS(10).best_effort(),
    [logger = node->get_logger(), &prev_x, &prev_stamp, &has_previous, &latest_position](
      const uav_interfaces::msg::UAVState & msg) {
      RCLCPP_INFO(
        logger, "UAV %u | position = (%.2f, %.2f, %.2f) m",
        static_cast<unsigned int>(msg.drone_id),
        msg.position.x, msg.position.y, msg.position.z);

      const rclcpp::Time stamp(msg.header.stamp);
      if (has_previous) {
        const double dt = (stamp - prev_stamp).seconds();
        if (dt > 0.0) {
          const double estimated_vx = (msg.position.x - prev_x) / dt;
          RCLCPP_INFO(
            logger, "estimated vx = %.6f m/s | reported vx = %.6f m/s",
            estimated_vx, msg.velocity.x);
        }
      }

      prev_x = msg.position.x;
      prev_stamp = stamp;
      latest_position = msg.position;
      has_previous = true;
    });

  using GetUavPosition = uav_interfaces::srv::GetUavPosition;
  auto service = node->create_service<GetUavPosition>(
    "/get_uav_position",
    [&has_previous, &latest_position](
      const std::shared_ptr<GetUavPosition::Request>,
      std::shared_ptr<GetUavPosition::Response> response) {
      response->available = has_previous;
      if (has_previous) {
        response->position = latest_position;
      }
    });

  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
