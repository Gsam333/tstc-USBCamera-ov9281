#include "signal_handler.h"
#include "../include/USBCam_API/USBCam_API.h"
#include <stdio.h>

// 静态成员变量定义和初始化
SignalHandler* SignalHandler::instance_ = nullptr;
bool SignalHandler::exit_requested_ = false;

/**
 * @brief 获取单例实例
 * @return SignalHandler实例指针
 * @note 简单的单例实现，在多线程环境中需要考虑线程安全
 *       这里假设只在主线程中调用
 */
SignalHandler* SignalHandler::get_instance() {
    if (!instance_) {
        instance_ = new SignalHandler();
        fprintf(stderr, "SignalHandler singleton instance created\n");
    }
    return instance_;
}

/**
 * @brief 设置信号处理函数
 * @note 注册两个关键信号的处理函数：
 *       - SIGINT: 用户按Ctrl+C时发送
 *       - SIGQUIT: 用户按Ctrl+\时发送
 *       两个信号都会触发优雅退出流程
 */
void SignalHandler::setup_signal_handlers() {
    // 注册SIGINT信号处理函数(Ctrl+C)
    if (signal(SIGINT, signal_quit_handler) == SIG_ERR) {
        fprintf(stderr, "Failed to register SIGINT handler\n");
        return;
    }
    
    // 注册SIGQUIT信号处理函数(Ctrl+\)
    if (signal(SIGQUIT, signal_quit_handler) == SIG_ERR) {
        fprintf(stderr, "Failed to register SIGQUIT handler\n");
        return;
    }
    
    fprintf(stderr, "Signal handlers registered (SIGINT, SIGQUIT)\n");
    fprintf(stderr, "Press Ctrl+C to gracefully exit the program\n");
}

/**
 * @brief 信号处理函数实现
 * @param sig 接收到的信号类型
 * @note 这是信号处理的核心函数，执行以下步骤：
 *       1. 检查信号类型
 *       2. 设置退出标志
 *       3. 停止摄像头的事件循环
 *       保持简单直接，避免在信号处理函数中执行复杂操作
 */
void SignalHandler::signal_quit_handler(int sig) {
    // 只处理我们关心的信号
    if (sig != SIGINT && sig != SIGQUIT) {
        return;
    }
    
    // 显示收到的信号信息
    const char* signal_name = (sig == SIGINT) ? "SIGINT (Ctrl+C)" : "SIGQUIT (Ctrl+\\)";
    fprintf(stderr, "\nReceived %s, initiating graceful shutdown...\n", signal_name);
    
    // 获取单例实例
    SignalHandler* handler = get_instance();
    if (!handler) {
        fprintf(stderr, "Error: SignalHandler instance is null\n");
        return;
    }
    
    // 设置退出标志
    exit_requested_ = true;
    
    // 如果摄像头设备可用，停止其事件循环
    if (handler->camera_device_) {
        fprintf(stderr, "Stopping camera event loop...\n");
        TST_USBCam_EVENT_LoopMode(handler->camera_device_, 0);
    } else {
        fprintf(stderr, "No camera device to stop\n");
    }
    
    fprintf(stderr, "Graceful shutdown initiated\n");
}