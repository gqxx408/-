# 抢领土 3D - Android 平台构建指南

## 项目概述

抢领土 3D 是一款基于 C++ 和 OpenGL ES 3.0 的 3D 多人在线策略游戏，现已支持 Android 平台。

## 系统要求

### Android 设备要求
- **Android 版本**: Android 5.0 (API 21) 或更高
- **处理器**: ARMv7 或 ARM64 架构
- **内存**: 2GB 或更高
- **GPU**: 支持 OpenGL ES 3.0
- **存储空间**: 100MB 可用空间
- **网络**: 宽带互联网连接（多人模式）

### 开发环境要求
- **Android Studio**: 4.2 或更高版本
- **Android SDK**: API 31 或更高
- **Android NDK**: 21.4.7075529 或更高
- **JDK**: 11 或更高
- **CMake**: 3.18.1 或更高

## 项目结构

```
android/
├── app/
│   ├── build.gradle           # 应用构建配置
│   ├── src/main/
│   │   ├── AndroidManifest.xml # Android 清单文件
│   │   ├── java/com/territorywar3d/  # Java 代码
│   │   │   ├── MainActivity.java    # 主活动
│   │   │   └── TerritoryWar3D.java  # 游戏包装类
│   │   ├── res/               # 资源文件
│   │   ├── assets/            # 资产文件
│   │   └── cpp/               # C++ 代码
│   │       ├── CMakeLists.txt # CMake 配置
│   │       └── android_app.cpp # Android 入口
├── build.gradle               # 项目构建配置
├── local.properties           # 本地 SDK 路径
└── settings.gradle            # 项目设置
```

## 构建步骤

### 1. 导入项目到 Android Studio

1. 打开 Android Studio
2. 选择 "Open an existing project"
3. 浏览到 `android` 目录并选择它
4. 等待 Gradle 同步完成

### 2. 配置 SDK 和 NDK

1. 确保 `local.properties` 文件包含正确的 SDK 和 NDK 路径：
   ```properties
   sdk.dir=C:\Users\YourUsername\AppData\Local\Android\Sdk
   ndk.dir=C:\Users\YourUsername\AppData\Local\Android\Sdk\ndk\21.4.7075529
   ```

2. 在 Android Studio 中，点击 "File" > "Project Structure"
3. 确认 SDK 和 NDK 路径正确

### 3. 构建项目

1. 点击 "Build" > "Make Project" 或使用快捷键 Ctrl+F9
2. 等待构建完成

### 4. 运行应用

1. 连接 Android 设备或启动模拟器
2. 点击 "Run" > "Run 'app'" 或使用快捷键 Shift+F10
3. 选择目标设备并点击 "OK"

## 主要功能

### Android 特有功能
- **触控输入**：支持触摸屏幕进行相机控制和游戏操作
- **屏幕适配**：自动适应不同屏幕尺寸和方向
- **硬件加速**：使用 OpenGL ES 3.0 充分利用 GPU
- **网络同步**：支持与桌面版玩家联机

### 游戏核心功能
- **四种难度等级**：新手(20关)、中等(40关)、困难(60关)、地狱(70关)
- **6种建筑**：公司(200)、炼铁厂(400)、军工厂(600)、飞机厂(800)、炸弹厂(1000)、兵营(500)
- **兵营升级**：3级升级系统 (500→1000金币)
- **税率系统**：0-100% 可调税率，通过收税获得收入
- **50-100个不规则岛屿**：根据难度生成
- **6种矿产**：石油、铁矿、铀矿、稀土、金矿、煤矿
- **桥梁系统**：可建造和摧毁桥梁
- **最多200人联机**：支持大规模多人对战

## 触控操作

| 操作 | 功能 |
|------|------|
| 单指拖动 | 旋转视角 |
| 双指缩放 | 缩放视角 |
| 双指拖动 | 平移视角 |
| 点击岛屿 | 选择岛屿 |
| 长按岛屿 | 显示岛屿信息 |

## 常见问题解决

### 1. NDK 路径错误

**症状**：构建失败，提示 NDK 路径不存在

**解决方法**：
- 确保 `local.properties` 中的 NDK 路径正确
- 打开 Android Studio SDK Manager 安装指定版本的 NDK

### 2. OpenGL ES 版本不兼容

**症状**：应用崩溃，提示 OpenGL ES 版本过低

**解决方法**：
- 使用支持 OpenGL ES 3.0 的设备
- 在 `AndroidManifest.xml` 中已设置 `android:glEsVersion="0x00030000"`

### 3. 网络连接问题

**症状**：无法连接到服务器

**解决方法**：
- 确保设备已连接到互联网
- 检查防火墙设置
- 确保服务器正在运行

### 4. 性能问题

**症状**：游戏运行卡顿

**解决方法**：
- 关闭后台应用
- 降低游戏画质（如需）
- 使用性能更好的设备

## 调试技巧

### 查看日志
- 在 Android Studio 中，打开 "Logcat" 面板查看日志输出
- 搜索 `TerritoryWar3D` 标签查看游戏日志

### 分析性能
- 使用 Android Studio 的 Profiler 工具分析 CPU、内存和 GPU 使用情况
- 查看渲染性能和帧率

## 构建发布版本

1. 在 `app/build.gradle` 中设置 `minifyEnabled true` 启用代码混淆
2. 生成签名密钥并配置签名信息
3. 点击 "Build" > "Generate Signed Bundle / APK"
4. 选择 "APK" 并点击 "Next"
5. 配置签名信息并点击 "Next"
6. 选择 "release" 构建类型并点击 "Finish"

## 技术细节

### 渲染系统
- 使用 OpenGL ES 3.0 进行 3D 渲染
- 支持 GPU 加速和着色器编程
- 实现了 Phong 光照模型和水面效果

### 网络系统
- 使用 TCP/IP 协议进行网络通信
- 支持最多 200 个玩家同时联机
- 实现了游戏状态同步和消息传递

### 输入系统
- 适配 Android 触控输入
- 支持多点触控和手势识别
- 映射到游戏的相机控制和操作

## 许可证

本项目为学习演示项目，代码可自由使用和修改。
