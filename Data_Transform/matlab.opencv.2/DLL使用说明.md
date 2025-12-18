# 数据转换 DLL 使用说明

## 概述

DataTransformDLL.dll 用于将原始光强二进制文件转换为分类特征 CSV 文件。

### 输入
- 5 个二进制文件：ch1.bin, ch2.bin, ch3.bin, ch4.bin, ch5.bin
- 每个文件包含 uint16 类型的光强数据

### 输出
- 1 个 CSV 文件：包含提取的特征数据
- 每行 20 个特征值（可直接用于分类）

---

## 编译 DLL

### 使用 Visual Studio

1. 打开 Visual Studio 项目
2. 将 DataTransformDLL.cpp 添加到项目
3. 配置项目属性：
   - 配置类型：动态库 (.dll)
   - 平台：x64
   - 字符集：使用 Unicode 字符集
4. 编译项目（Release 模式）

### 使用命令行

```bash
cl /LD /EHsc /O2 DataTransformDLL.cpp /Fe:DataTransformDLL.dll
```

---

## C# 调用示例

### 基本用法

```csharp
using DataTransform;

// 创建转换器实例
using (var transformer = new DataTransformer())
{
    try
    {
        // 转换数据
        bool success = transformer.Transform(
            "path/to/data",      // 输入目录
            "output.csv"         // 输出文件
        );
        
        if (success)
        {
            Console.WriteLine("转换成功！");
        }
    }
    catch (Exception ex)
    {
        Console.WriteLine($"转换失败: {ex.Message}");
    }
}
```

### WPF 集成示例

```csharp
private void TransformButton_Click(object sender, RoutedEventArgs e)
{
    // 选择输入目录
    var folderDialog = new System.Windows.Forms.FolderBrowserDialog();
    if (folderDialog.ShowDialog() != System.Windows.Forms.DialogResult.OK)
        return;
    
    string inputDir = folderDialog.SelectedPath;
    string outputFile = "features.csv";
    
    try
    {
        using (var transformer = new DataTransformer())
        {
            // 显示进度
            StatusText.Text = "正在转换数据...";
            
            // 转换数据
            bool success = transformer.Transform(inputDir, outputFile);
            
            if (success)
            {
                StatusText.Text = "转换完成！";
                MessageBox.Show($"数据已保存到: {outputFile}", 
                    "成功", MessageBoxButton.OK, MessageBoxImage.Information);
            }
        }
    }
    catch (Exception ex)
    {
        StatusText.Text = "转换失败";
        MessageBox.Show($"转换失败: {ex.Message}", 
            "错误", MessageBoxButton.OK, MessageBoxImage.Error);
    }
}
```

---

## API 参考

### TransformData

```cpp
int TransformData(const wchar_t* input_dir, const wchar_t* output_file)
```

**功能：** 转换数据

**参数：**
- `input_dir`: 输入目录路径（包含 ch1.bin ~ ch5.bin）
- `output_file`: 输出 CSV 文件路径

**返回值：**
- `0`: 成功
- `-1`: 失败
- `-999`: 异常

### GetLastError

```cpp
int GetLastError(wchar_t* buffer, int buffer_size)
```

**功能：** 获取最后的错误信息

**参数：**
- `buffer`: 输出缓冲区
- `buffer_size`: 缓冲区大小

**返回值：**
- `0`: 成功
- `-1`: 参数错误

### Cleanup

```cpp
void Cleanup()
```

**功能：** 清理资源

---

## 输入文件要求

### 文件结构

```
输入目录/
├── ch1.bin    # 通道 1 数据
├── ch2.bin    # 通道 2 数据
├── ch3.bin    # 通道 3 数据
├── ch4.bin    # 通道 4 数据
└── ch5.bin    # 通道 5 数据
```

### 文件格式

- 二进制格式
- 数据类型：uint16 (无符号 16 位整数)
- 所有文件长度必须相同

---

## 输出文件格式

### CSV 格式

- 无表头
- 每行 20 个特征值
- 逗号分隔
- 可直接用于分类器预测

### 特征说明

每行包含 20 个特征：

| 特征索引 | 说明 |
|---------|------|
| 1-5 | 5个通道的均值 |
| 6-10 | 5个通道的中值 |
| 11-15 | 5个通道的最大值 |
| 16-20 | 5个通道的标准差 |

---

## 完整工作流程

### 数据处理 + 分类流程

```
原始光强数据 (5个.bin文件)
    ↓
DataTransformDLL.dll (数据转换)
    ↓
特征 CSV 文件
    ↓
ClassifierDLL.dll (分类预测)
    ↓
分类结果
```

### C# 完整示例

```csharp
using DataTransform;
using ClassifierDemo;

public class DataPipeline
{
    public void ProcessAndClassify(string rawDataDir)
    {
        string featuresFile = "temp_features.csv";
        
        // 步骤 1: 数据转换
        Console.WriteLine("步骤 1: 转换原始数据...");
        using (var transformer = new DataTransformer())
        {
            transformer.Transform(rawDataDir, featuresFile);
        }
        
        // 步骤 2: 分类预测
        Console.WriteLine("步骤 2: 进行分类预测...");
        using (var classifier = new Classifier())
        {
            classifier.InitializeClassifier(
                "lightgbm_model.onnx",
                "scaler_params.json",
                "label_mapping.json"
            );
            
            var results = classifier.PredictFromCSV(featuresFile);
            
            // 显示结果
            Console.WriteLine($"共处理 {results.SampleCount} 个样本");
            foreach (var result in results.Results)
            {
                Console.WriteLine($"预测: {result.ClassName} ({result.Confidence:P2})");
            }
        }
    }
}
```

---

## 常见问题

### Q1: 找不到 DataTransformDLL.dll

**原因：** DLL 不在程序目录或平台不匹配

**解决方案：**
1. 确保 DLL 在程序输出目录
2. 确保编译的是 x64 平台
3. 检查 DLL 是否被杀毒软件拦截

### Q2: 转换失败，错误代码 -1

**原因：** 输入文件不存在或格式错误

**解决方案：**
1. 检查输入目录是否包含所有 5 个 .bin 文件
2. 检查文件是否为二进制格式
3. 检查所有文件长度是否相同

### Q3: 输出的 CSV 文件为空

**原因：** 没有检测到有效信号

**解决方案：**
1. 检查输入数据是否正确
2. 可能需要调整阈值（默认 400）
3. 检查数据是否包含有效的光学信号

### Q4: 如何修改阈值？

**解决方案：**
修改 DataTransformDLL.cpp 中的阈值：

```cpp
// 找到这一行
effSig_unprocessed[i] = (stokes_fI[i] > 400.0f);

// 改为你需要的阈值
effSig_unprocessed[i] = (stokes_fI[i] > 300.0f);  // 例如改为 300
```

然后重新编译 DLL。

---

## 性能指标

- **处理速度：** 取决于数据量，通常每秒可处理数万个数据点
- **内存占用：** 取决于输入文件大小
- **输出大小：** 每个检测到的粒子占一行（20个特征值）

---

## 部署清单

### 必需文件

```
程序目录/
├── DataTransformDLL.dll    # 数据转换 DLL
├── DataTransformer.cs      # C# 包装类（编译到程序中）
└── 输入数据目录/
    ├── ch1.bin
    ├── ch2.bin
    ├── ch3.bin
    ├── ch4.bin
    └── ch5.bin
```

### 可选文件

- ClassifierDLL.dll - 如果需要进行分类预测
- onnxruntime.dll - 分类器依赖
- lightgbm_model.onnx - 分类模型
- scaler_params.json - 标准化参数
- label_mapping.json - 类别映射

---

## 总结

DataTransformDLL.dll 提供了简单易用的接口，可以：

1. ✅ 将原始光强数据转换为特征 CSV
2. ✅ 支持 C# WPF 直接调用
3. ✅ 可以与分类器 DLL 串联使用
4. ✅ 完整的错误处理和异常捕获

完整工作流程：
```
原始数据 -> DataTransformDLL -> 特征CSV -> ClassifierDLL -> 分类结果
```
