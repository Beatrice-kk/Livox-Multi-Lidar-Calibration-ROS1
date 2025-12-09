#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
Complete automatic calibration script
"""

import rospy
from std_srvs.srv import Trigger
import sys
import time


def wait_for_recording_complete():
    """Wait for recording node to complete"""
    rospy.loginfo("Waiting for recording to complete...")
    
    # Wait for recorder node to shutdown
    timeout = 300  # 5 minutes timeout
    start_time = time.time()
    
    while not rospy.is_shutdown():
        if time.time() - start_time > timeout:
            rospy.logerr("Recording timeout!")
            return False
        
        # Check if recorder node is still running
        try:
            nodes = rospy.get_published_topics()
            # If recorder is done, it will shutdown
            time.sleep(1)
        except:
            break
    
    rospy.loginfo("Recording completed!")
    return True


def start_calibration():
    """Call calibration service"""
    rospy.loginfo("Starting calibration process...")
    
    try:
        rospy.wait_for_service('/start_calibration', timeout=10.0)
        start_calib = rospy.ServiceProxy('/start_calibration', Trigger)
        
        response = start_calib()
        
        if response.success:
            rospy.loginfo("Calibration completed successfully!")
            rospy.loginfo(response.message)
            return True
        else:
            rospy.logerr("Calibration failed: {}".format(response.message))
            return False
    
    except rospy.ServiceException as e:
        rospy.logerr("Service call failed: {}".format(e))
        return False
    except rospy.ROSException as e:
        rospy.logerr("Timeout waiting for service: {}".format(e))
        return False


def main():
    rospy.init_node('auto_calibration_script', anonymous=True)
    
    rospy.loginfo("========================================")
    rospy.loginfo("Automatic Calibration Script")
    rospy.loginfo("========================================")
    
    # Step 1: Wait for recording to complete
    if not wait_for_recording_complete():
        rospy.logerr("Recording failed!")
        return False
    
    # Step 2: Start calibration
    rospy.loginfo("\nStarting calibration pipeline...")
    if not start_calibration():
        rospy.logerr("Calibration failed!")
        return False
    
    rospy.loginfo("\n========================================")
    rospy.loginfo("ALL DONE!")
    rospy.loginfo("========================================")
    
    return True


if __name__ == '__main__':
    try:
        success = main()
        sys.exit(0 if success else 1)
    except rospy.ROSInterruptException:
        pass
