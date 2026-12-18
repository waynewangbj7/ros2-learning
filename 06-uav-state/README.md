# 06-uav-state · 无人机状态发布、回放与查询

用 ROS 2 Jazzy 的两个 C++ 节点模拟单架无人机的状态。发布端生成坐标，订阅端估算速度、保存最新坐标，并在收到服务请求时返回它。沿用 [05-topic-object-position](../05-topic-object-position/) 对比的两种通信方式：用话题持续传数据，用服务按需查询。

## 数据怎么走

```text
uav_state_pub ── /uav_state ──▶ uav_state_sub
                                    ▲
                           /get_uav_position
                                    │
                              查询客户端
```

- `uav_interfaces` 定义 `UAVState.msg` 和 `GetUavPosition.srv`。消息包含编号、三维位置、速度和时间戳。查询请求为空，响应包含 `available` 和 `position`。
- `my_first_pkg` 中的发布端以名义周期 50 ms 运行，按实测回调间隔更新 X 坐标。订阅端用相邻两帧的坐标差和 `header.stamp` 时间差估算速度，首帧先保存，时间差小于等于零时跳过除法。
- 收到消息后，订阅端缓存最新坐标。有查询请求时，服务直接读缓存。`available` 表示是否至少收到过一帧。数据可能停留在最后一帧，因此这个字段也有助于区分有效零坐标与默认零值。

## 复跑步骤

前提是已在 ROS 2 Jazzy 工作区构建 `uav_interfaces` 和 `my_first_pkg`。每个终端先加载 Jazzy 环境，再在工作区根目录执行 `source install/local_setup.bash`。

1. 用 `ros2 launch my_first_pkg uav_state_launch.py` 启动两个节点。在另一个终端用 `ros2 topic hz /uav_state` 测接收频率，再用 `ros2 param set /uav_state_pub speed 0.8` 调整速度。观察订阅端的 `reported vx` 和 `estimated vx`。
2. 在准备存放录制的目录运行 `ros2 bag record -o uav_state_demo --topics /uav_state`。录几秒后按 Ctrl+C，再运行 `ros2 bag info uav_state_demo`。要回放时，停止 Launch，单独启动 `ros2 run my_first_pkg uav_state_sub`，再在录制目录运行 `ros2 bag play uav_state_demo`。
3. 另起一次实验，只启动订阅端，在第一帧到来前查询一次。然后启动 `ros2 run my_first_pkg uav_state_pub`，等订阅端收到消息后再查询一次。两次都用下面的命令。

   ```bash
   ros2 service call /get_uav_position uav_interfaces/srv/GetUavPosition '{}'
   ```

## 实测结果

| 检查 | 实际观察 |
|---|---|
| 话题与定时器 | 目标周期 50 ms，`ros2 topic hz` 测得平均接收频率约 20 Hz |
| 运行时调参 | 速度改为 0.8 m/s 后，订阅端显示发送值 0.800000 m/s，两次估算为 0.799998 m/s 和 0.799962 m/s |
| 录制与回放 | 约 32.15 秒录得 644 条状态消息。停掉原发布端后，订阅端收到了回放数据，其中一帧显示 X 坐标为 20.28 m |
| 收到首帧前查询 | `available=False`，坐标字段为默认值 `(0, 0, 0)` |
| 收到状态后查询 | `available=True`，一次返回约 `(14.00015, 2.0, 1.5) m` |

## 排查记录

- 整数周期除以 `1000` 会先做整数除法。用 `1000.0` 把毫秒换成秒，避免 50 ms 被算成 0 s。
- 按包名运行 Launch 时，确认 `my_first_pkg/CMakeLists.txt` 安装了同一个包内的 `launch/`。修改后重新构建并加载工作区环境。
- 回放保留消息里的 `header.stamp`。订阅端打印日志的时间来自本次运行，两者可以用于回答不同的问题。

坐标来自简单的匀速计算。实测结果覆盖 ROS 2 消息、参数和服务链路。
