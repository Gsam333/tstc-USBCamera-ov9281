#ifndef CAMERA_MANAGER_H
#define CAMERA_MANAGER_H

#include "../include/USBCam_API/USBCam_API.h"

/**
 * @brief 摄像头管理器 - 负责设备发现、初始化和配置
 * @note 遵循Linus的"好品味"原则：数据结构优先，消除特殊情况
 *       这个类封装了所有与USB摄像头设备相关的操作
 */
class CameraManager {
private:
    v4l2_dev_sys_data_t *device_list_;  ///< 设备列表指针
    void *camera_device_;               ///< 当前使用的摄像头设备句柄
    int32_t device_fd_;                 ///< 设备文件描述符
    int32_t device_count_;              ///< 发现的设备数量
    
public:
    /**
     * @brief 构造函数 - 初始化所有成员变量为安全状态
     */
    CameraManager();
    
    /**
     * @brief 析构函数 - 自动清理所有资源
     * @note 遵循RAII原则，确保资源不泄漏
     */
    ~CameraManager();
    
    /**
     * @brief 发现系统中的USB摄像头设备
     * @return true 找到设备, false 未找到设备
     * @note 查找所有VID/PID的USB摄像头设备
     */
    bool discover_devices();
    
    /**
     * @brief 初始化指定的摄像头设备
     * @param device_index 设备索引，默认为0(第一个设备)
     * @return true 初始化成功, false 初始化失败
     * @note 包括创建设备节点、打开设备文件、初始化视频流
     */
    bool initialize_device(int device_index = 0);
    
    /**
     * @brief 配置摄像头参数(曝光等)
     * @return true 配置成功, false 配置失败
     * @note 必须在视频流启动后调用
     */
    bool configure_parameters();
    
    /**
     * @brief 获取摄像头设备句柄
     * @return 设备句柄指针，用于其他API调用
     */
    void* get_device_handle() const { return camera_device_; }
    
    /**
     * @brief 打印所有发现的设备信息
     * @note 显示VID、PID、厂商、产品名称等信息
     */
    void print_device_info() const;
    
    /**
     * @brief 打印设备支持的视频格式
     * @note 显示像素格式、分辨率、帧率等信息
     */
    void print_supported_formats() const;
    
private:
    /**
     * @brief 打开设备文件
     * @param device_path 设备文件路径(如/dev/video0)
     * @return true 打开成功, false 打开失败
     * @note 以非阻塞模式打开设备文件
     */
    bool open_device_file(const char* device_path);
    
    /**
     * @brief 初始化视频流处理
     * @return true 初始化成功, false 初始化失败
     * @note 调用SDK的视频流初始化函数
     */
    bool init_video_stream();
};

#endif // CAMERA_MANAGER_H