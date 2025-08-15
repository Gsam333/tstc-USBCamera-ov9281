100万黑白420帧USBcmera-ov9281

include-----
lib---------------------------------库
	aarch64-------------------------ARM 64平台
TSTC_USBCam_API.chm-----------------接口说明


开发环境搭建：
	sudo apt update
	sudo apt install cmake -y
	sudo apt install g++ -y
	sudo apt install libudev-dev -y
	sudo apt install libusb-1.0-0-dev -y
	sudo apt install ffmpeg -y          # 用于MP4视频转换
	
编译方法：
1、创建并进入build目录
	mkdir -p build
	cd build
2、清理和编译
	make clean
	make
3、运行可执行文件
	./tstc_USBCam

验证FFmpeg安装：
	ffmpeg -version

项目功能：
- USB摄像头设备管理和视频流获取
- 10秒视频录制功能 (MJPEG格式保存为.jpg帧文件)
- 自动MP4格式转换 (使用FFmpeg将.jpg帧序列转换为MP4)
- 时间戳文件命名
- 临时文件自动清理

数据结构关键理解：
- Frame_Buffer_Data.pMem指向JPEG压缩数据，不是原始像素
- u_PixFormat=0表示MJPEG格式，应保存为.jpg文件
- SDK内存管理：获取帧后必须立即释放资源
- 优化方案：内存缓冲区避免I/O阻塞，提高录制稳定性



