@echo off
REM 抢领土 3D - Windows编译脚本
REM 支持使用Visual Studio或MinGW编译

echo ========================================
echo 抢领土 3D - Windows编译脚本
echo ========================================
echo.

REM 检查CMake是否安装
where cmake >nul 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo [错误] 未找到CMake，请先安装CMake
    echo 下载地址: https://cmake.org/download/
    echo.
    echo 安装时请选择"Add CMake to system PATH"
    pause
    exit /b 1
)

echo [提示] 确保已安装以下依赖:
echo   - GLFW (https://www.glfw.org/download.html)
echo   - GLEW (http://glew.sourceforge.net/)
echo   - Visual Studio 2019/2022 或 MinGW
echo.

REM 选择编译器
echo 请选择编译器:
echo 1. Visual Studio 2022 (推荐)
echo 2. Visual Studio 2019
echo 3. MinGW
echo.
set /p compiler_choice="请输入选择 (1-3): "

if "%compiler_choice%"=="1" (
    set GENERATOR="Visual Studio 17 2022"
    set BUILD_TOOL=msbuild
) else if "%compiler_choice%"=="2" (
    set GENERATOR="Visual Studio 16 2019"
    set BUILD_TOOL=msbuild
) else if "%compiler_choice%"=="3" (
    set GENERATOR="MinGW Makefiles"
    set BUILD_TOOL=mingw32-make
) else (
    echo 无效选择，使用默认Visual Studio 2022
    set GENERATOR="Visual Studio 17 2022"
    set BUILD_TOOL=msbuild
)

echo.
echo [1/4] 创建构建目录...
if not exist build mkdir build
cd build

echo.
echo [2/4] 运行CMake配置...
cmake .. -G %GENERATOR% -DCMAKE_BUILD_TYPE=Release
if %ERRORLEVEL% NEQ 0 (
    echo [错误] CMake配置失败
    echo.
    echo 常见问题:
    echo 1. 未安装Visual Studio或MinGW
    echo 2. GLFW或GLEW未安装或CMake找不到
    echo 3. 需要设置依赖库路径
    echo.
    echo 如果依赖库安装在非标准位置，请使用:
    echo cmake .. -DGLFW_ROOT=路径 -DGLEW_ROOT=路径
    cd ..
    pause
    exit /b 1
)

echo.
echo [3/4] 编译项目...
if "%BUILD_TOOL%"=="msbuild" (
    cmake --build . --config Release
) else (
    mingw32-make -j%NUMBER_OF_PROCESSORS%
)

if %ERRORLEVEL% NEQ 0 (
    echo [错误] 编译失败
    cd ..
    pause
    exit /b 1
)

echo.
echo [4/4] 编译完成！
echo.
echo 可执行文件位于:
if "%BUILD_TOOL%"=="msbuild" (
    echo   build\bin\Release\TerritoryWar3D.exe
    set EXE_PATH=bin\Release\TerritoryWar3D.exe
) else (
    echo   build\bin\TerritoryWar3D.exe
    set EXE_PATH=bin\TerritoryWar3D.exe
)
echo.

REM 复制必要的DLL到输出目录
echo [提示] 确保以下DLL在可执行文件同目录下:
echo   - glew32.dll
echo   - glfw3.dll
echo   - opengl32.dll ^(系统自带^)
echo.

REM 尝试自动复制DLL
if exist "C:\Program Files\GLEW\bin\Release\x64\glew32.dll" (
    copy "C:\Program Files\GLEW\bin\Release\x64\glew32.dll" "%EXE_PATH%\..\" >nul 2>nul
)
if exist "C:\Program Files\GLFW\lib\glfw3.dll" (
    copy "C:\Program Files\GLFW\lib\glfw3.dll" "%EXE_PATH%\..\" >nul 2>nul
)

echo 运行方式:
echo   单机游戏: %EXE_PATH%
echo   服务器模式: %EXE_PATH% --server
echo   客户端模式: %EXE_PATH% --client 127.0.0.1
echo.

set /p run_now="是否立即运行游戏? (y/n): "
if /i "%run_now%"=="y" (
    cd bin
    if "%BUILD_TOOL%"=="msbuild" (
        cd Release
    )
    TerritoryWar3D.exe
    cd ..\..
)

cd ..
pause
