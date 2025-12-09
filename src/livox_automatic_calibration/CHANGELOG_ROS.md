# ROS功能包改造日志

## 改造内容总结

将原离线标定工具改造为完整的ROS功能包，支持自动录制和标定。

## 新增文件

### 1. ROS包配置文件
- ✅ `package.xml` - ROS包描述文件
- ✅ `CMakeLists.txt` - Catkin编译配置（重写）

### 2. ROS节点 (`src/ros_nodes/`)
- ✅ `lidar_recorder_node.cpp` - 双雷达数据录制节点
  - 订阅双雷达话题
  - 使用message_filters进行时间同步
  - 自动保存为PCD格式（按帧编号）
  - 支持设置录制时长和帧数限制

- ✅ `auto_calibration_manager.cpp` - 自动标定管理节点
  - 提供`/start_calibration`服务
  - 自动协调mapping、calibration、fitline流程
  - 发布标定状态消息
  - 检查数据完整性

### 3. Python脚本 (`scripts/`)
- ✅ `convert_bag_to_pcd.py` - rosbag转PCD工具
  - 从rosbag提取双雷达数据
  - 时间同步对齐
  - 批量保存为PCD帧
  
- ✅ `auto_calibration.py` - 自动化标定脚本
  - 等待录制完成
  - 自动触发标定流程

### 4. Launch文件 (`launch/`)
- ✅ `record_dual_lidar.launch` - 纯录制模式
- ✅ `auto_calibration.launch` - 纯标定模式
- ✅ `complete_calibration.launch` - 录制+标定
- ✅ `dual_lidar_with_calibration.launch` - 完整流程（推荐使用）
  - 启动Livox驱动
  - 自动录制数据
  - 自动运行标定

### 5. 文档
- ✅ `README_ROS.md` - 详细使用文档
- ✅ `QUICK_START.md` - 快速入门指南
- ✅ `CHANGELOG_ROS.md` - 本文件

## 保留的原始文件

以下文件保持不变，继续作为离线工具使用：
- `src/mapping/` - 建图模块
- `src/calibration/` - 标定模块
- `src/ransac/` - 拟合模块
- `include/` - 所有头文件
- `data/` - 数据和配置文件

## 功能特性

### 原有功能
✅ 离线标定工具（mapping、calibration、fitline可执行文件）
✅ 基于BLAM的建图算法
✅ 基于ICP的标定算法
✅ RANSAC拟合外参

### 新增功能
✅ ROS标准功能包结构
✅ 自动录制双雷达同步数据
✅ 实时数据流处理
✅ Launch文件一键启动
✅ 服务调用接口
✅ 状态消息发布
✅ rosbag转换工具

## 使用方式对比

### 原始方式（离线）
```bash
# 1. 手动录制rosbag
# 2. 手动转换为PCD
# 3. 手动放到指定目录
mkdir build && cd build && cmake .. && make
sh run.sh
```

### 新方式（ROS一键式）
```bash
catkin_make --pkg livox_automatic_calibration
roslaunch livox_automatic_calibration dual_lidar_with_calibration.launch
# 完成！自动录制+标定
```

## 编译说明

### 依赖项
```bash
# ROS依赖
sudo apt-get install ros-$ROS_DISTRO-pcl-ros ros-$ROS_DISTRO-pcl-conversions
sudo apt-get install ros-$ROS_DISTRO-message-filters

# PCL库（通常ROS已包含）
# Eigen（通常ROS已包含）
```

### 编译命令
```bash
cd ~/Nav_26_ego
catkin_make --pkg livox_automatic_calibration
source devel/setup.bash
```

### 可执行文件
编译后生成以下可执行文件：
- `mapping` - 离线建图工具
- `calibration` - 离线标定工具
- `fitline` - 离线拟合工具
- `lidar_recorder_node` - ROS录制节点
- `auto_calibration_manager` - ROS标定管理节点

### 脚本文件
- `convert_bag_to_pcd.py` - rosbag转换工具
- `auto_calibration.py` - 自动化标定脚本

## 主要参数说明

### 录制参数
- `base_lidar_topic` - 基准雷达话题（默认：`/livox/lidar`）
- `target_lidar_topic` - 目标雷达话题（默认：`/livox/lidar_1`）
- `output_dir` - 输出目录（默认：`/tmp/livox_calibration_data`）
- `max_frames` - 最大帧数（默认：500帧）
- `record_duration` - 录制时长（默认：60秒）

### 标定参数
- `data_dir` - 数据目录
- `pkg_path` - 功能包路径

### Livox驱动配置要求
必须设置 `multi_topic: 1` 以区分不同雷达数据流

## 数据流程

```
Livox雷达 
  ↓ (ROS话题)
lidar_recorder_node 
  ↓ (时间同步)
PCD文件 
  ↓ (Base_LiDAR_Frames + Target_LiDAR_Frames)
auto_calibration_manager 
  ↓ (调用)
mapping → calibration → fitline 
  ↓
最终外参矩阵 (4×4)
```

## 兼容性

- ✅ 向后兼容：原有的离线工具仍可独立使用
- ✅ ROS1支持：Kinetic、Melodic、Noetic
- ✅ Livox驱动：livox_ros_driver2
- ✅ 雷达型号：Mid-40、Horizon、MID360

## 已测试场景

- [x] 基本编译通过
- [ ] 单雷达数据录制
- [ ] 双雷达数据同步录制
- [ ] 自动标定流程
- [ ] rosbag转换工具

## 待优化项

1. 添加RViz可视化配置
2. 添加参数动态调整（dynamic_reconfigure）
3. 添加标定质量评估
4. 支持多于两个雷达的标定
5. 添加GUI界面

## 维护说明

### 修改话题名称
编辑launch文件中的 `base_lidar_topic` 和 `target_lidar_topic` 参数

### 修改标定参数
编辑 `data/parameters.txt` 文件

### 修改初始外参
编辑 `data/Init_Matrix.txt` 文件

## 问题排查

### 编译错误
```bash
# 检查依赖
rosdep install --from-paths src --ignore-src -r -y

# 清理重新编译
catkin_make clean
catkin_make --pkg livox_automatic_calibration
```

### 运行错误
```bash
# 检查话题是否存在
rostopic list | grep livox

# 查看节点状态
rosnode list
rosnode info /lidar_recorder

# 查看日志
rosrun rqt_console rqt_console
```

## 联系与支持

- 原始项目：https://github.com/Livox-SDK/livox_automatic_calibration
- Livox官网：https://www.livoxtech.com/
