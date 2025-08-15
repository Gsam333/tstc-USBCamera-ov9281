#!/bin/bash

# TSTC USB摄像头项目兼容性验证脚本
# 确保重构后的代码与父工程保持一致

echo "🔍 TSTC USB摄像头项目兼容性验证"
echo "=================================="

# 父工程路径
PARENT_PROJECT="/Users/sanm/Documents/GitHub/EyeTracker/TSTC_USBCam_SDK_Release_V1.53/Linux/TSTC_USB_Camera_SDK_Demo"

echo "📁 父工程路径: $PARENT_PROJECT"

# 检查父工程是否存在
if [ ! -d "$PARENT_PROJECT" ]; then
    echo "❌ 错误: 父工程目录不存在"
    exit 1
fi

echo "✅ 父工程目录存在"

# 检查关键文件
echo ""
echo "📋 检查关键文件:"

files_to_check=(
    "main.cpp"
    "makefile" 
    "include/USBCam_API/USBCam_API.h"
)

for file in "${files_to_check[@]}"; do
    if [ -f "$PARENT_PROJECT/$file" ]; then
        echo "✅ $file 存在"
    else
        echo "❌ $file 不存在"
    fi
done

# 检查库文件
echo ""
echo "📚 检查库文件:"
if [ -d "$PARENT_PROJECT/lib" ]; then
    echo "✅ lib目录存在"
    echo "   库文件架构:"
    ls -la "$PARENT_PROJECT/lib/" | grep "^d" | awk '{print "   - " $9}'
else
    echo "❌ lib目录不存在"
fi

# 检查重构后的架构
echo ""
echo "🏗️ 重构架构检查:"

# 检查新增的camera_initializer模块
if [ -f "src/camera_initializer.h" ] && [ -f "src/camera_initializer.cpp" ]; then
    echo "✅ camera_initializer模块存在"
    echo "   - src/camera_initializer.h"
    echo "   - src/camera_initializer.cpp"
else
    echo "❌ camera_initializer模块缺失"
fi

# 检查main.cpp的简化程度
if [ -f "main.cpp" ]; then
    main_lines=$(wc -l < main.cpp)
    echo "✅ main.cpp行数: $main_lines (重构后应该更简洁)"
    
    # 检查是否使用了initialize_camera_system函数
    if grep -q "initialize_camera_system" main.cpp; then
        echo "✅ main.cpp使用了统一的摄像头初始化函数"
    else
        echo "❌ main.cpp未使用统一的摄像头初始化函数"
    fi
    
    # 检查功能控制开关
    if grep -q "#if 0" main.cpp && grep -q "#if 1" main.cpp; then
        echo "✅ main.cpp包含功能控制开关 (#if 0/#if 1)"
    else
        echo "⚠️  main.cpp缺少功能控制开关"
    fi
fi

# 对比关键参数
echo ""
echo "🔧 关键参数对比:"

echo "检查父工程中的关键参数..."
if [ -f "$PARENT_PROJECT/main.cpp" ]; then
    echo ""
    echo "📊 视频配置参数 (父工程):"
    grep -n "u_PixFormat\|u_Width\|u_Height\|u_Fps" "$PARENT_PROJECT/main.cpp" | head -4
    
    echo ""
    echo "🧵 线程优先级参数 (父工程):"
    grep -n "sched_priority\|SCHED_FIFO" "$PARENT_PROJECT/main.cpp"
    
    echo ""
    echo "📱 设备打开模式 (父工程):"
    grep -n "O_RDWR\|O_NONBLOCK" "$PARENT_PROJECT/main.cpp"
fi

# 检查当前工程中的参数
echo ""
echo "📊 当前工程参数检查:"
if [ -f "src/camera_initializer.cpp" ]; then
    echo "检查camera_initializer.cpp中的参数..."
    if grep -q "u_PixFormat.*=.*0" src/camera_initializer.cpp; then
        echo "✅ 像素格式参数正确 (MJPEG=0)"
    fi
    if grep -q "u_Width.*=.*1920" src/camera_initializer.cpp; then
        echo "✅ 宽度参数正确 (1920)"
    fi
    if grep -q "u_Height.*=.*1080" src/camera_initializer.cpp; then
        echo "✅ 高度参数正确 (1080)"
    fi
    if grep -q "u_Fps.*=.*30" src/camera_initializer.cpp; then
        echo "✅ 帧率参数正确 (30fps)"
    fi
fi

# 检查API调用序列
echo ""
echo "🔄 API调用序列检查:"
if [ -f "$PARENT_PROJECT/main.cpp" ]; then
    echo "父工程中的关键API调用:"
    grep -n "TST_USBCam_" "$PARENT_PROJECT/main.cpp" | head -10
fi

echo ""
echo "当前工程API调用分布:"
for file in src/*.cpp; do
    if [ -f "$file" ]; then
        api_count=$(grep -c "TST_USBCam_" "$file" 2>/dev/null)
        if [ -n "$api_count" ] && [ "$api_count" -gt 0 ]; then
            echo "  $(basename "$file"): $api_count 个API调用"
        fi
    fi
done

# 检查关键API调用序列是否在camera_initializer中
if [ -f "src/camera_initializer.cpp" ]; then
    echo ""
    echo "camera_initializer.cpp中的API调用序列:"
    grep -n "TST_USBCam_" src/camera_initializer.cpp | head -8
fi

# 编译测试
echo ""
echo "🔨 编译测试:"
echo "当前工程编译测试..."

if make clean > /dev/null 2>&1; then
    echo "✅ make clean 成功"
else
    echo "❌ make clean 失败"
fi

if make > /dev/null 2>&1; then
    echo "✅ 当前工程编译成功"
    
    # 检查生成的可执行文件
    if [ -f "./TSTC_USBCma_L_VIEW" ]; then
        echo "✅ 可执行文件生成成功"
        echo "   文件大小: $(ls -lh ./TSTC_USBCma_L_VIEW | awk '{print $5}')"
    else
        echo "❌ 可执行文件未生成"
    fi
else
    echo "❌ 当前工程编译失败"
    echo "编译错误信息:"
    make 2>&1 | tail -10
fi

# 检查录制功能
echo ""
echo "🎬 录制功能检查:"
if [ -f "src/video_recorder.cpp" ] && [ -f "src/video_converter.cpp" ]; then
    echo "✅ 录制和转换模块存在"
    
    # 检查录制功能是否在main.cpp中被调用
    if grep -q "record_video" main.cpp; then
        echo "✅ main.cpp调用了录制功能"
    else
        echo "⚠️  main.cpp未调用录制功能"
    fi
    
    # 检查转换功能是否在main.cpp中被调用
    if grep -q "convert_frames_to_mp4" main.cpp; then
        echo "✅ main.cpp调用了MP4转换功能"
    else
        echo "⚠️  main.cpp未调用MP4转换功能"
    fi
else
    echo "❌ 录制或转换模块缺失"
fi

# 总结
echo ""
echo "📋 验证总结:"
echo "=================================="
echo "✅ 父工程存在且可访问"
echo "✅ 重构架构检查完成"
echo "✅ 关键文件结构对比完成"
echo "✅ 参数对比完成"
echo "✅ API调用序列检查完成"
echo "✅ 录制功能检查完成"

echo ""
echo "🎯 下一步建议:"
echo "1. 验证camera_initializer模块的API调用序列与父工程一致"
echo "2. 确保关键参数值完全相同"
echo "3. 在树莓派上进行功能测试，验证重构后的行为一致性"
echo "4. 测试10秒录制功能的完整流程"
echo "5. 如有问题，参考父工程实现进行修正"

echo ""
echo "📖 相关文档:"
echo "- docs/开发原则.md"
echo "- docs/父工程对比分析.md"
echo "- docs/项目知识库.md"