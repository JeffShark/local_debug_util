# test_util 示例构建（Makefile）
# 用法：
#   make         编译生成 demo（默认目标）
#   make run     编译并运行
#   make clean   清理构建产物
#
# 注意：
#   - 默认使用 g++/clang++（Linux/macOS/MinGW 均可）。
#   - 可用 make CXX=clang++ 或 make CXXFLAGS="-std=c++17 -O2" 覆盖默认值。
#   - Windows 上使用 MSVC 时请改用：
#       cl /nologo /std:c++17 /EHsc /utf-8 /Iinclude main.cpp /Fe:demo.exe
#     （/utf-8 必须加，否则中文日志会因 ANSI 代码页转码而乱码）
#   - 配方行缩进必须是 Tab（本文件已使用 Tab，勿改成空格）。

CXX      ?= g++
# 库与示例兼容 C++11（最低标准）；如你的工程使用 C++17，改为 -std=c++17 即可
CXXFLAGS ?= -std=c++11 -Wall -Wextra -O2
INCLUDES  = -Iinclude
TARGET    = demo

# 跨平台删除命令：Windows cmd 用 del，其它平台用 rm
ifeq ($(OS),Windows_NT)
RM_CMD = del /q /f
else
RM_CMD = rm -f
endif

.PHONY: all run clean

all: $(TARGET)

$(TARGET): main.cpp include/test_util.h
	$(CXX) $(CXXFLAGS) $(INCLUDES) main.cpp -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	-$(RM_CMD) $(TARGET) $(TARGET).exe main.o *.obj *.pdb *.ilk