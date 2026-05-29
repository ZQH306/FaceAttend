cmake_minimum_required(VERSION 3.10)
project(FaceAttend VERSION 1.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# 自动查找 Qt5（支持多种安装方式）
if(NOT Qt5_DIR)
    # 方法1: 使用环境变量 QTDIR
    if(DEFINED ENV{QTDIR} AND EXISTS "$ENV{QTDIR}")
        set(Qt5_DIR "$ENV{QTDIR}" CACHE PATH "Qt5 directory" FORCE)
        message(STATUS "Found Qt5 via QTDIR: ${Qt5_DIR}")
    endif()
endif()

# 如果还没找到，尝试常见路径
if(NOT Qt5_DIR OR NOT EXISTS "${Qt5_DIR}/Qt5Config.cmake")
    # 常见 Qt 安装路径列表（按优先级排序）
    set(QT_CANDIDATE_PATHS
        "$ENV{QTDIR}"
        "$ENV{HOME}/Qt5.14.2/5.14.2/gcc_64"
        "$ENV{HOME}/Qt/5.14.2/gcc_64"
        "/opt/qt514"
        "/opt/qt5.14.2"
        "/usr/lib/x86_64-linux-gnu/cmake/Qt5"
        "/usr/local/lib/cmake/Qt5"
    )
    
    # 遍历路径查找
    foreach(QT_CANDIDATE ${QT_CANDIDATE_PATHS})
        if(EXISTS "${QT_CANDIDATE}")
            if(IS_DIRECTORY "${QT_CANDIDATE}/lib/cmake/Qt5" AND EXISTS "${QT_CANDIDATE}/lib/cmake/Qt5/Qt5Config.cmake")
                set(Qt5_DIR "${QT_CANDIDATE}/lib/cmake/Qt5" CACHE PATH "Qt5 directory" FORCE)
                message(STATUS "Found Qt5 at: ${Qt5_DIR}")
            elseif(EXISTS "${QT_CANDIDATE}/Qt5Config.cmake")
                set(Qt5_DIR "${QT_CANDIDATE}" CACHE PATH "Qt5 directory" FORCE)
                message(STATUS "Found Qt5 at: ${Qt5_DIR}")
            endif()
        endif()
    endforeach()
endif()

find_package(Qt5 REQUIRED COMPONENTS
    Core
    Widgets
    Sql
)

# 查找 OpenCV (需要 4.5.4+ 以支持 FaceDetectorYN 和 FaceRecognizerSF)
find_package(OpenCV 4.5.4 REQUIRED)

message(STATUS "Qt5 version: ${Qt5_VERSION}")
message(STATUS "OpenCV version: ${OpenCV_VERSION}")

# 验证 OpenCV 版本支持 YuNet/SFace
if(OpenCV_VERSION VERSION_LESS "4.5.4")
    message(FATAL_ERROR "OpenCV 4.5.4+ required for YuNet and SFace support! Found: ${OpenCV_VERSION}")
endif()

# 添加源文件
set(SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    facedetector.cpp
    facedetector.h
    facerecognizer.cpp
    facerecognizer.h
    dnn_recognizer.cpp
    dnn_recognizer.h
    databasemanager.cpp
    databasemanager.h
    employeemanager.cpp
    employeemanager.h
    employeemanager.ui
    attendancewidget.cpp
    attendancewidget.h
    attendancewidget.ui
)

add_executable(${PROJECT_NAME} ${SOURCES})

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt5::Core
    Qt5::Widgets
    Qt5::Sql
    ${OpenCV_LIBS}
)

# Linux 特定设置
if(UNIX AND NOT APPLE)
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra)
    install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION bin)
endif()

add_custom_command(TARGET ${PROJECT_NAME} PRE_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_SOURCE_DIR}/models"
    COMMENT "Ensuring models directory exists in project root"
)
