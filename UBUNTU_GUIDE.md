# FaceAttend - 人脸考勤系统

**Ubuntu 20.04 部署指南 v1.1**

基于 Qt 5.14.2 + OpenCV 4.5.4+ (DNN) 开发的智能人脸识别考勤系统

---

## 目录

- [系统简介](#系统简介)
- [系统要求](#系统要求)
- [快速开始](#快速开始)
  - [完整安装（未安装 Qt/OpenCV）](#完整安装未安装-qtopencv)
  - [快速部署（已安装 Qt/OpenCV）](#快速部署已安装-qtopencv)
- [高级配置](#高级配置)
- [常见问题](#常见问题)
- [从源码编译 OpenCV（含 DNN 模块）](#从源码编译-opencv含-dnn-模块)

---

## 系统简介

FaceAttend 是一个基于深度学习的人脸识别考勤系统，采用 YuNet + SFace 方案实现注册即识别。

### 核心功能

| 功能 | 描述 |
|------|------|
| 实时人脸检测 | YuNet (ONNX) 深度学习检测器，高精度实时检测 |
| 智能人脸识别 | SFace (ONNX) 深度学习特征提取，注册即识别 |
| 自动/手动打卡 | 检测到人脸后自动签到，也可手动打卡 |
| 人员管理 | 注册、删除、编辑员工信息，拍照录入人脸 |
| 考勤统计 | 按日期/部门/员工查询记录，导出 CSV 报表 |
| 数据持久化 | SQLite 数据库存储，无需额外数据库服务器 |

### 技术栈

```
操作系统:    Ubuntu 20.04 LTS+
开发框架:    Qt 5.14.2 (Qt5Core, Qt5Widgets, Qt5Sql)
图像处理:    OpenCV 4.5.4+ (必须包含 DNN 模块)
识别方案:    YuNet (yunet.onnx) + SFace (face_recognizer_fast.onnx)
数据库:      SQLite (嵌入式数据库)
构建工具:    CMake 3.10+
编程语言:    C++14
```

---

## 系统要求

### 硬件要求

| 配置项 | 最低要求 | 推荐配置 |
|--------|---------|---------|
| CPU | 双核 2.0 GHz+ | 四核 3.0 GHz+ |
| 内存 | 4 GB RAM | 8 GB RAM |
| 硬盘空间 | 5 GB 可用空间 | 10 GB+ SSD |
| 摄像头 | USB 摄像头 (640x480+) | 1080p 网络摄像头 |
| 显示器 | 1280x720 分辨率 | 1920x1080 全高清 |

### 软件依赖

#### 必需组件

```bash
# 操作系统
Ubuntu 20.04 LTS (Focal Fossa) 或更新版本

# 开发工具链
GCC 9.x+ / G++ 9.x+
CMake 3.10+

# Qt 5.14.2
Qt5Core, Qt5Widgets, Qt5Sql

# OpenCV 4.5.4+（必须包含 DNN 模块）
# DNN 模块用于加载 YuNet 和 SFace 的 ONNX 模型
# apt 安装的 OpenCV 通常不包含 DNN 模块，需从源码编译
```

#### 可选组件

```bash
# 中文字体支持（防止中文乱码）
fonts-wqy-zenhei

# Git 版本控制
git
```

---

## 快速开始

> 重要：请根据你的情况选择对应的安装方式。

---

### 完整安装（未安装 Qt/OpenCV）

**适用人群：**
- 未安装 Qt
- 未安装 OpenCV
- 希望一键完成所有环境配置和编译

#### 步骤 1：获取项目代码

```bash
# 从 GitHub 克隆
git clone https://github.com/your-repo/FaceAttend.git
cd FaceAttend

# 或解压下载的压缩包
unzip FaceAttend-master.zip
cd FaceAttend-master
```

#### 步骤 2：运行全自动安装脚本

```bash
# 赋予脚本执行权限
chmod +x *.sh

# 运行完整安装脚本（自动安装所有依赖）
./setup_full.sh
```

脚本会自动执行以下操作：

```
1. 更新系统包列表
2. 安装编译工具和基础依赖（build-essential, cmake, git 等）
3. 安装 Qt 5.14.2（下载并启动图形界面安装器）
4. 安装 OpenCV 4.5.4+（含 DNN 模块，从源码编译）
5. 创建必要目录并下载 ONNX 模型文件
6. 自动编译项目
```

#### 步骤 3：Qt 安装向导（仅首次运行时需要）

当 setup_full.sh 运行到 Qt 安装步骤时，会启动图形界面安装器：

1. **登录 Qt 账号** - 没有账号可点击 "Create Qt Account" 免费注册
2. **选择安装类型** - 选择 "Custom Installation"（自定义安装）
3. **设置安装路径** - 必须设置为 `/home/你的用户名/Qt5.14.2`
4. **勾选要安装的组件**：
   - Qt 5.14.2 -> Desktop gcc 64-bit（必须勾选）
   - Qt Tools -> CMake（推荐勾选）
5. **接受许可协议并安装** - 等待下载和安装完成（约 10-30 分钟）
6. **安装完成后** - 点击 "Finish" 关闭安装器，回到终端按回车继续

#### 步骤 4：验证安装

安装脚本完成后，你应该看到类似输出：

```
==========================================
         编译成功！
==========================================
可执行文件: build/FaceAttend
Qt 版本:    5.14.2
==========================================

运行程序: ./run.sh
```

#### 步骤 5：启动程序

```bash
./run.sh
```

---

### 快速部署（已安装 Qt/OpenCV）

**适用人群：**
- 已安装 Qt 5.14.2
- 已安装 OpenCV 4.5.4+（含 DNN 模块）
- 希望快速编译和运行

#### 步骤 1：获取项目代码

```bash
cd /path/to/FaceAttend
```

#### 步骤 2：检查依赖

**检查 Qt 是否已正确安装：**

```bash
# 查找 qmake 的位置
find ~/Qt* /opt/qt* -name "qmake" -type f 2>/dev/null

# 检查 Qt 版本
/path/to/qmake --version
# 输出应包含: Using Qt version 5.14.2
```

**检查 OpenCV 是否已安装且包含 DNN 模块：**

```bash
pkg-config --modversion opencv4
# 输出应显示版本号 >= 4.5.4

# 检查 DNN 模块是否存在
pkg-config --libs opencv4 | grep dnn
# 应包含 -lopencv_dnn
```

如果上述命令报错，请转至完整安装或手动安装缺失的依赖。

#### 步骤 3：编译项目

```bash
chmod +x build.sh run.sh

# 一键编译（自动检测 Qt 和 OpenCV 路径）
./build.sh
```

如果 build.sh 无法找到你的 Qt，可以手动指定路径：

```bash
./build.sh --qt-path /你的/qt/实际路径
```

#### 步骤 4：启动程序

```bash
./run.sh
```

---

## 高级配置

### 自定义 Qt 路径

如果 Qt 安装在非标准位置，可以通过以下方式指定：

```bash
# 编译时指定
./build.sh --qt-path /path/to/qt

# 或设置环境变量
QTDIR=/custom/qt/path ./build.sh
```

### 修改工作时间设置

默认工作时间：09:00 - 18:00

编辑文件 `databasemanager.cpp`，找到以下位置修改：

```cpp
QTime workStartTime(9, 0, 0);  // 上班时间
QTime workEndTime(18, 0, 0);   // 下班时间
```

修改后重新编译：

```bash
./build.sh rebuild
```

### 修改识别阈值

默认识别阈值：0.363（余弦距离，值越小越严格）

编辑文件 `dnn_recognizer.cpp`，找到 threshold 相关配置修改：

```cpp
// 默认阈值
threshold = 0.363;
```

建议值：

| 场景 | 推荐值 | 说明 |
|------|--------|------|
| 高安全性（银行/实验室） | 0.30-0.35 | 减少误识别 |
| 一般办公室 | 0.35-0.40 | 平衡准确性和便利性 |
| 宽松模式 | 0.40-0.50 | 更容易识别成功 |

修改后重新编译：

```bash
./build.sh rebuild
```

### 数据存储位置

所有运行时数据存储在项目根目录（非 build/ 目录下）：

| 文件/目录 | 说明 |
|-----------|------|
| attendance.db | SQLite 数据库，存储考勤记录和员工信息 |
| face_model.yml | 人脸特征模型文件 |
| faces/ | 注册人脸照片目录 |
| photos/ | 拍照保存目录 |
| models/ | ONNX 模型文件目录 |

models/ 目录下需包含以下模型文件：

| 模型文件 | 用途 |
|----------|------|
| yunet.onnx | YuNet 人脸检测模型 |
| face_recognizer_fast.onnx | SFace 人脸特征提取模型 |

---

## 常见问题

### 问题 1：找不到 Qt5

**错误信息：**
```
错误：找不到 Qt 5.14.2！
```

**解决方案：**

```bash
# 确认 Qt 是否安装
ls -la ~/Qt5.14.2/5.14.2/gcc_64/bin/qmake

# 如果路径不同，手动指定
./build.sh --qt-path /home/你的用户名/Qt5.14.2/5.14.2/gcc_64
```

### 问题 2：CMake 找不到 Qt5

**错误信息：**
```
CMake Error: Could not find a package configuration file provided by "Qt5"
```

**解决方案：**

```bash
./build.sh --qt-path /home/你的用户名/Qt5.14.2/5.14.2/gcc_64

# 或直接用 cmake 命令
cd build
cmake .. -DQt5_DIR=/home/你的用户名/Qt5.14.2/5.14.2/gcc_64/lib/cmake/Qt5
```

### 问题 3：OpenCV 缺少 DNN 模块

**错误信息：**
```
undefined reference to `cv::dnn::readNetFromONNX'
```

**原因：** apt 安装的 OpenCV 不包含 DNN 模块，YuNet 和 SFace 均依赖 DNN 模块加载 ONNX 模型。

**解决方案：** 从源码编译带 DNN 模块的 OpenCV 4.5.4+。详见下方"从源码编译 OpenCV"章节。

### 问题 4：摄像头无法打开

**错误信息：**
```
Could not open camera!
```

**解决方案：**

```bash
# 检查摄像头设备是否存在
ls -l /dev/video*

# 将当前用户加入 video 组
sudo usermod -aG video $USER

# 注销并重新登录使权限生效

# 验证权限
groups
# 输出应包含 video
```

### 问题 5：界面中文显示乱码

**现象：** 界面上的中文字符显示为方框或问号

**解决方案：**

```bash
# 安装中文字体
sudo apt install fonts-wqy-zenhei

# 清除字体缓存
fc-cache -fv

# 重启程序
./run.sh
```

### 问题 6：编译缓存问题

**现象：** 修改代码后编译结果未更新，或出现奇怪的链接错误

**解决方案：**

```bash
# 清理后重新编译
./build.sh rebuild
```

### 问题 7：运行时共享库找不到

**错误信息：**
```
error while loading shared libraries: libQt5Widgets.so.5: cannot open shared object file
```

**解决方案：**

```bash
# 使用 run.sh 启动脚本（已自动处理此问题）
./run.sh

# 或手动设置 LD_LIBRARY_PATH
export LD_LIBRARY_PATH=/home/用户名/Qt5.14.2/5.14.2/gcc_64/lib:$LD_LIBRARY_PATH
./build/FaceAttend
```

### 问题 8：ONNX 模型文件缺失

**错误信息：**
```
Failed to load ONNX model: models/yunet.onnx
```

**解决方案：**

确保 models/ 目录下包含 yunet.onnx 和 face_recognizer_fast.onnx 模型文件。可从 OpenCV 官方仓库下载：

```bash
mkdir -p models
# 下载 YuNet 模型
wget -O models/yunet.onnx https://github.com/opencv/opencv_zoo/raw/main/models/face_detection_yunet/face_detection_yunet_2023mar.onnx
# 下载 SFace 模型
wget -O models/face_recognizer_fast.onnx https://github.com/opencv/opencv_zoo/raw/main/models/face_recognition_sface/face_recognition_sface_2021dec.onnx
```

---

## 从源码编译 OpenCV（含 DNN 模块）

apt 安装的 OpenCV 通常不包含 DNN 模块。YuNet 和 SFace 均依赖 DNN 模块，因此必须从源码编译。

### 前置准备

```bash
# 安装编译依赖
sudo apt update
sudo apt install -y build-essential cmake git pkg-config \
    libgtk-3-dev libavcodec-dev libavformat-dev libswscale-dev \
    libtbb2 libtbb-dev libjpeg-dev libpng-dev libtiff-dev \
    libdc1394-22-dev python3-numpy python3-dev
```

### 下载源码

```bash
cd ~
git clone --depth 1 --branch 4.5.4 https://github.com/opencv/opencv.git
git clone --depth 1 --branch 4.5.4 https://github.com/opencv/opencv_contrib.git
```

### 编译安装

```bash
cd opencv
mkdir build && cd build

cmake -D CMAKE_BUILD_TYPE=RELEASE \
      -D CMAKE_INSTALL_PREFIX=/usr/local \
      -D OPENCV_EXTRA_MODULES_PATH=~/opencv_contrib/modules \
      -D BUILD_opencv_dnn=ON \
      -D WITH_PROTOBUF=ON \
      -D WITH_OPENGL=ON \
      -D BUILD_EXAMPLES=OFF \
      -D BUILD_TESTS=OFF \
      -D BUILD_PERF_TESTS=OFF \
      -D BUILD_DOCS=OFF \
      -D WITH_CUDA=OFF ..

# 编译（耗时较长，约 30-60 分钟）
make -j$(nproc)

# 安装
sudo make install
sudo ldconfig

# 验证安装
pkg-config --modversion opencv4
# 应输出: 4.5.4

# 验证 DNN 模块
pkg-config --libs opencv4 | grep dnn
# 应包含 -lopencv_dnn
```

### 编译完成后重新编译 FaceAttend

```bash
cd /path/to/FaceAttend
./build.sh rebuild
```

---

**最后更新：** 2026-05-29
**文档版本：** v1.1
**适用系统：** Ubuntu 20.04 LTS+
