# FaceAttend 快速入门

**人脸考勤系统 | 文档版本 v1.1**

技术栈: Qt 5.14.2 + OpenCV 4.5.4+ + SQLite
识别方案: YuNet + SFace (ONNX模型, 即注册即识别)

---

## 快速开始

### 1. 获取代码

```bash
git clone <仓库地址>
cd FaceAttend
```

或直接解压项目压缩包。

### 2. 安装依赖 (二选一)

完整安装 (自动安装 Qt + OpenCV + 编译):

```bash
./setup_full.sh
```

快速部署 (已安装 Qt/OpenCV 时使用):

```bash
./setup_ubuntu.sh
```

### 3. 编译

```bash
./build.sh
```

如需清理后重新编译:

```bash
./build.sh rebuild
```

### 4. 运行

```bash
./run.sh
```

---

## 首次使用

### 第一步: 打开摄像头

启动程序后, 点击主界面的"打开摄像头"按钮。

### 第二步: 注册员工

1. 点击菜单 **文件 -> 人员管理** (或按 `Ctrl+M`)
2. 填写工号 (1-6位数字)、姓名、部门
3. 点击"拍照采集人脸", 正对摄像头, 等待绿色框出现后完成拍摄
4. 点击"注册员工"

注册完成后该员工即可被识别。

### 第三步: 签到/签退

1. 回到主界面, 确保摄像头已打开
2. 让员工正对摄像头, 等待识别 (出现绿框及姓名)
3. 点击"签到打卡"或"签退下班"

---

## 数据存储

所有数据存储在项目根目录下 (非 build/):

| 路径 | 内容 |
|------|------|
| `attendance.db` | 考勤数据库 |
| `face_model.yml` | 人脸识别模型 |
| `faces/` | 员工人脸照片 |
| `photos/` | 拍照缓存 |
| `models/` | ONNX模型文件 |

---

## 常见问题

**找不到 Qt**

```bash
./build.sh --qt-path /path/to/qt
```

**找不到 OpenCV**

确保 OpenCV 版本为 4.5.4 及以上, 且包含 DNN 模块。

**摄像头打不开**

```bash
sudo usermod -aG video $USER
```

执行后需重新登录。

**中文乱码**

```bash
sudo apt install fonts-wqy-zenhei
```

---

**文档版本**: v1.1 (2026-05-29)
