using System;
using System.Collections.ObjectModel;
using System.Windows;

namespace ocean4_4
{
    /// <summary>
    /// ADC校准系数设置窗口
    /// </summary>
    public partial class AdcCalibWindow : Window
    {
        public AdcCalibWindow()
        {
            InitializeComponent();
        }

        // RAM操作
        private void BtnCalibRead_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 实现从RAM读取校准系数功能

        }

        private void BtnCalibWrite_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 实现写入校准系数到RAM功能
 
        }

        // Flash操作
        private void BtnCalibReadFlash_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 实现从Flash读取校准系数功能

        }

        private void BtnCalibWriteFlash_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 实现写入校准系数到Flash功能

        }

        // 关闭按钮
        private void BtnClose_Click(object sender, RoutedEventArgs e)
        {
            this.Close();
        }
    }
}
