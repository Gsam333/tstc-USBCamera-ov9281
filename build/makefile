######################################
#
######################################
#source file
#源文件，自动找所有.c和.cpp文件，并将目标定义为同名.o文件
DIR_INC	:= ./include/

DIR_SRC	:= ./source/


# makefile现在在build目录，源文件在上级目录
SRC_ROOT := ..
SOURCE  := $(SRC_ROOT)/main.cpp $(wildcard $(SRC_ROOT)/src/*.cpp)
INCLUDE := -I$(SRC_ROOT) -I$(SRC_ROOT)/src -I$(SRC_ROOT)/include
LIBS_PATH := -L $(SRC_ROOT)/lib/aarch64/static

# 生成对象文件列表(去掉路径前缀)
OBJS := $(notdir $(patsubst %.c,%.o,$(patsubst %.cpp,%.o,$(SOURCE))))
  
#target you can change test to what you want
#目标文件名，输入任意你想要的执行文件名
TARGET  := tstc_USBCam
  
#compile and lib parameter
#编译参数

# 检测编译环境：优先使用交叉编译器，如果不可用则使用本地编译器
ifeq ($(shell which aarch64-linux-gnu-g++ 2>/dev/null),)
    # 检查是否有aarch64-elf-gcc (Homebrew版本)
    ifeq ($(shell which aarch64-elf-gcc 2>/dev/null),)
        # macOS本地编译 (仅用于语法检查，无法运行)
        CXX      := g++
        LIBS     := -pthread
        CFLAGS   := -g -Wall -O3 $(DEFINES) $(INCLUDE) -fPIC
        $(info 使用本地编译器进行语法检查 (无法在macOS上运行))
    else
        # macOS交叉编译到ARM64 (可在树莓派运行)
        CXX      := aarch64-elf-g++
        LIBS     := -L ./lib/aarch64/static -ltstc_usbcam -static-libgcc -static-libstdc++
        CFLAGS   := -g -Wall -O3 $(DEFINES) $(INCLUDE) -fPIC -march=armv8-a
        $(info 使用macOS ARM64交叉编译器 (目标：树莓派))
    endif
else
    # Linux环境的交叉编译器或本地编译器
    CXX      := g++
    LIBS     := $(LIBS_PATH) -ltstc_usbcam -ludev -pthread
    CFLAGS   := -g -Wall -O3 $(DEFINES) $(INCLUDE) -fPIC
    $(info 使用本地编译器 (树莓派))
endif

LDFLAGS :=
DEFINES := -D _GLIBCXX_USE_CXX11_ABI=0
INCLUDE := -I. -I./src -I./include
CXXFLAGS:= $(CFLAGS) -DHAVE_CONFIG_H
  
  
#i think you should do anything here
#下面的基本上不需要做任何改动了
.PHONY : everything objs clean veryclean rebuild
  
everything : $(TARGET)
  
all : $(TARGET)

objs : $(OBJS)
  
rebuild: veryclean everything
                
clean :
	rm -fr *.so
	rm -fr *.o
	rm -fr $(OBJS)
	
    
veryclean : clean
	rm -fr $(TARGET)

# 编译规则：支持从不同目录编译源文件
%.o: $(SRC_ROOT)/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

%.o: $(SRC_ROOT)/src/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@
  
$(TARGET) : $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS) $(LDFLAGS) $(LIBS)
