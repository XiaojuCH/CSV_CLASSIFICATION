using System;
using System.Collections.Generic;
using System.Collections.ObjectModel;
using System.ComponentModel;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Data;
using System.Windows.Documents;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Shapes;
using DataTransform;
using ClassifierDemo;

namespace ocean4_4
{
    /// <summary>
    /// MainWindow.xaml 的交互逻辑
    /// </summary>
    public partial class MainWindow : Window
    {
        public MainWindow()
        {
            InitializeComponent();
            InitializePolarizationVisuals();
        }

        /// <summary>
        /// 初始化偏振态可视化效果
        /// </summary>
        private void InitializePolarizationVisuals()
        {

        }

        /// <summary>
        /// 高亮或取消高亮偏振态标记点
        /// </summary>
        private void HighlightPolarization(System.Windows.Shapes.Ellipse ellipse, bool highlight)
        {
            if (highlight)
            {
                ellipse.Width = 12;
                ellipse.Height = 12;
                ellipse.StrokeThickness = 2.5;
            }
            else
            {
                ellipse.Width = 10;
                ellipse.Height = 10;
                ellipse.StrokeThickness = 1.5;
                ellipse.Opacity = 0.5;
            }
        }

        #region 其他事件处理函数占位符（需要根据实际功能实现）

        // 菜单栏事件
        private void 打开ToolStripMenuItem_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 实现打开板卡功能
        }

        private void 关闭ToolStripMenuItem_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 实现关闭板卡功能
        }

        private void 温度ToolStripMenuItem_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 实现温度显示功能
        }

        private void ADC系数设置ToolStripMenuItem_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 打开ADC系数设置窗口
        }

        // 激光器控制
        private void BtnWriteDAC_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 实现写入DAC功能
        }

        // 电机控制 - 1/2波片
        private void BtnSetAngle1_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 实现发送角度功能
        }

        private void BtnSetZero1_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 实现置零功能
        }

        private void BtnReturnZero1_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 实现归零功能
        }

        private void BtnStopMotor1_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 实现断电功能
        }

        // 电机控制 - 1/4波片
        private void BtnSetAngle2_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 实现发送角度功能
        }

        private void BtnSetZero2_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 实现置零功能
        }

        private void BtnReturnZero2_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 实现归零功能
        }

        private void BtnStopMotor2_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 实现断电功能
        }

        // 电机控制 - 其他功能
        private void cmbMotorType_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            // TODO: 处理电机类型选择变化
        }

        private void BtnEnableZeroing_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 启用置零功能
        }

        private void BtnDisableZeroing_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 禁用置零功能
        }

        private void BtnMotorInit_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 电机初始化
        }

        private void BtnMotorTest_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 电机转动测试
        }

        private void BtnClearFault_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 清除故障
        }

        private void BtnSetDefault_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 将当前值设为默认值
        }

        // 偏振态选择
        private void ChkSelectAll_Checked(object sender, RoutedEventArgs e)
        {
            chk0Deg.IsChecked = true;
            chk45Deg.IsChecked = true;
            chk90Deg.IsChecked = true;
            chk135Deg.IsChecked = true;
            chkLeftCircular.IsChecked = true;
            chkRightCircular.IsChecked = true;
        }

        private void ChkSelectAll_Unchecked(object sender, RoutedEventArgs e)
        {
            chk0Deg.IsChecked = false;
            chk45Deg.IsChecked = false;
            chk90Deg.IsChecked = false;
            chk135Deg.IsChecked = false;
            chkLeftCircular.IsChecked = false;
            chkRightCircular.IsChecked = false;
        }

        private void ChkTimedCycle_Checked(object sender, RoutedEventArgs e)
        {
            txtCycleMinutes.IsEnabled = true;
        }

        private void ChkTimedCycle_Unchecked(object sender, RoutedEventArgs e)
        {
            txtCycleMinutes.IsEnabled = false;
        }

        // 数据采集参数
        private void txtCollectionTimes_ValueChanged(object sender, RoutedPropertyChangedEventArgs<object> e)
        {
            // 处理采集次数变化
        }

        private void TxtCollectionTime_ValueChanged(object sender, RoutedPropertyChangedEventArgs<object> e)
        {
            // 处理采集时间变化，计算采集长度
        }

        private void cmbSampleRate_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            // 处理采样速率变化
        }

        // 数据采集控制按钮
        private void BtnUploadOnly_Click(object sender, RoutedEventArgs e)
        {
            // 实现仅上传功能

        }

        private void BtnShowParams_Click(object sender, RoutedEventArgs e)
        {
            // 显示参数

        }

        private void BtnDataProcess_Click(object sender, RoutedEventArgs e)
        {
            // 一键检测：数据转换 + 分类预测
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
                    for (int i = 1; i <= 5; i++)
                    {
                        string binFile = System.IO.Path.Combine(inputDir, $"ch{i}.bin");
                        if (!System.IO.File.Exists(binFile))
                        {
                            MessageBox.Show($"错误: 找不到文件 ch{i}.bin", "文件缺失",
                                MessageBoxButton.OK, MessageBoxImage.Error);
                            return;
                        }
                    }

                    // 生成临时 CSV 文件
                    string tempCsvFile = System.IO.Path.Combine(System.IO.Path.GetTempPath(),
                        $"temp_detection_{DateTime.Now:yyyyMMddHHmmss}.csv");

                    MessageBox.Show($"开始数据转换和预测...\n\n输入目录: {inputDir}", "一键检测",
                        MessageBoxButton.OK, MessageBoxImage.Information);

                    // 步骤 1: 数据转换
                    using (var transformer = new DataTransform.DataTransformer())
                    {
                        bool transformSuccess = transformer.Transform(inputDir, tempCsvFile);

                        if (!transformSuccess)
                        {
                            MessageBox.Show("数据转换失败！", "错误", MessageBoxButton.OK, MessageBoxImage.Error);
                            return;
                        }
                    }

                    // 步骤 2: 读取 CSV 文件
                    if (!System.IO.File.Exists(tempCsvFile))
                    {
                        MessageBox.Show("转换后的 CSV 文件不存在！", "错误", MessageBoxButton.OK, MessageBoxImage.Error);
                        return;
                    }

                    var lines = System.IO.File.ReadAllLines(tempCsvFile);
                    int totalSamples = lines.Length;

                    // 步骤 3: 初始化分类器并预测前 10 行
                    using (var classifier = new Classifier())
                    {
                        string baseDir = AppDomain.CurrentDomain.BaseDirectory;
                        string modelPath = System.IO.Path.Combine(baseDir, "lightgbm_model.onnx");
                        string scalerPath = System.IO.Path.Combine(baseDir, "scaler_params.json");
                        string labelPath = System.IO.Path.Combine(baseDir, "label_mapping.json");

                        // 检查模型文件是否存在
                        if (!System.IO.File.Exists(modelPath) || !System.IO.File.Exists(scalerPath) || !System.IO.File.Exists(labelPath))
                        {
                            MessageBox.Show("错误: 找不到模型文件！\n\n请确保以下文件在程序目录下:\n" +
                                           "- ClassifierDLL.dll\n" +
                                           "- lightgbm_model.onnx\n" +
                                           "- scaler_params.json\n" +
                                           "- label_mapping.json",
                                           "模型文件缺失", MessageBoxButton.OK, MessageBoxImage.Error);
                            return;
                        }

                        classifier.InitializeClassifier(modelPath, scalerPath, labelPath);

                        int predictCount = Math.Min(10, totalSamples);
                        var results = new System.Collections.Generic.List<Classifier.PredictionResult>();
                        string resultText = $"=== 一键检测结果 ===\n\n";
                        resultText += $"总样本数: {totalSamples}\n";
                        resultText += $"预测前 {predictCount} 个样本:\n\n";

                        for (int i = 0; i < predictCount; i++)
                        {
                            var values = lines[i].Split(',');
                            if (values.Length != 20)
                            {
                                resultText += $"样本 {i + 1}: 特征数量错误\n";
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
                                resultText += $"样本 {i + 1}: 特征解析失败\n";
                                continue;
                            }

                            var result = classifier.Predict(features);
                            results.Add(result);

                            resultText += $"样本 {i + 1}: {result.ClassName} (置信度: {result.Confidence:P2})\n";
                        }

                        // 统计各类别数量
                        var classCount = new System.Collections.Generic.Dictionary<string, int>();
                        foreach (var result in results)
                        {
                            if (!classCount.ContainsKey(result.ClassName))
                                classCount[result.ClassName] = 0;
                            classCount[result.ClassName]++;
                        }

                        resultText += "\n类别分布:\n";
                        foreach (var kvp in classCount)
                        {
                            resultText += $"  {kvp.Key}: {kvp.Value} 个 ({(kvp.Value * 100.0 / predictCount):F1}%)\n";
                        }

                        // 显示结果窗口（包含文本和饼图）
                        var chartWindow = new ResultChartWindow(resultText, results);
                        chartWindow.ShowDialog();
                    }

                    // 询问是否保存 CSV 文件
                    var saveResult = MessageBox.Show(
                        $"检测完成！\n\n总样本数: {totalSamples}\n\n是否保存转换后的 CSV 文件？",
                        "保存文件",
                        MessageBoxButton.YesNo,
                        MessageBoxImage.Question);

                    if (saveResult == MessageBoxResult.Yes)
                    {
                        var saveDialog = new Microsoft.Win32.SaveFileDialog
                        {
                            Filter = "CSV 文件 (*.csv)|*.csv",
                            Title = "保存转换后的 CSV 文件",
                            FileName = "detection_result.csv"
                        };

                        if (saveDialog.ShowDialog() == true)
                        {
                            System.IO.File.Copy(tempCsvFile, saveDialog.FileName, true);
                            MessageBox.Show($"CSV 文件已保存到:\n{saveDialog.FileName}", "保存成功",
                                MessageBoxButton.OK, MessageBoxImage.Information);
                        }
                    }

                    // 清理临时文件
                    try
                    {
                        if (System.IO.File.Exists(tempCsvFile))
                            System.IO.File.Delete(tempCsvFile);
                    }
                    catch { }
                }
            }
            catch (Exception ex)
            {
                MessageBox.Show($"一键检测失败: {ex.Message}", "错误",
                    MessageBoxButton.OK, MessageBoxImage.Error);
            }
        }

        private void BtnStopCollection_Click(object sender, RoutedEventArgs e)
        {
            // 停止采集

        }

        private void BtnStartCollection_Click(object sender, RoutedEventArgs e)
        {
            // 开始采集

        }

        // 路径设置
        private void txtDataSavePath_TextChanged(object sender, TextChangedEventArgs e)
        {
            // 处理路径变化
        }

        private void BtnOpenPath_Click(object sender, RoutedEventArgs e)
        {
            // 打开路径

        }

        private void BtnSelectPath_Click(object sender, RoutedEventArgs e)
        {
            // 选择路径

        }

        private void BtnSelectMatrixPath_Click(object sender, RoutedEventArgs e)
        {
            // 选择矩阵路径

        }

        // 日志
        private void txtLog_TextChanged(object sender, TextChangedEventArgs e)
        {
            // 自动滚动到底部
            txtLog.ScrollToEnd();
        }

        private void BtnClearLog_Click(object sender, RoutedEventArgs e)
        {
            txtLog.Clear();
        }

        #endregion

        private void MenuItem_Click(object sender, RoutedEventArgs e)
        {

        }

        private void GridSplitter_DragDelta(object sender, System.Windows.Controls.Primitives.DragDeltaEventArgs e)
        {

        }

        private void cmbWorkMode_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {

        }
    }
}
