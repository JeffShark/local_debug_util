# test_util 示例构建（Makefile）
# 用法：
#   make       编译生成 demo
#   make run   编译并运行
#   make clean 清理
#
# 注意：
#   - 默认使用 g++/clang++（Linux/macOS/MinGW 均可）。
#   - Windows 上使用 MSVC 时请改用：
#       cl /nologo /std:c++17 /EHsc /utf-8 /Iinclude main.cpp /Fe:demo.exe
#     （/utf-8 必须加，否则中文日志会因 ANSI 代码页转码而乱码）

CXX      ?= g++
# 库与示例兼容 C++11（最低标准）；如你的工程使用 C++17，改为 -std=c++17 即可
CXXFLAGS ?= -std=c++11 -Wall -Wextra -O2
INCLUDES  = -Iinclude
TARGET    = demo

$(TARGET): main.cpp include/test_util.h
	$(CXX) $(CXXFLAGS) $(INCLUDES) main.cpp -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) main.o
