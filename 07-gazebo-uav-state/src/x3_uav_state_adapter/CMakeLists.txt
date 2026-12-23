cmake_minimum_required(VERSION 3.8)
project(x3_uav_state_adapter)

find_package(ament_cmake REQUIRED)
find_package(nav_msgs REQUIRED)
find_package(rclcpp REQUIRED)
find_package(tf2 REQUIRED)
find_package(uav_interfaces REQUIRED)

add_executable(x3_odom_sub src/x3_odom_sub.cpp)
target_compile_features(x3_odom_sub PRIVATE cxx_std_17)
ament_target_dependencies(x3_odom_sub nav_msgs rclcpp tf2 uav_interfaces)
install(TARGETS x3_odom_sub DESTINATION lib/${PROJECT_NAME})

ament_package()
