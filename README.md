# FaceAttend - 人脸考勤系统

基于 Qt + OpenCV DNN 的离线人脸识别考勤系统，采用 YuNet 人脸检测与 SFace 人脸识别方案，即注册即识别，无需提前训练。

> 文档版本: v1.1

---

## 功能特性

- **实时人脸检测与识别** -- 绿框标注已注册人员（显示姓名与相似度百分比），红框标注未识别人脸
- **手动/自动双模式打卡** -- 手动模式由用户确认操作，自动模式检测到人脸后自动完成签到或签退
- **人员管理** -- 注册时手动填写工号（1-6位数字，唯一性校验），拍照录入人脸
- **考勤统计与CSV导出** -- 按日期范围查询记录，支持导出为CSV格式
- **SQLite数据库存储** -- 轻量嵌入式数据库，零配置，数据完全本地化
- **防重复机制** -- 每人每日仅可签到、签退各一次

---

## 技术架构

### 技术栈

| 组件 | 技术 | 版本要求 |
|------|------|----------|
| GUI框架 | Qt | 5.14.2 |
| 图像处理 | OpenCV | 4.5.4+ (需包含DNN模块) |
| 数据库 | SQLite | 内置 |
| 构建工具 | CMake | 3.10+ |
| 编程语言 | C++ | C++14 |

### 识别方案

| 模块 | 模型 | 说明 |
|------|------|------|
| 人脸检测 | YuNet (yunet.onnx) | OpenCV官方人脸检测器，输出N x 15矩阵（bbox + 5关键点 + 置信度） |
| 人脸识别 | SFace (face_recognizer_fast.onnx) | OpenCV官方人脸识别器，128维特征向量，LFW准确率99.60% |

关键设计要点：

- **余弦相似度阈值**: 0.363，高于此值判定为同一人
- **关键点对齐**: 使用 `alignCrop` 进行人脸对齐，这是识别精度的关键步骤
- **即注册即识别**: 注册时提取特征存入模型文件，识别时直接比对，无需离线训练过程

---

## 目录结构与文件说明

### 源代码文件

| 文件 | 作用 |
|------|------|
| `main.cpp` | 程序入口，初始化Qt应用并启动主窗口 |
| `mainwindow.h/cpp/ui` | 主窗口，负责摄像头控制、视频帧处理、人脸框绘制（绿框/红框）、签到/签退逻辑、UI布局 |
| `facedetector.h/cpp` | 人脸检测器，封装YuNet（yunet.onnx），提供`detectFacesRaw()`返回N×15检测矩阵（含5个关键点） |
| `dnn_recognizer.h/cpp` | DNN识别引擎，封装SFace（face_recognizer_fast.onnx），提供特征提取（alignCrop+feature）、特征比对（match）、员工注册/识别 |
| `facerecognizer.h/cpp` | 识别器门面类，组合FaceDetector和DNNRecognizer，提供统一的`predictFace()`、`trainModelWithFrame()`等接口 |
| `databasemanager.h/cpp` | 数据库管理，SQLite操作（员工CRUD、考勤记录、统计查询），单例模式 |
| `employeemanager.h/cpp/ui` | 人员管理窗口，注册员工（拍照+填写工号/姓名/部门）、删除员工（同步删除照片文件）、员工列表展示 |
| `attendancewidget.h/cpp/ui` | 考勤记录窗口，按日期/部门/员工筛选记录，统计出勤率，导出CSV |

### 构建配置

| 文件 | 作用 |
|------|------|
| `CMakeLists.txt` | CMake构建配置，定义编译选项、Qt/OpenCV依赖、源文件列表 |

### 脚本文件

| 文件 | 作用 |
|------|------|
| `build.sh` | 编译脚本，支持增量编译、`rebuild`完全重编译、`--qt-path`指定Qt路径 |
| `run.sh` | 启动脚本，自动设置LD_LIBRARY_PATH后运行程序 |
| `setup_full.sh` | 完整环境安装脚本，自动安装Qt 5.14.2 + OpenCV + 编译项目 |
| `setup_ubuntu.sh` | Ubuntu快速部署脚本，已装Qt/OpenCV时使用，只编译项目 |
| `db_manager.sh` | 数据库管理工具，命令行查看/备份/清理/重置数据库 |

### 文档文件

| 文件 | 作用 |
|------|------|
| `README.md` | 项目总览，功能特性、技术架构、文件说明、快速开始 |
| `QUICK_START.md` | 快速入门指南，面向新用户的最简安装和使用步骤 |
| `USER_GUIDE.md` | 用户使用手册，详细的操作指南（注册、签到、考勤、管理） |
| `UBUNTU_GUIDE.md` | Ubuntu部署指南，面向管理员/开发者，环境配置和高级设置 |

### 运行时数据目录

```
FaceAttend/
├── models/                        # ONNX模型文件
│   ├── yunet.onnx                 # YuNet人脸检测模型
│   └── face_recognizer_fast.onnx  # SFace人脸识别模型
│
├── faces/                         # 注册人脸照片（运行时生成）
├── photos/                        # 拍照保存目录（运行时生成）
├── attendance.db                  # SQLite数据库（运行时生成）
└── face_model.yml                 # 人脸特征模型（运行时生成）
```

数据存储路径说明：所有运行时数据（数据库、模型、照片）均存放在项目根目录下，与源代码同级。

---

## 快速开始

### 前置条件

- Ubuntu 20.04 LTS 或更新版本
- Qt 5.14.2
- OpenCV 4.5.4+ (需编译DNN模块)
- USB摄像头

### 方式一: 已安装依赖

```bash
git clone <repo-url>
cd FaceAttend
chmod +x *.sh
./build.sh
./run.sh
```

### 方式二: 从零部署 (Ubuntu)

```bash
git clone <repo-url>
cd FaceAttend
chmod +x *.sh
./setup_ubuntu.sh    # 快速部署环境
./build.sh
./run.sh
```

### 方式三: 完整环境安装

```bash
./setup_full.sh      # 安装Qt + OpenCV等全部依赖
./build.sh
./run.sh
```

### 编译脚本用法

```bash
./build.sh                    # 增量编译
./build.sh rebuild            # 清理后重新编译
./build.sh --qt-path /path   # 指定Qt安装路径
```

---

## 配置说明

### 快捷键

| 快捷键 | 功能 |
|--------|------|
| F1 | 打开摄像头 |
| F2 | 关闭摄像头 |
| Space | 拍照 |
| Ctrl+M | 打开人员管理 |
| Ctrl+A | 打开考勤记录 |
| Ctrl+Q | 退出程序 |

### 工作时间

默认工作时间为 09:00 - 18:00，可在 `databasemanager.cpp` 中修改。

### 模型文件

将以下ONNX模型文件放置于项目根目录的 `models/` 文件夹中：

- `yunet.onnx` -- YuNet人脸检测模型
- `face_recognizer_fast.onnx` -- SFace人脸识别模型

这两个模型可从OpenCV官方仓库获取。

---

## 常见问题

**Q: 编译时提示找不到OpenCV DNN模块?**

A: 确认OpenCV编译时启用了DNN模块。可通过 `pkg-config --libs opencv4` 检查链接库中是否包含DNN。若未包含，需重新编译OpenCV并开启 `-DBUILD_opencv_dnn=ON`。

**Q: 人脸识别准确率低?**

A: 检查以下几点：(1) 确认 `models/` 目录下的ONNX模型文件完整且版本正确；(2) 注册时确保光线充足、人脸正对摄像头；(3) 关键点对齐（alignCrop）是识别精度的关键，确认该步骤未被跳过。

**Q: 运行时找不到数据库或模型文件?**

A: 所有数据文件均存放在项目根目录下，请确保从项目根目录启动程序（使用 `./run.sh` 而非从build目录直接运行二进制）。

**Q: 如何修改相似度阈值?**

A: 余弦相似度阈值默认为0.363，可在 `facerecognizer.cpp` 中调整。降低阈值可减少误识别但可能增加漏识别，提高阈值则相反。

**Q: 如何重置数据库?**

A: 运行 `./db_manager.sh`，选择"完全重置数据库"；或直接删除项目根目录下的 `attendance.db` 文件，程序下次启动时会自动重建。

**Q: 工号格式要求?**

A: 工号为1-6位纯数字，系统会进行唯一性校验，不可与已注册工号重复。
