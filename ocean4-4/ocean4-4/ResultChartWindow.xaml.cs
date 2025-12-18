using System;
using System.Collections.Generic;
using System.Linq;
using System.Windows;
using System.Windows.Controls;
using OxyPlot;
using OxyPlot.Series;
using ClassifierDemo;

namespace ocean4_4
{
    public partial class ResultChartWindow : Window
    {
        private List<Classifier.PredictionResult> _results;
        private string[] _classNames = { "DH", "KD", "PS10", "PS10-H", "QZ", "YM" };

        // 定义类别颜色
        private Dictionary<string, OxyColor> _classColors = new Dictionary<string, OxyColor>
        {
            { "DH", OxyColor.FromRgb(255, 99, 132) },
            { "KD", OxyColor.FromRgb(54, 162, 235) },
            { "PS10", OxyColor.FromRgb(255, 206, 86) },
            { "PS10-H", OxyColor.FromRgb(75, 192, 192) },
            { "QZ", OxyColor.FromRgb(153, 102, 255) },
            { "YM", OxyColor.FromRgb(255, 159, 64) }
        };

        public ResultChartWindow(string resultText, List<Classifier.PredictionResult> results)
        {
            InitializeComponent();

            // 显示文本结果
            ResultTextBlock.Text = resultText;

            // 保存结果
            _results = results;

            // 填充样本选择器
            for (int i = 0; i < results.Count; i++)
            {
                SampleSelector.Items.Add($"样本 {i + 1}: {results[i].ClassName} ({results[i].Confidence:P2})");
            }

            // 默认选择第一个样本
            if (results.Count > 0)
            {
                SampleSelector.SelectedIndex = 0;
            }
        }

        private void SampleSelector_SelectionChanged(object sender, SelectionChangedEventArgs e)
        {
            if (SampleSelector.SelectedIndex >= 0 && SampleSelector.SelectedIndex < _results.Count)
            {
                CreatePieChart(_results[SampleSelector.SelectedIndex]);
            }
        }

        private void CreatePieChart(Classifier.PredictionResult result)
        {
            var plotModel = new PlotModel
            {
                Title = $"样本置信度分布 - 预测: {result.ClassName}",
                TitleFontSize = 16
            };

            var pieSeries = new PieSeries
            {
                StrokeThickness = 2.0,
                InsideLabelPosition = 0.5,
                AngleSpan = 360,
                StartAngle = 0
            };

            // 为每个类别创建饼图切片
            for (int i = 0; i < _classNames.Length && i < result.Probabilities.Length; i++)
            {
                string className = _classNames[i];
                float probability = result.Probabilities[i];

                // 只显示概率大于 1% 的类别
                if (probability > 0.01f)
                {
                    var color = _classColors.ContainsKey(className)
                        ? _classColors[className]
                        : OxyColor.FromRgb(128, 128, 128);

                    pieSeries.Slices.Add(new PieSlice(className, probability)
                    {
                        Fill = color,
                        IsExploded = (i == result.ClassIndex) // 突出显示预测类别
                    });
                }
            }

            plotModel.Series.Add(pieSeries);
            PieChartView.Model = plotModel;
        }

        private void CloseButton_Click(object sender, RoutedEventArgs e)
        {
            this.Close();
        }
    }
}
