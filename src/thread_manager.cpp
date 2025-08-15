#include "thread_manager.h"
#include <stdio.h>
#include <sched.h>

/**
 * @brief 构造函数实现
 * @param camera_device 摄像头设备句柄
 * @note 初始化所有成员变量，确保线程状态为安全的初始状态
 */
ThreadManager::ThreadManager(void *camera_device) 
    : camera_device_(camera_device), thread_running_(false) {
    if (!camera_device_) {
        fprintf(stderr, "Warning: ThreadManager initialized with null camera device\n");
    }
}

/**
 * @brief 析构函数实现 - 确保线程被正确停止
 * @note 遵循RAII原则，自动清理线程资源
 *       如果线程还在运行，会先停止线程再销毁对象
 */
ThreadManager::~ThreadManager() {
    if (thread_running_) {
        fprintf(stderr, "ThreadManager destructor: stopping running thread\n");
        stop_video_thread();
    }
}

/**
 * @brief 启动视频流处理线程
 * @return true 启动成功, false 启动失败
 * @note 简单的成功/失败逻辑，没有复杂的特殊情况处理
 *       如果线程已经在运行，直接返回成功
 */
bool ThreadManager::start_video_thread() {
    // 检查线程是否已经在运行
    if (thread_running_) {
        fprintf(stderr, "Video thread is already running\n");
        return true;
    }
    
    if (!camera_device_) {
        fprintf(stderr, "Cannot start thread: camera device is null\n");
        return false;
    }
    
    // 创建新线程执行视频流处理
    int result = pthread_create(&video_thread_, nullptr, video_stream_worker, camera_device_);
    if (result == 0) {
        thread_running_ = true;
        fprintf(stderr, "Video thread started successfully\n");
        return true;
    }
    
    fprintf(stderr, "Failed to create video thread, error code: %d\n", result);
    return false;
}

/**
 * @brief 停止视频流处理线程
 * @note 与父工程一致：线程已分离，只需停止事件循环
 *       不需要pthread_join，因为线程已经通过pthread_detach分离
 */
void ThreadManager::stop_video_thread() {
    if (!thread_running_) {
        fprintf(stderr, "Video thread is not running\n");
        return;
    }
    
    fprintf(stderr, "Stopping video thread...\n");
    
    // 停止SDK的事件循环(参数0表示立即停止)
    if (camera_device_) {
        TST_USBCam_EVENT_LoopMode(camera_device_, 0);
    }
    
    // 注意：不调用pthread_join，因为线程已通过pthread_detach分离
    // 分离的线程会自动清理资源
    
    thread_running_ = false;
    fprintf(stderr, "Video thread stopped successfully\n");
}

/**
 * @brief 视频流处理工作线程函数
 * @param arg 传入的摄像头设备句柄
 * @return nullptr
 * @note 严格按照父工程的逻辑实现：
 *       1. 设置实时调度策略
 *       2. 配置视频参数(1920x1080@30fps MJPEG)
 *       3. 启动视频流处理循环(阻塞调用)
 *       4. 清理资源(与父工程一致)
 */
void* ThreadManager::video_stream_worker(void* arg) {
    void* camera_device = arg;
    
    if (!camera_device) {
        fprintf(stderr, "Video worker thread: null camera device\n");
        return nullptr;
    }
    
    fprintf(stderr, "Video worker thread started\n");
    
    // 步骤1: 设置当前线程为实时调度(对应父工程的Set_Thread_attr)
    setup_realtime_scheduling();
    
    // 步骤2: 配置视频流参数(与父工程完全相同)
    Pix_Format config;
    config.u_PixFormat = 0;      // 0 = MJPEG格式
    config.u_Width = 1920;       // 视频宽度
    config.u_Height = 1080;      // 视频高度
    config.u_Fps = 30;           // 帧率30fps
    
    fprintf(stderr, "Video config: %dx%d @ %d fps, format=%d\n",
           config.u_Width, config.u_Height, config.u_Fps, config.u_PixFormat);
    
    // 步骤3: 启动视频流处理(这是阻塞调用，直到停止才返回)
    TST_USBCam_Video_DEAL_WITH(camera_device, config);
    
    // 步骤4: 清理资源(与父工程保持一致的清理顺序)
    fprintf(stderr, "Video stream ended, cleaning up resources...\n");
    TST_USBCam_Video_DEAL_WITH_UNINIT(camera_device);  // 解除视频流配置
    TST_USBCam_DELETE_DEVICE_POINT(camera_device);     // 删除设备节点
    
    fprintf(stderr, "Video worker thread exiting\n");
    return nullptr;
}

/**
 * @brief 设置实时调度策略
 * @note 为当前线程设置SCHED_FIFO调度策略和最高优先级
 *       这确保视频流处理线程能够获得最高的CPU优先级
 */
void ThreadManager::setup_realtime_scheduling() {
    pthread_attr_t attr;
    int32_t result = pthread_attr_init(&attr);
    
    if (result != 0) {
        fprintf(stderr, "Failed to initialize thread attributes: %d\n", result);
        return;
    }
    
    // 设置线程调度策略
    set_thread_policy(&attr);
    
    // 清理线程属性对象
    pthread_attr_destroy(&attr);
}

/**
 * @brief 获取并显示线程调度策略
 * @param attr 线程属性指针
 * @return 当前的调度策略类型
 * @note 用于调试目的，显示当前线程的调度策略类型
 */
int32_t ThreadManager::get_thread_policy(pthread_attr_t *attr) {
    if (!attr) {
        fprintf(stderr, "Invalid thread attributes pointer\n");
        return -1;
    }
    
    int32_t policy = 0;
    int32_t result = pthread_attr_getschedpolicy(attr, &policy);
    
    if (result != 0) {
        fprintf(stderr, "Failed to get thread policy: %d\n", result);
        return policy;
    }
    
    // 显示调度策略类型
    switch (policy) {
        case SCHED_FIFO:
            fprintf(stderr, "Thread scheduling policy: SCHED_FIFO (Real-time FIFO)\n");
            break;
        case SCHED_RR:
            fprintf(stderr, "Thread scheduling policy: SCHED_RR (Real-time Round-Robin)\n");
            break;
        case SCHED_OTHER:
            fprintf(stderr, "Thread scheduling policy: SCHED_OTHER (Normal)\n");
            break;
        default:
            fprintf(stderr, "Thread scheduling policy: UNKNOWN (%d)\n", policy);
            break;
    }
    
    return policy;
}

/**
 * @brief 设置线程调度策略为实时FIFO
 * @param attr 线程属性指针
 * @note 设置线程为SCHED_FIFO调度策略，优先级99(最高优先级)
 *       这确保视频流处理线程能够抢占其他普通线程
 */
void ThreadManager::set_thread_policy(pthread_attr_t *attr) {
    if (!attr) {
        fprintf(stderr, "Invalid thread attributes pointer\n");
        return;
    }
    
    // 显示当前策略
    get_thread_policy(attr);
    
    // 设置调度策略为FIFO
    int result = pthread_attr_setschedpolicy(attr, SCHED_FIFO);
    if (result != 0) {
        fprintf(stderr, "Failed to set SCHED_FIFO policy: %d\n", result);
        return;
    }
    
    // 设置调度参数(优先级)
    struct sched_param param;
    param.sched_priority = 99;  // 最高优先级(1-99)
    result = pthread_attr_setschedparam(attr, &param);
    if (result != 0) {
        fprintf(stderr, "Failed to set thread priority: %d\n", result);
        return;
    }
    
    // 设置继承调度策略
    result = pthread_attr_setinheritsched(attr, PTHREAD_EXPLICIT_SCHED);
    if (result != 0) {
        fprintf(stderr, "Failed to set inherit schedule: %d\n", result);
        return;
    }
    
    // 分离当前线程(使其在结束时自动清理资源)
    pthread_detach(pthread_self());
    
    fprintf(stderr, "Real-time scheduling configured: SCHED_FIFO, priority=99\n");
}