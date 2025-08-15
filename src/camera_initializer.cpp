#include "camera_initializer.h"
#include "camera_manager.h"
#include "frame_processor.h"
#include "signal_handler.h"
#include "thread_manager.h"
#include "../include/USBCam_API/USBCam_API.h"
#include <stdio.h>

/**
 * @brief 初始化摄像头并验证其可用性
 * @return 摄像头设备句柄，失败返回NULL
 * @note 遵循Linus的"好品味"：
 *       - 数据结构优先：返回可用的设备句柄
 *       - 消除特殊情况：统一的初始化流程
 *       - 简洁直接：成功返回句柄，失败返回NULL
 */
void* initialize_camera_system() {
    // 步骤1: 设备发现和初始化
    static CameraManager camera;  // 静态变量确保生命周期
    
    if (!camera.discover_devices()) {
        fprintf(stderr, "[INIT ERROR] Failed to discover camera devices\n");
        return NULL;
    }
    
    camera.print_device_info();
    
    if (!camera.initialize_device()) {
        fprintf(stderr, "[INIT ERROR] Failed to initialize camera device\n");
        return NULL;
    }
    
    camera.print_supported_formats();
    
    // 步骤2: 获取设备句柄并配置信号处理
    void* camera_device = camera.get_device_handle();
    if (!camera_device) {
        fprintf(stderr, "[INIT ERROR] Invalid camera device handle\n");
        return NULL;
    }
    
    SignalHandler* signal_handler = SignalHandler::get_instance();
    signal_handler->set_camera_device(camera_device);
    
    // 步骤3: 启动视频流处理线程
    static ThreadManager thread_manager(camera_device);  // 静态变量确保生命周期
    
    if (!thread_manager.start_video_thread()) {
        fprintf(stderr, "[INIT ERROR] Failed to start video thread\n");
        return NULL;
    }
    
    // 步骤4: 启动视频流状态
    TST_USBCam_Video_STREAM_STATUS(camera_device, 1);
    
    // 步骤5: 配置摄像头参数
    if (!camera.configure_parameters()) {
        fprintf(stderr, "[INIT ERROR] Failed to configure camera parameters\n");
        return NULL;
    }
    
    // 步骤6: 验证摄像头完全就绪
    fprintf(stderr, "[INIT] Camera initialization completed, verifying readiness...\n");
    
    FrameProcessor frame_processor(camera_device, 10);
    int verification_frames = 0;
    
    while (verification_frames < 10 && frame_processor.should_continue()) {
        if (frame_processor.process_frame()) {
            verification_frames++;
        }
    }
    
    if (verification_frames < 5) {
        fprintf(stderr, "[INIT ERROR] Camera verification failed: only got %d frames\n", verification_frames);
        return NULL;
    }
    
    fprintf(stderr, "[INIT SUCCESS] Camera verified and ready (%d frames captured)\n", verification_frames);
    
    return camera_device;
}