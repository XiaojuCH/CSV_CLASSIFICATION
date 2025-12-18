using System;
using System.ComponentModel;
using System.IO;
using System.Text.Json;
using System.Text.Json.Serialization;

namespace ocean4_4
{
    /// <summary>
    /// 配置类，用于保存和读取程序配置
    /// </summary>
    public class Config : INotifyPropertyChanged
    {
        // ========== 路径配置 ==========
        public string Path_collection { get; set; } = "";
        public string Matpath { get; set; } = "";

        // ========== 画图配置 ==========
        public double Plot_Ymax { get; set; } = 62000;

        // ========== 光源控制配置 ==========
        public decimal Num_Power_output { get; set; } = 700;  // DAC电压值
        public decimal Num_Power_cycle { get; set; } = 5;     // PWM周期
        public decimal Num_Power_width { get; set; } = 100;   // PWM占空比

        // ========== 电机控制配置 ==========
        public decimal Motor1Angle { get; set; } = 0;         // 1/2波片角度
        public decimal Motor2Angle { get; set; } = 0;         // 1/4波片角度
        public int MotorType { get; set; } = 0;               // 电机类型 0:DM-Z, 1:RMD-L

        // ========== 偏振数据采集配置 ==========
        public bool SelectAll { get; set; } = true;           // 以上全选
        public bool InfiniteCycle { get; set; } = false;      // 无限循环
        public bool TimedCycle { get; set; } = false;         // 定时循环
        public decimal CycleMinutes { get; set; } = 5;        // 循环时间(分钟)

        public decimal PzTimes { get; set; } = 1;             // 采集次数
        public decimal PzTime { get; set; } = 1;              // 采集时间
        public decimal PzOffset { get; set; } = 3000;         // 写入地址
        public int PzRate { get; set; } = 6;                  // 采样速率索引
        public int PzMode { get; set; } = 0;                  // 工作模式

        // ========== ADC采集配置 ==========
        public decimal Num_AdcOffset { get; set; } = 3000;    // ADC写入地址

        // ========== 数据处理配置 ==========
        public bool DataProcessingEnabled { get; set; } = true;

        // ========== 数据处理参数 ==========
        public decimal Num_NMaxpeakhigh { get; set; } = 100;
        public decimal Num_NNoisereduction { get; set; } = 10;
        public decimal Num_NFiltering { get; set; } = 50;
        public string Num_TNoise1 { get; set; } = "0";
        public string Num_TNoise2 { get; set; } = "0";
        public string Num_TNoise3 { get; set; } = "0";
        public string Num_TNoise4 { get; set; } = "0";
        public string Num_TNoise5 { get; set; } = "0";
        public int FDete_P { get; set; } = 0;
        public decimal Num_NDete_P { get; set; } = 0;

        // ========== 偏振态选择 ==========
        public bool Polarization0Checked { get; set; } = true;
        public bool Polarization45Checked { get; set; } = true;
        public bool Polarization90Checked { get; set; } = true;
        public bool Polarization135Checked { get; set; } = true;
        public bool PolarizationLeftChecked { get; set; } = true;
        public bool PolarizationRightChecked { get; set; } = true;

        // ========== INotifyPropertyChanged 实现 ==========
        public event PropertyChangedEventHandler? PropertyChanged;

        protected virtual void OnPropertyChanged(string propertyName)
        {
            PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(propertyName));
        }

        // ========== 静态方法：保存配置到JSON文件 ==========
        public static void SaveToJson(string filePath, Config config)
        {
            try
            {
                var options = new JsonSerializerOptions
                {
                    WriteIndented = true,  // 格式化输出
                    Encoder = System.Text.Encodings.Web.JavaScriptEncoder.UnsafeRelaxedJsonEscaping  // 支持中文
                };

                string jsonString = JsonSerializer.Serialize(config, options);
                File.WriteAllText(filePath, jsonString);
            }
            catch (Exception ex)
            {
                throw new Exception($"保存配置文件失败: {ex.Message}", ex);
            }
        }

        // ========== 静态方法：从JSON文件读取配置 ==========
        public static Config LoadFromJson(string filePath)
        {
            try
            {
                if (!File.Exists(filePath))
                {
                    // 如果文件不存在，返回默认配置
                    return new Config();
                }

                string jsonString = File.ReadAllText(filePath);
                var config = JsonSerializer.Deserialize<Config>(jsonString);

                return config ?? new Config();
            }
            catch (Exception ex)
            {
                throw new Exception($"读取配置文件失败: {ex.Message}", ex);
            }
        }

        // ========== 静态方法：获取默认配置文件路径 ==========
        public static string GetDefaultConfigPath()
        {
            return Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "config.json");
        }
    }
}
