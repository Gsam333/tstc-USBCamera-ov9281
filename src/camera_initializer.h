#ifndef CAMERA_INITIALIZER_H
#define CAMERA_INITIALIZER_H

/**
 * @brief 摄像头初始化器 - 封装完整的摄像头初始化流程
 * @note 遵循Linus的"好品味"原则：单一职责，消除特殊情况
 *       将复杂的初始化流程封装为一个简单的函数调用
 */

/**
 * @brief 初始化摄像头并验证其可用性
 * @return 摄像头设备句柄，失败返回NULL
 * @note 执行完整的初始化流程：
 *       1. 设备发现和初始化
 *       2. 线程启动和参数配置  
 *       3. 摄像头就绪验证
 *       成功返回可用的设备句柄，失败返回NULL
 */
void* initialize_camera_system();

#endif // CAMERA_INITIALIZER_H