# 抢领土 3D - 跨平台编译与运行指南

## 项目概述

抢领土 3D 是一款基于 OpenGL 的 3D 多人在线策略游戏，支持 Windows 和 Linux 平台。

## 系统要求

### 最低配置
- **操作系统**: Windows 10/11 或 Linux (Ubuntu 18.04+)
- **处理器**: Intel Core i3 或同等性能
- **内存**: 4 GB RAM
- **显卡**: 支持 OpenGL 3.3 的独立显卡或集成显卡
- **存储空间**: 500 MB 可用空间
- **网络**: 宽带互联网连接（多人模式）

### 推荐配置
- **操作系统**: Windows 11 或 Linux (Ubuntu 22.04+)
- **处理器**: Intel Core i5 或同等性能
- **内存**: 8 GB RAM
- **显卡**: NVIDIA GTX 1050 / AMD RX 560 或更高
- **存储空间**: 1 GB 可用空间

## 依赖库

游戏需要以下第三方库：

1. **OpenGL 3.3+** - 图形渲染API
2. **GLFW 3.x** - 窗口和输入管理
3. **GLEW 2.x** - OpenGL扩展加载
4. **CMake 3.10+** - 构建系统

## Windows 平台编译与运行

### 方法一：使用 Visual Studio (推荐)

#### 1. 安装依赖

1. **安装 Visual Studio 2022**
   - 下载地址: https://visualstudio.microsoft.com/
   - 安装时选择"使用C++的桌面开发"工作负载

2. **安装 CMake**
   - 下载地址: https://cmake.org/download/
   - 安装时勾选"Add CMake to the system PATH for all users"

3. **安装 GLFW**
   - 下载地址: https://www.glfw.org/download.html
   - 下载 Windows 64-bit 预编译二进制文件
   - 解压到 `C:\Program Files\GLFW`

4. **安装 GLEW**
   - 下载地址: http://glew.sourceforge.net/
   - 下载 Windows 64-bit 二进制文件
   - 解压到 `C:\Program Files\GLEW`

#### 2. 编译项目

1. 打开命令提示符或 PowerShell
2. 进入项目目录:
   ```cmd
   cd c:\Users\William Guo\Documents\trae_projects\1
   ```

3. 运行编译脚本:
   ```cmd
   build_windows.bat
   ```

4. 按提示选择编译器 (推荐选择 1 - Visual Studio 2022)

5. 等待编译完成

#### 3. 运行游戏

**单机模式:**
```cmd
.\build\bin\Release\TerritoryWar3D.exe
```

**服务器模式:**
```cmd
.\build\bin\Release\TerritoryWar3D.exe --server
```

**客户端模式:**
```cmd
.\build\bin\Release\TerritoryWar3D.exe --client 127.0.0.1
```

### 方法二：使用 MinGW

#### 1. 安装 MinGW-w64

1. 下载 MinGW-w64:
   - 地址: https://www.mingw-w64.org/downloads/
   - 或使用 MSYS2: https://www.msys2.org/

2. 如果使用 MSYS2，安装所需包:
   ```bash
   pacman -S mingw-w64-x86_64-gcc
   pacman -S mingw-w64-x86_64-cmake
   pacman -S mingw-w64-x86_64-glfw
   pacman -S mingw-w64-x86_64-glew
   ```

#### 2. 编译和运行

1. 打开 MSYS2 MinGW 64-bit 终端
2. 进入项目目录
3. 运行:
   ```bash
   mkdir build && cd build
   cmake .. -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
   mingw32-make -j$(nproc)
   ```

## Linux 平台编译与运行

### 安装依赖

#### Ubuntu/Debian
```bash
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    cmake \
    libglfw3-dev \
    libglew-dev \
    libopengl-dev \
    mesa-common-dev
```

#### Fedora
```bash
sudo dnf install -y \
    gcc-c++ \
    cmake \
    glfw-devel \
    glew-devel \
    mesa-libGL-devel
```

#### Arch Linux
```bash
sudo pacman -S \
    base-devel \
    cmake \
    glfw-x11 \
    glew \
    mesa
```

### 编译项目

1. 进入项目目录:
   ```bash
   cd ~/trae_projects/1
   ```

2. 运行编译脚本:
   ```bash
   chmod +x build_linux.sh
   ./build_linux.sh
   ```

3. 选择编译目标:
   - 选项 1: 编译 Linux 本地版本
   - 选项 2: 编译 Windows 版本 (需要 mingw-w64)

### 运行游戏

**单机模式:**
```bash
./build/bin/TerritoryWar3D
```

**服务器模式:**
```bash
./build/bin/TerritoryWar3D --server
```

**客户端模式:**
```bash
./build/bin/TerritoryWar3D --client <服务器IP地址>
```

## 在 Linux 中编译 Windows 可执行文件 (exe)

### 安装交叉编译工具

#### Ubuntu/Debian
```bash
sudo apt-get install -y mingw-w64
```

#### Fedora
```bash
sudo dnf install -y mingw64-gcc-c++ mingw64-glfw mingw64-glew
```

#### Arch Linux
```bash
sudo pacman -S mingw-w64-gcc
# 需要手动编译 GLFW 和 GLEW 的 Windows 版本
```

### 编译步骤

1. 确保已安装 MinGW 和 Windows 版本的 GLFW/GLEW:
   ```bash
   # 检查编译器
   x86_64-w64-mingw32-g++ --version
   ```

2. 使用脚本编译:
   ```bash
   ./build_linux.sh
   # 选择选项 2
   ```

3. 或手动编译:
   ```bash
   mkdir build_windows && cd build_windows
   cmake .. -DCMAKE_TOOLCHAIN_FILE=../cmake/mingw-w64-x86_64.cmake \
            -DCMAKE_BUILD_TYPE=Release
   make -j$(nproc)
   ```

4. 编译完成后，Windows 可执行文件位于:
   ```
   build_windows/bin/TerritoryWar3D.exe
   ```

### 运行 Windows exe 文件

#### 在 Windows 上运行
1. 将 `TerritoryWar3D.exe` 复制到 Windows 电脑
2. 确保以下 DLL 文件在同一目录:
   - `glew32.dll`
   - `glfw3.dll`
   - `opengl32.dll` (系统自带)
3. 双击运行或在命令行执行:
   ```cmd
   TerritoryWar3D.exe
   ```

#### 使用 Wine 在 Linux 上测试
```bash
# 安装 Wine
sudo apt-get install wine

# 运行
wine build_windows/bin/TerritoryWar3D.exe
```

## 多人联机设置

### 启动服务器

1. 选择一台电脑作为服务器
2. 确保防火墙允许端口 7777
3. 启动服务器:
   ```bash
   # Linux
   ./build/bin/TerritoryWar3D --server

   # Windows
   TerritoryWar3D.exe --server
   ```

4. 服务器将监听端口 7777，最多支持 200 个玩家

### 客户端连接

1. 其他玩家启动客户端:
   ```bash
   # Linux
   ./build/bin/TerritoryWar3D --client <服务器IP>

   # Windows
   TerritoryWar3D.exe --client <服务器IP>
   ```

2. 例如，如果服务器IP是 192.168.1.100:
   ```bash
   ./build/bin/TerritoryWar3D --client 192.168.1.100
   ```

## 游戏控制说明

| 按键 | 功能 |
|------|------|
| 鼠标左键拖动 | 旋转视角 |
| 鼠标右键拖动 | 平移视角 |
| 鼠标滚轮 | 缩放 |
| 鼠标左键点击 | 选择岛屿 |
| 1 | 建造公司 (200金币) |
| 2 | 建造炼铁厂 (400金币) |
| 3 | 建造军工厂 (600金币) |
| 4 | 建造飞机厂 (800金币) |
| 5 | 建造炸弹厂 (1000金币) |
| B | 建造桥梁 (200金币) |
| A | 攻击选中岛屿 |
| N | 显示玩家信息 |
| I | 显示岛屿信息 |
| SPACE | 下一关/重新开始 |
| ESC | 退出游戏 |

## 常见问题

### Q: 编译时找不到 GLFW/GLEW?
**A:** 确保库已安装，并设置正确的路径:
```bash
cmake .. -DGLFW_ROOT=/path/to/glfw -DGLEW_ROOT=/path/to/glew
```

### Q: Windows 下提示缺少 DLL?
**A:** 将以下 DLL 复制到 exe 同目录:
- `glew32.dll`
- `glfw3.dll`

### Q: Linux 下无法启动图形界面?
**A:** 确保已安装显卡驱动和 Mesa:
```bash
sudo apt-get install mesa-utils
# 检查 OpenGL 支持
glxinfo | grep "OpenGL version"
```

### Q: 多人联机连接失败?
**A:**
1. 检查防火墙设置，确保端口 7777 开放
2. 确认服务器 IP 地址正确
3. 检查网络连接是否正常

## 技术架构

- **渲染引擎**: OpenGL 3.3+ with GLSL shaders
- **窗口管理**: GLFW
- **GPU加速**: 顶点缓冲对象(VBO)、顶点数组对象(VAO)
- **网络通信**: 基于 TCP socket 的客户端-服务器架构
- **最大玩家数**: 200人
- **关卡系统**: 新手20关、中等40关、困难60关、地狱70关

## 项目文件结构

```
.
├── main.cpp          # 程序入口
├── game.cpp/h        # 游戏核心逻辑
├── player.cpp/h      # 玩家管理
├── island.cpp/h      # 岛屿生成与管理
├── factory.cpp/h     # 工厂系统
├── bridge.cpp/h      # 桥梁系统
├── renderer.cpp/h    # OpenGL渲染器
├── network.cpp/h     # 网络通信
├── game_types.h      # 类型定义
├── CMakeLists.txt    # CMake构建配置
├── build_linux.sh    # Linux编译脚本
├── build_windows.bat # Windows编译脚本
├── cmake/            # CMake工具链文件
└── BUILD_GUIDE.md    # 本指南
```

## 许可证

本项目为学习演示项目，代码可自由使用和修改。
