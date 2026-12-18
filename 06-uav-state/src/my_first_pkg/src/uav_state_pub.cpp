#include <chrono>
#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "uav_interfaces/msg/uav_state.hpp"

class UavStatePublisher : public rclcpp::Node
{
public:
  UavStatePublisher() : Node("uav_state_pub")
  {
    publisher_ = create_publisher<uav_interfaces::msg::UAVState>(
      "/uav_state", rclcpp::QoS(10).best_effort());

    // 在启动定时器之前记录起始时刻。
    declare_parameter<double>("speed", 0.5);
    last_time_ = std::chrono::steady_clock::now();

    timer_ = create_wall_timer(std::chrono::milliseconds(period_ms_), [this]() {
      // 用本次时刻减去上次时刻，得到实测间隔，单位为秒。
      const auto current_time = std::chrono::steady_clock::now();
      const double measured_dt =
        std::chrono::duration<double>(current_time - last_time_).count();
      last_time_ = current_time;

      uav_interfaces::msg::UAVState msg;
      msg.header.stamp = now();
      msg.header.frame_id = "map";
      msg.drone_id = 1;

      // 用实测间隔更新位置，固定步长用于日志对照。
      const double dt = period_ms_ / 1000.0;
      msg.velocity.x = get_parameter("speed").as_double();
      x_ = x_ + msg.velocity.x * measured_dt;

      msg.position.x = x_;
      msg.position.y = 2.0;
      msg.position.z = 1.5;
      msg.orientation.w = 1.0;

      publisher_->publish(msg);
      RCLCPP_INFO(
        get_logger(), "fixed = %.6f s | measured = %.6f s | x = %.6f m",
        dt, measured_dt, x_);
    });
  }

private:
  double x_ = 3.0;
  const int period_ms_ = 50;
  rclcpp::Publisher<uav_interfaces::msg::UAVState>::SharedPtr publisher_;
  rclcpp::TimerBase::SharedPtr timer_;
  std::chrono::steady_clock::time_point last_time_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<UavStatePublisher>());
  rclcpp::shutdown();
  return 0;
}
