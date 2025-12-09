/**
 * @file auto_calibration_manager.cpp
 * @brief Manager node to coordinate the automatic calibration pipeline
 */

#include <ros/ros.h>
#include <std_msgs/String.h>
#include <std_srvs/Trigger.h>
#include <cstdlib>
#include <string>
#include <fstream>

class AutoCalibrationManager
{
private:
    ros::NodeHandle nh_;
    ros::NodeHandle pnh_;
    
    std::string data_dir_;
    std::string pkg_path_;
    
    ros::ServiceServer start_calibration_srv_;
    ros::Publisher status_pub_;
    
public:
    AutoCalibrationManager() : pnh_("~")
    {
        pnh_.param<std::string>("data_dir", data_dir_, "/tmp/livox_calibration_data");
        pnh_.param<std::string>("pkg_path", pkg_path_, "");
        
        status_pub_ = nh_.advertise<std_msgs::String>("calibration_status", 10);
        start_calibration_srv_ = nh_.advertiseService("start_calibration", 
            &AutoCalibrationManager::startCalibrationCallback, this);
        
        ROS_INFO("Auto Calibration Manager initialized");
        ROS_INFO("Data directory: %s", data_dir_.c_str());
    }
    
    bool startCalibrationCallback(std_srvs::Trigger::Request& req,
                                  std_srvs::Trigger::Response& res)
    {
        ROS_INFO("Starting automatic calibration pipeline...");
        
        // Step 1: Check if data exists
        if (!checkDataExists())
        {
            res.success = false;
            res.message = "Error: PCD data not found in " + data_dir_;
            ROS_ERROR("%s", res.message.c_str());
            return true;
        }
        
        // Step 2: Copy data to package data directory
        publishStatus("Preparing data...");
        if (!prepareData())
        {
            res.success = false;
            res.message = "Error: Failed to prepare data";
            return true;
        }
        
        // Step 3: Run mapping
        publishStatus("Running mapping (building base LiDAR map)...");
        if (!runMapping())
        {
            res.success = false;
            res.message = "Error: Mapping failed";
            return true;
        }
        
        // Step 4: Run calibration
        publishStatus("Running calibration (aligning target LiDAR)...");
        if (!runCalibration())
        {
            res.success = false;
            res.message = "Error: Calibration failed";
            return true;
        }
        
        // Step 5: Run fitline
        publishStatus("Computing final calibration matrix...");
        if (!runFitline())
        {
            res.success = false;
            res.message = "Error: Fitline failed";
            return true;
        }
        
        publishStatus("Calibration completed successfully!");
        res.success = true;
        res.message = "Calibration completed. Check the terminal for final transformation matrix.";
        
        ROS_INFO("========================================");
        ROS_INFO("CALIBRATION COMPLETED SUCCESSFULLY!");
        ROS_INFO("========================================");
        
        return true;
    }
    
private:
    void publishStatus(const std::string& msg)
    {
        std_msgs::String status_msg;
        status_msg.data = msg;
        status_pub_.publish(status_msg);
        ROS_INFO("%s", msg.c_str());
    }
    
    bool checkDataExists()
    {
        std::string base_dir = data_dir_ + "/Base_LiDAR_Frames";
        std::string target_dir = data_dir_ + "/Target_LiDAR_Frames";
        
        std::string cmd = "ls " + base_dir + "/*.pcd 2>/dev/null | wc -l";
        FILE* pipe = popen(cmd.c_str(), "r");
        if (!pipe) return false;
        
        char buffer[128];
        std::string result = "";
        while (fgets(buffer, sizeof(buffer), pipe) != NULL)
        {
            result += buffer;
        }
        pclose(pipe);
        
        int count = std::atoi(result.c_str());
        ROS_INFO("Found %d PCD files in base LiDAR directory", count);
        
        return count > 0;
    }
    
    bool prepareData()
    {
        // Copy recorded data to package data directory
        std::string pkg_data = pkg_path_.empty() ? "../data" : pkg_path_ + "/data";
        
        std::string cmd1 = "rm -rf " + pkg_data + "/Base_LiDAR_Frames/*";
        std::string cmd2 = "rm -rf " + pkg_data + "/Target_LiDAR_Frames/*";
        std::string cmd3 = "cp " + data_dir_ + "/Base_LiDAR_Frames/*.pcd " + pkg_data + "/Base_LiDAR_Frames/ 2>/dev/null";
        std::string cmd4 = "cp " + data_dir_ + "/Target_LiDAR_Frames/*.pcd " + pkg_data + "/Target_LiDAR_Frames/ 2>/dev/null";
        
        system(cmd1.c_str());
        system(cmd2.c_str());
        int ret3 = system(cmd3.c_str());
        int ret4 = system(cmd4.c_str());
        
        return (ret3 == 0 && ret4 == 0);
    }
    
    bool runMapping()
    {
        std::string cmd = "rosrun livox_automatic_calibration mapping";
        int ret = system(cmd.c_str());
        return ret == 0;
    }
    
    bool runCalibration()
    {
        std::string cmd = "rosrun livox_automatic_calibration calibration";
        int ret = system(cmd.c_str());
        return ret == 0;
    }
    
    bool runFitline()
    {
        std::string cmd = "rosrun livox_automatic_calibration fitline";
        int ret = system(cmd.c_str());
        return ret == 0;
    }
};

int main(int argc, char** argv)
{
    ros::init(argc, argv, "auto_calibration_manager");
    
    AutoCalibrationManager manager;
    
    ROS_INFO("Auto Calibration Manager ready. Call /start_calibration service to begin.");
    
    ros::spin();
    
    return 0;
}
