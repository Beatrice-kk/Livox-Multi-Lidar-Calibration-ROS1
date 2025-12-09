cmake_minimum_required(VERSION 3.0.2)
project(livox_automatic_calibration)

set(CMAKE_BUILD_TYPE Release)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++14")

## Find catkin and required components
find_package(catkin REQUIRED COMPONENTS
  roscpp
  rospy
  std_msgs
  sensor_msgs
  geometry_msgs
  pcl_ros
  pcl_conversions
  rosbag
  message_filters
)

## Find PCL
find_package(PCL 1.7 REQUIRED)

###################################
## catkin specific configuration ##
###################################
catkin_package(
  INCLUDE_DIRS include
  CATKIN_DEPENDS 
    roscpp 
    rospy
    std_msgs 
    sensor_msgs 
    geometry_msgs
    pcl_ros 
    pcl_conversions
    rosbag
    message_filters
)

###########
## Build ##
###########

include_directories(
  include
  ${catkin_INCLUDE_DIRS}
  ${PCL_INCLUDE_DIRS}
)

link_directories(${PCL_LIBRARY_DIRS})
add_definitions(${PCL_DEFINITIONS})

## Original offline tools
FILE(GLOB SRCS0 src/mapping/*.cpp)
FILE(GLOB SRCS1 src/calibration/*.cpp)
FILE(GLOB SRCS2 src/ransac/*.cpp)

add_executable(mapping ${SRCS0})
target_link_libraries(mapping ${PCL_LIBRARIES} ${catkin_LIBRARIES})

add_executable(calibration ${SRCS1})
target_link_libraries(calibration ${PCL_LIBRARIES} ${catkin_LIBRARIES})

add_executable(fitline ${SRCS2})
target_link_libraries(fitline ${PCL_LIBRARIES} ${catkin_LIBRARIES})

## New ROS node for automatic recording and conversion
add_executable(lidar_recorder_node 
  src/ros_nodes/lidar_recorder_node.cpp
)
target_link_libraries(lidar_recorder_node 
  ${catkin_LIBRARIES}
  ${PCL_LIBRARIES}
)

## Auto calibration manager node
add_executable(auto_calibration_manager
  src/ros_nodes/auto_calibration_manager.cpp
)
target_link_libraries(auto_calibration_manager
  ${catkin_LIBRARIES}
  ${PCL_LIBRARIES}
)

#############
## Install ##
#############

install(TARGETS 
  mapping 
  calibration 
  fitline
  lidar_recorder_node
  auto_calibration_manager
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)

install(DIRECTORY include/
  DESTINATION ${CATKIN_PACKAGE_INCLUDE_DESTINATION}
)

install(DIRECTORY launch/
  DESTINATION ${CATKIN_PACKAGE_SHARE_DESTINATION}/launch
)

install(DIRECTORY data/
  DESTINATION ${CATKIN_PACKAGE_SHARE_DESTINATION}/data
)

install(PROGRAMS
  scripts/convert_bag_to_pcd.py
  scripts/auto_calibration.py
  DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)
