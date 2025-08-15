/**
 * @file main_optimized_example.cpp
 * @brief 优化后的主程序示例 - 体现Linus Torvalds的"好品味"
 * @note 核心改进：
 *       1. 分离关注点：录制和转换分开处理
 *       2. 消除I/O阻塞：录制时只做内存操作
 *       3. 简洁直接：清晰的三阶段流程
 */

#include "src/camera_initializer.h"
#include "src/optimized_video_recorder.h"
#include "src/signal_handler.h"
#include "src/video_converter.h"
#include <climits>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <time.h>
#include <unistd.h>

/**
 * @brief 生成时间戳文件名
 */
std::string generate_timestamped_filename() {
  struct timespec ts;
  clock_gettime(CLOCK_REALTIME, &ts);
  struct tm *timeinfo = localtime(&ts.tv_sec);
  char buffer[64];
  snprintf(buffer, sizeof(buffer), "video_%04d%02d%02d_%02d%02d%02d_%03ld.mp4",
           timeinfo->tm_year + 1900, timeinfo->tm_mon + 1, timeinfo->tm_mday,
           timeinfo->tm_hour, timeinfo->tm_min, timeinfo->tm_sec,
           ts.tv_nsec / 1000000); // 毫秒精度
  return std::string(buffer);
}

/**
 * @brief 获取程序所在目录的绝对路径
 */
std::string get_program_directory(const char *argv0) {
  char resolved_path[PATH_MAX];
  char *real_path = realpath(argv0, resolved_path);
  if (real_path) {
    std::string path(real_path);
    size_t last_slash = path.find_last_of('/');
    if (last_slash != std::string::npos) {
      return path.substr(0, last_slash);
    }
  }
  return "."; // fallback to current directory
}

/**
 * @brief 主函数 - Linus式"好品味"：三阶段清晰流程
 */
int main(int argc, char *argv[]) {
  // ========== 阶段0: 路径初始化 ==========
  std::string program_dir = get_program_directory(argv[0]);
  std::string project_root = program_dir + "/..";
  std::string temp_frames_dir = program_dir + "/temp_frames";
  std::string mp4_output_dir = project_root + "/mp4_video";

  fprintf(stderr, "Program directory: %s\n", program_dir.c_str());
  fprintf(stderr, "Project root: %s\n", project_root.c_str());
  fprintf(stderr, "Temp frames: %s\n", temp_frames_dir.c_str());
  fprintf(stderr, "MP4 output: %s\n", mp4_output_dir.c_str());

  // ========== 阶段1: 系统初始化 ==========
  SignalHandler *signal_handler = SignalHandler::get_instance();
  signal_handler->setup_signal_handlers();

  void *camera_device = initialize_camera_system();
  if (!camera_device) {
    fprintf(stderr, "Camera system initialization failed\n");
    return -1;
  }

  fprintf(stderr, "=== Camera System Initialized Successfully ===\n");
  fprintf(stderr, "Starting optimized 10-second video recording...\n");
  fprintf(stderr, "============================================\n");

  // ========== 阶段2: 高性能录制 ==========
  OptimizedVideoRecorder recorder(camera_device, 10); // 10秒录制

  int frame_count = recorder.record();
  if (frame_count <= 0) {
    fprintf(stderr, "Recording failed\n");
    return -1;
  }

  fprintf(stderr, "Recording statistics:\n");
  fprintf(stderr, "  Frames captured: %d\n", frame_count);
  fprintf(stderr, "  Actual duration: %.2fs\n", recorder.get_actual_duration());
  fprintf(stderr, "  Actual FPS: %.1f\n", recorder.get_actual_fps());

  // ========== 阶段3: 批量处理和转换 ==========
  fprintf(stderr, "\nStarting batch processing...\n");

  // 3.1 批量保存JPEG文件到build目录下的temp_frames
  int saved_count = recorder.save_as_jpeg_sequence(temp_frames_dir);
  if (saved_count != frame_count) {
    fprintf(stderr, "Warning: Only saved %d/%d frames\n", saved_count,
            frame_count);
  }

  // 3.2 转换为MP4 (保存到项目根目录的mp4_video目录)
  std::string mp4_filename =
      mp4_output_dir + "/" + generate_timestamped_filename();

  if (convert_frames_to_mp4(temp_frames_dir.c_str(), mp4_filename.c_str(),
                            30) == 0) {
    fprintf(stderr, "Video saved successfully: %s\n", mp4_filename.c_str());

    // 3.3 清理临时文件
    std::string cleanup_cmd = "rm -rf " + temp_frames_dir;
    int cleanup_result = system(cleanup_cmd.c_str());
    if (cleanup_result != 0) {
      fprintf(stderr, "Warning: Failed to cleanup temp files\n");
    }
  } else {
    fprintf(stderr, "MP4 conversion failed, JPEG frames saved in %s\n",
            temp_frames_dir.c_str());
  }

  fprintf(stderr, "Application completed successfully\n");
  return 0;
}
