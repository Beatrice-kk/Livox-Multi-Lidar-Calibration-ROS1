# 快速开始指南

## 最简单的使用方法（一键式）

### 前提条件
1. 已连接双雷达（例如两个MID360）
2. 已安装livox_ros_driver2驱动
3. 已编译本功能包

### 步骤1：编译
```bash
cd ~/Nav_26_ego
catkin_make --pkg livox_automatic_calibration
source devel/setup.bash
```

### 步骤2：检查初始外参
确保 `data/Init_Matrix.txt` 文件包含合理的初始外参矩阵（当前已有默认值）

### 步骤3：运行一键标定
```bash
roslaunch livox_automatic_calibration dual_lidar_with_calibration.launch
```

**完成！** 🎉

程序会：
1. ✅ 自动启动Livox驱动
2. ✅ 自动录制60秒数据
3. ✅ 自动运行标定流程
4. ✅ 输出最终外参矩阵

## 如果你只想先启动雷达

```bash
# 终端1：启动livox驱动
roslaunch livox_ros_driver2 msg_MID360.launch

# 终端2：录制数据（60秒）
roslaunch livox_automatic_calibration record_dual_lidar.launch

# 终端3：等录制完成后，运行标定
roslaunch livox_automatic_calibration auto_calibration.launch

# 终端4：触发标定开始
rosservice call /start_calibration "{}"
```

## 自定义话题名称

如果你的雷达话题不是默认的 `/livox/lidar` 和 `/livox/lidar_1`：

```bash
roslaunch livox_automatic_calibration dual_lidar_with_calibration.launch \
  base_lidar_topic:=/your/base/topic \
  target_lidar_topic:=/your/target/topic
```

## 常用参数调整

```bash
roslaunch livox_automatic_calibration dual_lidar_with_calibration.launch \
  record_duration:=90.0 \
  max_frames:=800 \
  output_dir:=/home/user/calib_data
```

## 查看标定状态

```bash
# 查看标定状态消息
rostopic echo /calibration_status

# 查看录制的帧数
ls /tmp/livox_calibration_data/Base_LiDAR_Frames/ | wc -l
```

## 重新标定

如果需要重新标定：

```bash
# 清除旧数据
rm -rf /tmp/livox_calibration_data/*

# 重新运行
roslaunch livox_automatic_calibration dual_lidar_with_calibration.launch
```

## 注意事项

⚠️ **录制期间请：**
- 缓慢移动平台
- 尽量走"0"字形轨迹或原地旋转
- 避开移动物体
- 选择室内或地下车库等特征丰富的环境

⚠️ **确保：**
- Livox驱动配置文件中 `multi_topic` 设置为 `1`
- 双雷达时间已同步（使用HUB或PTP）
- `data/Init_Matrix.txt` 包含合理的初始外参

## 结果示例

标定完成后，终端会输出类似：

```
========================================
CALIBRATION COMPLETED SUCCESSFULLY!
========================================
Result Matrix:
  0.9999  -0.0141   0.0016   0.1052
  0.0141   0.9999  -0.0019   0.1082
 -0.0016   0.0019   1.0000  -0.0010
  0.0000   0.0000   0.0000   1.0000
```

这就是目标雷达到基准雷达的外参变换矩阵！
