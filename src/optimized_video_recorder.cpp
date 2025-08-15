#include "optimized_video_recorder.h"
#include <time.h>
#include <stdio.h>
#include <sys/stat.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>

/**
 * @brief 构造函数 - 预分配内存避免录制时的动态分配
 */
OptimizedVideoRecorder::OptimizedVideoRecorder(void* camera_device, int duration_seconds, int estimated_fps)
    : camera_device_(camera_device), duration_seconds_(duration_seconds), start_time_(0) {
    
    // Linus式"好品味"：预分配内存，避免录制时的性能问题
    max_frames_ = duration_seconds * estimated_fps * 1.2;  // 20%缓冲
    frames_.reserve(max_frames_);
    
    fprintf(stderr, "[RECORDER] Initialized for %d seconds, estimated %zu frames\n", 
           duration_seconds_, max_frames_);
}

/**
 * @brief 析构函数 - RAII自动清理
 */
OptimizedVideoRecorder::~OptimizedVideoRecorder() {
    // FrameData的析构函数会自动清理内存
    fprintf(stderr, "[RECORDER] Cleaned up %zu frames\n", frames_.size());
}

/**
 * @brief 核心录制函数 - 体现Linus的"好品味"
 * @note 设计原则：
 *       1. 快速获取帧，立即释放SDK资源
 *       2. 内存拷贝比文件I/O快得多
 *       3. 批量处理比逐个处理效率高
 */
int OptimizedVideoRecorder::record() {
    if (!camera_device_) {
        fprintf(stderr, "[RECORDER ERROR] Invalid camera device\n");
        return -1;
    }
    
    time(&start_time_);
    fprintf(stderr, "[RECORDER] Starting optimized recording for %d seconds...\n", duration_seconds_);
    
    int frame_count = 0;
    
    while (!should_stop_recording()) {
        // 步骤1: 快速获取帧
        Frame_Buffer_Data* pFrame = TST_USBCam_GET_FRAME_BUFF(camera_device_, 0);
        
        if (pFrame != NULL) {
            // 步骤2: 快速添加到内存缓冲区
            if (add_frame_fast(pFrame)) {
                frame_count++;
                
                // 每100帧显示一次进度
                if (frame_count % 100 == 0) {
                    double elapsed = difftime(time(nullptr), start_time_);
                    fprintf(stderr, "[RECORDER] %d frames in %.1fs (%.1f fps)\n", 
                           frame_count, elapsed, frame_count / elapsed);
                }
            } else {
                fprintf(stderr, "[RECORDER WARNING] Buffer full, stopping early\n");
                TST_USBCam_SAVE_FRAME_RES(camera_device_, pFrame);
                break;
            }
            
            // 步骤3: 立即释放SDK资源 - 关键！
            TST_USBCam_SAVE_FRAME_RES(camera_device_, pFrame);
        }
        
        // 步骤4: 最小延时，避免过度占用CPU
        usleep(100);  // 0.1ms
    }
    
    double actual_duration = difftime(time(nullptr), start_time_);
    fprintf(stderr, "[RECORDER] Recording completed: %d frames in %.2fs (%.1f fps)\n", 
           frame_count, actual_duration, frame_count / actual_duration);
    
    return frame_count;
}

/**
 * @brief 快速添加帧到内存缓冲区
 * @note Linus式设计：快速内存拷贝，无I/O阻塞
 */
bool OptimizedVideoRecorder::add_frame_fast(const Frame_Buffer_Data* pFrame) {
    if (frames_.size() >= max_frames_) {
        return false;  // 缓冲区满
    }
    
    // 创建新的帧数据
    FrameData frame_data;
    frame_data.size = pFrame->buffer.bytesused;
    frame_data.index = pFrame->index;
    frame_data.timestamp = pFrame->Frame_Time;
    
    // 快速内存拷贝 - 比文件I/O快几个数量级
    frame_data.data = new uint8_t[frame_data.size];
    memcpy(frame_data.data, pFrame->pMem, frame_data.size);
    
    // 移动到容器中
    frames_.push_back(std::move(frame_data));
    
    return true;
}

/**
 * @brief 检查是否应该停止录制
 */
bool OptimizedVideoRecorder::should_stop_recording() const {
    if (start_time_ == 0) return false;
    
    time_t current_time;
    time(&current_time);
    
    return difftime(current_time, start_time_) >= duration_seconds_;
}

/**
 * @brief 批量保存为JPEG文件序列
 * @note 在录制完成后进行，不影响录制性能
 */
int OptimizedVideoRecorder::save_as_jpeg_sequence(const std::string& output_dir) {
    fprintf(stderr, "[RECORDER] Saving %zu frames to %s...\n", frames_.size(), output_dir.c_str());
    
    // 确保输出目录存在
    struct stat st;
    if (stat(output_dir.c_str(), &st) != 0) {
        if (mkdir(output_dir.c_str(), 0755) != 0) {
            fprintf(stderr, "[RECORDER ERROR] Failed to create directory: %s\n", strerror(errno));
            return -1;
        }
    }
    
    int saved_count = 0;
    
    for (size_t i = 0; i < frames_.size(); ++i) {
        const auto& frame = frames_[i];
        
        // 生成文件路径
        char file_path[512];
        snprintf(file_path, sizeof(file_path), "%s/frame_%04zu.jpg", output_dir.c_str(), i);
        
        // 保存JPEG数据
        FILE* file_fd = fopen(file_path, "wb");
        if (file_fd != NULL) {
            size_t written = fwrite(frame.data, 1, frame.size, file_fd);
            fclose(file_fd);
            
            if (written == frame.size) {
                saved_count++;
            } else {
                fprintf(stderr, "[RECORDER WARNING] Incomplete write for frame %zu\n", i);
            }
        } else {
            fprintf(stderr, "[RECORDER ERROR] Failed to create file: %s\n", file_path);
        }
        
        // 每100个文件显示进度
        if ((i + 1) % 100 == 0) {
            fprintf(stderr, "[RECORDER] Saved %zu/%zu frames\n", i + 1, frames_.size());
        }
    }
    
    fprintf(stderr, "[RECORDER] Saved %d/%zu frames successfully\n", saved_count, frames_.size());
    return saved_count;
}

/**
 * @brief 获取实际录制时长
 */
double OptimizedVideoRecorder::get_actual_duration() const {
    if (frames_.size() < 2) return 0.0;
    
    const auto& first = frames_.front();
    const auto& last = frames_.back();
    
    double start_sec = first.timestamp.tv_sec + first.timestamp.tv_usec / 1000000.0;
    double end_sec = last.timestamp.tv_sec + last.timestamp.tv_usec / 1000000.0;
    
    return end_sec - start_sec;
}

/**
 * @brief 获取实际帧率
 */
double OptimizedVideoRecorder::get_actual_fps() const {
    double duration = get_actual_duration();
    return duration > 0 ? frames_.size() / duration : 0.0;
}