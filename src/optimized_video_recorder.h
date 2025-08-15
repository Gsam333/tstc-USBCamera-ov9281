#ifndef OPTIMIZED_VIDEO_RECORDER_H
#define OPTIMIZED_VIDEO_RECORDER_H

#include "../include/USBCam_API/USBCam_API.h"
#include <vector>
#include <string>

/**
 * @brief 优化的视频录制器 - 基于Linus Torvalds的"好品味"原则
 * @note 核心设计理念：
 *       1. 数据结构优先：使用内存缓冲区避免关键路径上的I/O
 *       2. 消除特殊情况：统一的帧处理逻辑
 *       3. 简洁直接：先收集，后处理
 */
class OptimizedVideoRecorder {
private:
    struct FrameData {
        uint8_t* data;          // 帧数据
        size_t size;            // 数据大小
        uint32_t index;         // 帧索引
        struct timeval timestamp; // 时间戳
        
        FrameData() : data(nullptr), size(0), index(0) {}
        ~FrameData() { delete[] data; }
        
        // 禁用拷贝，只允许移动
        FrameData(const FrameData&) = delete;
        FrameData& operator=(const FrameData&) = delete;
        FrameData(FrameData&& other) noexcept 
            : data(other.data), size(other.size), index(other.index), timestamp(other.timestamp) {
            other.data = nullptr;
        }
    };
    
    std::vector<FrameData> frames_;
    void* camera_device_;
    size_t max_frames_;
    int duration_seconds_;
    time_t start_time_;
    
public:
    /**
     * @brief 构造函数
     * @param camera_device 摄像头设备句柄
     * @param duration_seconds 录制时长
     * @param estimated_fps 估算帧率，用于预分配内存
     */
    OptimizedVideoRecorder(void* camera_device, int duration_seconds, int estimated_fps = 30);
    
    /**
     * @brief 析构函数 - 自动清理资源
     */
    ~OptimizedVideoRecorder();
    
    /**
     * @brief 开始录制 - Linus式简洁接口
     * @return 录制的帧数，-1表示失败
     */
    int record();
    
    /**
     * @brief 保存为JPEG文件序列
     * @param output_dir 输出目录
     * @return 保存的文件数量，-1表示失败
     */
    int save_as_jpeg_sequence(const std::string& output_dir);
    
    /**
     * @brief 获取录制统计信息
     */
    size_t get_frame_count() const { return frames_.size(); }
    double get_actual_duration() const;
    double get_actual_fps() const;
    
private:
    /**
     * @brief 快速添加帧到内存缓冲区
     * @param pFrame 帧数据指针
     * @return true成功，false缓冲区满
     */
    bool add_frame_fast(const Frame_Buffer_Data* pFrame);
    
    /**
     * @brief 检查是否应该停止录制
     */
    bool should_stop_recording() const;
};

#endif // OPTIMIZED_VIDEO_RECORDER_H