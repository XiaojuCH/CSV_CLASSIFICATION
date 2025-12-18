# C++ DLL 到 C# WPF 调用详解

**面向对象**：想了解如何让 C++ DLL 在 C# 中被调用的开发者
**技术**：P/Invoke (Platform Invocation Services)

---

## 📚 目录

1. [核心概念](#核心概念)
2. [C++ 端：导出函数](#c-端导出函数)
3. [C# 端：声明和调用](#c-端声明和调用)
4. [数据类型映射](#数据类型映射)
5. [完整示例](#完整示例)
6. [常见问题](#常见问题)

---

## 核心概念

### 什么是 P/Invoke？

**P/Invoke (Platform Invocation Services)** 是 .NET 提供的一种机制，允许 C# 代码调用非托管代码（如 C/C++ DLL）中的函数。

### 工作流程

```
┌─────────────┐         P/Invoke         ┌─────────────┐
│   C# WPF    │  ──────────────────────> │  C++ DLL    │
│  (托管代码)  │                          │ (非托管代码) │
│             │  <──────────────────────  │             │
└─────────────┘      返回结果            └─────────────┘
```

---

## C++ 端：导出函数

### 1. 使用 `extern "C"` 和 `__declspec(dllexport)`

**为什么需要 `extern "C"`？**
- C++ 编译器会对函数名进行 **名称修饰 (Name Mangling)**
- 例如：`Initialize` 可能被编译为 `?Initialize@@YAHPEB_W00@Z`
- `extern "C"` 告诉编译器使用 C 风格的函数名（不修饰）

**为什么需要 `__declspec(dllexport)`？**
- 告诉编译器将这个函数导出到 DLL 的导出表
- 这样其他程序才能找到并调用这个函数

### 2. 示例：Initialize 函数

```cpp
// ClassifierDLL.cpp

extern "C" __declspec(dllexport) int Initialize(
    const wchar_t* model_path,      // 宽字符字符串指针
    const wchar_t* scaler_path,     // 宽字符字符串指针
    const wchar_t* label_path       // 宽字符字符串指针
) {
    try {
        // 加载模型文件
        wifstream scaler_file(scaler_path);
        if (!scaler_file.is_open()) {
            return -1; // 失败返回错误码
        }

        // ... 其他初始化代码 ...

        g_initialized = true;
        return 0; // 成功返回 0
    } catch (...) {
        return -99; // 异常返回错误码
    }
}
```

**关键点：**
- ✅ 使用 `extern "C"` 避免名称修饰
- ✅ 使用 `__declspec(dllexport)` 导出函数
- ✅ 使用简单的数据类型（int, float, 指针）
- ✅ 返回错误码而不是抛出异常（C# 无法捕获 C++ 异常）

### 3. 示例：Predict 函数

```cpp
extern "C" __declspec(dllexport) int Predict(
    const float* features,          // 输入：特征数组指针
    int feature_count,              // 输入：特征数量
    float* probabilities,           // 输出：概率数组指针
    int* predicted_class            // 输出：预测类别指针
) {
    if (!g_initialized) {
        return -1; // 未初始化
    }

    if (feature_count != 20) {
        return -2; // 特征数量错误
    }

    try {
        // 标准化特征
        vector<float> scaled_features(20);
        for (int i = 0; i < 20; i++) {
            scaled_features[i] = (features[i] - g_mean[i]) / g_scale[i];
        }

        // ONNX 推理
        // ... 推理代码 ...

        // 将结果写入输出参数
        *predicted_class = max_index;
        for (int i = 0; i < num_classes; i++) {
            probabilities[i] = output_data[i];
        }

        return 0; // 成功
    } catch (...) {
        return -99; // 异常
    }
}
```

**关键点：**
- ✅ 使用指针传递输出参数（`float* probabilities`, `int* predicted_class`）
- ✅ 返回错误码表示成功/失败
- ✅ 不抛出异常，所有错误通过返回值传递

---

## C# 端：声明和调用

### 1. 使用 `DllImport` 声明函数

```csharp
// Classifier.cs

using System.Runtime.InteropServices;

public class Classifier
{
    // 声明 C++ DLL 中的 Initialize 函数
    [DllImport("ClassifierDLL.dll", CallingConvention = CallingConvention.Cdecl)]
    private static extern int Initialize(
        [MarshalAs(UnmanagedType.LPWStr)] string modelPath,
        [MarshalAs(UnmanagedType.LPWStr)] string scalerPath,
        [MarshalAs(UnmanagedType.LPWStr)] string labelPath
    );

    // 声明 C++ DLL 中的 Predict 函数
    [DllImport("ClassifierDLL.dll", CallingConvention = CallingConvention.Cdecl)]
    private static extern int Predict(
        float[] features,           // C# 数组自动转换为指针
        int featureCount,
        float[] probabilities,      // 输出数组
        out int predictedClass      // out 参数对应 C++ 的指针
    );
}
```

**关键点：**
- ✅ `[DllImport("ClassifierDLL.dll")]` - 指定 DLL 文件名
- ✅ `CallingConvention = CallingConvention.Cdecl` - 指定调用约定（必须与 C++ 一致）
- ✅ `[MarshalAs(UnmanagedType.LPWStr)]` - 指定字符串编码方式
- ✅ `out` 关键字 - 对应 C++ 的输出指针参数

### 2. 封装为友好的 C# 接口

```csharp
public class Classifier : IDisposable
{
    private bool _initialized = false;

    // 公开的初始化方法
    public bool InitializeClassifier(string modelPath, string scalerPath, string labelPath)
    {
        int result = Initialize(modelPath, scalerPath, labelPath);

        if (result == 0)
        {
            _initialized = true;
            return true;
        }

        // 根据错误码抛出友好的异常
        string errorMessage = result switch
        {
            -1 => "无法打开标准化参数文件",
            -2 => "标准化参数无效",
            -3 => "类别映射无效",
            _ => $"初始化失败，错误代码: {result}"
        };
        throw new Exception(errorMessage);
    }

    // 公开的预测方法
    public PredictionResult Predict(float[] features)
    {
        if (!_initialized)
            throw new InvalidOperationException("分类器未初始化");

        if (features.Length != 20)
            throw new ArgumentException("特征数组必须包含20个元素");

        float[] probabilities = new float[6];
        int predictedClass;

        int result = Predict(features, 20, probabilities, out predictedClass);

        if (result != 0)
            throw new Exception($"预测失败，错误代码: {result}");

        // 获取类别名称
        StringBuilder className = new StringBuilder(256);
        GetClassName(predictedClass, className, 256);

        return new PredictionResult
        {
            ClassIndex = predictedClass,
            ClassName = className.ToString(),
            Confidence = probabilities[predictedClass],
            Probabilities = probabilities
        };
    }

    public void Dispose()
    {
        if (_initialized)
        {
            Cleanup();
            _initialized = false;
        }
    }
}
```

**关键点：**
- ✅ 封装底层的 P/Invoke 调用
- ✅ 提供友好的错误处理（异常而不是错误码）
- ✅ 实现 `IDisposable` 接口，自动清理资源
- ✅ 返回强类型的结果对象

### 3. 在 WPF 中使用

```csharp
// MainWindow.xaml.cs

private void BtnPredict_Click(object sender, RoutedEventArgs e)
{
    using (var classifier = new Classifier())
    {
        // 初始化
        classifier.InitializeClassifier(
            "lightgbm_model.onnx",
            "scaler_params.json",
            "label_mapping.json"
        );

        // 准备特征数据
        float[] features = new float[20] { /* 你的数据 */ };

        // 预测
        var result = classifier.Predict(features);

        // 显示结果
        MessageBox.Show($"预测类别: {result.ClassName}\n" +
                       $"置信度: {result.Confidence:P2}");
    }
    // using 结束时自动调用 Dispose，清理资源
}
```

---

## 数据类型映射

### C++ 到 C# 的类型对应关系

| C++ 类型 | C# 类型 | 说明 |
|---------|---------|------|
| `int` | `int` | 32位整数 |
| `float` | `float` | 32位浮点数 |
| `double` | `double` | 64位浮点数 |
| `const char*` | `string` + `[MarshalAs(UnmanagedType.LPStr)]` | ANSI 字符串 |
| `const wchar_t*` | `string` + `[MarshalAs(UnmanagedType.LPWStr)]` | Unicode 字符串 |
| `float*` | `float[]` | 浮点数组 |
| `int*` (输出参数) | `out int` | 输出整数 |
| `void*` | `IntPtr` | 通用指针 |

### 字符串编码说明

**为什么使用 `wchar_t*` 和 `LPWStr`？**

```cpp
// C++ 端
extern "C" __declspec(dllexport) int Initialize(
    const wchar_t* model_path  // 宽字符（Unicode）
);
```

```csharp
// C# 端
[DllImport("ClassifierDLL.dll")]
private static extern int Initialize(
    [MarshalAs(UnmanagedType.LPWStr)] string modelPath  // 对应 wchar_t*
);
```

- ✅ `wchar_t*` (C++) ↔ `LPWStr` (C#) - Unicode 字符串
- ✅ 支持中文路径和文件名
- ✅ Windows 原生字符串格式

如果使用 `char*`：
```csharp
[MarshalAs(UnmanagedType.LPStr)] string path  // 对应 char* (ANSI)
```

---

## 完整示例

### 场景：从 WPF 调用分类器

#### 1. C++ DLL 导出函数

```cpp
// ClassifierDLL.cpp

extern "C" __declspec(dllexport) int Initialize(
    const wchar_t* model_path,
    const wchar_t* scaler_path,
    const wchar_t* label_path
) {
    // 初始化代码
    return 0; // 成功
}

extern "C" __declspec(dllexport) int Predict(
    const float* features,
    int feature_count,
    float* probabilities,
    int* predicted_class
) {
    // 预测代码
    return 0; // 成功
}

extern "C" __declspec(dllexport) void Cleanup() {
    // 清理资源
}
```

#### 2. C# 包装类

```csharp
// Classifier.cs

using System;
using System.Runtime.InteropServices;
using System.Text;

namespace ClassifierDemo
{
    public class Classifier : IDisposable
    {
        // P/Invoke 声明
        [DllImport("ClassifierDLL.dll", CallingConvention = CallingConvention.Cdecl)]
        private static extern int Initialize(
            [MarshalAs(UnmanagedType.LPWStr)] string modelPath,
            [MarshalAs(UnmanagedType.LPWStr)] string scalerPath,
            [MarshalAs(UnmanagedType.LPWStr)] string labelPath);

        [DllImport("ClassifierDLL.dll", CallingConvention = CallingConvention.Cdecl)]
        private static extern int Predict(
            float[] features,
            int featureCount,
            float[] probabilities,
            out int predictedClass);

        [DllImport("ClassifierDLL.dll", CallingConvention = CallingConvention.Cdecl)]
        private static extern void Cleanup();

        private bool _initialized = false;

        // 公开方法
        public bool InitializeClassifier(string modelPath, string scalerPath, string labelPath)
        {
            int result = Initialize(modelPath, scalerPath, labelPath);
            if (result == 0)
            {
                _initialized = true;
                return true;
            }
            throw new Exception($"初始化失败，错误代码: {result}");
        }

        public PredictionResult Predict(float[] features)
        {
            if (!_initialized)
                throw new InvalidOperationException("分类器未初始化");

            float[] probabilities = new float[6];
            int predictedClass;

            int result = Predict(features, 20, probabilities, out predictedClass);
            if (result != 0)
                throw new Exception($"预测失败，错误代码: {result}");

            return new PredictionResult
            {
                ClassIndex = predictedClass,
                Confidence = probabilities[predictedClass],
                Probabilities = probabilities
            };
        }

        public void Dispose()
        {
            if (_initialized)
            {
                Cleanup();
                _initialized = false;
            }
        }
    }

    public class PredictionResult
    {
        public int ClassIndex { get; set; }
        public string ClassName { get; set; }
        public float Confidence { get; set; }
        public float[] Probabilities { get; set; }
    }
}
```

#### 3. WPF 中使用

```csharp
// MainWindow.xaml.cs

using ClassifierDemo;

private void BtnPredict_Click(object sender, RoutedEventArgs e)
{
    try
    {
        using (var classifier = new Classifier())
        {
            // 初始化
            classifier.InitializeClassifier(
                "lightgbm_model.onnx",
                "scaler_params.json",
                "label_mapping.json"
            );

            // 准备数据
            float[] features = new float[20];
            // ... 填充特征数据 ...

            // 预测
            var result = classifier.Predict(features);

            // 显示结果
            MessageBox.Show(
                $"预测类别: {result.ClassName}\n" +
                $"置信度: {result.Confidence:P2}",
                "预测结果"
            );
        }
    }
    catch (Exception ex)
    {
        MessageBox.Show($"错误: {ex.Message}", "错误");
    }
}
```

---

## 常见问题

### Q1: 找不到 DLL 或入口点

**错误信息：**
```
System.DllNotFoundException: 无法加载 DLL 'ClassifierDLL.dll'
```

**原因：**
1. DLL 文件不在程序目录
2. DLL 依赖的其他 DLL 缺失（如 `onnxruntime.dll`）
3. 平台不匹配（x86 vs x64）

**解决方案：**
```bash
# 确保所有 DLL 在程序输出目录
ls bin/Debug/net8.0-windows/
# 应该看到：
# - ClassifierDLL.dll
# - onnxruntime.dll
# - lightgbm_model.onnx
# - scaler_params.json
# - label_mapping.json
```

### Q2: 调用约定不匹配

**错误信息：**
```
System.Runtime.InteropServices.SEHException: 外部组件发生异常
```

**原因：**
C# 和 C++ 的调用约定不一致

**解决方案：**
```csharp
// 确保使用 Cdecl 调用约定
[DllImport("ClassifierDLL.dll", CallingConvention = CallingConvention.Cdecl)]
```

### Q3: 字符串乱码

**原因：**
字符串编码不匹配

**解决方案：**
```cpp
// C++ 使用宽字符
extern "C" __declspec(dllexport) int Initialize(const wchar_t* path);
```

```csharp
// C# 使用 LPWStr
[DllImport("ClassifierDLL.dll")]
private static extern int Initialize(
    [MarshalAs(UnmanagedType.LPWStr)] string path
);
```

### Q4: 内存访问冲突

**错误信息：**
```
System.AccessViolationException: 尝试读取或写入受保护的内存
```

**原因：**
1. 数组大小不匹配
2. 指针参数错误
3. 未初始化就调用

**解决方案：**
```csharp
// 确保数组大小正确
float[] probabilities = new float[6];  // 必须预先分配内存

// 使用 out 参数
int predictedClass;
Predict(features, 20, probabilities, out predictedClass);
```

---

## 总结

### 关键步骤

1. **C++ 端**：
   - 使用 `extern "C"` 避免名称修饰
   - 使用 `__declspec(dllexport)` 导出函数
   - 使用简单数据类型和指针
   - 返回错误码而不是抛出异常

2. **C# 端**：
   - 使用 `[DllImport]` 声明函数
   - 指定正确的调用约定 (`CallingConvention.Cdecl`)
   - 使用 `[MarshalAs]` 指定字符串编码
   - 封装为友好的 C# 接口

3. **部署**：
   - 确保所有 DLL 在同一目录
   - 确保平台一致（x64）
   - 包含所有依赖文件

### 优势

- ✅ 性能高（直接调用原生代码）
- ✅ 可以复用现有的 C++ 库
- ✅ 跨语言集成（C++ 算法 + C# 界面）

### 注意事项

- ⚠️ 需要手动管理内存
- ⚠️ 错误处理需要通过返回值
- ⚠️ 调试相对困难
- ⚠️ 平台相关（Windows x64）

---

**相关文档：**
- [算法工程师工作流程指南.md](算法工程师工作流程指南.md)
- [CPP/DLL使用指南.md](CPP/DLL使用指南.md)
