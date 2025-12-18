using System;
using System.Runtime.InteropServices;

namespace ocean4_4
{
    /// <summary>
    /// 设备API封装类，用于与eth1x8.dll通信
    /// </summary>
    public class DeviceApi
    {
        #region DLL导入
        const string DLL_PATH = "eth1x8.dll";

        // 板卡操作
        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int Open();

        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern void Close();

        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int ReadTemp(ref float temp);

        // ADC配置
        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int ADC_SetRate(uint rate);

        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int ADC_SetRef(uint val);

        // ADC校准
        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int ADC_Calib_Write(float[] k, float[] b, bool save_flash);

        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int ADC_Calib_Read(float[] k, float[] b, bool read_flash);

        // ADC采集
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        public delegate void ON_RECV_EVENT(IntPtr intptr, int size);

        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int ADC_Start(uint mode, uint offset, uint length, ON_RECV_EVENT on_recv, uint on_recv_size);

        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int ADC_Stop();

        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int ADC_Status(ref float ok, ref bool busy);

        // SD卡操作
        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int Sdcard_Status(ref uint card_size, ref bool card_detect, ref bool card_init_ok);

        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int Sdcard_Read(uint offset, uint length, ushort[] data, int timeout);

        // DAC操作
        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int DAC_Read(ref uint data);

        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int DAC_Write(uint data);

        // PWM操作
        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int PWM_Set(uint id, uint period, uint width);

        // RS232操作
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        public delegate void ON_RS232_RECV_EVENT(byte data);
        public static ON_RS232_RECV_EVENT on_rs232_recv_event;

        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int RS232_SetRecvEvent(ON_RS232_RECV_EVENT rs232_recv_event);

        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int RS232_SetBauds(uint bauds);

        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int RS232_SenBytes(byte[] data, int size);

        // RS485操作
        [UnmanagedFunctionPointer(CallingConvention.Cdecl)]
        public delegate void ON_RS485_RECV_EVENT(byte data);
        public static ON_RS485_RECV_EVENT on_rs485_recv_event;

        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int RS485_SetRecvEvent(ON_RS485_RECV_EVENT rs485_recv_event);

        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int RS485_SetBauds(uint bauds);

        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int RS485_SetTxMode(bool tx);

        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int RS485_SenBytes(byte[] data, int size);

        // 寄存器操作
        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int Debug_ReadPLReg(uint addr, ref uint data);

        [DllImport(DLL_PATH, CallingConvention = CallingConvention.Cdecl)]
        public static extern int Debug_WritePLReg(uint addr, uint data);

        #endregion

        #region 公共属性
        public static int CH = 8;  // 通道数
        public static uint Offset_K = 0;
        public static uint Length_K = 0;
        public static uint TotalSector = 0;
        public static uint MaxK = 0;
        #endregion

        #region 辅助方法
        /// <summary>
        /// 将字节数转换为可读字符串
        /// </summary>
        public static string Size2String(long b)
        {
            if (b >= 1024 * 1024 * 1024)
            {
                return (b / (1024.0 * 1024.0 * 1024.0)).ToString("F3") + "GB";
            }
            else if (b >= 1024 * 1024)
            {
                return (b / (1024.0 * 1024.0)).ToString("F3") + "MB";
            }
            else if (b >= 1024)
            {
                return (b / 1024.0).ToString("F3") + "KB";
            }
            else
            {
                return b.ToString() + "B";
            }
        }

        /// <summary>
        /// 将纳秒时间转换为可读字符串
        /// </summary>
        public static string Time2String(long xns)
        {
            long step = 1000;
            long s = xns / step / step / step;
            long ms = xns / step / step % step;
            long us = xns / step % step;
            long ns = xns % step;

            if (s > 0)
            {
                return $"{s}.{ms + (us > 500 ? 1 : 0):000}s";
            }
            else if (ms > 0)
            {
                return $"{ms}.{us + (ns > 500 ? 1 : 0):000}ms";
            }
            else if (us > 0)
            {
                return $"{us}.{ns:000}us";
            }
            else
            {
                return $"{ns}ns";
            }
        }
        #endregion
    }
}
