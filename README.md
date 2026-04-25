# 抢领土 3D 游戏 (Territory War 3D)

## 游戏特性

- **4种难度等级**: 新手(20关)、中等(40关)、困难(60关)、地狱(70关)
- **OpenGL 3.3 GPU渲染**: 岛屿、水面、天空、桥梁、矿产资源全3D渲染
- **经济系统**: 金币(开局1000)、工厂生产、税收收入
- **6种工厂**: 公司(200)、炼铁厂(400)、军工厂(600)、飞机厂(800)、炸弹厂(1000)、兵营(500)
- **50个不规则岛屿**: 每岛有多种矿产(石油、铁矿、金矿、煤矿、铀矿、稀土)
- **桥梁系统**: 可建造和摧毁桥梁
- **税收系统**: 可调整税率0-100%

## 操作说明

| 按键 | 功能 |
|------|------|
| 鼠标左键拖拽 | 旋转视角 |
| 鼠标右键拖拽 | 平移视角 |
| 滚轮 | 缩放 |
| TAB | 切换选中岛屿 |
| 1-6 | 建造工厂(公司/炼铁厂/军工厂/飞机厂/炸弹厂/兵营) |
| A | 攻击选中岛屿 |
| B | 在最近岛屿间建桥 |
| D | 摧毁桥梁 |
| T/Y | 提高/降低税率 |
| 空格 | 下一关(通关后) |
| ESC | 退出 |

## Windows 编译和运行

### 方法1: Dev-C++ (TDM-GCC)

1. 确保已安装 Dev-C++ 6.3+ (TDM-GCC 64-bit)
2. 安装 GLEW 和 GLFW 库到:
   - `C:\glew\glew-2.3.1\` (含include和lib目录)
   - `C:\glfw\glfw-3.4.bin.WIN64\` (含include和lib目录)
3. 复制 DLL 到项目目录:
   - `glew32.dll` 从 `C:\glew\glew-2.3.1\bin\Release\x64\`
   - `glfw3.dll` 从 `C:\glfw\glfw-3.4.bin.WIN64\lib-mingw-w64\`
4. 打开 `island.dev` 项目文件
5. 点击 **运行 → 编译** (F9)
6. 点击 **运行 → 运行** (F10)

### 方法2: CMake + MinGW

```bash
mkdir build && cd build
cmake -G "MinGW Makefiles" ..
mingw32-make
.\territory_war.exe
```

## Linux 编译

### 安装依赖 (Ubuntu/Debian)

```bash
sudo apt update
sudo apt install cmake g++ libglfw3-dev libglew-dev libgl1-mesa-dev
```

### 编译

```bash
mkdir build && cd build
cmake ..
make
./territory_war
```

### 编译为可执行文件

```bash
# 静态链接 (可移植到其他Linux机器)
cmake -DCMAKE_BUILD_TYPE=Release ..
make
strip territory_war

# 生成 AppImage (可选)
# 使用 linuxdeploy 打包
```

## 游戏截图

运行后会看到:
- 3D不规则岛屿(绿色地形)
- 动态水面效果(蓝色波浪)
- 天空盒(蓝天+太阳)
- 矿产资源方块(不同颜色)
- 桥梁连接岛屿
- UI显示金币、军事、岛屿数、税率

## 文件结构

```
├── game_types.h     - 基础类型定义
├── island.h/cpp     - 岛屿生成和渲染
├── player.h/cpp     - 玩家系统
├── factory.h/cpp    - 工厂系统
├── bridge.h/cpp     - 桥梁系统
├── game.h/cpp       - 游戏逻辑
├── renderer.h/cpp   - OpenGL渲染器
├── main.cpp         - 程序入口
├── CMakeLists.txt   - CMake构建配置
└── island.dev       - Dev-C++项目文件
```

## 系统要求

- **GPU**: 支持 OpenGL 3.3 的显卡
- **内存**: 2GB+ RAM
- **存储**: 50MB
- **操作系统**: Windows 7+ / Linux
