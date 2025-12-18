using System;
using System.IO;
using System.Windows;
using System.Windows.Media;
using Microsoft.Win32;
using OxyPlot;
using OxyPlot.Axes;
using OxyPlot.Series;
using DataTransform;

namespace ClassifierDemo
{
    public partial class MainWindow : Window
    {
        private Classifier? classifier;
        private readonly string[] classNames = { "DH", "KD", "PS10", "PS10-H", "QZ", "YM" };
        private readonly OxyColor[] classColors =
        {
            OxyColor.FromRgb(255, 99, 132),   // 红色 - DH
            OxyColor.FromRgb(54, 162, 235),   // 蓝色 - KD
            OxyColor.FromRgb(255, 206, 86),   // 黄色 - PS10
            OxyColor.FromRgb(75, 192, 192),   // 青色 - PS10-H
            OxyColor.FromRgb(153, 102, 255),  // 紫色 - QZ
            OxyColor.FromRgb(255, 159, 64)    // 橙色 - YM
        };

        public MainWindow()
        {
            InitializeComponent();
            InitializeClassifier();
        }

        private void InitializeClassifier()
        {
            try
            {
                classifier = new Classifier();

                // 初始化分类器（DLL 和模型文件应该在程序目录下）
                string baseDir = AppDomain.CurrentDomain.BaseDirectory;
                string modelPath = Path.Combine(baseDir, "lightgbm_model.onnx");
                string scalerPath = Path.Combine(baseDir, "scaler_params.json");
                string labelPath = Path.Combine(baseDir, "label_mapping.json");

                // 检查文件是否存在
                if (!File.Exists(modelPath) || !File.Exists(scalerPath) || !File.Exists(labelPath))
                {
                    StatusText.Text = "状态: ❌ 缺少模型文件";
                    ResultText.Text = "错误: 找不到模型文件！\n\n" +
                                     "请确保以下文件在程序目录下:\n" +
                                     "- ClassifierDLL.dll\n" +
                                     "- onnxruntime.dll\n" +
                                     "- lightgbm_model.onnx\n" +
                                     "- scaler_params.json\n" +
                                     "- label_mapping.json";
                    return;
                }

                classifier.InitializeClassifier(modelPath, scalerPath, labelPath);

                StatusText.Text = "状态: ✓ 分类器已初始化";
                ResultText.Text = "分类器初始化成功！\n\n" +
                                 "请选择功能:\n" +
                                 "- 单样本预测: 输入20个特征值进行预测\n" +
                                 "- 批量 CSV 预测: 从 CSV 文件批量预测";
            }
            catch (Exception ex)
            {
                StatusText.Text = "状态: ❌ 初始化失败";
                ResultText.Text = $"初始化失败:\n{ex.Message}\n\n" +
                                 "请检查:\n" +
                                 "1. DLL 文件是否存在\n" +
                                 "2. 模型文件是否完整\n" +
                                 "3. ONNX Runtime 版本是否正确";
                MessageBox.Show($"初始化失败: {ex.Message}", "错误",
                    MessageBoxButton.OK, MessageBoxImage.Error);
            }
        }

        private void SinglePredictButton_Click(object sender, RoutedEventArgs e)
        {
            if (classifier == null)
            {
                MessageBox.Show("分类器未初始化", "错误", MessageBoxButton.OK, MessageBoxImage.Error);
                return;
            }

            try
            {
                // 示例数据（你可以修改为从界面输入）
                float[] features = new float[20]
                {
                    581.722f, -0.411162f, -0.262966f, 0.1029f, 355.387f,
                    454.773f, -0.31918f, -0.311743f, 0.148278f, 469.285f,
                    283.031f, -0.330887f, 0.247207f, 0.24066f, 395.569f,
                    434.787f, -0.419953f, -0.0362641f, 0.120564f, 524.24f
                };

                ResultText.Text = "正在预测...\n";

                var result = classifier.Predict(features);

                ResultText.Text = "=== 单样本预测结果 ===\n\n";
                ResultText.Text += $"预测类别: {result.ClassName}\n";
                ResultText.Text += $"置信度: {result.Confidence:P2}\n\n";
                ResultText.Text += "所有类别概率:\n";

                for (int i = 0; i < result.Probabilities.Length; i++)
                {
                    ResultText.Text += $"  {classNames[i]}: {result.Probabilities[i]:P4}\n";
                }

                ResultText.Text += "\n特征值 (前5个):\n";
                for (int i = 0; i < 5; i++)
                {
                    ResultText.Text += $"  特征{i + 1}: {features[i]}\n";
                }

                // 更新图表显示 - 直接使用 DLL 返回的数据
                UpdateCharts(result);
            }
            catch (Exception ex)
            {
                MessageBox.Show($"预测失败: {ex.Message}", "错误",
                    MessageBoxButton.OK, MessageBoxImage.Error);
                ResultText.Text = $"预测失败:\n{ex.Message}";
            }
        }

        private void BatchPredictButton_Click(object sender, RoutedEventArgs e)
        {
            if (classifier == null)
            {
                MessageBox.Show("分类器未初始化", "错误", MessageBoxButton.OK, MessageBoxImage.Error);
                return;
            }

            try
            {
                // 打开文件对话框选择 CSV 文件
                OpenFileDialog openFileDialog = new OpenFileDialog
                {
                    Filter = "CSV 文件 (*.csv)|*.csv|所有文件 (*.*)|*.*",
                    Title = "选择 CSV 文件"
                };

                if (openFileDialog.ShowDialog() == true)
                {
                    ResultText.Text = $"正在处理文件: {Path.GetFileName(openFileDialog.FileName)}\n";
                    ResultText.Text += "请稍候...\n\n";

                    var batchResult = classifier.PredictFromCSV(openFileDialog.FileName);

                    ResultText.Text = "=== 批量预测结果 ===\n\n";
                    ResultText.Text += $"文件: {Path.GetFileName(openFileDialog.FileName)}\n";
                    ResultText.Text += $"总样本数: {batchResult.SampleCount}\n\n";

                    // 显示每个样本的结果
                    for (int i = 0; i < batchResult.SampleCount; i++)
                    {
                        var result = batchResult.Results[i];
                        ResultText.Text += $"[样本 {i + 1}]\n";
                        ResultText.Text += $"  预测: {result.ClassName}\n";
                        ResultText.Text += $"  置信度: {result.Confidence:P2}\n";

                        // 显示概率分布
                        ResultText.Text += "  概率: ";
                        string[] classNames = { "DH", "KD", "PS10", "PS10-H", "QZ", "YM" };
                        for (int j = 0; j < result.Probabilities.Length; j++)
                        {
                            if (result.Probabilities[j] > 0.01) // 只显示大于1%的概率
                            {
                                ResultText.Text += $"{classNames[j]}={result.Probabilities[j]:P1} ";
                            }
                        }
                        ResultText.Text += "\n\n";
                    }

                    ResultText.Text += "=== 预测完成 ===\n";

                    // 显示最后一个样本的图表
                    if (batchResult.SampleCount > 0)
                    {
                        UpdateCharts(batchResult.Results[batchResult.SampleCount - 1]);
                    }

                    MessageBox.Show($"成功处理 {batchResult.SampleCount} 个样本！",
                        "完成", MessageBoxButton.OK, MessageBoxImage.Information);
                }
            }
            catch (Exception ex)
            {
                MessageBox.Show($"批量预测失败: {ex.Message}", "错误",
                    MessageBoxButton.OK, MessageBoxImage.Error);
                ResultText.Text = $"批量预测失败:\n{ex.Message}";
            }
        }

        private void OneClickDetectButton_Click(object sender, RoutedEventArgs e)
        {
            try
            {
                if (classifier == null)
                {
                    MessageBox.Show("分类器未初始化！", "错误", MessageBoxButton.OK, MessageBoxImage.Error);
                    return;
                }

                // 选择包含二进制文件的目录
                var folderDialog = new System.Windows.Forms.FolderBrowserDialog
                {
                    Description = "选择包含 ch1.bin ~ ch5.bin 的目录",
                    ShowNewFolderButton = false
                };

                if (folderDialog.ShowDialog() == System.Windows.Forms.DialogResult.OK)
                {
                    string inputDir = folderDialog.SelectedPath;

                    // 检查是否包含必要的文件
                    for (int i = 1; i <= 5; i++)
                    {
                        string binFile = Path.Combine(inputDir, $"ch{i}.bin");
                        if (!File.Exists(binFile))
                        {
                            MessageBox.Show($"错误: 找不到文件 ch{i}.bin", "文件缺失",
                                MessageBoxButton.OK, MessageBoxImage.Error);
                            return;
                        }
                    }

                    // 生成临时 CSV 文件
                    string tempCsvFile = Path.Combine(Path.GetTempPath(), $"temp_detection_{DateTime.Now:yyyyMMddHHmmss}.csv");

                    ResultText.Text = "=== 🚀 一键检测开始 ===\n\n";
                    ResultText.Text += "步骤 1/3: 正在转换数据...\n";
                    ResultText.Text += $"输入目录: {inputDir}\n";
                    ResultText.Text += $"临时文件: {tempCsvFile}\n\n";

                    // 步骤 1: 数据转换
                    using (var transformer = new DataTransformer())
                    {
                        bool transformSuccess = transformer.Transform(inputDir, tempCsvFile);

                        if (!transformSuccess)
                        {
                            MessageBox.Show("数据转换失败！", "错误", MessageBoxButton.OK, MessageBoxImage.Error);
                            return;
                        }
                    }

                    ResultText.Text += "✓ 数据转换成功！\n\n";

                    // 步骤 2: 读取 CSV 文件
                    if (!File.Exists(tempCsvFile))
                    {
                        MessageBox.Show("转换后的 CSV 文件不存在！", "错误", MessageBoxButton.OK, MessageBoxImage.Error);
                        return;
                    }

                    var lines = File.ReadAllLines(tempCsvFile);
                    int totalSamples = lines.Length;

                    ResultText.Text += $"步骤 2/3: 读取 CSV 文件\n";
                    ResultText.Text += $"检测到样本数: {totalSamples}\n\n";

                    // 步骤 3: 预测前 N 行（默认 10 行）
                    int predictCount = Math.Min(10, totalSamples);
                    ResultText.Text += $"步骤 3/3: 预测前 {predictCount} 个样本\n\n";
                    ResultText.Text += "=== 预测结果 ===\n\n";

                    var results = new System.Collections.Generic.List<Classifier.PredictionResult>();

                    for (int i = 0; i < predictCount; i++)
                    {
                        var values = lines[i].Split(',');
                        if (values.Length != 20)
                        {
                            ResultText.Text += $"样本 {i + 1}: 特征数量错误 (期望 20，实际 {values.Length})\n";
                            continue;
                        }

                        float[] features = new float[20];
                        bool parseSuccess = true;
                        for (int j = 0; j < 20; j++)
                        {
                            if (!float.TryParse(values[j], out features[j]))
                            {
                                parseSuccess = false;
                                break;
                            }
                        }

                        if (!parseSuccess)
                        {
                            ResultText.Text += $"样本 {i + 1}: 特征解析失败\n";
                            continue;
                        }

                        var result = classifier.Predict(features);
                        results.Add(result);

                        ResultText.Text += $"样本 {i + 1}: {result.ClassName} (置信度: {result.Confidence:P2})\n";
                    }

                    ResultText.Text += $"\n=== 检测完成 ===\n";
                    ResultText.Text += $"总样本数: {totalSamples}\n";
                    ResultText.Text += $"已预测: {predictCount} 个样本\n\n";

                    // 统计各类别数量
                    var classCount = new System.Collections.Generic.Dictionary<string, int>();
                    foreach (var result in results)
                    {
                        if (!classCount.ContainsKey(result.ClassName))
                            classCount[result.ClassName] = 0;
                        classCount[result.ClassName]++;
                    }

                    ResultText.Text += "类别分布:\n";
                    foreach (var kvp in classCount)
                    {
                        ResultText.Text += $"  {kvp.Key}: {kvp.Value} 个 ({(kvp.Value * 100.0 / predictCount):F1}%)\n";
                    }

                    // 显示最后一个样本的图表
                    if (results.Count > 0)
                    {
                        UpdateCharts(results[results.Count - 1]);
                    }

                    // 询问是否保存 CSV 文件
                    var saveResult = MessageBox.Show(
                        $"检测完成！\n\n" +
                        $"总样本数: {totalSamples}\n" +
                        $"已预测: {predictCount} 个样本\n\n" +
                        $"是否保存转换后的 CSV 文件？",
                        "检测完成",
                        MessageBoxButton.YesNo,
                        MessageBoxImage.Question);

                    if (saveResult == MessageBoxResult.Yes)
                    {
                        SaveFileDialog saveDialog = new SaveFileDialog
                        {
                            Filter = "CSV 文件 (*.csv)|*.csv",
                            Title = "保存转换后的 CSV 文件",
                            FileName = "detection_result.csv"
                        };

                        if (saveDialog.ShowDialog() == true)
                        {
                            File.Copy(tempCsvFile, saveDialog.FileName, true);
                            MessageBox.Show($"CSV 文件已保存到:\n{saveDialog.FileName}", "保存成功",
                                MessageBoxButton.OK, MessageBoxImage.Information);
                        }
                    }

                    // 清理临时文件
                    try
                    {
                        if (File.Exists(tempCsvFile))
                            File.Delete(tempCsvFile);
                    }
                    catch { }
                }
            }
            catch (Exception ex)
            {
                MessageBox.Show($"一键检测失败: {ex.Message}", "错误",
                    MessageBoxButton.OK, MessageBoxImage.Error);
                ResultText.Text = $"一键检测失败:\n{ex.Message}";
            }
        }

        private void TransformDataButton_Click(object sender, RoutedEventArgs e)
        {
            try
            {
                // 选择包含二进制文件的目录
                var folderDialog = new System.Windows.Forms.FolderBrowserDialog
                {
                    Description = "选择包含 ch1.bin ~ ch5.bin 的目录",
                    ShowNewFolderButton = false
                };

                if (folderDialog.ShowDialog() == System.Windows.Forms.DialogResult.OK)
                {
                    string inputDir = folderDialog.SelectedPath;

                    // 检查是否包含必要的文件
                    bool hasAllFiles = true;
                    for (int i = 1; i <= 5; i++)
                    {
                        string binFile = Path.Combine(inputDir, $"ch{i}.bin");
                        if (!File.Exists(binFile))
                        {
                            hasAllFiles = false;
                            MessageBox.Show($"错误: 找不到文件 ch{i}.bin", "文件缺失",
                                MessageBoxButton.OK, MessageBoxImage.Error);
                            return;
                        }
                    }

                    if (!hasAllFiles) return;

                    // 选择输出 CSV 文件
                    SaveFileDialog saveDialog = new SaveFileDialog
                    {
                        Filter = "CSV 文件 (*.csv)|*.csv",
                        Title = "保存转换后的 CSV 文件",
                        FileName = "data.csv"
                    };

                    if (saveDialog.ShowDialog() == true)
                    {
                        string outputFile = saveDialog.FileName;

                        ResultText.Text = "正在转换数据...\n";
                        ResultText.Text += $"输入目录: {inputDir}\n";
                        ResultText.Text += $"输出文件: {outputFile}\n\n";
                        ResultText.Text += "请稍候...\n";

                        // 执行数据转换
                        using (var transformer = new DataTransformer())
                        {
                            bool success = transformer.Transform(inputDir, outputFile);

                            if (success)
                            {
                                ResultText.Text = "=== 数据转换成功 ===\n\n";
                                ResultText.Text += $"输入目录: {inputDir}\n";
                                ResultText.Text += $"输出文件: {outputFile}\n\n";

                                // 读取生成的 CSV 文件，显示前几行
                                if (File.Exists(outputFile))
                                {
                                    var lines = File.ReadAllLines(outputFile);
                                    ResultText.Text += $"生成的样本数: {lines.Length}\n\n";
                                    ResultText.Text += "前 5 行数据预览:\n";
                                    for (int i = 0; i < Math.Min(5, lines.Length); i++)
                                    {
                                        var values = lines[i].Split(',');
                                        ResultText.Text += $"样本 {i + 1}: {values.Length} 个特征\n";
                                    }
                                }

                                MessageBox.Show($"数据转换成功！\n\n输出文件: {outputFile}",
                                    "成功", MessageBoxButton.OK, MessageBoxImage.Information);
                            }
                        }
                    }
                }
            }
            catch (Exception ex)
            {
                MessageBox.Show($"数据转换失败: {ex.Message}", "错误",
                    MessageBoxButton.OK, MessageBoxImage.Error);
                ResultText.Text = $"数据转换失败:\n{ex.Message}";
            }
        }

        protected override void OnClosed(EventArgs e)
        {
            classifier?.Dispose();
            base.OnClosed(e);
        }

        /// <summary>
        /// 更新图表显示 - 直接使用 DLL 返回的概率数据
        /// </summary>
        private void UpdateCharts(Classifier.PredictionResult result)
        {
            // 绘制柱状图
            UpdateBarChart(result);

            // 绘制饼图
            UpdatePieChart(result);
        }

        /// <summary>
        /// 更新柱状图 - 显示所有类别的概率
        /// </summary>
        private void UpdateBarChart(Classifier.PredictionResult result)
        {
            var plotModel = new PlotModel
            {
                Title = $"预测结果: {result.ClassName} ({result.Confidence:P2})",
                TitleFontSize = 16,
                TitleFontWeight = OxyPlot.FontWeights.Bold
            };

            // 创建柱状图系列
            var barSeries = new BarSeries
            {
                FillColor = OxyColor.FromRgb(54, 162, 235),
                StrokeThickness = 1,
                StrokeColor = OxyColors.White
            };

            // 添加数据 - 直接使用 DLL 返回的 Probabilities 数组
            for (int i = 0; i < result.Probabilities.Length; i++)
            {
                barSeries.Items.Add(new BarItem
                {
                    Value = result.Probabilities[i] * 100,  // 转换为百分比
                    Color = classColors[i]
                });
            }

            plotModel.Series.Add(barSeries);

            // 配置 Y 轴（类别）
            var categoryAxis = new CategoryAxis
            {
                Position = AxisPosition.Left,
                Key = "CategoryAxis",
                ItemsSource = classNames,
                FontSize = 12
            };
            plotModel.Axes.Add(categoryAxis);

            // 配置 X 轴（概率百分比）
            var valueAxis = new LinearAxis
            {
                Position = AxisPosition.Bottom,
                Title = "概率 (%)",
                Minimum = 0,
                Maximum = 100,
                MajorGridlineStyle = LineStyle.Solid,
                MinorGridlineStyle = LineStyle.Dot,
                FontSize = 12
            };
            plotModel.Axes.Add(valueAxis);

            // 更新图表
            BarChartView.Model = plotModel;
        }

        /// <summary>
        /// 更新饼图 - 显示概率分布
        /// </summary>
        private void UpdatePieChart(Classifier.PredictionResult result)
        {
            var plotModel = new PlotModel
            {
                Title = "概率分布",
                TitleFontSize = 16,
                TitleFontWeight = OxyPlot.FontWeights.Bold
            };

            var pieSeries = new PieSeries
            {
                StrokeThickness = 2.0,
                InsideLabelPosition = 0.8,
                AngleSpan = 360,
                StartAngle = 0,
                FontSize = 12
            };

            // 添加数据 - 直接使用 DLL 返回的 Probabilities 数组
            for (int i = 0; i < result.Probabilities.Length; i++)
            {
                double percentage = result.Probabilities[i] * 100;

                // 只显示大于 0.01% 的类别
                if (percentage > 0.01)
                {
                    pieSeries.Slices.Add(new PieSlice(
                        classNames[i],
                        result.Probabilities[i]
                    )
                    {
                        Fill = classColors[i],
                        IsExploded = i == result.ClassIndex  // 突出显示预测的类别
                    });
                }
            }

            plotModel.Series.Add(pieSeries);

            // 更新图表
            PieChartView.Model = plotModel;
        }
    }
}
