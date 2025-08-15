#include "frame_processor.h"
#include "signal_handler.h"
#include <stdio.h>

/**
 * @brief 构造函数实现
 * @param camera_device 摄像头设备句柄
 * @param max_frames 最大处理帧数，默认1000帧
 * @note 初始化所有成员变量，确保帧计数器从0开始
 */
FrameProcessor::FrameProcessor(void* camera_device, int32_t max_frames)
    : camera_device_(camera_device), frame_count_(0), max_frames_(max_frames) {
    
    if (!camera_device_) {
        fprintf(stderr, "Warning: FrameProcessor initialized with null camera device\n");
    }
    
    if (max_frames_ <= 0) {
        fprintf(stderr, "Warning: Invalid max_frames value: %d, using default 1000\n", max_frames);
        max_frames_ = 1000;
    }
    
    fprintf(stderr, "FrameProcessor initialized: max_frames=%d\n", max_frames_);
}

/**
 * @brief 处理一帧视频数据
 * @return true 处理成功或无帧可用, false 处理失败
 * @note 执行以下步骤：
 *       1. 从摄像头获取一帧数据(非阻塞)
 *       2. 如果有帧可用，处理并显示帧信息
 *       3. 释放帧资源(防止内存泄漏)
 *       4. 更新帧计数器
 */
bool FrameProcessor::process_frame() {
    if (!camera_device_) {
        fprintf(stderr, "Cannot process frame: camera device is null\n");
        return false;
    }
    
    // 步骤1: 获取视频帧(非阻塞模式，参数0表示不等待)
    Frame_Buffer_Data* frame = TST_USBCam_GET_FRAME_BUFF(camera_device_, 0);
    
    // 步骤2: 检查是否获取到帧
    if (!frame) {
        // 没有帧可用是正常情况，继续等待下一帧
        return true;
    }
    
    // 步骤3: 处理帧数据(当前只是显示信息)
    print_frame_info(frame);
    frame_count_++;
    
    // 步骤4: 释放帧资源(重要：必须调用以回收内存)
    TST_USBCam_SAVE_FRAME_RES(camera_device_, frame);
    
    return true;
}

/**
 * @brief 检查是否应该继续处理
 * @return true 应该继续, false 应该停止
 * @note 检查两个退出条件：
 *       1. 收到信号中断(用户按Ctrl+C)
 *       2. 达到最大处理帧数
 *       任何一个条件满足都会停止处理
 */
bool FrameProcessor::should_continue() const {
    // 条件1: 检查是否收到退出信号
    if (SignalHandler::is_exit_requested()) {
        fprintf(stderr, "Exit requested by signal, stopping frame processing\n");
        return false;
    }
    
    // 条件2: 检查是否达到最大帧数
    if (frame_count_ >= max_frames_) {
        fprintf(stderr, "Reached maximum frame count: %d/%d\n", frame_count_, max_frames_);
        return false;
    }
    
    // 继续处理
    return true;
}

/**
 * @brief 打印帧信息
 * @param frame 视频帧数据指针
 * @note 显示帧的关键信息：
 *       - 帧索引号
 *       - 图像分辨率(宽x高)
 *       - 帧率
 *       - 数据大小
 *       这些信息有助于调试和监控视频流状态
 */
void FrameProcessor::print_frame_info(const Frame_Buffer_Data* frame) const {
    if (!frame) {
        fprintf(stderr, "Cannot print info: frame is null\n");
        return;
    }
    
    // 显示帧的基本信息
    fprintf(stderr, "Frame #%d: %dx%d @ %d fps, size=%d bytes, format=0x%x\n",
           frame->index,                        // 帧索引
           frame->PixFormat.u_Width,            // 图像宽度
           frame->PixFormat.u_Height,           // 图像高度
           frame->PixFormat.u_Fps,              // 帧率
           frame->buffer.bytesused,             // 数据大小
           frame->PixFormat.u_PixFormat);       // 像素格式
}