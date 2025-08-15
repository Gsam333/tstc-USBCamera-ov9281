#include "video_converter.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

/**
 * @brief 检查FFmpeg是否可用
 * @return true FFmpeg可用, false FFmpeg不可用
 * @note 通过执行ffmpeg -version命令检查工具是否安装
 *       这是一个简单的可用性检查，避免复杂的版本兼容性判断
 */
bool check_ffmpeg_available() {
    fprintf(stderr, "Checking FFmpeg availability...\n");
    
    // 执行ffmpeg -version命令，重定向输出到/dev/null
    int result = system("ffmpeg -version > /dev/null 2>&1");
    
    if (result == 0) {
        fprintf(stderr, "FFmpeg is available\n");
        return true;
    } else {
        fprintf(stderr, "FFmpeg is not available or not installed\n");
        fprintf(stderr, "Please install FFmpeg to use video conversion features\n");
        return false;
    }
}

/**
 * @brief 确保输出目录存在
 * @param file_path 输出文件路径
 * @return true 目录存在或创建成功, false 创建失败
 * @note 从文件路径中提取目录部分，确保目录存在
 */
static bool ensure_output_directory_for_file(const char* file_path) {
    if (!file_path) {
        return false;
    }
    
    // 复制文件路径以便修改
    char dir_path[512];
    strncpy(dir_path, file_path, sizeof(dir_path) - 1);
    dir_path[sizeof(dir_path) - 1] = '\0';
    
    // 找到最后一个'/'，截取目录部分
    char* last_slash = strrchr(dir_path, '/');
    if (last_slash) {
        *last_slash = '\0'; // 截断，只保留目录部分
        
        // 检查目录是否存在
        struct stat st;
        if (stat(dir_path, &st) == 0) {
            return S_ISDIR(st.st_mode);
        }
        
        // 创建目录，设置为775权限，确保用户和组都有写权限
        if (mkdir(dir_path, 0775) == 0) {
            fprintf(stderr, "Created output directory: %s\n", dir_path);
            return true;
        }
        
        fprintf(stderr, "Failed to create directory %s: %s\n", dir_path, strerror(errno));
        return false;
    }
    
    return true; // 没有目录分隔符，假设当前目录
}

/**
 * @brief 检查输入目录是否包含帧文件
 * @param input_dir 输入目录路径
 * @return true 包含帧文件, false 不包含帧文件
 * @note 简单检查是否存在frame_0000.raw文件
 */
static bool check_input_frames(const char* input_dir) {
    char test_file[512];
    snprintf(test_file, sizeof(test_file), "%s/frame_0000.jpg", input_dir);
    
    struct stat st;
    if (stat(test_file, &st) == 0) {
        fprintf(stderr, "Found input frames in directory: %s\n", input_dir);
        return true;
    }
    
    fprintf(stderr, "No input frames found in directory: %s\n", input_dir);
    fprintf(stderr, "Expected file: %s\n", test_file);
    return false;
}

/**
 * @brief 将录制的原始帧转换为MP4格式
 * @param input_dir 输入目录，包含原始帧文件
 * @param output_file 输出MP4文件路径
 * @param framerate 输出视频帧率
 * @return 0 转换成功, -1 转换失败
 * @note 执行以下步骤：
 *       1. 检查FFmpeg可用性
 *       2. 验证输入文件存在
 *       3. 确保输出目录存在
 *       4. 构建FFmpeg命令
 *       5. 执行转换
 *       6. 检查转换结果
 */
int convert_frames_to_mp4(const char* input_dir, const char* output_file, int framerate) {
    // 步骤1: 参数验证
    if (!input_dir || !output_file) {
        fprintf(stderr, "Invalid input or output path\n");
        return -1;
    }
    
    if (framerate <= 0 || framerate > 120) {
        fprintf(stderr, "Invalid framerate: %d (should be 1-120)\n", framerate);
        return -1;
    }
    
    // 步骤2: 检查FFmpeg可用性
    if (!check_ffmpeg_available()) {
        return -1;
    }
    
    // 步骤3: 检查输入文件
    if (!check_input_frames(input_dir)) {
        return -1;
    }
    
    // 步骤4: 确保输出目录存在
    if (!ensure_output_directory_for_file(output_file)) {
        return -1;
    }
    
    // 步骤5: 构建FFmpeg命令 (处理MJPEG格式的帧文件，保存为.jpg)
    char command[1024];
    snprintf(command, sizeof(command),
        "ffmpeg -y -loglevel warning -framerate %d -i %s/frame_%%04d.jpg -c:v libx264 -pix_fmt yuv420p -crf 23 %s",
        framerate, input_dir, output_file);
    
    fprintf(stderr, "Starting video conversion...\n");
    fprintf(stderr, "Command: %s\n", command);
    
    // 步骤6: 执行转换
    int result = system(command);
    
    // 步骤7: 检查转换结果
    if (result == 0) {
        fprintf(stderr, "Video conversion completed successfully\n");
        fprintf(stderr, "Output file: %s\n", output_file);
        
        // 检查输出文件是否存在
        struct stat st;
        fprintf(stderr, "Checking output file: %s\n", output_file);
        if (stat(output_file, &st) == 0) {
            fprintf(stderr, "Output file size: %lld bytes\n", (long long)st.st_size);
            
            // 设置文件权限为664 (rw-rw-r--)，确保用户和组都有读写权限
            if (chmod(output_file, 0664) != 0) {
                fprintf(stderr, "Warning: Failed to set file permissions: %s\n", strerror(errno));
            } else {
                fprintf(stderr, "File permissions set to 664 (rw-rw-r--)\n");
            }
            
            // 额外验证：尝试用ls命令确认文件存在
            char ls_command[1024];
            snprintf(ls_command, sizeof(ls_command), "ls -la \"%s\"", output_file);
            fprintf(stderr, "Verifying with ls command:\n");
            system(ls_command);
            
            return 0;
        } else {
            fprintf(stderr, "Warning: Output file not found after conversion\n");
            fprintf(stderr, "stat() error: %s\n", strerror(errno));
            
            // 尝试列出输出目录内容
            char dir_path[512];
            strncpy(dir_path, output_file, sizeof(dir_path) - 1);
            dir_path[sizeof(dir_path) - 1] = '\0';
            char* last_slash = strrchr(dir_path, '/');
            if (last_slash) {
                *last_slash = '\0';
                char ls_dir_command[1024];
                snprintf(ls_dir_command, sizeof(ls_dir_command), "ls -la \"%s/\"", dir_path);
                fprintf(stderr, "Directory contents:\n");
                system(ls_dir_command);
            }
            
            return -1;
        }
    } else {
        fprintf(stderr, "Video conversion failed with exit code: %d\n", result);
        fprintf(stderr, "Please check:\n");
        fprintf(stderr, "1. FFmpeg is properly installed\n");
        fprintf(stderr, "2. Input frames are in correct format\n");
        fprintf(stderr, "3. Output directory has write permissions\n");
        return -1;
    }
}

/**
 * @brief 转换为MP4格式的便捷函数
 * @return 0 转换成功, -1 转换失败
 * @note 这是convert_frames_to_mp4的简单封装，使用默认参数：
 *       - 输入目录: src/
 *       - 输出文件: mp4_video/output.mp4
 *       - 帧率: 30fps
 */
int convert_to_mp4() {
    fprintf(stderr, "Converting frames to MP4 with default settings...\n");
    return convert_frames_to_mp4("src/", "mp4_video/output.mp4", 30);
}