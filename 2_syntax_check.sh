#!/bin/bash

# TSTC USB摄像头项目 - macOS语法检查脚本
# 专门用于在macOS上进行语法和结构检查，跳过Linux特定的依赖

echo "🔍 macOS语法检查模式"
echo "===================="

# 创建临时的语法检查版本
echo "创建临时语法检查文件..."

# 备份原始头文件
cp include/USBCam_API/USBCam_API.h include/USBCam_API/USBCam_API.h.backup

# 创建macOS兼容的头文件版本
cat > include/USBCam_API/USBCam_API.h.macos << 'EOF'
#ifndef USBCam_API_H
#define USBCam_API_H

#include <stdio.h>
#include <stdint.h>
#include <float.h>
#include <math.h>
#include <memory.h>

// macOS语法检查模式：模拟Linux头文件中的关键定义
#ifdef __APPLE__
// 模拟v4l2_buffer结构
struct v4l2_buffer {
    uint32_t index;
    uint32_t type;
    uint32_t bytesused;
    uint32_t flags;
    uint32_t field;
    struct timeval timestamp;
    uint32_t sequence;
    uint32_t memory;
    union {
        uint32_t offset;
        unsigned long userptr;
    } m;
    uint32_t length;
    uint32_t reserved2;
    uint32_t reserved;
};

// 模拟V4L2常量
#define V4L2_CID_EXPOSURE_AUTO 0x009a0901
#define V4L2_CID_EXPOSURE_ABSOLUTE 0x009a0902

#else
#include <linux/videodev2.h>
#endif

#ifndef SUCCESS_RETURN
#define SUCCESS_RETURN              (0)
#define FAIL_RETURN                 (-1)
#define NULL_RETURN                 (-2)
#define MES_PAIR_ERROR_RETURN       (-4)
#endif

#define String_Max_Lenght (256)

// 其余结构体和函数声明保持不变...
typedef struct _v4l2_dev_sys_data_t {
    char        *device;
    char        *name;
    char        *driver;
    char        *location;
    uint32_t    vendor;
    uint32_t    product;
    int32_t     valid;
    int32_t     current;
    uint64_t    busnum;
    uint64_t    devnum;
    uint16_t    Vid;
    uint16_t    Pid;
    uint16_t    Bcd;
    char        iManufacturer[String_Max_Lenght];
    char        iProduct[String_Max_Lenght];
    char        iSerialNumber[String_Max_Lenght];
    char        Device_Path[String_Max_Lenght];
} v4l2_dev_sys_data_t, *p_V4l2_dev_sys_data_t;

struct Pix_Format {
    uint32_t    u_PixFormat;
    uint32_t    u_Width;
    uint32_t    u_Height;
    uint32_t    u_Fps;
};

struct Frame_Buffer_Data {
    struct  v4l2_buffer buffer;
    struct  Pix_Format  PixFormat;
    struct timeval      Frame_Time;
    int32_t             fd;
    char                device_path[String_Max_Lenght];
    void*               pMem;
    uint32_t            buff_Length;
    uint32_t            buff_Offset;
    uint32_t            index;
};

#ifdef __cplusplus
extern "C" {
#endif

// 函数声明（在macOS上这些只是声明，不会实际调用）
const char* TST_USBCam_Log();
void TST_USBCam_Set_Log(const char*str,uint8_t size);
char* TST_USBCam_Get_Cache();
int32_t TST_USBCam_DEVICE_FIND_ID(v4l2_dev_sys_data_t**ppDevList, uint16_t uVID, uint16_t uPID);
void* TST_USBCam_CREATE_DEVICE_POINT(v4l2_dev_sys_data_t sDevinfo);
void TST_USBCam_DELETE_DEVICE_POINT(void*pDevPoint);
int32_t TST_USBCam_Video_STREAM_STATUS(void*pDevPoint, bool block);
struct Frame_Buffer_Data* TST_USBCam_GET_FRAME_BUFF(void*pDevPoint, bool bBlock);
void TST_USBCam_SAVE_FRAME_RES(void*pDevPoint, struct Frame_Buffer_Data *pFrame);
int32_t TST_USBCam_Video_DEAL_WITH(void*pDevPoint, Pix_Format arg);
void TST_USBCam_EVENT_LoopMode(void*pDevPoint, int32_t iVal);
int32_t TST_USBCam_Video_DEAL_WITH_INIT(void*pDevPoint, int32_t fd);
void TST_USBCam_Video_DEAL_WITH_UNINIT(void*pDevPoint);
int32_t TST_USBCam_PU_Set(void*pDevPoint, int32_t id, int32_t val);
int32_t TST_USBCam_PU_Get(void*pDevPoint, int32_t id, int32_t *val);
int32_t TST_USBCam_Get_Format_List(void*pDevPoint, Pix_Format *pix_format);
int32_t TST_USBCam_Get_Format_List_Size(void*pDevPoint);

#ifdef __cplusplus
}
#endif

#endif // USBCam_API_H
EOF

# 使用macOS兼容版本
cp include/USBCam_API/USBCam_API.h.macos include/USBCam_API/USBCam_API.h

echo "开始语法检查编译..."

# 清理之前的编译结果
make clean >/dev/null 2>&1

# 只进行编译检查，不链接
echo "进行语法和编译检查 (不链接)..."
compile_success=true

# 编译所有源文件
for source_file in main.cpp src/*.cpp; do
    if [ -f "$source_file" ]; then
        obj_file="${source_file%.cpp}.o"
        echo "检查: $source_file"
        if ! g++ -c -I. -I./src -I./include -std=c++17 "$source_file" -o "$obj_file" 2>/dev/null; then
            echo "❌ $source_file 编译失败"
            g++ -c -I. -I./src -I./include -std=c++17 "$source_file" -o "$obj_file" 2>&1 | head -5
            compile_success=false
        fi
    fi
done

if [ "$compile_success" = true ]; then
    echo "✅ 所有源文件语法检查通过！"
    echo "ℹ️  注意：仅进行了语法检查，未进行链接"
    
    # 显示编译的对象文件
    echo "ℹ️  生成的对象文件:"
    ls -la *.o src/*.o 2>/dev/null | awk '{print "  - " $9 " (" $5 " bytes)"}'
else
    echo "❌ 语法检查发现问题"
fi

# 清理对象文件
rm -f *.o src/*.o

# 恢复原始头文件
echo "恢复原始头文件..."
cp include/USBCam_API/USBCam_API.h.backup include/USBCam_API/USBCam_API.h

# 清理临时文件
rm -f include/USBCam_API/USBCam_API.h.macos
rm -f include/USBCam_API/USBCam_API.h.backup

echo "语法检查完成！"