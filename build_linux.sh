#!/bin/bash
# 抢领土 3D - Linux跨平台编译脚本
# 支持编译为Windows可执行文件（使用MinGW交叉编译）

echo "========================================"
echo "抢领土 3D - 跨平台编译脚本"
echo "========================================"
echo ""

# 检查CMake是否安装
if ! command -v cmake &> /dev/null; then
    echo "[错误] 未找到CMake，请先安装CMake"
    echo "Ubuntu/Debian: sudo apt-get install cmake"
    echo "Fedora: sudo dnf install cmake"
    echo "Arch: sudo pacman -S cmake"
    exit 1
fi

# 检查编译器是否安装
if ! command -v g++ &> /dev/null; then
    echo "[错误] 未找到g++编译器"
    echo "Ubuntu/Debian: sudo apt-get install build-essential"
    echo "Fedora: sudo dnf install gcc-c++"
    echo "Arch: sudo pacman -S base-devel"
    exit 1
fi

# 安装依赖提示
echo "[提示] 确保已安装以下依赖:"
echo "  - libglfw3-dev (GLFW)"
echo "  - libglew-dev (GLEW)"
echo "  - libopengl-dev (OpenGL)"
echo ""
echo "Ubuntu/Debian安装命令:"
echo "  sudo apt-get install libglfw3-dev libglew-dev libopengl-dev"
echo ""

# 选择编译目标
echo "请选择编译目标:"
echo "1. Linux本地可执行文件"
echo "2. Windows可执行文件 (需要mingw-w64)"
echo -n "请输入选择 (1-2): "
read target_choice

if [ "$target_choice" == "2" ]; then
    # Windows交叉编译
    if ! command -v x86_64-w64-mingw32-g++ &> /dev/null; then
        echo "[错误] 未找到MinGW交叉编译器"
        echo "Ubuntu/Debian: sudo apt-get install mingw-w64"
        exit 1
    fi

    echo ""
    echo "[1/4] 创建Windows构建目录..."
    mkdir -p build_windows
    cd build_windows

    echo ""
    echo "[2/4] 配置CMake (MinGW)..."
    cmake .. -DCMAKE_TOOLCHAIN_FILE=../cmake/mingw-w64-x86_64.cmake -DCMAKE_BUILD_TYPE=Release
    if [ $? -ne 0 ]; then
        echo "[错误] CMake配置失败"
        cd ..
        exit 1
    fi

    echo ""
    echo "[3/4] 编译Windows版本..."
    make -j$(nproc)
    if [ $? -ne 0 ]; then
        echo "[错误] 编译失败"
        cd ..
        exit 1
    fi

    echo ""
    echo "[4/4] Windows编译完成！"
    echo "可执行文件位于: build_windows/bin/TerritoryWar3D.exe"
    echo ""
    echo "注意: 运行Windows版本需要以下DLL文件:"
    echo "  - glew32.dll"
    echo "  - glfw3.dll"
    echo "  - opengl32.dll (系统自带)"
    echo ""
    echo "可以将这些DLL放在exe同目录下，或在Windows中安装对应库"

    cd ..
else
    # Linux本地编译
    echo ""
    echo "[1/4] 创建构建目录..."
    mkdir -p build
    cd build

    echo ""
    echo "[2/4] 运行CMake配置..."
    cmake .. -DCMAKE_BUILD_TYPE=Release
    if [ $? -ne 0 ]; then
        echo "[错误] CMake配置失败"
        echo "请检查依赖库是否已安装"
        cd ..
        exit 1
    fi

    echo ""
    echo "[3/4] 编译项目..."
    make -j$(nproc)
    if [ $? -ne 0 ]; then
        echo "[错误] 编译失败"
        cd ..
        exit 1
    fi

    echo ""
    echo "[4/4] 编译完成！"
    echo "可执行文件位于: build/bin/TerritoryWar3D"
    echo ""
    echo "运行方式:"
    echo "  单机游戏: ./build/bin/TerritoryWar3D"
    echo "  服务器模式: ./build/bin/TerritoryWar3D --server"
    echo "  客户端模式: ./build/bin/TerritoryWar3D --client <服务器IP>"
    echo ""
    echo "按Enter键运行游戏..."
    read

    cd bin
    ./TerritoryWar3D

    cd ../..
fi

echo ""
echo "编译脚本执行完毕"
