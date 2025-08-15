#ifndef FRAME_PROCESSOR_H
#define FRAME_PROCESSOR_H

#include "../include/USBCam_API/USBCam_API.h"

/**
 * @brief 帧处理器 - 负责视频帧的获取和处理
 * @note 遵循Linus的"好品味"：简单、直接的帧处理逻辑，无特殊情况
 *       这个类封装了视频帧的获取、处理和状态管理
 */
class FrameProcessor {
private:
    void* camera_device_;       ///< 摄像头设备句柄
    int32_t frame_count_;       ///< 已处理的帧数量
    int32_t max_frames_;        ///< 最大处理帧数
    
public:
    /**
     * @brief 构造函数
     * @param camera_device 摄像头设备句柄
     * @param max_frames 最大处理帧数，默认1000帧
     */
    FrameProcessor(void* camera_device, int32_t max_frames = 1000);
    
    /**
     * @brief 处理一帧视频数据
     * @return true 处理成功或无帧可用, false 处理失败
     * @note 获取一帧数据，处理后释放资源
     *       这是非阻塞调用，如果没有帧可用会立即返回
     */
    bool process_frame();
    
    /**
     * @brief 检查是否应该继续处理
     * @return true 应该继续, false 应该停止
     * @note 检查退出条件：信号中断或达到最大帧数
     */
    bool should_continue() const;
    
    /**
     * @brief 获取已处理的帧数量
     * @return 当前已处理的帧数
     */
    int32_t get_frame_count() const { return frame_count_; }
    
    /**
     * @brief 重置帧计数器
     * @note 将帧计数器重置为0，用于重新开始计数
     */
    void reset_frame_count() { frame_count_ = 0; }
    
private:
    /**
     * @brief 打印帧信息
     * @param frame 视频帧数据指针
     * @note 显示帧的基本信息：索引、分辨率、帧率等
     */
    void print_frame_info(const Frame_Buffer_Data* frame) const;
};

#endif // FRAME_PROCESSOR_H