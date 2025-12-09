#!/bin/bash
# Livox自动标定ROS功能包 - 设置和编译脚本

set -e

echo "=========================================="
echo "Livox双雷达自动标定 - 初始化脚本"
echo "=========================================="

# 获取脚本所在目录
SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
cd "$SCRIPT_DIR"

echo ""
echo "步骤1: 创建必要的目录结构..."
mkdir -p data/Base_LiDAR_Frames
mkdir -p data/Target_LiDAR_Frames
mkdir -p data/H-LiDAR-Map-data
mkdir -p src/ros_nodes
mkdir -p launch
mkdir -p scripts
mkdir -p rviz

echo "✓ 目录结构创建完成"

echo ""
echo "步骤2: 设置脚本执行权限..."
chmod +x scripts/*.py
chmod +x setup_and_build.sh

echo "✓ 权限设置完成"

echo ""
echo "步骤3: 检查ROS依赖..."

# 检查是否source了ROS环境
if [ -z "$ROS_DISTRO" ]; then
    echo "警告: 未检测到ROS环境!"
    echo "请先运行: source /opt/ros/YOUR_DISTRO/setup.bash"
    exit 1
fi

echo "✓ ROS环境已配置 ($ROS_DISTRO)"

echo ""
echo "步骤4: 检查功能包依赖..."

# 检查关键ROS包
REQUIRED_PKGS="pcl_ros pcl_conversions message_filters"
MISSING_PKGS=""

for pkg in $REQUIRED_PKGS; do
    if ! rospack find $pkg > /dev/null 2>&1; then
        MISSING_PKGS="$MISSING_PKGS $pkg"
    fi
done

if [ -n "$MISSING_PKGS" ]; then
    echo "缺少以下ROS包:$MISSING_PKGS"
    echo "请安装: sudo apt-get install ros-$ROS_DISTRO-pcl-ros ros-$ROS_DISTRO-pcl-conversions ros-$ROS_DISTRO-message-filters"
    exit 1
fi

echo "✓ 所有依赖已满足"

echo ""
echo "步骤5: 编译功能包..."

# 返回工作空间根目录
cd ../../..
WORKSPACE_ROOT=$(pwd)

echo "工作空间: $WORKSPACE_ROOT"
echo "开始编译..."

catkin_make --pkg livox_automatic_calibration

if [ $? -eq 0 ]; then
    echo "✓ 编译成功!"
else
    echo "✗ 编译失败!"
    exit 1
fi

echo ""
echo "步骤6: Source工作空间..."
source devel/setup.bash

echo "✓ 环境配置完成"

echo ""
echo "=========================================="
echo "初始化完成！"
echo "=========================================="
echo ""
echo "下一步操作："
echo ""
echo "1. 检查初始外参矩阵:"
echo "   nano $SCRIPT_DIR/data/Init_Matrix.txt"
echo ""
echo "2. 运行完整标定流程:"
echo "   roslaunch livox_automatic_calibration dual_lidar_with_calibration.launch"
echo ""
echo "3. 或者分步执行:"
echo "   # 终端1: 启动雷达"
echo "   roslaunch livox_ros_driver2 msg_MID360.launch"
echo ""
echo "   # 终端2: 录制数据"
echo "   roslaunch livox_automatic_calibration record_dual_lidar.launch"
echo ""
echo "   # 终端3: 运行标定"
echo "   roslaunch livox_automatic_calibration auto_calibration.launch"
echo "   rosservice call /start_calibration \"{}\""
echo ""
echo "详细文档："
echo "  - README_ROS.md     - 完整使用说明"
echo "  - QUICK_START.md    - 快速入门"
echo "  - CHANGELOG_ROS.md  - 改造说明"
echo ""
echo "=========================================="
