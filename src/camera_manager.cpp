#include "camera_manager.h"
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

/**
 * @brief 构造函数实现 - 初始化所有成员变量
 * @note 使用初始化列表确保所有指针和文件描述符都是安全的初始值
 */
CameraManager::CameraManager() 
    : device_list_(nullptr), camera_device_(nullptr), device_fd_(-1), device_count_(0) {
}

/**
 * @brief 析构函数实现 - 清理文件描述符
 * @note 重要：设备节点的清理由线程函数负责(与父工程保持一致)
 *       这里只清理文件描述符，避免重复清理导致的问题
 */
CameraManager::~CameraManager() {
    // 只关闭设备文件描述符
    if (device_fd_ >= 0) {
        close(device_fd_);
        fprintf(stderr, "Device file descriptor closed\n");
    }
    
    // 注意：camera_device_的清理由ThreadManager的线程函数负责
    // 这与父工程的逻辑保持一致，避免重复清理
}

/**
 * @brief 发现系统中的USB摄像头设备
 * @return true 找到设备, false 未找到设备
 * @note 使用0xFFFF作为通配符查找所有USB摄像头设备
 *       这是一个简单的成功/失败判断，没有复杂的特殊情况处理
 */
bool CameraManager::discover_devices() {
    // 调用SDK函数查找设备，0xFFFF表示查找所有VID/PID
    device_count_ = TST_USBCam_DEVICE_FIND_ID(&device_list_, 0xFFFF, 0xFFFF);
    
    // 检查是否找到设备(简单的成功/失败判断)
    if (device_count_ <= 0 || device_count_ == NULL_RETURN) {
        fprintf(stderr, "No USB camera devices found\n");
        return false;
    }
    
    fprintf(stdout, "Found %d USB camera device(s)\n", device_count_);
    return true;
}

/**
 * @brief 初始化指定的摄像头设备
 * @param device_index 设备索引，默认为0(第一个设备)
 * @return true 初始化成功, false 初始化失败
 * @note 按照固定顺序执行三个步骤：
 *       1. 创建设备节点
 *       2. 打开设备文件
 *       3. 初始化视频流
 *       任何一步失败都会返回false，简单直接
 */
bool CameraManager::initialize_device(int device_index) {
    // 参数有效性检查
    if (!device_list_ || device_index >= device_count_) {
        fprintf(stderr, "Invalid device index or no devices found\n");
        return false;
    }
    
    // 步骤1: 创建设备节点
    camera_device_ = TST_USBCam_CREATE_DEVICE_POINT(device_list_[device_index]);
    if (!camera_device_) {
        fprintf(stderr, "Failed to create device point\n");
        return false;
    }
    
    // 步骤2: 打开设备文件
    if (!open_device_file(device_list_[device_index].Device_Path)) {
        fprintf(stderr, "Failed to open device file\n");
        return false;
    }
    
    // 步骤3: 初始化视频流
    return init_video_stream();
}

/**
 * @brief 配置摄像头参数(曝光控制)
 * @return true 配置成功, false 配置失败
 * @note 必须在视频流启动后调用，因为PU控制需要活跃的视频流
 *       当前只配置曝光参数，可以根据需要扩展其他参数
 */
bool CameraManager::configure_parameters() {
    if (!camera_device_) {
        fprintf(stderr, "Camera device not initialized\n");
        return false;
    }
    
    // 获取当前曝光模式(1:手动, 3:自动)
    int32_t exposure_mode;
    int32_t result = TST_USBCam_PU_Get(camera_device_, V4L2_CID_EXPOSURE_AUTO, &exposure_mode);
    if (result != SUCCESS_RETURN) {
        fprintf(stderr, "Failed to get exposure mode\n");
        return false;
    }
    
    fprintf(stderr, "Current exposure mode: %d (1=manual, 3=auto)\n", exposure_mode);
    
    // 只在手动模式下设置曝光值(与父工程逻辑一致)
    if (exposure_mode == 1) {
        // 手动模式：先获取当前曝光值，然后设置
        int32_t current_exposure;
        result = TST_USBCam_PU_Get(camera_device_, V4L2_CID_EXPOSURE_ABSOLUTE, &current_exposure);
        if (result == SUCCESS_RETURN) {
            fprintf(stderr, "Current exposure value: %d\n", current_exposure);
            
            // 设置曝光值为0(最小曝光)
            result = TST_USBCam_PU_Set(camera_device_, V4L2_CID_EXPOSURE_ABSOLUTE, 0);
            if (result != SUCCESS_RETURN) {
                fprintf(stderr, "Failed to set exposure value\n");
                return false;
            }
            fprintf(stderr, "Exposure value set to 0\n");
        }
    } else {
        // 自动模式：不设置曝光值，避免I/O错误
        fprintf(stderr, "Auto exposure mode - skipping manual exposure setting\n");
    }
    
    fprintf(stderr, "Camera parameters configured successfully\n");
    return true;
}

/**
 * @brief 打印所有发现的设备信息
 * @note 遍历设备列表，显示每个设备的详细信息
 *       包括VID、PID、厂商名称、产品名称、物理位置等
 *       这是一个纯显示函数，不修改任何状态
 */
void CameraManager::print_device_info() const {
    if (!device_list_) {
        fprintf(stderr, "No device list available\n");
        return;
    }
    
    fprintf(stdout, "\n=== USB Camera Device Information ===\n");
    for (int32_t i = 0; i < device_count_; i++) {
        fprintf(stdout, "Device %d:\n", i);
        fprintf(stdout, "  VID: %04x\n", device_list_[i].Vid);                    // 厂商ID
        fprintf(stdout, "  PID: %04x\n", device_list_[i].Pid);                    // 产品ID
        fprintf(stdout, "  BCD: %04x\n", device_list_[i].Bcd);                    // 设备版本
        fprintf(stdout, "  Manufacturer: %s\n", device_list_[i].iManufacturer);   // 厂商名称
        fprintf(stdout, "  Product: %s\n", device_list_[i].iProduct);             // 产品名称
        fprintf(stdout, "  Serial: %s\n", device_list_[i].iSerialNumber);         // 序列号
        fprintf(stdout, "  Location: %s\n", device_list_[i].location);            // 物理位置
        fprintf(stdout, "  Device Path: %s\n", device_list_[i].Device_Path);      // 设备文件路径
        fprintf(stdout, "\n");
    }
}

/**
 * @brief 打印设备支持的视频格式
 * @note 查询并显示设备支持的所有视频格式组合
 *       包括像素格式(MJPEG/YUYV等)、分辨率、帧率
 *       使用RAII管理动态分配的内存
 */
void CameraManager::print_supported_formats() const {
    if (!camera_device_) {
        fprintf(stderr, "Camera device not initialized\n");
        return;
    }
    
    // 获取支持的格式数量
    int32_t format_count = TST_USBCam_Get_Format_List_Size(camera_device_);
    if (format_count <= 0) {
        fprintf(stderr, "No supported formats found\n");
        return;
    }
    
    // 分配内存获取格式列表(使用RAII管理内存)
    Pix_Format *formats = new Pix_Format[format_count];
    TST_USBCam_Get_Format_List(camera_device_, formats);
    
    fprintf(stderr, "\n=== Supported Video Formats (%d) ===\n", format_count);
    for (int32_t i = 0; i < format_count; i++) {
        // 将32位像素格式转换为4字符标识符显示
        fprintf(stderr, "  Format %d: %C%C%C%C %dx%d @ %d fps\n", i,
               formats[i].u_PixFormat >> 0 & 0xFF,   // 格式标识符第1字节
               formats[i].u_PixFormat >> 8 & 0xFF,   // 格式标识符第2字节
               formats[i].u_PixFormat >> 16 & 0xFF,  // 格式标识符第3字节
               formats[i].u_PixFormat >> 24 & 0xFF,  // 格式标识符第4字节
               formats[i].u_Width,                   // 图像宽度
               formats[i].u_Height,                  // 图像高度
               formats[i].u_Fps);                    // 帧率
    }
    fprintf(stderr, "\n");
    
    // 清理动态分配的内存
    delete[] formats;
}

/**
 * @brief 打开设备文件
 * @param device_path 设备文件路径(如/dev/video0)
 * @return true 打开成功, false 打开失败
 * @note 以读写+非阻塞模式打开设备文件
 *       非阻塞模式确保不会在I/O操作时挂起程序
 */
bool CameraManager::open_device_file(const char* device_path) {
    if (!device_path) {
        fprintf(stderr, "Invalid device path\n");
        return false;
    }
    
    // 以读写+非阻塞模式打开设备文件
    device_fd_ = open(device_path, O_RDWR | O_NONBLOCK, 0);
    if (device_fd_ < 0) {
        fprintf(stderr, "Failed to open device file: %s\n", device_path);
        return false;
    }
    
    fprintf(stderr, "Device file opened successfully: %s (fd=%d)\n", device_path, device_fd_);
    return true;
}

/**
 * @brief 初始化视频流处理
 * @return true 初始化成功, false 初始化失败
 * @note 调用SDK的视频流初始化函数，传入设备句柄和文件描述符
 *       这是使用摄像头前的必要步骤
 */
bool CameraManager::init_video_stream() {
    if (!camera_device_ || device_fd_ < 0) {
        fprintf(stderr, "Invalid camera device or file descriptor\n");
        return false;
    }
    
    // 调用SDK初始化视频流处理
    int32_t result = TST_USBCam_Video_DEAL_WITH_INIT(camera_device_, device_fd_);
    if (result != SUCCESS_RETURN) {
        fprintf(stderr, "Video stream initialization failed with code: %d\n", result);
        return false;
    }
    
    fprintf(stderr, "Video stream initialized successfully\n");
    return true;
}