/**
 * @file lidar_recorder_node.cpp
 * @brief ROS node to record dual LiDAR data and save as synchronized PCD frames
 */

#include <ros/ros.h>
#include <sensor_msgs/PointCloud2.h>
#include <pcl_conversions/pcl_conversions.h>
#include <pcl/point_cloud.h>
#include <pcl/point_types.h>
#include <pcl/io/pcd_io.h>
#include <message_filters/subscriber.h>
#include <message_filters/time_synchronizer.h>
#include <message_filters/sync_policies/approximate_time.h>

#include <string>
#include <sstream>
#include <iomanip>

class DualLidarRecorder
{
private:
    ros::NodeHandle nh_;
    ros::NodeHandle pnh_;
    
    // Message filters for synchronization
    message_filters::Subscriber<sensor_msgs::PointCloud2> base_lidar_sub_;
    message_filters::Subscriber<sensor_msgs::PointCloud2> target_lidar_sub_;
    
    typedef message_filters::sync_policies::ApproximateTime<sensor_msgs::PointCloud2, sensor_msgs::PointCloud2> SyncPolicy;
    typedef message_filters::Synchronizer<SyncPolicy> Synchronizer;
    boost::shared_ptr<Synchronizer> sync_;
    
    std::string base_lidar_topic_;
    std::string target_lidar_topic_;
    std::string output_dir_;
    
    int frame_count_;
    int max_frames_;
    double record_duration_;
    bool is_recording_;
    ros::Time start_time_;
    
public:
    DualLidarRecorder() : pnh_("~"), frame_count_(100000), is_recording_(false)
    {
        // Load parameters
        pnh_.param<std::string>("base_lidar_topic", base_lidar_topic_, "/livox/base/lidar");
        pnh_.param<std::string>("target_lidar_topic", target_lidar_topic_, "/livox/target/lidar");
        pnh_.param<std::string>("output_dir", output_dir_, "/tmp/livox_calibration_data");
        pnh_.param<int>("max_frames", max_frames_, 500);
        pnh_.param<double>("record_duration", record_duration_, 60.0); // 60 seconds
        
        ROS_INFO("Base LiDAR topic: %s", base_lidar_topic_.c_str());
        ROS_INFO("Target LiDAR topic: %s", target_lidar_topic_.c_str());
        ROS_INFO("Output directory: %s", output_dir_.c_str());
        ROS_INFO("Max frames: %d", max_frames_);
        ROS_INFO("Record duration: %.1f seconds", record_duration_);
        
        // Create output directories
        std::string cmd1 = "mkdir -p " + output_dir_ + "/Base_LiDAR_Frames";
        std::string cmd2 = "mkdir -p " + output_dir_ + "/Target_LiDAR_Frames";
        system(cmd1.c_str());
        system(cmd2.c_str());
        
        // Setup subscribers with message filter
        base_lidar_sub_.subscribe(nh_, base_lidar_topic_, 10);
        target_lidar_sub_.subscribe(nh_, target_lidar_topic_, 10);
        
        // Setup synchronizer
        sync_.reset(new Synchronizer(SyncPolicy(10), base_lidar_sub_, target_lidar_sub_));
        sync_->registerCallback(boost::bind(&DualLidarRecorder::syncCallback, this, _1, _2));
        
        ROS_INFO("Dual LiDAR recorder initialized. Waiting for data...");
    }
    
    void syncCallback(const sensor_msgs::PointCloud2ConstPtr& base_msg,
                      const sensor_msgs::PointCloud2ConstPtr& target_msg)
    {
        if (!is_recording_)
        {
            is_recording_ = true;
            start_time_ = ros::Time::now();
            ROS_INFO("Recording started!");
        }
        
        // Check if we should stop recording
        ros::Duration elapsed = ros::Time::now() - start_time_;
        if (elapsed.toSec() > record_duration_ || (frame_count_ - 100000) >= max_frames_)
        {
            ROS_INFO("Recording completed! Total frames: %d", frame_count_ - 100000);
            ROS_INFO("Data saved to: %s", output_dir_.c_str());
            ros::shutdown();
            return;
        }
        
        // Convert ROS messages to PCL
        pcl::PointCloud<pcl::PointXYZ>::Ptr base_cloud(new pcl::PointCloud<pcl::PointXYZ>);
        pcl::PointCloud<pcl::PointXYZ>::Ptr target_cloud(new pcl::PointCloud<pcl::PointXYZ>);
        
        pcl::fromROSMsg(*base_msg, *base_cloud);
        pcl::fromROSMsg(*target_msg, *target_cloud);
        
        // Save PCD files
        std::stringstream ss;
        ss << std::setw(6) << std::setfill('0') << frame_count_;
        std::string frame_name = ss.str() + ".pcd";
        
        std::string base_path = output_dir_ + "/Base_LiDAR_Frames/" + frame_name;
        std::string target_path = output_dir_ + "/Target_LiDAR_Frames/" + frame_name;
        
        pcl::io::savePCDFileBinary(base_path, *base_cloud);
        pcl::io::savePCDFileBinary(target_path, *target_cloud);
        
        frame_count_++;
        
        if ((frame_count_ - 100000) % 10 == 0)
        {
            ROS_INFO("Recorded %d frames (%.1f seconds elapsed)", 
                     frame_count_ - 100000, elapsed.toSec());
        }
    }
};

int main(int argc, char** argv)
{
    ros::init(argc, argv, "lidar_recorder_node");
    
    DualLidarRecorder recorder;
    
    ros::spin();
    
    return 0;
}
