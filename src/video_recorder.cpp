#include "video_recorder.h"
#include <time.h>
#include <stdio.h>
#include <sys/stat.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>

/**
 * @brief 创建输出目录(如果不存在)
 * @param dir_path 目录路径
 * @return true 目录存在或创建成功, false 创建失败
 * @note 简单的目录创建逻辑，避免复杂的错误处理
 */
static bool ensure_output_directory(const char* dir_path) {
    if (!dir_path) {
        fprintf(stderr, "Invalid directory path\n");
        return false;
    }
    
    // 检查目录是否已存在
    struct stat st;
    if (stat(dir_path, &st) == 0) {
        if (S_ISDIR(st.st_mode)) {
            return true; // 目录已存在
        } else {
            fprintf(stderr, "Path exists but is not a directory: %s\n", dir_path);
            return false;
        }
    }
    
    // 创建目录
    if (mkdir(dir_path, 0755) == 0) {
        fprintf(stderr, "Created output directory: %s\n", dir_path);
        return true;
    }
    
    fprintf(stderr, "Failed to create directory %s: %s\n", dir_path, strerror(errno));
    return false;
}

/**
 * @brief 录制指定时长的视频并保存到指定目录
 * @param pUSBCam 摄像头设备句柄
 * @param duration_seconds 录制时长(秒)
 * @param output_dir 输出目录
 * @return 0 录制成功, -1 录制失败
 * @note 执行以下步骤：
 *       1. 验证输入参数
 *       2. 确保输出目录存在
 *       3. 记录开始时间
 *       4. 循环获取和保存视频帧
 *       5. 检查录制时长
 *       6. 返回录制结果
 */
int record_video(void* pUSBCam, int duration_seconds, const char* output_dir) {
    // 步骤1: 参数验证
    if (!pUSBCam) {
        fprintf(stderr, "Invalid camera device handle\n");
        return -1;
    }
    
    if (duration_seconds <= 0) {
        fprintf(stderr, "Invalid duration: %d seconds\n", duration_seconds);
        return -1;
    }
    
    if (!output_dir) {
        output_dir = "src/"; // 使用默认目录
    }
    
    // 步骤2: 确保输出目录存在
    if (!ensure_output_directory(output_dir)) {
        return -1;
    }
    
    // 步骤3: 记录开始时间
    time_t start_time;
    time(&start_time);
    
    int frame_count = 0;
    bool recording = true;
    
    fprintf(stderr, "Starting video recording: %d seconds to %s\n", duration_seconds, output_dir);
    
    // 步骤4: 录制循环
    while (recording) {
        // 获取视频帧
        Frame_Buffer_Data* pFrame = TST_USBCam_GET_FRAME_BUFF(pUSBCam, 0);
        
        if (pFrame != NULL) {
            // 步骤5: 检查录制时长
            time_t current_time;
            time(&current_time);
            
            if (difftime(current_time, start_time) >= duration_seconds) {
                recording = false;
                fprintf(stderr, "Recording completed: %d frames in %d seconds\n", 
                       frame_count, duration_seconds);
                TST_USBCam_SAVE_FRAME_RES(pUSBCam, pFrame);
                break;
            }
            
            // 保存视频帧到文件 (MJPEG格式保存为.jpg)
            char file_path[512];
            snprintf(file_path, sizeof(file_path), "%s/frame_%04d.jpg", output_dir, frame_count);
            
            FILE* file_fd = fopen(file_path, "wb");
            if (file_fd != NULL) {
                size_t written = fwrite(pFrame->pMem, 1, pFrame->buffer.bytesused, file_fd);
                fflush(file_fd);
                fclose(file_fd);
                
                if (written == pFrame->buffer.bytesused) {
                    fprintf(stderr, "Saved frame %d: %s (%d bytes)\n", 
                           frame_count, file_path, pFrame->buffer.bytesused);
                    frame_count++;
                } else {
                    fprintf(stderr, "Failed to write complete frame %d\n", frame_count);
                }
            } else {
                fprintf(stderr, "Failed to create file: %s\n", file_path);
            }
            
            // 释放帧资源
            TST_USBCam_SAVE_FRAME_RES(pUSBCam, pFrame);
        }
        
        // 简单的延时，避免过度占用CPU
        usleep(1000); // 1ms
    }
    
    // 步骤6: 返回结果
    fprintf(stderr, "Video recording finished: %d frames saved\n", frame_count);
    return 0;
}

/**
 * @brief 录制10秒视频的便捷函数
 * @param pUSBCam 摄像头设备句柄
 * @return 0 录制成功, -1 录制失败
 * @note 这是record_video的简单封装，使用默认参数
 *       录制10秒视频到src目录
 */
int record_10s_video(void* pUSBCam) {
    fprintf(stderr, "Starting 10-second video recording...\n");
    return record_video(pUSBCam, 10, "src/");
}