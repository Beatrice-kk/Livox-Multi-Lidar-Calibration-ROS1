# Livox 双雷达自动标定 ROS 功能包

这是一个完整的ROS功能包，用于Livox双雷达的自动外参标定。支持自动录制数据和标定流程。

## 功能特性

- ✅ ROS标准功能包结构
- ✅ 自动录制双雷达同步数据
- ✅ 自动转换为PCD格式
- ✅ 一键式自动标定流程
- ✅ Launch文件支持
- ✅ 可视化支持

## 依赖项

```bash
sudo apt-get install ros-$ROS_DISTRO-pcl-ros ros-$ROS_DISTRO-pcl-conversions
sudo apt-get install ros-$ROS_DISTRO-message-filters
```

## 编译

```bash
cd ~/Nav_26_ego
catkin_make --pkg livox_automatic_calibration
source devel/setup.bash
```

## 使用方法

### 方法一：完全自动化（推荐）

**一条命令完成所有流程：启动雷达 + 录制数据 + 自动标定**

```bash
# 1. 确保双雷达已连接并配置好
# 2. 编辑 Init_Matrix.txt 填入初始外参（粗略即可）
# 3. 运行完整流程
roslaunch livox_automatic_calibration dual_lidar_with_calibration.launch
```

参数说明：
- `base_lidar_topic`: 基准雷达话题（默认: `/livox/lidar`）
- `target_lidar_topic`: 目标雷达话题（默认: `/livox/lidar_1`）
- `record_duration`: 录制时长（秒，默认: 60）
- `max_frames`: 最大录制帧数（默认: 500）

**流程说明：**
1. 启动Livox驱动（需要配置好multi_topic=1）
2. 等待3秒后开始录制数据（60秒或500帧）
3. 录制完成后自动运行标定流程
4. 最终在终端输出4×4外参矩阵

### 方法二：分步执行

#### 步骤1：启动雷达驱动

```bash
# 启动Livox驱动（需要设置multi_topic=1以区分不同雷达）
roslaunch livox_ros_driver2 msg_MID360.launch
```

#### 步骤2：录制数据

在新终端中：
```bash
roslaunch livox_automatic_calibration record_dual_lidar.launch \
  base_lidar_topic:=/livox/lidar \
  target_lidar_topic:=/livox/lidar_1 \
  record_duration:=60.0 \
  output_dir:=/tmp/livox_calibration_data
```

**注意事项：**
- 录制期间请缓慢移动平台（建议"0"字形或原地旋转）
- 确保环境有丰富的几何特征（室内或地下车库最佳）
- 避免有移动物体（行人、车辆等）
- 保持缓慢平稳运动，特别是转弯时

#### 步骤3：运行标定

录制完成后，在新终端中：
```bash
# 启动标定管理器
roslaunch livox_automatic_calibration auto_calibration.launch

# 在另一个终端中触发标定
rosservice call /start_calibration "{}"
```

标定流程会自动运行：
1. Mapping - 用基准雷达建图
2. Calibration - 在地图上对齐目标雷达
3. Fitline - 计算最终外参矩阵

最终会在终端输出4×4外参变换矩阵。

### 方法三：从rosbag转换

如果已经录制了rosbag：

```bash
rosrun livox_automatic_calibration convert_bag_to_pcd.py \
  /path/to/your.bag \
  --base-topic /livox/lidar \
  --target-topic /livox/lidar_1 \
  --output-dir /tmp/livox_calibration_data \
  --max-duration 60.0
```

然后运行标定：
```bash
roslaunch livox_automatic_calibration auto_calibration.launch
rosservice call /start_calibration "{}"
```

## 配置文件

### 初始外参矩阵 (`data/Init_Matrix.txt`)

在标定前**必须**提供一个初始外参矩阵。格式为4×4齐次变换矩阵：

```
1.0 0.0 0.0 0.2
0.0 1.0 0.0 0.0
0.0 0.0 1.0 0.1
0.0 0.0 0.0 1.0
```

**如何获取初始外参：**
1. **方法1**：根据机械设计尺寸手工测量
2. **方法2**：在Livox Viewer中手动粗对齐
3. **方法3**：如果雷达固件中已写入外参，可以用单位矩阵

**精度要求：** 不需要很精确，但要能大致对齐（误差在10cm和10°以内为佳）

### SLAM参数 (`data/parameters.txt`)

包含建图和ICP的各种参数，通常不需要修改。关键参数：
- `octree_resolution`: 地图分辨率（默认0.05m）
- `grid_res`: 体素滤波分辨率（默认0.2m）
- `corr_dist`: ICP对应点最大距离（默认2.0m）

## 数据采集要求

### ⚠️ 重要提示

1. **时间同步**：双雷达数据必须时间同步（建议使用Livox HUB）
2. **运动要求**：
   - 缓慢平稳运动
   - 建议"0"字形轨迹或原地旋转
   - 转弯时大半径、慢速
3. **环境要求**：
   - 室内或地下车库最佳
   - 需要丰富的几何特征
   - 避免空旷室外场景
   - 无移动物体（行人、车辆等）
4. **传感器配置**：
   - Livox驱动需开启`multi_topic=1`
   - 建议每帧100ms（10Hz发布频率）
5. **视野要求**：
   - 两雷达可以无重叠视野
   - 但需要能扫描到相同区域（通过运动）

## 验证标定结果

### 方法1：重叠区域检查
如果双雷达有重叠视野：
1. 将标定结果写入雷达
2. 用Livox Viewer查看融合点云
3. 检查重叠区域是否有错层

### 方法2：建图验证
如果双雷达无重叠视野：
1. 用标定结果变换目标雷达点云
2. 融合两个雷达点云
3. 保存为PCD并用mapping程序建图
4. 检查建图结果是否有错层

## 输出文件

标定过程会生成以下文件：

- `data/T_Matrix.txt` - 基准雷达轨迹
- `data/H-LiDAR-Map-data/H_LiDAR_Map.pcd` - 基准雷达地图
- `data/calib_data.txt` - 每帧标定结果
- 终端输出：最终4×4外参矩阵

## 话题说明

### 订阅话题
- `/livox/lidar` - 基准雷达点云（可配置）
- `/livox/lidar_1` - 目标雷达点云（可配置）

### 发布话题
- `/calibration_status` - 标定状态信息

### 服务
- `/start_calibration` - 触发标定流程

## 常见问题

**Q: 如何确保双雷达数据同步？**
A: 使用Livox HUB硬件同步，或在launch文件中使用message_filters的ApproximateTime策略（已集成）。

**Q: 录制多长时间合适？**
A: 建议60秒左右，确保有足够的运动和场景覆盖。

**Q: 建图失败怎么办？**
A: 检查运动是否过快、环境特征是否足够、基准雷达数据质量。

**Q: 标定结果不准确？**
A: 
1. 检查初始外参是否合理
2. 增加录制时间和运动范围
3. 选择更好的标定场景（特征丰富、无动态物体）
4. 确保运动足够缓慢

**Q: 如何使用标定结果？**
A: 终端输出的4×4矩阵即为目标雷达到基准雷达的变换矩阵，可以写入雷达固件或在代码中使用。

## 原理说明

标定分三步：
1. **Mapping**: 用基准雷达做增量SLAM建图，记录每帧位姿
2. **Calibration**: 把目标雷达点云投影到地图坐标系，通过ICP与地图对齐，逐帧优化外参
3. **Fitline**: 对所有帧的外参结果做统计/拟合，输出最终矩阵

核心思想：利用基准雷达的建图和定位能力，把目标雷达当作"移动扫描仪"来估计其相对位置。

## 参考

原始项目：[Livox-SDK/livox_calibration](https://github.com/Livox-SDK/livox_automatic_calibration)

修改：增加了ROS功能包支持和自动化工作流程
