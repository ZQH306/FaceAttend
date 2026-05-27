# 🎭 FaceAttend - 人脸考勤系统

**Ubuntu 20.04 部署指南**

基于 **Qt 5.14.2 + OpenCV 4.x** 开发的智能人脸识别考勤系统

---

## 📖 目录

- [🎯 系统简介](#-系统简介)
- [📋 系统要求](#-系统要求)
- [🚀 快速开始](#-快速开始)
  - [版本 A：完整安装（未安装 Qt/OpenCV）](#版本-a完整安装未安装-qtopencv)
  - [版本 B：快速部署（已安装 Qt/OpenCV）](#版本-b快速部署已安装-qtopencv)
- [🔧 高级配置](#-高级配置)
- [❓ 常见问题](#-常见问题)
- [📊 功能说明](#-功能说明)

---

## 🎯 系统简介

**FaceAttend** 是一个现代化的人脸识别考勤系统，具有以下特点：

### ✨ 核心功能

| 功能 | 描述 |
|------|------|
| **实时人脸检测** | 使用 Haar 级联分类器，30 FPS 实时检测 |
| **智能人脸识别** | LBPH 算法识别员工身份，支持多人同时识别 |
| **自动/手动打卡** | 检测到人脸后 1.5 秒自动签到，也可手动打卡 |
| **人员管理** | 注册、删除、编辑员工信息，拍照录入人脸 |
| **考勤统计** | 按日期/部门/员工查询记录，导出 CSV 报表 |
| **数据持久化** | SQLite 数据库存储，无需额外数据库服务器 |

### 🛠️ 技术栈

```
操作系统:    Ubuntu 20.04 LTS
开发框架:    Qt 5.14.2 (C++ GUI)
图像处理:    OpenCV 4.x (计算机视觉)
数据库:      SQLite (嵌入式数据库)
构建工具:    CMake 3.10+
编程语言:    C++14
```

---

## 📋 系统要求

### 硬件要求

| 配置项 | 最低要求 | 推荐配置 |
|--------|---------|---------|
| CPU | 双核 2.0 GHz+ | 四核 3.0 GHz+ |
| 内存 | 4 GB RAM | 8 GB RAM |
| 硬盘空间 | 5 GB 可用空间 | 10 GB+ SSD |
| 摄像头 | USB 摄像头 (640x480+) | 1080p 网络摄像头 |
| 显示器 | 1280×720 分辨率 | 1920×1080 全高清 |

### 软件依赖

#### 必需组件

```bash
# 操作系统
Ubuntu 20.04 LTS (Focal Fossa) 或更新版本

# 开发工具链
GCC 9.x (系统默认) / G++ 9.x
CMake >= 3.10
Make >= 4.2

# Qt 5.14.2 (或 5.x 系列)
Qt5Core, Qt5Widgets, Qt5Sql

# OpenCV 4.x (>= 4.2)
OpenCV 核心库 + opencv_contrib (可选，用于 face 模块)
```

#### 可选组件

```bash
# 中文字体支持
fonts-wqy-zenhei  # 防止中文乱码

# Git 版本控制（如果从 GitHub 克隆）
git
```

---

## 🚀 快速开始

> ⚠️ **重要提示：请根据你的情况选择对应的安装方式！**

---

## 版本 A：完整安装（未安装 Qt/OpenCV）

**适用人群：**
- ❌ 未安装 Qt
- ❌ 未安装 OpenCV
- ✨ 希望一键完成所有环境配置和编译

### 📦 安装步骤

#### 步骤 1：获取项目代码

```bash
# 方式 1：从 GitHub 克隆（推荐）
git clone https://github.com/your-repo/FaceAttend.git
cd FaceAttend

# 方式 2：解压下载的压缩包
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

**脚本会自动执行以下操作：**

```
✅ 步骤 1: 更新系统包列表
✅ 步骤 2: 安装编译工具和基础依赖（build-essential, cmake, git 等）
✅ 步骤 3: 安装 Qt 5.14.2（下载并启动图形界面安装器）
✅ 步骤 4: 安装 OpenCV 4.x（使用 apt 包管理器）
✅ 步骤 5: 创建必要目录并下载人脸检测模型文件
✅ 步骤 6: 自动编译项目
```

#### 步骤 3：Qt 安装向导（仅首次运行时需要）

当 `setup_full.sh` 运行到步骤 3 时，会启动 **Qt 图形界面安装器**：

![Qt Installer](https://via.placeholder.com/600x400?text=Qt+Installer+Screenshot)

**请按照以下提示操作：**

1. **登录 Qt 账号**
   - 如果没有账号，点击 "Create Qt Account" 免费注册
   - 网站：https://account.qt.io
   
2. **选择安装类型**
   - 选择 **"Custom Installation"**（自定义安装）
   
3. **设置安装路径** ⚠️ **关键！**
   ```
   必须设置为: /home/你的用户名/Qt5.14.2
   示例:     /home/zhangsan/Qt5.14.2
   ```

4. **勾选要安装的组件** ☑️
   ```
   ☑ Qt 5.14.2
     └─ Desktop gcc 64-bit        ← 必须勾选！
   
   ☑ Qt Tools (可选但推荐)
     └─ CMake                     ← 推荐勾选
   
   ☑ Qt Creator (可选)
     ← 如果你需要 IDE 开发环境
   ```

5. **接受许可协议并安装**
   - 勾选 "I have read and agree to..." 
   - 点击 "Install"
   - 等待下载和安装完成（约 10-30 分钟，取决于网速）

6. **安装完成后**
   - 点击 "Finish" 关闭安装器
   - 回到终端窗口，按 **回车键** 继续后续步骤

#### 步骤 4：验证安装

安装脚本完成后，你应该看到类似输出：

```
==========================================
         ✅ 编译成功！
==========================================
可执行文件: build/FaceAttend
文件大小:   12.5 MB
Qt 版本:    5.14.2
==========================================

📋 运行程序:

方式 1: 使用启动脚本（推荐）
./run.sh

方式 2: 手动运行
cd build && \
export LD_LIBRARY_PATH=/home/zhangsan/Qt5.14.2/5.14.2/gcc_64/lib:$LD_LIBRARY_PATH && \
./FaceAttend
```

#### 步骤 5：启动程序！

```bash
# 启动 FaceAttend
./run.sh
```

🎉 **恭喜！你现在应该看到 FaceAttend 的主界面了！**

---

## 版本 B：快速部署（已安装 Qt/OpenCV）

**适用人群：**
- ✅ 已安装 Qt 5.14.2（或 5.x）
- ✅ 已安装 OpenCV 4.x
- ⚡ 希望快速编译和运行，跳过环境安装步骤

### ⚡ 快速部署步骤

#### 步骤 1：获取项目代码

```bash
cd ~/
git clone <your-repo-url>
cd FaceAttend
```

或者如果你已经拿到了项目文件夹：

```bash
cd /path/to/FaceAttend
```

#### 步骤 2：检查依赖

**检查 Qt 是否已正确安装：**

```bash
# 方法 1: 查找 qmake 的位置
find ~/Qt* /opt/qt* -name "qmake" -type f 2>/dev/null

# 你应该看到类似输出：
# /home/zhangsan/Qt5.14.2/5.14.2/gcc_64/bin/qmake  ✓ 正确！

# 方法 2: 检查 Qt 版本
/home/zhangsan/Qt5.14.2/5.14.2/gcc_64/bin/qmake --version
# 输出应包含: QMake version 3.1
#           Using Qt version 5.14.2 in ...
```

**检查 OpenCV 是否已安装：**

```bash
pkg-config --modversion opencv4 || pkg-config --modversion opencv
# 输出应显示版本号，例如: 4.2.0
```

> ❌ **如果上述命令报错？**
> 
> 请转至 [版本 A：完整安装](#版本-a完整安装未安装-qtopencv) 或手动安装缺失的依赖。

#### 步骤 3：赋予脚本权限

```bash
chmod +x build.sh run.sh
```

#### 步骤 4：编译项目

```bash
# 一键编译（自动检测 Qt 和 OpenCV 路径）
./build.sh
```

**预期输出示例：**

```
╔══════════════════════════════════════╗
║     FaceAttend - 自动编译脚本        ║
║     Ubuntu 20.04 + Qt 5.14.2         ║
╚══════════════════════════════════════╝

[*] 查找 Qt 5.14.2...
✓ 找到 Qt 安装: /home/zhangsan/Qt5.14.2/5.14.2/gcc_64

[*] 检查 OpenCV...
✓ OpenCV 版本: 4.2.0

[*] 运行 CMake 配置...
-- The CXX compiler identification is GNU 9.4.0
-- Found Qt5: /home/zhangsan/Qt5.14.2/5.14.2/gcc_64/bin/qmake (found suitable version "5.14.2", minimum required is "5.5")
-- Found OpenCV: /usr/lib/x86_64-linux-gnu/cmake/OpenCV/OpenCVConfig.cmake (found version "4.2.0")
✓ CMake 配置成功

[*] 开始编译（使用 8 个 CPU 核心）...
[ 25%] Built target FaceAttend_autogen
[ 50%] Built target FaceAttend
[100%] Built target FaceAttend
✓ 编译成功！

╔══════════════════════════════════════════╗
║         ✅ 编译成功！                      ║
╠══════════════════════════════════════════╣
║  可执行文件: build/FaceAttend            ║
║  文件大小:   12.5 MB                    ║
║  Qt 版本:    5.14.2                      ║
╚══════════════════════════════════════════╝

📋 运行程序:
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

方式 1: 使用启动脚本（推荐）
./run.sh

方式 2: 手动运行
cd build && \
export LD_LIBRARY_PATH=/home/zhangsan/Qt5.14.2/5.14.2/gcc_64/lib:$LD_LIBRARY_PATH && \
./FaceAttend

━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
```

> 💡 **提示：** 如果 `build.sh` 无法找到你的 Qt，可以使用以下命令手动指定路径：
> ```bash
> ./build.sh --qt-path /你的/qt/实际路径
> ```

#### 步骤 5：启动程序

```bash
# 方式 1: 使用启动脚本（推荐）⭐
./run.sh

# 方式 2: 手动运行
cd build
export LD_LIBRARY_PATH=/home/zhangsan/Qt5.14.2/5.14.2/gcc_64/lib:$LD_LIBRARY_PATH
./FaceAttend
```

🎉 **程序启动成功！你应该看到主界面了！**

---

## 🔧 高级配置

### 自定义 Qt 路径

如果你的 Qt 安装在非标准位置，可以通过以下方式指定：

#### 方法 1：环境变量（永久生效）

```bash
# 编辑 ~/.bashrc 或 ~/.profile
nano ~/.bashrc

# 在末尾添加：
export QTDIR="/path/to/your/qt/installation"

# 使其生效
source ~/.bashrc
```

#### 方法 2：命令行参数（临时生效）

```bash
# 编译时指定
./build.sh --qt-path /custom/qt/path

# 或者设置临时环境变量
QTDIR=/custom/qt/path ./build.sh
```

### 修改工作时间设置

默认工作时间：**09:00 - 18:00**

编辑文件 `databasemanager.cpp`，找到以下位置修改：

```cpp
// 第 ~175 行：判断迟到时间
QTime workStartTime(9, 0, 0);  // 改为你的上班时间，例如 QTime(8, 30, 0)

// 第 ~205 行：判断早退时间
QTime workEndTime(18, 0, 0);   // 改为你的下班时间，例如 QTime(17, 30, 0)
```

修改后重新编译：

```bash
./build.sh rebuild
```

### 调整人脸识别灵敏度

编辑 `mainwindow.cpp`，找到第 ~85 行：

```cpp
// 当前设置：置信度阈值 80（值越小越严格）
if (label >= 0 && confidence < 80.0 && ...) {
```

**建议值：**

| 场景 | 推荐值 | 说明 |
|------|--------|------|
| 高安全性（银行/实验室） | 60-70 | 减少误识别 |
| 一般办公室 | 70-85 | 平衡准确性和便利性 |
| 宽松模式（熟人少） | 90-100 | 更容易识别成功 |

### 多角度人脸采集（提高识别率）

默认情况下，注册员工时只采集一张正面照片。为提高识别准确率，可以采集多张不同角度的照片：

1. 打开 **人员管理** 窗口
2. 对同一员工多次点击 **"📸 拍照采集人脸"**
3. 每次稍微调整头部角度（左偏、右偏、抬头、低头等）
4. 每张照片都会被用于训练模型

> 💡 **建议：每个员工采集 5-10 张照片效果最佳**

---

## ❓ 常见问题

### ❌ 问题 1：找不到 Qt 5.14.2

**错误信息：**
```
错误：找不到 Qt 5.14.2！
```

**原因：** Qt 未安装或不在标准路径

**解决方案：**

```bash
# 1. 确认 Qt 是否真的安装了
ls -la ~/Qt5.14.2/5.14.2/gcc_64/bin/qmake

# 2. 如果不存在，重新安装 Qt（见版本 A 步骤 3）

# 3. 如果存在但路径不同，手动指定
export QTDIR=/你的实际/qt路径
./build.sh
```

---

### ❌ 问题 2：CMake 找不到 Qt5

**错误信息：**
```
CMake Error: Could not find a package configuration file provided by "Qt5"
```

**解决方案：**

```bash
# 手动告诉 CMake Qt 在哪里
./build.sh --qt-path /home/你的用户名/Qt5.14.2/5.14.2/gcc_64

# 或者直接用 cmake 命令
cd build
cmake .. \
    -DQt5_DIR=/home/你的用户名/Qt5.14.2/5.14.2/gcc_64/lib/cmake/Qt5
```

---

### ❌ 问题 3：缺少 OpenCV face 模块

**错误信息：**
```
undefined reference to `cv::face::LBPHFaceRecognizer::create'
```

**原因：** apt 安装的 OpenCV 不包含 `opencv_contrib` 扩展模块

**解决方案 A：改用其他算法（推荐，最简单）**

编辑 `facerecognizer.h` 和 `facerecognizer.cpp`，将：

```cpp
model = cv::face::LBPHFaceRecognizer::create(1, 8, 8, 8, 20.0);
```

改为：

```cpp
// 选择以下任一算法：
model = cv::face::EigenFaceRecognizer::create();    // 特征脸
// 或
model = cv::face::FisherFaceRecognizer::create();   // Fisher 脸
```

然后重新编译：

```bash
./build.sh rebuild
```

**解决方案 B：从源码编译带 contrib 的 OpenCV（完整功能）**

详见下方的"从源码编译 OpenCV"章节。

---

### ❌ 问题 4：找不到 Haar 级联分类器

**错误信息：**
```
Error: Could not load face cascade from haarcascade_frontalface_alt.xml
```

**解决方案：**

```bash
# 方法 1: 从 GitHub 下载到项目目录
cd /path/to/FaceAttend
wget -O haarcascade_frontalface_alt.xml \
    https://raw.githubusercontent.com/opencv/opencv/master/data/haarcascades/haarcascade_frontalface_alt.xml

# 方法 2: 从本地 OpenCV 复制
cp /usr/share/opencv4/haarcascades/haarcascade_frontalface_alt.xml .

# 方法 3: 创建符号链接
ln -s /usr/share/opencv4/haarcascades/haarcascade_frontalface_alt.xml .
```

---

### ❌ 问题 5：运行时共享库找不到

**错误信息：**
```
error while loading shared libraries: libQt5Widgets.so.5: cannot open shared object file
```

**解决方案：**

```bash
# 方法 1: 使用 run.sh 启动脚本（已自动处理此问题）⭐ 推荐
./run.sh

# 方法 2: 设置 LD_LIBRARY_PATH
export LD_LIBRARY_PATH=/home/用户名/Qt5.14.2/5.14.2/gcc_64/lib:$LD_LIBRARY_PATH
./build/FaceAttend

# 方法 3: 添加到系统库搜索路径（永久生效）
echo "/home/用户名/Qt5.14.2/5.14.2/gcc_64/lib" | sudo tee /etc/ld.so.conf.d/qt5.conf
sudo ldconfig
```

---

### ❌ 问题 6：摄像头无法打开

**错误信息：**
```
Could not open camera!
error: (-215:Assertion failed) !empty() in function 'read'
```

**解决方案：**

```bash
# 1. 检查摄像头设备是否存在
ls -l /dev/video*
# 应该看到: crw-rw---- 1 root video ...

# 2. 将当前用户加入 video 组（重要！）
sudo usermod -aG video $USER

# 3. 注销并重新登录（或重启电脑），使权限生效

# 4. 验证权限
groups
# 输出应包含: ... video ...

# 5. 测试摄像头
cheese  # Ubuntu 自带的摄像头测试工具
# 或
ffmpeg -f v4l2 -i /dev/video0 output.mp4  # 录制 5 秒视频测试
```

---

### ❌ 问题 7：界面中文显示乱码（方框/问号）

**现象：** 界面上的中文字符显示为 □□□ 或 ???

**解决方案：**

```bash
# 安装中文字体
sudo apt-get install fonts-wqy-zenhei fonts-wqy-microhei

# 清除字体缓存
fc-cache -fv

# 重启程序
./run.sh
```

如果仍然乱码，可以在代码中显式设置字体（编辑 `mainwindow.cpp` 构造函数添加）：

```cpp
// 在 MainWindow::MainWindow() 的开头添加：
QFont font("WenQuanYi Zen Hei", 10);
this->setFont(font);
```

---

### ❌ 问题 8：编译速度慢

**优化方案：**

```bash
# 1. 使用多核并行编译（默认已启用）
# build.sh 已经使用 make -j$(nproc)

# 2. 使用 Ninja 替代 Make（更快）
sudo apt-get install ninja-build

# 修改 CMakeLists.txt 或编译命令：
cmake .. -GNinja && ninja

# 3. 使用 ccache 加速重复编译
sudo apt-get install ccache
export CCACHE_DIR=~/.ccache
# 之后每次编译都会更快
```

---

## 📊 功能说明

### 主界面布局

```
┌──────────────────────────────────────────────────────┐
│  菜单栏: 文件(F)  视图(V)  帮助(H)                   │
├──────────────────────┬───────────────────────────────┤
│                      │                               │
│   📷 视频预览区域     │   📊 今日状态                 │
│   (640x480)          │   时间: 2024-01-15 09:30     │
│                      │   状态: 系统就绪               │
│   [实时人脸检测画面]  │                               │
│                      ├───────────────────────────────┤
│                      │   📋 今日考勤记录              │
│  [打开摄像头] [关闭]  │   ┌──────┬──────┬──────┬────┐│
│  [拍照]   [✅签到]   │   │姓名  │部门  │时间  │状态││
│                      │   │张三  │技术部│09:01│正常││
│                      │   │李四  │市场部│09:05│正常││
│                      │   │王五  │人事部│09:15│迟到││
│                      │   └──────┴──────┴──────┴────┘│
└──────────────────────┴───────────────────────────────┘
```

### 操作指南

#### 1️⃣ 注册新员工

1. 点击菜单 **文件 → 人员管理**（或按 `Ctrl+M`）
2. 在弹出的窗口中：
   - 点击 **"📸 拍照采集人脸"**
   - 正对摄像头，保持光线充足
   - 等待自动检测人脸框出现
   - 再次点击按钮拍摄
3. 输入员工姓名和所属部门
4. 点击 **"✅ 注册员工"**
5. 重复以上步骤注册更多员工

> 💡 **提示：** 为提高识别率，建议对每位员工采集 **5-10 张** 不同角度的照片

#### 2️⃣ 开始考勤

1. 回到主界面，点击 **"📷 打开摄像头"**
2. 让员工正对摄像头（距离 30-50 cm 最佳）
3. 系统会自动：
   - 检测人脸（绿色方框标识）
   - 识别身份（显示姓名和置信度）
   - **延迟 1.5 秒后自动打卡** ✅
4. 或手动点击 **"✅ 签到打卡"** 按钮

#### 3️⃣ 查看考勤记录

- **主界面右侧表格：** 显示今日实时考勤列表
- **详细统计：** 点击菜单 **视图 → 考勤记录**（或按 `Ctrl+A`）
  - 按日期范围筛选
  - 按员工查询个人记录
  - 查看出勤率和部门统计
  - 导出 CSV 报表

#### 4️⃣ 键盘快捷键

| 快捷键 | 功能 |
|--------|------|
| `F1` | 打开摄像头 |
| `F2` | 关闭摄像头 |
| `Space` | 拍照保存 |
| `Ctrl+M` | 打开人员管理 |
| `Ctrl+A` | 打开考勤记录 |
| `Ctrl+Q` | 退出程序 |

---

## 🔄 从源码编译 OpenCV（可选，高级用户）

如果你的 apt 安装的 OpenCV 缺少 `face` 模块，可以从源码编译完整版。

### 前置准备

```bash
# 安装额外依赖
sudo apt-get install -y python3-numpy python3-matplotlib python3-pip
```

### 下载源码

```bash
cd ~
git clone --depth 1 --branch 4.5.5 https://github.com/opencv/opencv.git
git clone --depth 1 --branch 4.5.5 https://github.com/opencv/opencv_contrib.git
```

### 编译安装

```bash
cd opencv
mkdir build && cd build

cmake -D CMAKE_BUILD_TYPE=RELEASE \
      -D CMAKE_INSTALL_PREFIX=/usr/local \
      -D OPENCV_EXTRA_MODULES_PATH=~/opencv_contrib/modules \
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
# 应输出: 4.5.5
```

---

## 📦 分发和打包

### 创建可分发的压缩包

```bash
# 在项目根目录执行
cd ..
tar -czvf FaceAttend-v1.0-Ubuntu20.04.tar.gz \
    --exclude='build' \
    --exclude='.git' \
    FaceAttend/

# 生成的文件可以发送给其他人
ls -lh FaceAttend-v1.0-Ubuntu20.04.tar.gz
```

### 文件清单说明

分发时应包含以下文件：

```
FaceAttend/
├── 📄 源代码文件
│   ├── main.cpp
│   ├── mainwindow.cpp/h/ui
│   ├── facedetector.cpp/h
│   ├── facerecognizer.cpp/h
│   ├── databasemanager.cpp/h
│   ├── employeemanager.cpp/h/ui
│   └── attendancewidget.cpp/h/ui
│
├── 🔧 构建配置
│   └── CMakeLists.txt
│
├── 🐧 Linux 脚本（必须包含！）
│   ├── setup_full.sh       # 完整安装脚本（给没装 Qt 的人）
│   ├── build.sh            # 自动编译脚本（给已装好 Qt 的人）
│   └── run.sh              # 启动脚本
│
├── 📘 文档
│   └── UBUNTU_GUIDE.md     # 本文档
│
└── 📝 其他
    └── README.md           # 项目简介（可选）
```

> ⚠️ **注意：** 不需要包含 `build/` 目录（编译产物）、`faces/` 和 `photos/` 目录（用户数据），这些会在运行时自动创建。

---

## 🆘 技术支持

遇到问题时，请按以下顺序排查：

1. **查看本文档的"常见问题"章节**
2. **检查终端输出的详细错误日志**
3. **确认所有依赖已正确安装**
4. **尝试完全重新编译：`./build.sh rebuild`**

如仍无法解决，请收集以下信息以便求助：

```bash
# 收集系统信息
echo "=== 系统信息 ===" > debug_info.txt
uname -a >> debug_info.txt
cat /etc/os-release >> debug_info.txt
echo "" >> debug_info.txt

echo "=== Qt 信息 ===" >> debug_info.txt
which qmake >> debug_info.txt
qmake --version >> debug_info.txt 2>&1
echo "" >> debug_info.txt

echo "=== OpenCV 信息 ===" >> debug_info.txt
pkg-config --modversion opencv4 >> debug_info.txt 2>&1 || pkg-config --modversion opencv >> debug_info.txt 2>&1
echo "" >> debug_info.txt

echo "=== 编译日志（最后 50 行）===" >> debug_info.txt
tail -n 50 build/CMakeFiles/FaceAttend.dir/build.make >> debug_info.txt 2>/dev/null || echo "无编译日志" >> debug_info.txt

# 将 debug_info.txt 内容贴给开发者查看
cat debug_info.txt
```

---

## 📄 许可证

本项目仅供学习和研究使用。

**第三方库许可证：**
- **Qt 5.14.2:** LGPLv3 (https://www.qt.io/licensing)
- **OpenCV 4.x:** Apache 2.0 (https://opencv.org/license/)

---

## 🙏 致谢

感谢以下开源项目：
- [Qt Framework](https://www.qt.io/) - 强大的跨平台 GUI 框架
- [OpenCV](https://opencv.org/) - 开源计算机视觉库
- [SQLite](https://sqlite.org/) - 轻量级嵌入式数据库

---

**最后更新：** 2026-05-27  
**文档版本：** 1.1 (更新实战经验)  
**适用系统：** Ubuntu 20.04 LTS  
**FaceAttend Version:** 1.0.0

---

## 🚨 实战经验与已知问题（2026-01-27 更新）

> ⚠️ **重要：以下问题已在代码中修复，但记录在此供参考！**

### ✅ 已解决的问题列表

| # | 问题 | 原因 | 解决方案 | 状态 |
|---|------|------|---------|------|
| **1** | **CMake 找不到 Qt5** | Qt 安装路径非标准 (`/home/user/Qt5.14.2/5.14.2/gcc_64`) | `build.sh` 自动搜索多路径 | ✅ 已修复 |
| **2** | **OpenCV 头文件路径错误** | 源码编译的 OpenCV 在 `/usr/local/include/opencv4/` 下 | 所有 `.h` 文件改用 `<opencv4/opencv2/...>` | ✅ 已修复 |
| **3** | **缺少 opencv_contrib face 模块** | OpenCV 4.5.4 编译时未包含 contrib | 改用直方图比对算法（无需 contrib）| ✅ 已修复 |
| **4** | **视频颜色偏蓝/底片效果** | BGR→RGB 转换方法不兼容 Qt 5.14.2 | 使用 `cvtColor(COLOR_BGR2RGB)` 强制转换 | ✅ 已修复 |
| **5** | **QHeaderView 不完整类型** | Qt 5 需要显式 include | 添加 `#include <QHeaderView>` | ✅ 已修复 |
| **6** | **setPlaceholderText 不存在** | Qt 5.14 的 QComboBox 不支持此 API | 改用 `setCurrentText()` | ✅ 已修复 |
| **7** | **statusBar() 在 QDialog 中不可用** | 只有 QMainWindow 有 statusBar() | 改用 `qDebug()` + `setWindowTitle()` | ✅ 已修复 |
| **8** | **imread 未声明** | OpenCV 函数需加命名空间 | 改为 `cv::imread()` | ✅ 已修复 |

### 🔧 关键配置信息

#### 你的环境（已验证可用）

```bash
# Qt 5.14.2 实际安装位置
/home/zqh/Qt5.14.2/5.14.2/gcc_64

# OpenCV 4.5.4 实际安装位置
/usr/local

# OpenCV 头文件实际路径
/usr/local/include/opencv4/opencv2/

# Haar 级联分类器
/usr/local/share/opencv4/haarcascades/haarcascade_frontalface_alt.xml
# 或
/usr/local/include/opencv4/../../share/opencv4/haarcascades/haarcascade_frontalface_alt.xml
```

### 💡 编译命令速查

```bash
# 标准编译
./build.sh

# 清理后重编译（解决 CMake 缓存问题）
./build.sh rebuild

# 手动指定 Qt 和 OpenCV 路径
./build.sh --qt-path /home/$USER/Qt5.14.2/5.14.2/gcc_64 --opencv-path /usr/local

# 运行程序
./run.sh
```

### ⚡ 性能优化建议

1. **识别准确率提升**
   - 每个员工注册 **5-10 张**不同角度的照片
   - 保持注册和识别时光线一致
   - 正对摄像头，距离 30-50cm

2. **系统流畅度**
   - 如果 CPU 占用高，可降低帧率：
     ```cpp
     // mainwindow.cpp 中修改
     frameTimer->start(50);  // 从 33ms 改为 50ms (20 FPS)
     ```

3. **数据库维护**
   - 定期备份 `attendance.db`
   - 考勤记录建议每月归档一次

---

<div align="center">

**🎉 感谢使用 FaceAttend！祝工作愉快！🎉**

*如有任何问题或建议，欢迎反馈*

</div>
