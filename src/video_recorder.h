#ifndef VIDEO_RECORDER_H
#define VIDEO_RECORDER_H

#include "../include/USBCam_API/USBCam_API.h"

/**
 * @brief 视频录制模块
 * @note 提供视频录制功能，将视频帧保存为原始数据文件
 *       遵循Linus的"好品味"：简单直接的录制逻辑，无复杂的特殊情况
 */

/**
 * @brief 录制指定时长的视频并保存到指定目录
 * @param pUSBCam 摄像头设备句柄
 * @param duration_seconds 录制时长(秒)，默认10秒
 * @param output_dir 输出目录，默认"src/"
 * @return 0 录制成功, -1 录制失败
 * @note 录制指定时长的视频，将每一帧保存为独立的原始数据文件
 *       文件命名格式: {output_dir}/frame_XXXX.raw
 *       这是一个阻塞调用，会持续录制直到达到指定时长
 */
int record_video(void* pUSBCam, int duration_seconds = 10, const char* output_dir = "src/");

/**
 * @brief 录制10秒视频的便捷函数
 * @param pUSBCam 摄像头设备句柄
 * @return 0 录制成功, -1 录制失败
 * @note 这是record_video的便捷封装，录制10秒视频到src目录
 */
int record_10s_video(void* pUSBCam);

#endif // VIDEO_RECORDER_H