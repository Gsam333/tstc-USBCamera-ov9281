#ifndef VIDEO_CONVERTER_H
#define VIDEO_CONVERTER_H

/**
 * @brief 视频转换模块
 * @note 提供视频格式转换功能，将原始帧数据转换为标准视频格式
 *       遵循Linus的"好品味"：简单直接的转换逻辑，依赖外部工具完成复杂任务
 */

/**
 * @brief 将录制的原始帧转换为MP4格式
 * @param input_dir 输入目录，包含原始帧文件，默认"src/"
 * @param output_file 输出MP4文件路径，默认"mp4_video/output.mp4"
 * @param framerate 输出视频帧率，默认30fps
 * @return 0 转换成功, -1 转换失败
 * @note 使用FFmpeg将原始帧序列转换为MP4视频文件
 *       要求系统中已安装FFmpeg工具
 */
int convert_frames_to_mp4(const char* input_dir = "src/", 
                         const char* output_file = "mp4_video/output.mp4",
                         int framerate = 30);

/**
 * @brief 转换为MP4格式的便捷函数
 * @return 0 转换成功, -1 转换失败
 * @note 这是convert_frames_to_mp4的简单封装，使用默认参数
 *       将src目录中的帧文件转换为mp4_video/output.mp4
 */
int convert_to_mp4();

/**
 * @brief 检查FFmpeg是否可用
 * @return true FFmpeg可用, false FFmpeg不可用
 * @note 通过执行ffmpeg命令检查工具是否安装
 */
bool check_ffmpeg_available();

#endif // VIDEO_CONVERTER_H