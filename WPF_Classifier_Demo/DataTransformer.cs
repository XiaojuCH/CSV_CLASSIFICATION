using System;
using System.Runtime.InteropServices;
using System.Text;

namespace DataTransform
{
    /// <summary>
    /// 数据转换器 - 将原始光强二进制文件转换为分类特征 CSV 文件
    /// </summary>
    public class DataTransformer : IDisposable
    {
        [DllImport("DataTransformDLL.dll", CallingConvention = CallingConvention.Cdecl)]
        private static extern int TransformData(
            [MarshalAs(UnmanagedType.LPWStr)] string inputDir,
            [MarshalAs(UnmanagedType.LPWStr)] string outputFile);

        [DllImport("DataTransformDLL.dll", CallingConvention = CallingConvention.Cdecl)]
        private static extern int GetLastErrorMessage(
            [MarshalAs(UnmanagedType.LPWStr)] StringBuilder buffer,
            int bufferSize);

        [DllImport("DataTransformDLL.dll", CallingConvention = CallingConvention.Cdecl)]
        private static extern void Cleanup();

        /// <summary>
        /// 转换数据
        /// </summary>
        /// <param name="inputDir">输入目录（包含 ch1.bin ~ ch5.bin）</param>
        /// <param name="outputFile">输出 CSV 文件路径</param>
        /// <returns>true: 成功, false: 失败</returns>
        public bool Transform(string inputDir, string outputFile)
        {
            if (string.IsNullOrEmpty(inputDir))
                throw new ArgumentException("输入目录不能为空", nameof(inputDir));

            if (string.IsNullOrEmpty(outputFile))
                throw new ArgumentException("输出文件路径不能为空", nameof(outputFile));

            int result = TransformData(inputDir, outputFile);

            if (result == 0)
            {
                return true;
            }
            else
            {
                string errorMessage = GetErrorMessage();
                throw new Exception($"数据转换失败 (错误代码: {result}): {errorMessage}");
            }
        }

        /// <summary>
        /// 获取最后的错误信息
        /// </summary>
        private string GetErrorMessage()
        {
            StringBuilder buffer = new StringBuilder(1024);
            int result = GetLastErrorMessage(buffer, buffer.Capacity);

            if (result == 0)
            {
                return buffer.ToString();
            }
            else
            {
                return "无法获取错误信息";
            }
        }

        /// <summary>
        /// 释放资源
        /// </summary>
        public void Dispose()
        {
            Cleanup();
        }
    }
}
