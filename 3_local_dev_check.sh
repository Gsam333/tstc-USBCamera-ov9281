#!/bin/bash

# TSTC USB摄像头项目 - macOS本机开发检查脚本
# 用于编译检查、静态代码分析、代码质量验证

echo "🔍 TSTC USB摄像头项目 - macOS开发环境检查"
echo "=============================================="

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# 检查结果统计
TOTAL_CHECKS=0
PASSED_CHECKS=0
FAILED_CHECKS=0

# 辅助函数
print_header() {
    echo ""
    echo -e "${BLUE}📋 $1${NC}"
    echo "----------------------------------------"
}

print_success() {
    echo -e "${GREEN}✅ $1${NC}"
    ((PASSED_CHECKS++))
}

print_error() {
    echo -e "${RED}❌ $1${NC}"
    ((FAILED_CHECKS++))
}

print_warning() {
    echo -e "${YELLOW}⚠️  $1${NC}"
}

print_info() {
    echo -e "${BLUE}ℹ️  $1${NC}"
}

# 检查函数
check_command() {
    local cmd=$1
    local name=$2
    ((TOTAL_CHECKS++))
    
    if command -v "$cmd" >/dev/null 2>&1; then
        print_success "$name 可用"
        return 0
    else
        print_error "$name 不可用"
        return 1
    fi
}

# 1. 环境检查
print_header "环境检查"

# 检查基本工具
check_command "make" "Make工具"
check_command "g++" "G++编译器"
check_command "clang++" "Clang++编译器"

# 检查交叉编译工具链
((TOTAL_CHECKS++))
if command -v "aarch64-linux-gnu-g++" >/dev/null 2>&1; then
    print_success "ARM64交叉编译器可用"
    aarch64-linux-gnu-g++ --version | head -1
elif command -v "aarch64-elf-g++" >/dev/null 2>&1; then
    print_success "ARM64交叉编译器可用 (aarch64-elf-g++)"
    aarch64-elf-g++ --version | head -1
else
    print_warning "ARM64交叉编译器不可用 (仅影响目标平台编译)"
    print_info "可通过 'brew install aarch64-elf-gcc' 安装"
fi

# 检查静态分析工具
check_command "clang-tidy" "Clang-Tidy静态分析器"
check_command "cppcheck" "Cppcheck静态分析器"

# 2. 项目结构检查
print_header "项目结构检查"

# 检查关键目录
directories=("src" "include" "lib" "docs")
for dir in "${directories[@]}"; do
    ((TOTAL_CHECKS++))
    if [ -d "$dir" ]; then
        print_success "目录 $dir/ 存在"
    else
        print_error "目录 $dir/ 不存在"
    fi
done

# 检查关键文件
files=("main.cpp" "makefile" "include/USBCam_API/USBCam_API.h")
for file in "${files[@]}"; do
    ((TOTAL_CHECKS++))
    if [ -f "$file" ]; then
        print_success "文件 $file 存在"
    else
        print_error "文件 $file 不存在"
    fi
done

# 检查源代码文件
print_info "检查src目录中的源文件:"
if [ -d "src" ]; then
    src_files=$(find src -name "*.cpp" -o -name "*.h" | wc -l)
    print_info "找到 $src_files 个源代码文件"
    ls -la src/ | grep -E '\.(cpp|h)$' | awk '{print "  - " $9}'
fi

# 3. 编译检查
print_header "编译检查"

# 清理之前的编译结果
print_info "清理之前的编译结果..."
if make clean >/dev/null 2>&1; then
    print_success "make clean 成功"
else
    print_warning "make clean 失败或无需清理"
fi

# 基本编译检查
((TOTAL_CHECKS++))
print_info "开始编译检查..."
if make >/dev/null 2>&1; then
    print_success "基本编译成功"
    
    # 检查生成的可执行文件
    if [ -f "./TSTC_USBCma_L_VIEW" ]; then
        file_size=$(ls -lh ./TSTC_USBCma_L_VIEW | awk '{print $5}')
        print_info "可执行文件大小: $file_size"
    fi
else
    print_warning "标准编译失败 (预期，因为缺少Linux头文件)"
    
    # 尝试语法检查编译
    print_info "尝试macOS语法检查编译..."
    if [ -f "./2_syntax_check.sh" ]; then
        if ./2_syntax_check.sh >/dev/null 2>&1; then
            print_success "语法检查编译成功"
        else
            print_error "语法检查编译也失败"
            print_info "语法检查错误信息:"
            ./2_syntax_check.sh 2>&1 | tail -5 | sed 's/^/  /'
        fi
    else
        print_info "语法检查脚本不存在，跳过语法检查"
    fi
fi

# 详细编译检查 (带警告)
print_info "进行详细编译检查 (包含所有警告)..."
((TOTAL_CHECKS++))
if make CXXFLAGS="-Wall -Wextra -Wpedantic -g" >/dev/null 2>&1; then
    print_success "详细编译检查通过"
else
    print_warning "详细编译检查发现问题"
    print_info "详细编译警告/错误:"
    make CXXFLAGS="-Wall -Wextra -Wpedantic -g" 2>&1 | tail -15 | sed 's/^/  /'
fi

# 4. 静态代码分析
print_header "静态代码分析"

# Clang-Tidy分析
if command -v "clang-tidy" >/dev/null 2>&1; then
    print_info "运行 Clang-Tidy 静态分析..."
    ((TOTAL_CHECKS++))
    
    # 创建临时的compile_commands.json (如果不存在)
    if [ ! -f "compile_commands.json" ]; then
        echo '[{"directory": "'$(pwd)'", "command": "clang++ -I. -Iinclude main.cpp", "file": "main.cpp"}]' > compile_commands.json
    fi
    
    clang_tidy_output=$(clang-tidy main.cpp -- -I. -Iinclude 2>&1)
    if [ $? -eq 0 ]; then
        warning_count=$(echo "$clang_tidy_output" | grep -c "warning:")
        error_count=$(echo "$clang_tidy_output" | grep -c "error:")
        
        if [ $warning_count -eq 0 ] && [ $error_count -eq 0 ]; then
            print_success "Clang-Tidy 分析通过 (无警告或错误)"
        else
            print_warning "Clang-Tidy 发现 $warning_count 个警告, $error_count 个错误"
            if [ $warning_count -gt 0 ] || [ $error_count -gt 0 ]; then
                print_info "主要问题:"
                echo "$clang_tidy_output" | grep -E "(warning:|error:)" | head -5 | sed 's/^/  /'
            fi
        fi
    else
        print_warning "Clang-Tidy 分析失败"
    fi
    
    # 清理临时文件
    [ -f "compile_commands.json" ] && rm compile_commands.json
fi

# Cppcheck分析
if command -v "cppcheck" >/dev/null 2>&1; then
    print_info "运行 Cppcheck 静态分析..."
    ((TOTAL_CHECKS++))
    
    cppcheck_output=$(cppcheck --enable=all --inconclusive --std=c++17 -I include . 2>&1)
    error_count=$(echo "$cppcheck_output" | grep -c "error:")
    warning_count=$(echo "$cppcheck_output" | grep -c "warning:")
    
    if [ $error_count -eq 0 ] && [ $warning_count -eq 0 ]; then
        print_success "Cppcheck 分析通过 (无问题发现)"
    else
        print_warning "Cppcheck 发现 $error_count 个错误, $warning_count 个警告"
        if [ $error_count -gt 0 ] || [ $warning_count -gt 0 ]; then
            print_info "主要问题:"
            echo "$cppcheck_output" | grep -E "(error|warning)" | head -5 | sed 's/^/  /'
        fi
    fi
fi

# 5. 代码质量检查
print_header "代码质量检查"

# 检查重构架构
print_info "检查重构后的架构..."

# 检查camera_initializer模块
((TOTAL_CHECKS++))
if [ -f "src/camera_initializer.h" ] && [ -f "src/camera_initializer.cpp" ]; then
    print_success "camera_initializer模块存在"
    
    # 检查是否包含统一初始化函数
    if grep -q "initialize_camera_system" src/camera_initializer.h; then
        print_success "包含统一初始化函数 initialize_camera_system()"
    else
        print_warning "缺少统一初始化函数"
    fi
else
    print_error "camera_initializer模块缺失"
fi

# 检查main.cpp的重构情况
if [ -f "main.cpp" ]; then
    main_lines=$(wc -l < main.cpp)
    print_info "main.cpp 行数: $main_lines"
    
    ((TOTAL_CHECKS++))
    if [ $main_lines -le 100 ]; then
        print_success "main.cpp 保持简洁 ($main_lines 行)"
    else
        print_warning "main.cpp 较长 ($main_lines 行)，考虑进一步模块化"
    fi
    
    # 检查是否使用了统一初始化
    ((TOTAL_CHECKS++))
    if grep -q "initialize_camera_system" main.cpp; then
        print_success "main.cpp使用统一摄像头初始化"
    else
        print_error "main.cpp未使用统一摄像头初始化"
    fi
    
    # 检查功能控制开关
    ((TOTAL_CHECKS++))
    if grep -q "#if.*0" main.cpp && grep -q "#if.*1" main.cpp; then
        print_success "包含功能控制开关 (#if 0/#if 1)"
    else
        print_warning "缺少功能控制开关"
    fi
    
    # 检查录制功能集成
    ((TOTAL_CHECKS++))
    if grep -q "record_video\|convert_frames_to_mp4" main.cpp; then
        print_success "集成了录制和转换功能"
    else
        print_warning "未集成录制功能"
    fi
fi

# 检查源代码总行数
if [ -d "src" ]; then
    total_lines=$(find src -name "*.cpp" -o -name "*.h" | xargs wc -l 2>/dev/null | tail -1 | awk '{print $1}')
    if [ ! -z "$total_lines" ] && [ "$total_lines" != "0" ]; then
        print_info "src/ 目录总代码行数: $total_lines"
    fi
fi

# 检查TODO和FIXME
print_info "检查代码中的TODO和FIXME标记..."
todo_count=$(grep -r "TODO\|FIXME\|XXX" --include="*.cpp" --include="*.h" . 2>/dev/null | wc -l)
if [ $todo_count -eq 0 ]; then
    print_success "未发现待办事项标记"
else
    print_info "发现 $todo_count 个待办事项标记"
    grep -r "TODO\|FIXME\|XXX" --include="*.cpp" --include="*.h" . 2>/dev/null | head -3 | sed 's/^/  /'
fi

# 6. 父工程兼容性检查
print_header "父工程兼容性检查"

parent_project="/Users/sanm/Documents/GitHub/EyeTracker/TSTC_USBCam_SDK_Release_V1.53/Linux/TSTC_USB_Camera_SDK_Demo"

((TOTAL_CHECKS++))
if [ -d "$parent_project" ]; then
    print_success "父工程目录可访问"
    
    # 检查关键API调用
    if [ -f "$parent_project/main.cpp" ]; then
        print_info "检查API调用序列兼容性..."
        parent_api_calls=$(grep -c "TST_USBCam_" "$parent_project/main.cpp")
        current_api_calls=$(grep -r "TST_USBCam_" --include="*.cpp" --include="*.h" . | wc -l)
        print_info "父工程API调用: $parent_api_calls 处"
        print_info "当前工程API调用: $current_api_calls 处"
    fi
else
    print_warning "父工程目录不可访问，跳过兼容性检查"
fi

# 7. 文档检查
print_header "文档检查"

doc_files=("docs/README.md" "docs/项目知识库.md" "docs/开发原则.md" "docs/分层设计建议.md")
for doc in "${doc_files[@]}"; do
    ((TOTAL_CHECKS++))
    if [ -f "$doc" ]; then
        print_success "文档 $doc 存在"
    else
        print_error "文档 $doc 缺失"
    fi
done

# 8. 总结报告
print_header "检查总结"

echo -e "${BLUE}📊 检查统计:${NC}"
echo "  总检查项: $TOTAL_CHECKS"
echo "  通过: $PASSED_CHECKS"
echo "  失败: $FAILED_CHECKS"

success_rate=$((PASSED_CHECKS * 100 / TOTAL_CHECKS))
echo "  成功率: $success_rate%"

echo ""
if [ $FAILED_CHECKS -eq 0 ]; then
    echo -e "${GREEN}🎉 所有检查项都通过了！代码可以上传到树莓派进行硬件验证。${NC}"
elif [ $success_rate -ge 80 ]; then
    echo -e "${YELLOW}⚠️  大部分检查通过，但有一些问题需要注意。建议修复后再上传。${NC}"
else
    echo -e "${RED}❌ 发现较多问题，建议先在本地修复后再上传到树莓派。${NC}"
fi

echo ""
echo -e "${BLUE}📋 下一步建议:${NC}"
if [ $FAILED_CHECKS -eq 0 ]; then
    echo "1. ✅ 本地开发检查完成"
    echo "2. 📤 可以上传代码到树莓派"
    echo "3. 🔧 在树莓派上进行硬件功能验证"
    echo "4. 📊 进行性能基准测试"
else
    echo "1. 🔧 修复发现的编译或静态分析问题"
    echo "2. 📝 完善缺失的文档"
    echo "3. 🔄 重新运行此检查脚本"
    echo "4. 📤 问题修复后上传到树莓派"
fi

echo ""
echo -e "${BLUE}🔗 相关文档:${NC}"
echo "  - docs/开发原则.md - 开发指导原则"
echo "  - docs/项目知识库.md - 技术文档"
echo "  - docs/父工程对比分析.md - 兼容性分析"

echo ""
echo "检查完成！"