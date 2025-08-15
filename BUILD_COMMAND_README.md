# TSTC USB摄像头项目 - 树莓派编译命令

## 概述

这个工具提供了一个方便的编译命令，可以在树莓派的任何目录执行，自动进入项目目录进行编译。

## 文件说明

- `build_tstc.sh` - 主编译脚本
- `install_build_command.sh` - 安装脚本，将编译脚本安装为系统命令
- `BUILD_COMMAND_README.md` - 本说明文档

## 安装步骤

### 1. 上传文件到树莓派

将以下文件上传到树莓派的项目目录：
```bash
# 在项目根目录 (~/tstcUSBCam/) 应该有：
build_tstc.sh
install_build_command.sh
BUILD_COMMAND_README.md
```

### 2. 设置执行权限

```bash
cd ~/tstcUSBCam
chmod +x build_tstc.sh install_build_command.sh
```

### 3. 安装系统命令

```bash
# 在项目根目录执行
./install_build_command.sh
```

安装过程会：
- 自动检测当前项目路径
- 更新脚本中的路径配置
- 将命令安装到 `/usr/local/bin/build-tstc`
- 验证安装是否成功

## 使用方法

安装完成后，可以在任何目录执行：

### 基本编译
```bash
# 在任何目录执行
build-tstc
```

### 可用选项
```bash
build-tstc           # 清理并编译项目
build-tstc -c        # 只清理，不编译
build-tstc -r        # 编译并自动运行程序
build-tstc -h        # 显示帮助信息
```

### 使用示例
```bash
# 在任何目录
cd /home/ubuntu/Documents
build-tstc           # 自动进入项目目录编译

# 编译并运行
cd /tmp
build-tstc -r        # 编译完成后自动运行程序

# 只清理编译结果
build-tstc -c
```

## 功能特性

### 🎯 **智能路径管理**
- 自动检测项目路径
- 可在任何目录执行
- 自动进入正确的build目录

### 🔧 **完整编译流程**
- 自动创建build目录（如果不存在）
- 执行 `make clean` 清理
- 执行 `make` 编译
- 显示编译结果和文件信息

### 🎨 **友好的用户界面**
- 彩色输出，易于识别状态
- 详细的进度信息
- 清晰的错误提示

### ⚡ **多种使用模式**
- 标准编译模式
- 清理模式
- 编译并运行模式
- 帮助模式

## 输出示例

```
================================
 TSTC USB摄像头项目编译工具
================================
[INFO] 项目目录: /home/ubuntu/tstcUSBCam
[INFO] 构建目录: /home/ubuntu/tstcUSBCam/build
[INFO] 进入构建目录: /home/ubuntu/tstcUSBCam/build
[INFO] 清理之前的编译结果...
[SUCCESS] 清理完成
[INFO] 开始编译...
编译输出:
----------------------------------------
使用本地编译器 (树莓派)
g++ -g -Wall -O3 ... (编译过程)
----------------------------------------
[SUCCESS] 编译完成！
[SUCCESS] 可执行文件生成成功: ./tstc_USBCam
[INFO] 文件大小: 2.1M
[INFO] 运行方法:
  cd /home/ubuntu/tstcUSBCam/build
  ./tstc_USBCam
```

## 卸载

如果需要卸载系统命令：

```bash
cd ~/tstcUSBCam
./install_build_command.sh -u
```

## 故障排除

### 权限问题
如果安装时遇到权限问题：
```bash
# 确保脚本有执行权限
chmod +x build_tstc.sh install_build_command.sh

# 安装时会自动请求sudo权限
```

### 路径问题
如果项目不在 `~/tstcUSBCam` 目录：
- 安装脚本会自动检测当前目录
- 确保在正确的项目根目录执行安装脚本

### 命令未找到
如果安装后命令不可用：
```bash
# 检查PATH环境变量
echo $PATH | grep "/usr/local/bin"

# 重新加载shell
source ~/.bashrc
# 或者重新登录
```

## 技术细节

### 脚本特性
- **自动路径检测**: 安装时自动配置正确的项目路径
- **错误处理**: 完善的错误检查和提示
- **彩色输出**: 使用ANSI颜色代码提供友好界面
- **参数解析**: 支持多种命令行选项

### 安全考虑
- 使用sudo权限安装到系统目录
- 脚本执行前进行路径和文件检查
- 提供卸载功能，便于清理

### 兼容性
- 适用于所有Linux发行版
- 兼容bash shell
- 支持树莓派ARM架构

## 更新日志

- **v1.0** - 初始版本
  - 基本编译功能
  - 系统命令安装
  - 多种使用模式
  - 彩色用户界面