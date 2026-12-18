cmake_minimum_required(VERSION 3.8)
project(my_first_pkg)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(uav_interfaces REQUIRED)

add_executable(uav_state_pub src/uav_state_pub.cpp)
ament_target_dependencies(uav_state_pub rclcpp uav_interfaces)

add_executable(uav_state_sub src/uav_state_sub.cpp)
ament_target_dependencies(uav_state_sub rclcpp geometry_msgs uav_interfaces)

install(TARGETS uav_state_pub uav_state_sub
  DESTINATION lib/${PROJECT_NAME}
)
install(DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
)

ament_package()
