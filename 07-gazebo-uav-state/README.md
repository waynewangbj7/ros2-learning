# 07 · Gazebo X3 里程计接入 ROS 2

沿用第 06 篇的 [UAVState 接口](../06-uav-state/src/uav_interfaces/msg/UAVState.msg)，把 Gazebo 单机 X3 的位置、姿态和速度发布成同一个 ROS 2 状态话题。示例节点见 [x3_odom_sub.cpp](src/x3_uav_state_adapter/src/x3_odom_sub.cpp)。

```text
Gazebo /model/x3/odometry
  → ros_gz_bridge
  → ROS 2 /x3/odom (nav_msgs/msg/Odometry)
  → x3_odom_sub
  → /x3/uav_state (uav_interfaces/msg/UAVState)
```

## 坐标从哪里来

| 原始消息字段 | 参考系 | 节点如何处理 |
| --- | --- | --- |
| `pose.pose.position`、`pose.pose.orientation` | `header.frame_id`，本场景为 `x3/odom` | 复制位置、姿态与原始消息头 |
| `twist.twist.linear` | `child_frame_id`，本场景为 `x3/base_footprint` | 用里程计里的姿态四元数，把机体速度旋转到 `x3/odom` |

发布后的 `position` 与 `velocity` 都用 `header.frame_id` 表达，单位分别是米和米每秒。速度是向量，转换时只用旋转。每收到一帧里程计就发布一帧状态。终端日志单独限频，便于观察。 [ROS 2 Odometry 消息定义](https://github.com/ros2/common_interfaces/blob/jazzy/nav_msgs/msg/Odometry.msg)

## 构建

使用 Ubuntu 24.04、ROS 2 Jazzy 和 Gazebo Harmonic。准备好 `colcon`，在各终端加载 Jazzy 环境。运行 Gazebo 实验需要 `ros_gz_bridge`。TF 可视化用到 `tf2_ros`、`tf2_tools` 和 RViz2。

在本学习仓库根目录执行以下命令。两处 `--base-paths` 分别选中已归档的消息接口和这一篇的 C++ 节点。

```bash
colcon build \
  --base-paths 06-uav-state/src/uav_interfaces 07-gazebo-uav-state/src \
  --packages-up-to x3_uav_state_adapter
source install/local_setup.bash
```

## 用 Gazebo 验证位置

1. 在 [七机仿真仓库的 gazebo-case1 目录](https://github.com/waynewangbj7/seven-uav-dmpc-replay/tree/6a1a08b2b47cb3a894385c8050c813d7d01560d9/gazebo-case1)下启动其中的单机 X3 场景，保持仿真播放。

   ```bash
   gz sim -r history/x3-demos/single_x3.sdf
   ```

2. 在第二个终端把里程计接到 ROS 2。

   ```bash
   ros2 run ros_gz_bridge parameter_bridge \
     '/model/x3/odometry@nav_msgs/msg/Odometry[gz.msgs.Odometry' \
     --ros-args -r '/model/x3/odometry:=/x3/odom'
   ```

3. 在本学习仓库根目录另开终端，启动 C++ 节点。

   ```bash
   source install/local_setup.bash
   ros2 run x3_uav_state_adapter x3_odom_sub
   ```

4. 在同一次仿真里水平拖动 X3，待它停稳后，在第四个终端读取两条话题。第四个终端也要在本学习仓库根目录加载工作区环境。

   ```bash
   source install/local_setup.bash
   ros2 topic echo /x3/odom --field pose.pose.position --once
   ros2 topic echo /x3/uav_state --field position --once
   ```

本人实测的两组位置逐项一致，四舍五入后均为 `(0.602, -0.906, 0.055) m`。这里比较的是移动后停稳的两次读数。手动拖动会造成位置跳变，所以速度旋转另用下面的已知输入验证。

## 用已知输入验证速度方向

在本学习仓库根目录，启动一个使用测试话题的节点。

```bash
source install/local_setup.bash
ros2 run x3_uav_state_adapter x3_odom_sub --ros-args \
  -r /x3/odom:=/x3/odom_test \
  -r /x3/uav_state:=/x3/uav_state_test
```

在另一个已加载 Jazzy 环境的终端发一帧。四元数表示绕 `+Z` 转 `90°`，线速度为机体 `+X` 方向的 `0.5 m/s`。

```bash
ros2 topic pub --once /x3/odom_test nav_msgs/msg/Odometry \
'header: {frame_id: x3/odom}
child_frame_id: x3/base_footprint
pose:
  pose:
    orientation: {z: 0.7071067811865476, w: 0.7071067811865476}
twist:
  twist:
    linear: {x: 0.5}'
```

本人实测节点打印 `v_odom=(0.000, 0.500, 0.000) m/s`。速度大小保持 `0.5 m/s`，方向变成 `x3/odom` 的 `+Y`。

已在独立的 Jazzy 工作区重新构建两个包，并用隔离话题检查实际收到的 `UAVState`。静止和绕 `+Z` 旋转 `90°` 两个用例均通过，原始时间戳、参考系、位置和姿态随消息保留。

## 用 TF 看坐标关系

保持 Gazebo 播放。在独立终端启动位姿桥接，把 Gazebo 的位姿变换送到 ROS 2 的 TF。

```bash
ros2 run ros_gz_bridge parameter_bridge \
  '/model/x3/pose@tf2_msgs/msg/TFMessage[gz.msgs.Pose_V' \
  --ros-args -r '/model/x3/pose:=/tf'
```

在另一个终端发布机头参考点，保持发布器运行。

```bash
ros2 run tf2_ros static_transform_publisher \
  --x 0.30 --frame-id x3/base_footprint --child-frame-id x3/front_marker
```

RViz 的 Fixed Frame 选 `x3/odom`，添加 TF 显示。机体转向时，标记点绕机体中心转动。查询标记点相对于机体的位置，仍是 `(0.300, 0.000, 0.000) m`。

```bash
ros2 run tf2_tools view_frames
ros2 run tf2_ros tf2_echo x3/base_footprint x3/front_marker
```

`view_frames` 用来核对父子坐标系是否连接，`tf2_echo` 用来核对两者之间的平移和旋转数值。

## 排查记录

- `/x3/uav_state` 暂未出现时，保持节点运行，用 `ros2 node info /x3_odom_sub` 查看是否已创建发布器，再用 `ros2 topic echo` 确认实际收到了消息。
- 编译找不到 tf2 头文件时，检查 `find_package(tf2 REQUIRED)`，并确认 `tf2` 写在该可执行目标的 `ament_target_dependencies` 内。
- 仿真重置后从新状态另取基线，再比较位移。若世界统计交替出现两组时间，可用 `gz topic -i -t /model/x3/odometry` 检查是否有多套仿真同时发布。

这篇实验验证单机仿真的状态读取、坐标转换与状态发布。后续用这条状态话题作为单轴闭环的输入。
