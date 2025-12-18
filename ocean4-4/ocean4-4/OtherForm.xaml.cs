using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Data;
using System.Windows.Documents;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Shapes;

namespace ocean4_4
{
    /// <summary>
    /// OtherForm.xaml 的交互逻辑
    /// </summary>
    public partial class OtherForm : Window
    {
        // 定义委托事件
        public delegate void OnLog(string format, params object[] args);
        public event OnLog Log;

        // PWM控件数组
        private TextBox[] PwmPeriod, PwmWidth;

        public OtherForm()
        {
            InitializeComponent();

            this.Closing += OtherForm_Closing;



            // TODO: 设置RS232和RS485接收事件
            // DeviceApi.on_rs232_recv_event = On_Rs232_Rx_Event;
            // DeviceApi.RS232_SetRecvEvent(DeviceApi.on_rs232_recv_event);
            // DeviceApi.on_rs485_recv_event = On_Rs485_Rx_Event;
            // DeviceApi.RS485_SetRecvEvent(DeviceApi.on_rs485_recv_event);
        }

        private void OtherForm_Closing(object sender, System.ComponentModel.CancelEventArgs e)
        {
            e.Cancel = true;
            Hide();
        }

        #region DAC

        private void btn_DAC_W_Click(object sender, RoutedEventArgs e)
        {
            if (uint.TryParse(txt_DAC.Text, out uint val))
            {
                // TODO: 实现DAC写入功能
                // DeviceApi.DAC_Write(val);
            }
            else
            {
                MessageBox.Show("请输入有效的数值", "错误", MessageBoxButton.OK, MessageBoxImage.Error);
            }
        }

        private void btn_DAC_R_Click(object sender, RoutedEventArgs e)
        {
            // TODO: 实现DAC读取功能
            // uint val = 0;
            // DeviceApi.DAC_Read(ref val);
            // txt_DAC.Text = val.ToString();
        }

        #endregion

        #region UART

        /// <summary>
        /// HEX字符串转数组
        /// </summary>
        private bool GetBytesFromHexString(string hex, out byte[] data)
        {
            try
            {
                var str = hex.Trim();
                var arr = str.Split(' ');

                data = new byte[arr.Length];
                for (int i = 0; i < arr.Length; i++)
                {
                    if (arr[i].Length != 2)
                        return false;
                    if (!byte.TryParse(arr[i], System.Globalization.NumberStyles.HexNumber, null, out data[i]))
                        return false;
                }

                return true;
            }
            catch (Exception)
            {
                data = null;
                return false;
            }
        }

        #region RS232

        public void On_Rs232_Rx_Event(byte data)
        {
            Dispatcher.Invoke(() =>
            {
                txt_Rs232_Rx.AppendText($"{data:X2} ");
                txt_Rs232_Rx.ScrollToEnd();
            });
        }

        private void btn_Rs232_Tx_Click(object sender, RoutedEventArgs e)
        {
            byte[] data;

            if (!GetBytesFromHexString(txt_Rs232_Tx.Text, out data))
            {
                MessageBox.Show("输入数据的格式不正确, 输入16进制HEX: 12 AB 中间空格隔开",
                    "错误", MessageBoxButton.OK, MessageBoxImage.Error);
                return;
            }

            // TODO: 实现RS232发送功能
            // DeviceApi.RS232_SenBytes(data, data.Length);
        }

        private void btn_Rs232_RxClr_Click(object sender, RoutedEventArgs e)
        {
            txt_Rs232_Rx.Clear();
        }

        private void btn_Rs232_TxClr_Click(object sender, RoutedEventArgs e)
        {
            txt_Rs232_Tx.Clear();
        }

        #endregion

        #region RS485

        public void On_Rs485_Rx_Event(byte data)
        {
            Dispatcher.Invoke(() =>
            {
                txt_Rs485_Rx.AppendText($"{data:X2} ");
                txt_Rs485_Rx.ScrollToEnd();
            });
        }

        private void btn_Rs485_Tx_Click(object sender, RoutedEventArgs e)
        {
            byte[] data;

            if (!GetBytesFromHexString(txt_Rs485_Tx.Text, out data))
            {
                MessageBox.Show("输入数据的格式不正确, 输入16进制HEX: 12 AB 中间空格隔开",
                    "错误", MessageBoxButton.OK, MessageBoxImage.Error);
                return;
            }

            // TODO: 实现RS485发送功能
            // DeviceApi.RS485_SetTxMode(true);
            // DeviceApi.RS485_SenBytes(data, data.Length);
            // Thread.Sleep(data.Length);
            // DeviceApi.RS485_SetTxMode(false);
        }

        private void btn_Rs485_RxClr_Click(object sender, RoutedEventArgs e)
        {
            txt_Rs485_Rx.Clear();
        }

        private void btn_Rs485_TxClr_Click(object sender, RoutedEventArgs e)
        {
            txt_Rs485_Tx.Clear();
        }

        #endregion

        #endregion

        #region PWM

        void PwmSet(uint id)
        {
            if (uint.TryParse(PwmPeriod[id].Text, out uint period) &&
                uint.TryParse(PwmWidth[id].Text, out uint width))
            {
                // TODO: 实现PWM设置功能
                // DeviceApi.PWM_Set(id, period, width);
            }
            else
            {
                MessageBox.Show("请输入有效的数值", "错误", MessageBoxButton.OK, MessageBoxImage.Error);
            }
        }

        private void btn_PWM_W0_Click(object sender, RoutedEventArgs e)
        {
            PwmSet(0);
        }

        private void btn_PWM_W1_Click(object sender, RoutedEventArgs e)
        {
            PwmSet(1);
        }

        private void btn_PWM_W2_Click(object sender, RoutedEventArgs e)
        {
            PwmSet(2);
        }

        private void btn_PWM_W3_Click(object sender, RoutedEventArgs e)
        {
            PwmSet(3);
        }

        private void btn_PWM_W4_Click(object sender, RoutedEventArgs e)
        {
            PwmSet(4);
        }

        private void btn_PWM_W5_Click(object sender, RoutedEventArgs e)
        {
            PwmSet(5);
        }

        private void btn_PWM_W6_Click(object sender, RoutedEventArgs e)
        {
            PwmSet(6);
        }

        private void Btn_PWM_R0_Click(object sender, EventArgs e)
        {

        }
        private void btn_PWM_W7_Click(object sender, RoutedEventArgs e)
        {
            PwmSet(7);
        }

        #endregion
    }
}
