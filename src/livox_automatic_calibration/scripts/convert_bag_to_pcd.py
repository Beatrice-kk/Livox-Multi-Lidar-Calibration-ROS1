#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
Convert rosbag with dual LiDAR data to synchronized PCD frames
"""

import rospy
import rosbag
from sensor_msgs.msg import PointCloud2
import sensor_msgs.point_cloud2 as pc2
import os
import sys
import numpy as np

try:
    import pcl
except ImportError:
    print("Warning: python-pcl not installed. Using alternative method.")
    pcl = None


def save_pointcloud_to_pcd(points, filename):
    """Save point cloud to PCD file"""
    if pcl is not None:
        # Use python-pcl if available
        cloud = pcl.PointCloud()
        cloud.from_array(points.astype(np.float32))
        pcl.save(cloud, filename, format='binary')
    else:
        # Fallback: use simple PCD writer
        with open(filename, 'w') as f:
            # PCD header
            f.write("# .PCD v0.7 - Point Cloud Data file format\n")
            f.write("VERSION 0.7\n")
            f.write("FIELDS x y z\n")
            f.write("SIZE 4 4 4\n")
            f.write("TYPE F F F\n")
            f.write("COUNT 1 1 1\n")
            f.write("WIDTH {}\n".format(len(points)))
            f.write("HEIGHT 1\n")
            f.write("VIEWPOINT 0 0 0 1 0 0 0\n")
            f.write("POINTS {}\n".format(len(points)))
            f.write("DATA ascii\n")
            
            for point in points:
                f.write("{} {} {}\n".format(point[0], point[1], point[2]))


def convert_bag_to_pcd(bag_file, base_topic, target_topic, output_dir, max_duration=60.0):
    """
    Convert rosbag to PCD frames
    
    Args:
        bag_file: Path to rosbag file
        base_topic: Topic name for base LiDAR
        target_topic: Topic name for target LiDAR
        output_dir: Output directory
        max_duration: Maximum duration to process (seconds)
    """
    
    # Create output directories
    base_dir = os.path.join(output_dir, "Base_LiDAR_Frames")
    target_dir = os.path.join(output_dir, "Target_LiDAR_Frames")
    
    os.makedirs(base_dir, exist_ok=True)
    os.makedirs(target_dir, exist_ok=True)
    
    print("Converting rosbag: {}".format(bag_file))
    print("Base LiDAR topic: {}".format(base_topic))
    print("Target LiDAR topic: {}".format(target_topic))
    print("Output directory: {}".format(output_dir))
    
    try:
        bag = rosbag.Bag(bag_file, 'r')
    except Exception as e:
        print("Error opening bag file: {}".format(e))
        return False
    
    # Get topics info
    info = bag.get_type_and_topic_info()
    if base_topic not in info.topics or target_topic not in info.topics:
        print("Error: Required topics not found in bag file")
        print("Available topics:")
        for topic in info.topics.keys():
            print("  - {}".format(topic))
        bag.close()
        return False
    
    # Collect messages
    base_msgs = []
    target_msgs = []
    
    start_time = None
    
    for topic, msg, t in bag.read_messages(topics=[base_topic, target_topic]):
        if start_time is None:
            start_time = t.to_sec()
        
        elapsed = t.to_sec() - start_time
        if elapsed > max_duration:
            break
        
        if topic == base_topic:
            base_msgs.append((t.to_sec(), msg))
        elif topic == target_topic:
            target_msgs.append((t.to_sec(), msg))
    
    bag.close()
    
    print("Collected {} base LiDAR messages".format(len(base_msgs)))
    print("Collected {} target LiDAR messages".format(len(target_msgs)))
    
    # Synchronize and save
    frame_count = 100000
    saved_count = 0
    
    base_idx = 0
    target_idx = 0
    
    time_threshold = 0.05  # 50ms synchronization threshold
    
    while base_idx < len(base_msgs) and target_idx < len(target_msgs):
        base_time, base_msg = base_msgs[base_idx]
        target_time, target_msg = target_msgs[target_idx]
        
        time_diff = abs(base_time - target_time)
        
        if time_diff < time_threshold:
            # Synchronized pair found
            # Convert PointCloud2 to numpy array
            base_points = []
            target_points = []
            
            for p in pc2.read_points(base_msg, field_names=("x", "y", "z"), skip_nans=True):
                base_points.append([p[0], p[1], p[2]])
            
            for p in pc2.read_points(target_msg, field_names=("x", "y", "z"), skip_nans=True):
                target_points.append([p[0], p[1], p[2]])
            
            if len(base_points) > 0 and len(target_points) > 0:
                base_points = np.array(base_points)
                target_points = np.array(target_points)
                
                # Save PCD files
                frame_name = "{:06d}.pcd".format(frame_count)
                base_path = os.path.join(base_dir, frame_name)
                target_path = os.path.join(target_dir, frame_name)
                
                save_pointcloud_to_pcd(base_points, base_path)
                save_pointcloud_to_pcd(target_points, target_path)
                
                frame_count += 1
                saved_count += 1
                
                if saved_count % 10 == 0:
                    print("Saved {} frame pairs...".format(saved_count))
            
            base_idx += 1
            target_idx += 1
        
        elif base_time < target_time:
            base_idx += 1
        else:
            target_idx += 1
    
    print("\nConversion completed!")
    print("Total frames saved: {}".format(saved_count))
    print("Base LiDAR frames: {}".format(base_dir))
    print("Target LiDAR frames: {}".format(target_dir))
    
    return True


if __name__ == '__main__':
    import argparse
    
    parser = argparse.ArgumentParser(description='Convert rosbag to PCD frames')
    parser.add_argument('bag_file', type=str, help='Path to rosbag file')
    parser.add_argument('--base-topic', type=str, default='/livox/base/lidar',
                        help='Base LiDAR topic (default: /livox/base/lidar)')
    parser.add_argument('--target-topic', type=str, default='/livox/target/lidar',
                        help='Target LiDAR topic (default: /livox/target/lidar)')
    parser.add_argument('--output-dir', type=str, default='/tmp/livox_calibration_data',
                        help='Output directory (default: /tmp/livox_calibration_data)')
    parser.add_argument('--max-duration', type=float, default=60.0,
                        help='Maximum duration to process in seconds (default: 60.0)')
    
    args = parser.parse_args()
    
    success = convert_bag_to_pcd(
        args.bag_file,
        args.base_topic,
        args.target_topic,
        args.output_dir,
        args.max_duration
    )
    
    sys.exit(0 if success else 1)
