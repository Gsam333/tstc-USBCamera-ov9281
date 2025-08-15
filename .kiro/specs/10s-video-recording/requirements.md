# Requirements Document

## Introduction

本功能为TSTC USB摄像头项目添加10秒视频录制功能，将录制的视频直接保存为MP4格式到mp4_video目录中。该功能基于现有的摄像头管理和帧处理架构，遵循Linus Torvalds的"好品味"设计原则：简洁、直接、无特殊情况。功能设计将保持与父工程API调用序列的完全一致性，确保系统稳定性。

## Requirements

### Requirement 1

**User Story:** 作为开发者，我希望能够录制10秒的视频并自动保存为MP4格式，以便快速获得可播放的视频文件。

#### Acceptance Criteria

1. WHEN 用户启动录制功能 THEN 系统 SHALL 开始录制10秒的视频流
2. WHEN 录制开始 THEN 系统 SHALL 在树莓派控制台显示录制状态和进度
3. WHEN 录制完成 THEN 系统 SHALL 自动将视频保存为MP4格式到mp4_video目录
4. WHEN 录制过程中 THEN 系统 SHALL 保持与现有帧处理逻辑的兼容性

### Requirement 2

**User Story:** 作为用户，我希望录制的视频文件有清晰的命名规则，以便管理多个录制文件。

#### Acceptance Criteria

1. WHEN 生成MP4文件 THEN 系统 SHALL 使用时间戳命名文件(格式: video_YYYYMMDD_HHMMSS.mp4)
2. WHEN mp4_video目录不存在 THEN 系统 SHALL 自动创建该目录
3. WHEN 文件名冲突 THEN 系统 SHALL 在文件名后添加序号避免覆盖
4. IF 磁盘空间不足 THEN 系统 SHALL 返回错误信息并停止录制

### Requirement 3

**User Story:** 作为开发者，我希望录制功能能够处理各种异常情况，确保系统稳定性。

#### Acceptance Criteria

1. WHEN 录制过程中摄像头断开 THEN 系统 SHALL 优雅地停止录制并保存已录制的内容
2. WHEN 录制过程中收到退出信号 THEN 系统 SHALL 完成当前录制并正常退出
3. WHEN FFmpeg不可用 THEN 系统 SHALL 提示用户安装FFmpeg并返回错误
4. WHEN 录制失败 THEN 系统 SHALL 清理临时文件并返回明确的错误信息

### Requirement 4

**User Story:** 作为用户，我希望录制的视频质量与实时预览保持一致，确保录制效果。

#### Acceptance Criteria

1. WHEN 录制视频 THEN 系统 SHALL 使用与实时流相同的分辨率(1920x1080)
2. WHEN 录制视频 THEN 系统 SHALL 使用与实时流相同的帧率(30fps)
3. WHEN 录制视频 THEN 系统 SHALL 使用与实时流相同的像素格式(MJPEG)
4. WHEN 录制完成 THEN 生成的MP4文件 SHALL 可以在标准播放器中正常播放

### Requirement 5

**User Story:** 作为开发者，我希望录制功能能够与现有架构无缝集成，不破坏现有功能。

#### Acceptance Criteria

1. WHEN 集成录制功能 THEN 系统 SHALL 保持现有的API调用序列不变
2. WHEN 录制功能运行 THEN 系统 SHALL 不影响现有的帧处理和信号处理逻辑
3. WHEN 录制功能完成 THEN 系统 SHALL 能够继续正常的帧处理流程
4. IF 录制功能出错 THEN 系统 SHALL 不影响主程序的稳定运行