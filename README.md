# 🎭 FaceAttend - 智能人脸考勤系统

<p align="center">
  <strong>基于 Qt 5.14.2 + OpenCV 4.x 的现代化人脸识别考勤系统</strong>
</p>

<p align="center">
  <img src="https://via.placeholder.com/800x400?text=FaceAttend+Main+Interface&font_size=24" alt="FaceAttend 主界面" />
</p>

---

## ✨ 功能特性

- 🎯 **实时人脸检测** - Haar 级联分类器，30 FPS 实时检测
- 🧠 **智能人脸识别** - 直方图比对算法，快速准确
- ⚡ **自动打卡** - 检测到人脸后 1.5 秒自动签到
- 👥 **多人支持** - 同时识别多张人脸
- 💾 **数据持久化** - SQLite 数据库，安全可靠
- 📊 **统计报表** - 支持导出 CSV，Excel 可直接打开

## 🛠️ 技术栈

| 组件 | 技术 | 版本 |
|------|------|------|
| GUI框架 | Qt (C++) | 5.14.2 |
| 图像处理 | OpenCV | 4.5.4 |
| 数据库 | SQLite | 内置 |
| 构建工具 | CMake | 3.10+ |
| 编程语言 | C++ | C++14 |

## 📋 系统要求

- ✅ **操作系统**: Ubuntu 20.04 LTS (或更新版本)
- ✅ **硬件**: 双核 CPU + 4GB RAM + USB摄像头
- ✅ **依赖**: Qt 5.14.2, OpenCV 4.x

## 🚀 快速开始

### 方式 A：已安装依赖（推荐）

```bash
# 1. 克隆仓库
git clone <your-repo-url>
cd FaceAttend

# 2. 赋予脚本权限
chmod +x *.sh

# 3. 编译
./build.sh

# 4. 运行
./run.sh
```

### 方式 B：从零开始安装

```bash
# 运行完整环境安装脚本（自动安装 Qt + OpenCV）
./setup_full.sh

# 然后编译运行...
./build.sh && ./run.sh
```

详细安装指南请查看 [UBUNTU_GUIDE.md](UBUNTU_GUIDE.md)

## 📖 文档

| 文档 | 说明 | 适用人群 |
|------|------|---------|
| [**QUICK_START.md**](QUICK_START.md) | ⚡ 一页纸快速入门 | 新手、急性子 |
| [**USER_GUIDE.md**](USER_GUIDE.md) | 📘 完整使用手册 | 所有用户 |
| [**UBUNTU_GUIDE.md**](UBUNTU_GUIDE.md) | 🐧 Ubuntu 部署指南 | 系统管理员 |

## 🎮 核心功能演示

### 1️⃣ 录入新员工人脸

```
Ctrl+M → 打开人员管理 → 📸拍照 → 填写信息 → ✅注册
```

详见 [USER_GUIDE.md 第 1 章](USER_GUIDE.md#1️⃣-录入新员工人脸)

### 2️⃣ 人脸签到打卡

```
F1 打开摄像头 → 正对摄像头 → 等 1.5 秒 → 自动完成！✅
```

详见 [USER_GUIDE.md 第 2 章](USER_GUIDE.md#2️⃣-人脸签到打卡)

### 3️⃣ 查看考勤统计

```
Ctrl+A → 选择日期范围 → 查看/导出报表
```

详见 [USER_GUIDE.md 第 3 章](USER_GUIDE.md#3️⃣-查看考勤记录)

## 📂 项目结构

```
FaceAttend/
├── 📄 核心源码 (13 files)
│   ├── main.cpp                    # 程序入口
│   ├── mainwindow.h/cpp/ui         # 主窗口界面
│   ├── facedetector.h/cpp          # 人脸检测模块
│   ├── facerecognizer.h/cpp        # 人脸识别模块
│   ├── databasemanager.h/cpp       # 数据库管理
│   ├── employeemanager.h/cpp/ui    # 人员管理界面
│   └── attendancewidget.h/cpp/ui   # 考勤统计界面
│
├── 🔧 配置与脚本
│   ├── CMakeLists.txt              # 构建配置
│   ├── build.sh                   # 自动编译脚本
│   ├── run.sh                     # 启动脚本
│   └── setup_full.sh              # 完整环境安装
│
├── 📘 文档 (3 files)
│   ├── QUICK_START.md             # 快速入门 ⚡
│   ├── USER_GUIDE.md              # 使用手册 📘
│   └── UBUNTU_GUIDE.md            # 部署指南 🐧
│
└── 📦 数据目录 (运行时生成)
    ├── faces/                     # 员工人脸照片
    ├── photos/                    # 拍照缓存
    ├── attendance.db              # SQLite 数据库
    └── face_model.yml             # 识别模型
```

## 🔒 安全与隐私

本项目高度重视用户隐私：

- ✅ **人脸照片本地存储** - 不上传云端
- ✅ **数据库加密保护** - SQLite 可选加密
- ✅ **无网络请求** - 完全离线运行
- ✅ **数据自主可控** - 用户完全拥有自己的数据

> ⚠️ **注意**: `faces/` 和 `attendance.db` 已加入 `.gitignore`，不会提交到 Git

## 🤝 贡献指南

欢迎提交 Issue 和 Pull Request！

### 开发流程

1. Fork 本仓库
2. 创建特性分支 (`git checkout -b feature/AmazingFeature`)
3. 提交更改 (`git commit -m 'Add some AmazingFeature'`)
4. 推送到分支 (`git push origin feature/AmazingFeature`)
5. 开启 Pull Request

### 代码规范

- 遵循现有代码风格
- 注释使用中文（与代码一致）
- 提交信息使用英文（符合国际惯例）

## 📜 许可证

本项目采用 MIT 许可证 - 详见 [LICENSE](LICENSE) 文件

## 👥 致谢

感谢以下开源项目：

- [Qt Framework](https://www.qt.io/) - 强大的跨平台 GUI 框架
- [OpenCV](https://opencv.org/) - 开源计算机视觉库
- [SQLite](https://sqlite.org/) - 轻量级嵌入式数据库

---

<div align="center">

**🌟 Star 这个项目如果对你有帮助！**

**📖 Issues 欢迎！PRs 更欢迎！**

</div>

<p align="center">
  <sub>Made with ❤️ using Qt + OpenCV</sub>
</p>
