# Design Document

## Overview

本设计文档描述了为TSTC USB摄像头项目添加10秒视频录制功能的技术方案。该功能将在现有的模块化架构基础上，集成视频录制和MP4转换能力，实现从视频流获取到MP4文件生成的完整工作流。

设计遵循Linus Torvalds的"好品味"原则：
- **数据结构优先**: 基于现有的Frame_Buffer_Data结构
- **消除特殊情况**: 统一的错误处理和资源管理
- **简洁直接**: 避免复杂的状态机和条件分支
- **保持兼容性**: 完全保持与父工程的API调用序列一致

## Architecture

### 系统架构图

```mermaid
graph TB
    A[Main Application] --> B[CameraManager]
    A --> C[FrameProcessor]
    A --> D[VideoRecordingService]
    
    B --> E[USB Camera API]
    C --> E
    D --> F[VideoRecorder]
    D --> G[VideoConverter]
    
    F --> H[Frame Files<br/>*.raw]
    G --> I[FFmpeg]
    I --> J[MP4 Output<br/>mp4_video/]
    
    K[SignalHandler] --> A
    K --> D
    
    subgraph "New Components"
        D
        L[RecordingSession]
        M[FileManager]
    end
    
    D --> L
    D --> M
```

### 组件交互流程

```mermaid
sequenceDiagram
    participant Main as Main Application
    participant Camera as CameraManager
    participant Service as VideoRecordingService
    participant Recorder as VideoRecorder
    participant Converter as VideoConverter
    participant FFmpeg as FFmpeg Tool
    
    Main->>Camera: initialize_device()
    Main->>Service: start_10s_recording()
    Service->>Recorder: record_frames_to_files(duration)
    
    loop duration seconds (或异常退出)
        Recorder->>Camera: TST_USBCam_GET_FRAME_BUFF()
        Camera-->>Recorder: Frame_Buffer_Data
        Recorder->>Recorder: save_frame_to_raw_file()
        Recorder->>Camera: TST_USBCam_SAVE_FRAME_RES()
    end
    
    Recorder-->>Service: frames_recorded (可能部分录制)
    Service->>Converter: convert_frames_to_mp4()
    Converter->>FFmpeg: ffmpeg -i temp_frames/frame_%04d.raw output.mp4
    FFmpeg-->>Converter: MP4 file created
    Converter-->>Service: conversion_complete
    Service->>Service: cleanup_temp_files()
    Service-->>Main: recording_session_complete
```

## Components and Interfaces

### 1. CameraInitializer (摄像头系统初始化器) - 已实现

```cpp
// src/camera_initializer.h/cpp - 统一的摄像头初始化入口
void* initialize_camera_system();  // 返回可用的设备句柄或NULL

// 实现特点：
// - 封装完整的初始化流程：设备发现、线程启动、参数配置、就绪验证
// - 使用静态变量确保对象生命周期
// - 统一的错误处理和日志输出
// - 符合Linus"好品味"：单一职责，消除特殊情况
```

### 2. 基于现有函数的录制实现 (已准备就绪)

```cpp
// 直接使用现有的record_video和convert_frames_to_mp4函数
// 在main.cpp中的实现：

// 录制10秒视频
if (record_video(camera_device, 10, "temp_frames/") == 0) {
    // 生成时间戳文件名
    char mp4_filename[256];
    snprintf(mp4_filename, sizeof(mp4_filename), 
             "mp4_video/video_%04d%02d%02d_%02d%02d%02d.mp4", ...);
    
    // 转换为MP4
    if (convert_frames_to_mp4("temp_frames/", mp4_filename, 30) == 0) {
        // 清理临时文件
        system("rm -rf temp_frames/");
    }
}
```

### 2. 基于现有函数的简单封装 (保持父工程API调用序列)

```cpp
// 直接使用现有的record_video和convert_frames_to_mp4函数
// 不引入复杂的会话管理，保持简单直接

// 时间戳文件名生成 (简单实用)
std::string generate_timestamped_mp4_filename() {
    time_t now = time(0);
    struct tm* timeinfo = localtime(&now);
    char buffer[64];
    strftime(buffer, sizeof(buffer), "video_%Y%m%d_%H%M%S.mp4", timeinfo);
    return std::string(buffer);
}

// 确保输出目录存在 (基于现有ensure_output_directory函数)
bool ensure_mp4_output_directory() {
    return ensure_output_directory("mp4_video/");
}

// 完整的录制和转换流程 (基于现有函数)
bool record_and_convert_to_mp4(void* camera_device, int duration_seconds) {
    // 步骤1: 录制原始帧 (使用现有record_video函数)
    if (record_video(camera_device, duration_seconds, "temp_frames/") != 0) {
        fprintf(stderr, "[ERROR] Failed to record video frames\n");
        return false;
    }
    
    // 步骤2: 生成输出文件名
    std::string output_file = "mp4_video/" + generate_timestamped_mp4_filename();
    
    // 步骤3: 转换为MP4 (使用现有convert_frames_to_mp4函数)
    if (convert_frames_to_mp4("temp_frames/", output_file.c_str(), 30) != 0) {
        fprintf(stderr, "[ERROR] Failed to convert to MP4\n");
        return false;
    }
    
    // 步骤4: 清理临时文件
    system("rm -rf temp_frames/");
    
    fprintf(stderr, "[SUCCESS] Video saved: %s\n", output_file.c_str());
    return true;
}
```

## Data Models

### 录制状态枚举

```cpp
// 简化状态管理，使用简单的返回值和控制台输出
// 不引入复杂的状态枚举，保持与现有代码风格一致

// 录制结果 (简单的返回值)
#define RECORDING_SUCCESS 0
#define RECORDING_FAILED -1

// 状态信息通过控制台输出，便于观察和调试
```

### 录制参数 (与父工程完全一致)

```cpp
// 直接使用父工程的参数，不引入额外的配置结构
// 保持与现有Pix_Format结构的一致性

const Pix_Format RECORDING_FORMAT = {
    .u_PixFormat = 0,    // MJPEG，与父工程相同
    .u_Width = 1920,     // 与父工程相同
    .u_Height = 1080,    // 与父工程相同  
    .u_Fps = 30          // 与父工程相同
};

// 录制参数
const int DEFAULT_DURATION = 10;           // 默认10秒
const char* TEMP_DIR = "temp_frames/";     // 临时帧目录
const char* OUTPUT_DIR = "mp4_video/";     // MP4输出目录
const int FFMPEG_FRAMERATE = 30;          // 与父工程相同的帧率
```

## Error Handling

### 简化错误处理策略 (遵循开发原则)

基于开发原则，错误处理只在控制台打印信息，不进行复杂的恢复机制：

```cpp
// 简单的错误打印，便于在控制台观察和解决问题
void print_recording_error(const char* error_type, const char* details) {
    fprintf(stderr, "[RECORDING ERROR] %s: %s\n", error_type, details);
    fprintf(stderr, "Please check the console output to resolve the issue\n");
}
```

### 错误情况处理

1. **API异常退出** (录制2秒左右退出): 
   ```cpp
   fprintf(stderr, "[WARNING] Recording terminated early after %d frames\n", frame_count);
   fprintf(stderr, "Expected duration: %d seconds, actual: %d seconds\n", expected, actual);
   ```

2. **摄像头断开**: 
   ```cpp
   fprintf(stderr, "[ERROR] Camera disconnected during recording\n");
   fprintf(stderr, "Frames recorded: %d\n", frame_count);
   ```

3. **FFmpeg不可用**: 
   ```cpp
   fprintf(stderr, "[ERROR] FFmpeg not found\n");
   fprintf(stderr, "Install: sudo apt-get install ffmpeg\n");
   ```

4. **文件写入错误**: 
   ```cpp
   fprintf(stderr, "[ERROR] Failed to write frame %d: %s\n", frame_index, strerror(errno));
   ```

5. **转换失败**: 
   ```cpp
   fprintf(stderr, "[ERROR] MP4 conversion failed\n");
   fprintf(stderr, "Raw frames saved in: %s\n", temp_directory);
   ```

## Testing Strategy

### 静态代码检查 (在macOS上进行)

使用项目根目录已有的检查脚本：

```bash
# 使用现有的检查脚本，不重复建设
./1_verify_compatibility.sh    # 兼容性验证
./2_syntax_check.sh           # 语法检查  
./3_local_dev_check.sh        # 本地开发检查
```

### 集成测试 (在树莓派上进行硬件测试)

```cpp
// 测试完整录制流程
TEST(VideoRecordingIntegrationTest, Complete10sRecording) {
    CameraManager camera;
    ASSERT_TRUE(camera.discover_devices());
    ASSERT_TRUE(camera.initialize_device());
    
    VideoRecordingService service(camera.get_device_handle());
    EXPECT_TRUE(service.start_10s_recording());
    
    // 等待录制完成
    while (service.is_recording()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    EXPECT_EQ(service.get_status(), RecordingStatus::COMPLETED);
    EXPECT_TRUE(std::filesystem::exists(service.get_current_output_file()));
}
```

### 性能测试

```cpp
// 测试录制性能
TEST(PerformanceTest, RecordingFrameRate) {
    // 验证录制过程中帧率稳定性
    // 检查内存使用情况
    // 验证文件写入速度
}
```

## Implementation Details

### 实际实现架构 (已验证成功)

**第一阶段**: 重构验证 (✅ 已完成)
```cpp
int main(int argc, char *argv[]) {
    // 1. 信号处理
    SignalHandler *signal_handler = SignalHandler::get_instance();
    signal_handler->setup_signal_handlers();

    // 2. 摄像头初始化 - 单一函数调用，消除复杂性
    void *camera_device = initialize_camera_system();
    if (!camera_device) return -1;

    // 3. 验证重构代码 - 与父工程行为一致：处理1000帧后退出
    FrameProcessor frame_processor(camera_device, 1000);
    while (frame_processor.should_continue()) {
        frame_processor.process_frame();
    }
    
    fprintf(stderr, "Processed %d frames, exiting...\n", frame_processor.get_frame_count());
    return 0;
}
```

**验证结果**: 
```
Reached maximum frame count: 1000/1000
Processed 1000 frames, exiting...
Application completed successfully
ThreadManager destructor: stopping running thread
Stopping video thread...
Video thread stopped successfully
Device file descriptor closed
```

**第二阶段**: 录制功能 (准备就绪)
```cpp
#if 1  // 将在验证通过后启用
    // 录制10秒视频到临时目录
    if (record_video(camera_device, 10, "temp_frames/") == 0) {
        // 生成时间戳文件名并转换为MP4
        // 清理临时文件
    }
#endif
```

### 录制流程实现 (与父工程流程完全一致)

保持与父工程相同的中间原始文件流程：

```cpp
// 第一阶段：录制原始帧文件 (与父工程相同)
class FrameRecorder {
private:
    void* camera_device_;
    std::string temp_directory_;
    
public:
    // 录制原始帧到临时文件 (与父工程逻辑相同)
    bool record_frames_to_files(int duration_seconds, const std::string& temp_dir);
    bool save_frame_to_file(const Frame_Buffer_Data* frame, int frame_index);
    
    // 处理异常退出情况
    bool handle_early_termination(int frames_recorded);
};

// 第二阶段：转换为MP4 (基于现有video_converter.cpp)
std::string build_ffmpeg_command(const std::string& temp_dir, 
                                const std::string& output_file) {
    std::ostringstream cmd;
    cmd << "ffmpeg -y"
        << " -framerate 30"                    // 与父工程相同的帧率
        << " -i " << temp_dir << "/frame_%04d.raw"  // 中间原始文件
        << " -c:v libx264"
        << " -preset medium"
        << " -crf 23"                          // 保持父工程画质
        << " -pix_fmt yuv420p"
        << " -movflags +faststart"
        << " " << output_file;
    return cmd.str();
}

// 完整录制流程 (两阶段，与父工程一致)
bool complete_recording_workflow(void* camera_device, int duration_seconds, 
                                const std::string& output_file) {
    // 阶段1: 录制原始帧 (与父工程相同)
    std::string temp_dir = "temp_frames/";
    FrameRecorder recorder;
    if (!recorder.record_frames_to_files(duration_seconds, temp_dir)) {
        return false;
    }
    
    // 阶段2: 转换为MP4 (基于现有video_converter.cpp)
    if (!convert_frames_to_mp4(temp_dir.c_str(), output_file.c_str(), 30)) {
        return false;
    }
    
    // 阶段3: 清理临时文件
    cleanup_temp_files(temp_dir);
    return true;
}
```

### 进度显示实现

在树莓派控制台显示录制进度：

```cpp
void display_recording_progress(const RecordingSession& session) {
    int elapsed = session.get_elapsed_seconds();
    int total = session.get_duration_seconds();
    int progress = (elapsed * 100) / total;
    
    fprintf(stderr, "\rRecording: [");
    for (int i = 0; i < 50; i++) {
        if (i < progress / 2) {
            fprintf(stderr, "=");
        } else if (i == progress / 2) {
            fprintf(stderr, ">");
        } else {
            fprintf(stderr, " ");
        }
    }
    fprintf(stderr, "] %d%% (%d/%ds, %d frames)", 
           progress, elapsed, total, session.get_frame_count());
    fflush(stderr);
}
```

## Deployment Considerations

### 系统环境

基于已有的运行环境：

```cpp
// FFmpeg已经在树莓派上可用，直接使用现有的check_ffmpeg_available()函数
// 不需要额外的依赖检查，因为本工程已经在树莓派正常运行

// 简单的目录检查即可
bool prepare_recording_environment() {
    // 确保输出目录存在 (基于现有函数)
    if (!ensure_output_directory("mp4_video/")) {
        fprintf(stderr, "[ERROR] Failed to create mp4_video directory\n");
        return false;
    }
    
    fprintf(stderr, "[INFO] Recording environment ready\n");
    return true;
}
```

### 跨平台开发流程

- **macOS开发**: 静态代码检查和语法验证
- **树莓派部署**: 完整功能测试和性能验证  
- **依赖环境**: FFmpeg已在树莓派上可用，无需额外配置

### 性能优化

1. **内存管理**: 重用帧缓冲区，避免频繁分配
2. **文件I/O**: 使用缓冲写入，减少系统调用
3. **并发处理**: 录制和转换可以并行进行(对于长时间录制)
4. **临时文件**: 使用内存映射文件提高写入性能