#ifndef SIGNAL_HANDLER_H
#define SIGNAL_HANDLER_H

#include <signal.h>

/**
 * @brief 信号处理器 - 负责优雅退出程序
 * @note 使用单例模式消除全局变量，遵循Linus的"好品味"原则
 *       提供统一的信号处理机制，确保程序能够优雅地响应中断信号
 */
class SignalHandler {
private:
    static SignalHandler* instance_;    ///< 单例实例指针
    static bool exit_requested_;        ///< 退出请求标志
    void* camera_device_;               ///< 摄像头设备句柄
    
    /**
     * @brief 私有构造函数 - 实现单例模式
     */
    SignalHandler() : camera_device_(nullptr) {}
    
public:
    /**
     * @brief 获取单例实例
     * @return SignalHandler实例指针
     * @note 线程安全的单例实现
     */
    static SignalHandler* get_instance();
    
    /**
     * @brief 设置信号处理函数
     * @note 注册SIGINT(Ctrl+C)和SIGQUIT信号的处理函数
     */
    void setup_signal_handlers();
    
    /**
     * @brief 设置摄像头设备句柄
     * @param device 摄像头设备句柄
     * @note 用于在信号处理时停止摄像头操作
     */
    void set_camera_device(void* device) { camera_device_ = device; }
    
    /**
     * @brief 检查是否收到退出请求
     * @return true 收到退出信号, false 未收到退出信号
     */
    static bool is_exit_requested() { return exit_requested_; }
    
    /**
     * @brief 请求程序退出
     * @note 设置退出标志，通知主循环退出
     */
    static void request_exit() { exit_requested_ = true; }
    
    /**
     * @brief 信号处理函数
     * @param signal 接收到的信号类型
     * @note 处理SIGINT和SIGQUIT信号，执行优雅退出流程
     */
    static void signal_quit_handler(int signal);
};

#endif // SIGNAL_HANDLER_H