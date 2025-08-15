#!/bin/bash

# TSTC USB摄像头项目 - 树莓派编译脚本
# 可在任何目录执行，自动进入项目目录进行编译

# 项目路径配置 (根据实际情况修改)
PROJECT_DIR="$HOME/tstcUSBCam"
BUILD_DIR="$PROJECT_DIR/build"

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# 打印带颜色的消息
print_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

print_header() {
    echo -e "${BLUE}================================${NC}"
    echo -e "${BLUE} TSTC USB摄像头项目编译工具${NC}"
    echo -e "${BLUE}================================${NC}"
}

# 主函数
main() {
    print_header
    
    # 检查项目目录是否存在
    if [ ! -d "$PROJECT_DIR" ]; then
        print_error "项目目录不存在: $PROJECT_DIR"
        print_info "请修改脚本中的 PROJECT_DIR 变量为正确路径"
        exit 1
    fi
    
    print_info "项目目录: $PROJECT_DIR"
    print_info "构建目录: $BUILD_DIR"
    
    # 创建build目录（如果不存在）
    if [ ! -d "$BUILD_DIR" ]; then
        print_info "创建构建目录..."
        mkdir -p "$BUILD_DIR"
        if [ $? -eq 0 ]; then
            print_success "构建目录创建成功"
        else
            print_error "构建目录创建失败"
            exit 1
        fi
    fi
    
    # 进入build目录
    print_info "进入构建目录: $BUILD_DIR"
    cd "$BUILD_DIR" || {
        print_error "无法进入构建目录"
        exit 1
    }
    
    # 执行make clean
    print_info "清理之前的编译结果..."
    if make clean > /dev/null 2>&1; then
        print_success "清理完成"
    else
        print_warning "清理失败或无需清理"
    fi
    
    # 执行make编译
    print_info "开始编译..."
    echo -e "${BLUE}编译输出:${NC}"
    echo "----------------------------------------"
    
    if make; then
        echo "----------------------------------------"
        print_success "编译完成！"
        
        # 检查可执行文件
        if [ -f "./tstc_USBCam" ]; then
            print_success "可执行文件生成成功: ./tstc_USBCam"
            
            # 显示文件信息
            file_size=$(ls -lh ./tstc_USBCam | awk '{print $5}')
            print_info "文件大小: $file_size"
            
            # 提示运行方法
            echo ""
            print_info "运行方法:"
            echo "  cd $BUILD_DIR"
            echo "  ./tstc_USBCam"
            echo ""
            print_info "或者直接运行:"
            echo "  $BUILD_DIR/tstc_USBCam"
            
        else
            print_error "可执行文件未生成"
            exit 1
        fi
    else
        echo "----------------------------------------"
        print_error "编译失败"
        print_info "请检查编译错误信息并修复"
        exit 1
    fi
}

# 显示帮助信息
show_help() {
    echo "TSTC USB摄像头项目编译工具"
    echo ""
    echo "用法: $0 [选项]"
    echo ""
    echo "选项:"
    echo "  -h, --help     显示此帮助信息"
    echo "  -c, --clean    只执行清理，不编译"
    echo "  -r, --run      编译完成后自动运行程序"
    echo ""
    echo "示例:"
    echo "  $0              # 清理并编译"
    echo "  $0 -c           # 只清理"
    echo "  $0 -r           # 编译并运行"
}

# 只清理函数
clean_only() {
    print_header
    print_info "只执行清理操作..."
    
    if [ ! -d "$BUILD_DIR" ]; then
        print_warning "构建目录不存在，无需清理"
        exit 0
    fi
    
    cd "$BUILD_DIR" || {
        print_error "无法进入构建目录"
        exit 1
    }
    
    if make clean; then
        print_success "清理完成"
    else
        print_warning "清理失败或无需清理"
    fi
}

# 编译并运行函数
build_and_run() {
    main
    
    if [ -f "$BUILD_DIR/tstc_USBCam" ]; then
        echo ""
        print_info "自动运行程序..."
        echo "========================================"
        cd "$BUILD_DIR"
        ./tstc_USBCam
    else
        print_error "可执行文件不存在，无法运行"
        exit 1
    fi
}

# 参数处理
case "$1" in
    -h|--help)
        show_help
        exit 0
        ;;
    -c|--clean)
        clean_only
        exit 0
        ;;
    -r|--run)
        build_and_run
        exit 0
        ;;
    "")
        main
        exit 0
        ;;
    *)
        print_error "未知选项: $1"
        show_help
        exit 1
        ;;
esac