#ifndef THREAD_MANAGER_H
#define THREAD_MANAGER_H

#include <pthread.h>
#include "../include/USBCam_API/USBCam_API.h"

/**
 * @brief 线程管理器 - 负责视频流处理线程的创建和管理
 * @note 消除全局变量，用清晰的数据结构管理线程状态
 *       遵循Linus的"好品味"：简单的数据结构，清晰的职责分离
 */
class ThreadManager {
private:
    pthread_t video_thread_;    ///< 视频流处理线程句柄
    void *camera_device_;       ///< 摄像头设备句柄
    bool thread_running_;       ///< 线程运行状态标志
    
    /**
     * @brief 设置实时调度策略
     * @note 为当前线程设置SCHED_FIFO调度策略和最高优先级
     */
    static void setup_realtime_scheduling();
    
    /**
     * @brief 获取并显示线程调度策略
     * @param attr 线程属性指针
     * @return 当前的调度策略类型
     */
    static int32_t get_thread_policy(pthread_attr_t *attr);
    
    /**
     * @brief 设置线程调度策略为实时FIFO
     * @param attr 线程属性指针
     * @note 设置优先级为99(最高优先级)，确保视频流处理的实时性
     */
    static void set_thread_policy(pthread_attr_t *attr);
    
public:
    /**
     * @brief 构造函数
     * @param camera_device 摄像头设备句柄
     */
    ThreadManager(void *camera_device);
    
    /**
     * @brief 析构函数 - 自动停止线程并清理资源
     */
    ~ThreadManager();
    
    /**
     * @brief 启动视频流处理线程
     * @return true 启动成功, false 启动失败
     * @note 创建新线程执行视频流处理任务
     */
    bool start_video_thread();
    
    /**
     * @brief 停止视频流处理线程
     * @note 优雅地停止线程并等待其结束
     */
    void stop_video_thread();
    
    /**
     * @brief 检查线程是否正在运行
     * @return true 线程运行中, false 线程已停止
     */
    bool is_running() const { return thread_running_; }
    
    /**
     * @brief 视频流处理工作线程函数
     * @param arg 传入的摄像头设备句柄
     * @return nullptr
     * @note 这是线程的入口函数，负责配置视频参数并启动处理循环
     */
    static void* video_stream_worker(void* arg);
};

#endif // THREAD_MANAGER_H