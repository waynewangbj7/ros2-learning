from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    return LaunchDescription([
        Node(package="my_first_pkg", executable="uav_state_pub", output="screen"),
        Node(package="my_first_pkg", executable="uav_state_sub", output="screen"),
    ])
