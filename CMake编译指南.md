# CMake 编译指南

**面向对象**：需要编译 C++ DLL 的开发者
**目标**：理解如何使用 CMake 编译 DataTransformDLL 和 ClassifierDLL

---

## 📚 目录

1. [CMake 基础概念](#cmake-基础概念)
2. [编译 DataTransformDLL](#编译-datatransformdll)
3. [编译 ClassifierDLL](#编译-classifierdll)
4. [CMakeLists.txt 详解](#cmakeliststxt-详解)
5. [常见问题](#常见问题)

---

## CMake 基础概念

### 什么是 CMake？

**CMake** 是一个跨平台的构建系统生成器。它不直接编译代码，而是生成特定平台的构建文件（如 Visual Studio 的 .sln 文件，或 Makefile）。

### CMake 工作流程

```
CMakeLists.txt  →  CMake  →  构建文件  →  编译器  →  可执行文件/DLL
   (配置文件)      (生成器)   (.sln等)    (MSVC等)
```

### 基本命令

```bash
# 1. 配置项目（生成构建文件）
cmake -S <源码目录> -B <构建目录> [选项]

# 2. 编译项目
cmake --build <构建目录> --config <配置>

# 3. 清理重新编译
cmake --build <构建目录> --config <配置> --clean-first
```

**参数说明：**
- `-S` (source)：源代码目录（包含 CMakeLists.txt）
- `-B` (build)：构建目录（生成的文件存放位置）
- `--config`：编译配置（Debug 或 Release）
- `--clean-first`：编译前先清理旧文件

---

## 编译 DataTransformDLL

### 项目结构

```
Data_Transform/matlab.opencv.2/
├── CMakeLists.txt              # CMake 配置文件
├── DataTransformDLL.cpp        # 源代码
└── build/                      # 构建目录（自动生成）
    ├── DataTransformDLL.sln    # Visual Studio 解决方案
    ├── bin/Release/            # 输出目录
    │   └── DataTransformDLL.dll
    └── ...
```

### 步骤 1: 首次配置（只需一次）

```bash
cd Data_Transform/matlab.opencv.2

# 配置项目
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

**命令解析：**
- `cmake`：调用 CMake
- `-S .`：源码在当前目录（`.` 表示当前目录）
- `-B build`：构建文件放在 `build` 目录
- `-DCMAKE_BUILD_TYPE=Release`：设置为 Release 模式（优化编译）

**输出示例：**
```
-- The C compiler identification is MSVC 19.41.34120.0
-- The CXX compiler identification is MSVC 19.41.34120.0
-- Detecting C compiler ABI info
-- Detecting C compiler ABI info - done
-- Check for working C compiler: C:/Program Files/Microsoft Visual Studio/.../cl.exe - skipped
-- Detecting C compile features
-- Detecting C compile features - done
-- Detecting CXX compiler ABI info
-- Detecting CXX compiler ABI info - done
-- Check for working CXX compiler: C:/Program Files/Microsoft Visual Studio/.../cl.exe - skipped
-- Detecting CXX compile features
-- Detecting CXX compile features - done
-- Configuring done
-- Generating done
-- Build files have been written to: D:/Projects_/Qinghua_Project/基于光学特征分类/Data_Transform/matlab.opencv.2/build
```

### 步骤 2: 编译

```bash
# 编译 Release 版本
cmake --build build --config Release
```

**命令解析：**
- `cmake --build build`：编译 `build` 目录中的项目
- `--config Release`：使用 Release 配置

**输出示例：**
```
MSBuild version 17.11.9+a69bbaaf5 for .NET Framework

  1>Checking Build System
  Building Custom Rule D:/Projects_/Qinghua_Project/基于光学特征分类/Data_Transform/matlab.opencv.2/CMakeLists.txt
  DataTransformDLL.cpp
  正在创建库 D:/Projects_/Qinghua_Project/基于光学特征分类/Data_Transform/matlab.opencv.2/build/lib/RELEASE/DataTransformDLL.lib 和对象 D:/Projects_/Qinghua_Project/基于光学特征分类/Data_Transform/matlab.opencv.2/build/lib/RELEASE/DataTransformDLL.exp
  DataTransformDLL.vcxproj -> D:\Projects_\Qinghua_Project\基于光学特征分类\Data_Transform\matlab.opencv.2\build\bin\RELEASE\DataTransformDLL.dll
```

### 步骤 3: 清理重新编译（修改代码后）

```bash
# 清理并重新编译
cmake --build build --config Release --clean-first
```

**命令解析：**
- `--clean-first`：先删除旧的编译文件，再重新编译

### 输出文件位置

编译成功后，DLL 文件在：
```
Data_Transform/matlab.opencv.2/build/bin/Release/DataTransformDLL.dll
```

---

## 编译 ClassifierDLL

### 项目结构

```
CPP/
├── CMakeLists.txt              # CMake 配置文件
├── ClassifierDLL.cpp           # 分类器 DLL 源码
├── simple_classifier.cpp       # 测试程序源码
├── lightgbm_model.onnx         # 模型文件
├── scaler_params.json          # 标准化参数
├── label_mapping.json          # 类别映射
└── build/                      # 构建目录
    ├── ClassifierDLL.sln       # Visual Studio 解决方案
    └── bin/Release/            # 输出目录
        ├── ClassifierDLL.dll
        ├── SimpleClassifier.exe
        ├── onnxruntime.dll
        ├── lightgbm_model.onnx
        ├── scaler_params.json
        └── label_mapping.json
```

### 步骤 1: 首次配置（只需一次）

```bash
cd CPP

# 配置项目（需要指定 ONNX Runtime 路径）
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DONNXRUNTIME_DIR=C:/onnxruntime
```

**命令解析：**
- `-DONNXRUNTIME_DIR=C:/onnxruntime`：指定 ONNX Runtime 库的位置
  - 这是一个自定义的 CMake 变量
  - 在 CMakeLists.txt 中会用到这个路径

**重要：** 确保 `C:/onnxruntime` 目录存在，并包含：
```
C:/onnxruntime/
├── include/
│   └── onnxruntime_cxx_api.h
└── lib/
    └── onnxruntime.lib
```

### 步骤 2: 编译

```bash
# 编译 Release 版本
cmake --build build --config Release
```

### 步骤 3: 清理重新编译

```bash
# 清理并重新编译
cmake --build build --config Release --clean-first
```

### 输出文件位置

编译成功后，文件在：
```
CPP/build/bin/Release/
├── ClassifierDLL.dll           # 分类器 DLL
├── SimpleClassifier.exe        # 测试程序
├── onnxruntime.dll             # ONNX Runtime 依赖
├── lightgbm_model.onnx         # 模型文件（自动复制）
├── scaler_params.json          # 标准化参数（自动复制）
└── label_mapping.json          # 类别映射（自动复制）
```

---

## CMakeLists.txt 详解

### DataTransformDLL 的 CMakeLists.txt

让我看看实际的配置文件：

```cmake
cmake_minimum_required(VERSION 3.10)
project(DataTransformDLL)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 添加 DLL 项目
add_library(DataTransformDLL SHARED
    DataTransformDLL.cpp
)

# 设置输出目录
set_target_properties(DataTransformDLL PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib
)

# Windows 特定设置
if(WIN32)
    target_compile_definitions(DataTransformDLL PRIVATE
        _CRT_SECURE_NO_WARNINGS
    )
endif()
```

**关键配置说明：**

1. **`cmake_minimum_required(VERSION 3.10)`**
   - 指定最低 CMake 版本

2. **`project(DataTransformDLL)`**
   - 项目名称

3. **`set(CMAKE_CXX_STANDARD 17)`**
   - 使用 C++17 标准

4. **`add_library(DataTransformDLL SHARED ...)`**
   - 创建一个共享库（DLL）
   - `SHARED` 表示动态链接库
   - 源文件：`DataTransformDLL.cpp`

5. **`set_target_properties(...)`**
   - 设置输出目录
   - `RUNTIME_OUTPUT_DIRECTORY`：DLL 输出位置
   - `LIBRARY_OUTPUT_DIRECTORY`：.lib 文件位置
   - `ARCHIVE_OUTPUT_DIRECTORY`：静态库位置

### ClassifierDLL 的 CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.10)
project(ClassifierDLL)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找 ONNX Runtime
set(ONNXRUNTIME_DIR "C:/onnxruntime" CACHE PATH "ONNX Runtime directory")

# 添加 DLL 项目
add_library(ClassifierDLL SHARED
    ClassifierDLL.cpp
)

# 包含 ONNX Runtime 头文件
target_include_directories(ClassifierDLL PRIVATE
    ${ONNXRUNTIME_DIR}/include
)

# 链接 ONNX Runtime 库
target_link_libraries(ClassifierDLL PRIVATE
    ${ONNXRUNTIME_DIR}/lib/onnxruntime.lib
)

# 添加测试程序
add_executable(SimpleClassifier
    simple_classifier.cpp
)

target_include_directories(SimpleClassifier PRIVATE
    ${ONNXRUNTIME_DIR}/include
)

target_link_libraries(SimpleClassifier PRIVATE
    ${ONNXRUNTIME_DIR}/lib/onnxruntime.lib
)

# 设置输出目录
set_target_properties(ClassifierDLL SimpleClassifier PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib
)

# 复制依赖文件到输出目录
add_custom_command(TARGET ClassifierDLL POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${ONNXRUNTIME_DIR}/lib/onnxruntime.dll
        $<TARGET_FILE_DIR:ClassifierDLL>
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/lightgbm_model.onnx
        $<TARGET_FILE_DIR:ClassifierDLL>
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/scaler_params.json
        $<TARGET_FILE_DIR:ClassifierDLL>
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/label_mapping.json
        $<TARGET_FILE_DIR:ClassifierDLL>
)
```

**关键配置说明：**

1. **`set(ONNXRUNTIME_DIR ...)`**
   - 定义 ONNX Runtime 路径变量
   - `CACHE PATH` 表示可以通过命令行覆盖

2. **`target_include_directories(...)`**
   - 添加头文件搜索路径
   - `PRIVATE` 表示只对当前目标有效

3. **`target_link_libraries(...)`**
   - 链接外部库
   - 链接 `onnxruntime.lib`

4. **`add_custom_command(... POST_BUILD)`**
   - 编译后自动执行的命令
   - `copy_if_different`：只在文件不同时复制
   - 自动复制 DLL 和模型文件到输出目录

---

## 常见问题

### Q1: 找不到 CMake

**错误信息：**
```
'cmake' 不是内部或外部命令，也不是可运行的程序
```

**解决方案：**
1. 安装 CMake：https://cmake.org/download/
2. 或者使用 Visual Studio 自带的 CMake：
   ```bash
   "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
   ```

### Q2: 找不到 ONNX Runtime

**错误信息：**
```
CMake Error: Could not find ONNX Runtime
```

**解决方案：**
1. 下载 ONNX Runtime：https://github.com/microsoft/onnxruntime/releases
2. 解压到 `C:/onnxruntime`
3. 或者在配置时指定路径：
   ```bash
   cmake -S . -B build -DONNXRUNTIME_DIR=D:/path/to/onnxruntime
   ```

### Q3: 编译警告 (Warning)

**警告信息：**
```
warning C4267: "初始化": 从"size_t"转换到"int"，可能丢失数据
```

**说明：**
- 这些是类型转换警告，不影响功能
- 可以忽略，或者修改代码消除警告

### Q4: 修改代码后如何重新编译？

**方法 1：清理重新编译（推荐）**
```bash
cmake --build build --config Release --clean-first
```

**方法 2：只编译修改的文件**
```bash
cmake --build build --config Release
```

**方法 3：删除 build 目录重新开始**
```bash
rm -rf build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

### Q5: Debug vs Release 有什么区别？

| 配置 | 优化 | 调试信息 | 文件大小 | 运行速度 | 用途 |
|------|------|----------|----------|----------|------|
| Debug | 无 | 有 | 大 | 慢 | 开发调试 |
| Release | 有 | 无 | 小 | 快 | 生产部署 |

**编译 Debug 版本：**
```bash
cmake --build build --config Debug
```

**编译 Release 版本：**
```bash
cmake --build build --config Release
```

### Q6: 如何查看详细的编译输出？

```bash
# 添加 --verbose 参数
cmake --build build --config Release --verbose
```

---

## 完整工作流程示例

### 场景 1: 首次编译 DataTransformDLL

```bash
# 1. 进入目录
cd Data_Transform/matlab.opencv.2

# 2. 配置项目
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

# 3. 编译
cmake --build build --config Release

# 4. 查看输出
ls build/bin/Release/DataTransformDLL.dll
```

### 场景 2: 修改代码后重新编译

```bash
# 1. 修改 DataTransformDLL.cpp
# 2. 清理并重新编译
cd Data_Transform/matlab.opencv.2
cmake --build build --config Release --clean-first

# 3. 复制到 WPF 项目
cd ../..
cp Data_Transform/matlab.opencv.2/build/bin/Release/DataTransformDLL.dll ocean4-4/ocean4-4/bin/Debug/net8.0-windows/
```

### 场景 3: 首次编译 ClassifierDLL

```bash
# 1. 确保模型文件在 CPP 目录
cd CPP
ls lightgbm_model.onnx scaler_params.json label_mapping.json

# 2. 配置项目
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DONNXRUNTIME_DIR=C:/onnxruntime

# 3. 编译
cmake --build build --config Release

# 4. 测试
cd build/bin/Release
./SimpleClassifier.exe ../../../TEST.csv

# 5. 复制到 WPF 项目
cd ../../../..
cp CPP/build/bin/Release/ClassifierDLL.dll ocean4-4/ocean4-4/bin/Debug/net8.0-windows/
cp CPP/build/bin/Release/onnxruntime.dll ocean4-4/ocean4-4/bin/Debug/net8.0-windows/
cp CPP/build/bin/Release/lightgbm_model.onnx ocean4-4/ocean4-4/bin/Debug/net8.0-windows/
cp CPP/build/bin/Release/scaler_params.json ocean4-4/ocean4-4/bin/Debug/net8.0-windows/
cp CPP/build/bin/Release/label_mapping.json ocean4-4/ocean4-4/bin/Debug/net8.0-windows/
```

---

## 快速参考

### 常用命令

```bash
# 配置项目（首次）
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

# 编译
cmake --build build --config Release

# 清理重新编译
cmake --build build --config Release --clean-first

# 查看详细输出
cmake --build build --config Release --verbose

# 删除构建目录
rm -rf build
```

### 目录结构

```
项目根目录/
├── CMakeLists.txt          # CMake 配置文件
├── 源代码.cpp
└── build/                  # 构建目录（自动生成）
    ├── *.sln               # Visual Studio 解决方案
    ├── bin/Release/        # 输出目录
    │   └── *.dll
    └── ...
```

---

## 总结

### CMake 的优势

- ✅ **跨平台**：同一份 CMakeLists.txt 可以在 Windows、Linux、macOS 上使用
- ✅ **自动化**：自动处理依赖关系、头文件路径、库链接
- ✅ **灵活**：支持多种编译器（MSVC、GCC、Clang）
- ✅ **可维护**：配置文件清晰，易于修改

### 关键概念

1. **配置阶段**：`cmake -S . -B build` - 生成构建文件
2. **编译阶段**：`cmake --build build` - 实际编译代码
3. **输出目录**：`build/bin/Release/` - 编译结果位置

### 下一步

- 学习更多 CMake 命令：https://cmake.org/cmake/help/latest/
- 了解 CMakeLists.txt 语法：https://cmake.org/cmake/help/latest/manual/cmake-language.7.html
- 查看项目的 CMakeLists.txt 文件，理解具体配置

---

**相关文档：**
- [算法工程师工作流程指南.md](算法工程师工作流程指南.md)
- [CPP_DLL_到_CSharp_调用详解.md](CPP_DLL_到_CSharp_调用详解.md)
- [数据转换程序封装方案.md](数据转换程序封装方案.md)
