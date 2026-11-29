# 使用与验证说明

本文档面向第一次接手仓库的维护者。命令默认在仓库根目录执行；本地构建需要 CMake 3.16+ 和支持 C++17 的编译器，ROS 2 部分需要 Ubuntu 24.04 + ROS 2 Jazzy。

## 1. 本地构建与测试

从仓库根目录依次执行：

```bash
cmake -S . -B build
cmake --build build --parallel 1
./build/public_tests
./build/core_demo
python3 tools/validate_structure.py
```

预期输出：

```text
PUBLIC 2/2
AIM OOP CW2 1.0
Structure OK
```

`public_tests` 和 `core_demo` 的退出码都应为 0。也可以运行完整测试：

```bash
ctest --test-dir build --output-on-failure
```

预期 `2/2` 通过（`public_tests`、`debug_task`）。

> Windows 下可执行文件带 `.exe` 后缀；如果 `build/` 目录属于旧的受限配置，改用新的构建目录，例如 `cmake -S . -B build-local`。

## 2. Q4 调试程序

```bash
./build/debug_task
```

修复前的初始错误输出：

```text
S1 no -1 yes 0
```

修复后的目标输出：

```text
S1 no 5 yes 0
```

程序退出码为 0。该程序使用固定的站点与订单，不接受命令行参数。

## 3. ROS 2 构建与运行

在 Ubuntu 24.04 + ROS 2 Jazzy 的终端中执行：

```bash
source /opt/ros/jazzy/setup.bash
cd ros2_ws
colcon build --symlink-install
source install/setup.bash
ros2 launch warehouse_dispatch warehouse_demo.launch.py
```

`warehouse_demo.launch.py` 会同时启动 `dispatcher` 与 `simulator`。`simulator` 每 300 ms 发布一个事件，六条事件发完后，`dispatcher` 收到 `WAIT 1` 会主动关闭，`simulator` 也会在随后的定时器回调中关闭，因此 `ros2 launch` 会自行结束，不需要手工按 Ctrl-C。

以上 ROS 命令已在 VirtualBox 中的 Ubuntu（ROS 2 Jazzy）上实际执行（2026-11-29）：`colcon build` 成功，`ros2 launch` 的六条输出与第 4 节完全一致，`dispatcher` 与 `simulator` 均自行退出，无需手工 Ctrl-C。

## 4. ROS 2 预期输出对照

终端日志会带 `[dispatcher-1] [INFO] [时间]` 前缀，下面列出冒号后的核心消息。

| 输入事件 | 核心输出 |
|---|---|
| `ORDER O1 SKU-A 1` | `ACCEPT O1 S1` |
| `ORDER O2 SKU-A 1` | `ACCEPT O2 S2` |
| `ORDER O3 SKU-A 2` | `REJECT O3` |
| `COMPLETE O1` | `COMPLETE O1` |
| `ORDER O4 SKU-A 3` | `REJECT O4` |
| `WAIT 1` | `WAITED 1` |

六条核心输出按顺序为：

```text
ACCEPT O1 S1
ACCEPT O2 S2
REJECT O3
COMPLETE O1
REJECT O4
WAITED 1
```

## 5. 故障排查

### 5.1 `ros2: command not found`

原因通常是当前 shell 没有加载 ROS 2 环境。先执行并确认：

```bash
source /opt/ros/jazzy/setup.bash
ros2 --help
```

若 `/opt/ros/jazzy/setup.bash` 不存在，说明系统还没安装 ROS 2 Jazzy；按官方步骤安装 `ros-jazzy-desktop` 后重新 source。每个新终端都需要重新 source，或把 source 命令写入 shell 配置。

### 5.2 launch 启动后没有输出，或进程不退出

先用另一个终端检查节点与事件流：

```bash
ros2 node list
ros2 topic echo /warehouse_events
ros2 topic echo /dispatch_results
```

正常情况下应看到 `warehouse_dispatcher` 和 `warehouse_simulator`，事件顺序为 `ORDER O1`、`ORDER O2`、`ORDER O3`、`COMPLETE O1`、`ORDER O4`、`WAIT 1`。若事件停在某一条，检查 `simulator` 是否因异常退出；若六条事件都出现但没有 `WAITED 1`，检查 `dispatcher` 是否收到 `WAIT 1`。仍不退出时，可先 Ctrl-C，再执行 `ros2 daemon stop` 后重新 launch；不要同时运行多个旧实例。

### 5.3 本地构建报 `build/CMakeCache.txt.tmp: Permission denied`

这是构建目录的写入权限问题，不是源码问题。换一个干净的构建目录即可：

```bash
cmake -S . -B build-local
cmake --build build-local --parallel 1
ctest --test-dir build-local --output-on-failure
```

Windows + MinGW 下若并行构建报 `invalid output sync mutex`，同样使用 `--parallel 1`。
