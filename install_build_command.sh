#!/bin/bash

# TSTC USB摄像头项目 - 安装编译命令脚本
# 将build_tstc.sh安装为系统命令，可在任何目录执行

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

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
    echo -e "${BLUE}========================================${NC}"
    echo -e "${BLUE} TSTC USB摄像头项目 - 安装编译命令${NC}"
    echo -e "${BLUE}========================================${NC}"
}

# 检查当前目录
check_current_directory() {
    if [ ! -f "build_tstc.sh" ]; then
        print_error "在当前目录找不到 build_tstc.sh 文件"
        print_info "请确保在项目根目录执行此脚本"
        exit 1
    fi
}

# 更新脚本中的项目路径
update_project_path() {
    local current_dir=$(pwd)
    local script_file="build_tstc.sh"
    
    print_info "更新脚本中的项目路径为: $current_dir"
    
    # 创建临时文件
    local temp_file=$(mktemp)
    
    # 替换PROJECT_DIR路径
    sed "s|PROJECT_DIR=\"\$HOME/tstcUSBCam\"|PROJECT_DIR=\"$current_dir\"|g" "$script_file" > "$temp_file"
    
    if [ $? -eq 0 ]; then
        mv "$temp_file" "$script_file"
        print_success "项目路径更新成功"
    else
        print_error "项目路径更新失败"
        rm -f "$temp_file"
        exit 1
    fi
}

# 安装命令
install_command() {
    local install_dir="/usr/local/bin"
    local command_name="build-tstc"
    local script_file="build_tstc.sh"
    
    print_info "安装编译命令到系统..."
    
    # 检查是否有sudo权限
    if [ "$EUID" -ne 0 ]; then
        print_info "需要sudo权限来安装系统命令"
        
        # 复制文件到系统目录
        if sudo cp "$script_file" "$install_dir/$command_name"; then
            print_success "文件复制成功"
        else
            print_error "文件复制失败"
            exit 1
        fi
        
        # 设置执行权限
        if sudo chmod +x "$install_dir/$command_name"; then
            print_success "执行权限设置成功"
        else
            print_error "执行权限设置失败"
            exit 1
        fi
    else
        # 以root身份运行
        cp "$script_file" "$install_dir/$command_name"
        chmod +x "$install_dir/$command_name"
        print_success "命令安装完成"
    fi
    
    print_success "编译命令安装成功！"
    print_info "命令名称: $command_name"
    print_info "安装位置: $install_dir/$command_name"
}

# 验证安装
verify_installation() {
    local command_name="build-tstc"
    
    print_info "验证安装..."
    
    if command -v "$command_name" > /dev/null 2>&1; then
        print_success "命令验证成功"
        print_info "现在可以在任何目录执行: $command_name"
    else
        print_error "命令验证失败"
        print_warning "可能需要重新加载shell或重新登录"
        exit 1
    fi
}

# 显示使用说明
show_usage() {
    echo ""
    print_info "使用说明:"
    echo "  build-tstc           # 清理并编译项目"
    echo "  build-tstc -c        # 只清理，不编译"
    echo "  build-tstc -r        # 编译并自动运行"
    echo "  build-tstc -h        # 显示帮助信息"
    echo ""
    print_info "示例:"
    echo "  cd /any/directory"
    echo "  build-tstc           # 自动进入项目目录编译"
}

# 卸载函数
uninstall_command() {
    local install_dir="/usr/local/bin"
    local command_name="build-tstc"
    
    print_info "卸载编译命令..."
    
    if [ -f "$install_dir/$command_name" ]; then
        if [ "$EUID" -ne 0 ]; then
            sudo rm "$install_dir/$command_name"
        else
            rm "$install_dir/$command_name"
        fi
        
        if [ $? -eq 0 ]; then
            print_success "命令卸载成功"
        else
            print_error "命令卸载失败"
            exit 1
        fi
    else
        print_warning "命令未安装或已被删除"
    fi
}

# 主函数
main() {
    print_header
    
    check_current_directory
    update_project_path
    install_command
    verify_installation
    show_usage
    
    echo ""
    print_success "安装完成！现在可以在任何目录使用 'build-tstc' 命令了"
}

# 显示帮助
show_help() {
    echo "TSTC USB摄像头项目 - 编译命令安装工具"
    echo ""
    echo "用法: $0 [选项]"
    echo ""
    echo "选项:"
    echo "  -h, --help        显示此帮助信息"
    echo "  -u, --uninstall   卸载编译命令"
    echo ""
    echo "说明:"
    echo "  此脚本会将 build_tstc.sh 安装为系统命令 'build-tstc'"
    echo "  安装后可在任何目录执行编译操作"
}

# 参数处理
case "$1" in
    -h|--help)
        show_help
        exit 0
        ;;
    -u|--uninstall)
        print_header
        uninstall_command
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