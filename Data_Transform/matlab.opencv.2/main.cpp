#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstdint>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cmath>
#include <numeric>
#include <array>
#include <chrono>

class ButterworthFix {
public:
    static bool GenerateDataCSV() {
        return ProcessDataAndGenerateCSV();
    }

private:
    static const std::array<std::array<float, 4>, 4> PINV_M;
    static const std::vector<double> b_coeff;
    static const std::vector<double> a_coeff;

    // 中值滤波 - 窗口大小为5，完全匹配MATLAB的medfilt1行为（零填充）
    static std::vector<float> OptimizedMedfilt1_5(const std::vector<float>& signal) {
        if (signal.empty()) return signal;

        int n = signal.size();
        std::vector<float> result(n);

        // MATLAB的medfilt1对边界使用零填充（zero-padding）
        // 窗口大小为5，中心在当前点，左右各2个点
        // 边界外的点用0填充

        for (int i = 0; i < n; i++) {
            std::vector<float> window(5);  // 固定5个元素的窗口

            // 填充窗口，边界外用0填充
            for (int j = 0; j < 5; j++) {
                int idx = i - 2 + j;  // 窗口索引：i-2, i-1, i, i+1, i+2
                if (idx >= 0 && idx < n) {
                    window[j] = signal[idx];
                } else {
                    window[j] = 0.0f;  // 边界外用0填充
                }
            }

            // 对窗口排序并取中值
            std::sort(window.begin(), window.end());
            // 5个元素的中值是第3个元素（索引2）
            result[i] = window[2];
        }

        return result;
    }

    // 精确的巴特沃斯滤波实现
    static std::vector<double> ExactButterworthFilter(const std::vector<double>& x) {
        if (x.empty()) return std::vector<double>();
        return filtfilt(b_coeff, a_coeff, x);
    }

    // 计算filtfilt的初始条件 - 精确匹配MATLAB
    static std::vector<double> compute_zi(const std::vector<double>& b, const std::vector<double>& a) {
        int nb = b.size();
        int na = a.size();
        int nfilt = std::max(nb, na);
        int nz = nfilt - 1;

        std::vector<double> zi(nz, 0.0);

        // 计算累积和
        for (int i = 0; i < nz; i++) {
            double sum_b = 0.0;
            double sum_a = 0.0;
            for (int j = i + 1; j < nb; j++) {
                sum_b += b[j];
            }
            for (int j = i + 1; j < na; j++) {
                sum_a += a[j];
            }
            zi[i] = sum_b - sum_a;
        }

        return zi;
    }

    // 零相位滤波实现 - 完全重写，精确匹配MATLAB的filtfilt
    static std::vector<double> filtfilt(const std::vector<double>& b,
        const std::vector<double>& a,
        const std::vector<double>& x) {
        int n = x.size();
        int nb = b.size();
        int na = a.size();
        int nfilt = std::max(nb, na);
        int nfact = 3 * (nfilt - 1);

        if (n <= nfact) return x;

        // 边界扩展 - 精确匹配MATLAB
        std::vector<double> x_ext(n + 2 * nfact);

        // 左边界: 2*x[0] - x[nfact:-1:1]
        for (int i = 0; i < nfact; i++) {
            x_ext[i] = 2.0 * x[0] - x[nfact - i];
        }

        // 中间部分
        for (int i = 0; i < n; i++) {
            x_ext[nfact + i] = x[i];
        }

        // 右边界: 2*x[end] - x[end-1:-1:end-nfact]
        for (int i = 0; i < nfact; i++) {
            x_ext[n + nfact + i] = 2.0 * x[n - 1] - x[n - 2 - i];
        }

        // 计算初始条件
        std::vector<double> zi_base = compute_zi(b, a);
        std::vector<double> zi(zi_base.size());

        // 缩放初始条件
        for (size_t i = 0; i < zi.size(); i++) {
            zi[i] = zi_base[i] * x_ext[0];
        }

        // 前向滤波
        std::vector<double> y_forward = filter(b, a, x_ext, zi);

        // 反向滤波
        std::reverse(y_forward.begin(), y_forward.end());

        // 重新计算初始条件
        for (size_t i = 0; i < zi.size(); i++) {
            zi[i] = zi_base[i] * y_forward[0];
        }

        std::vector<double> y_backward = filter(b, a, y_forward, zi);
        std::reverse(y_backward.begin(), y_backward.end());

        // 提取中间部分
        std::vector<double> y(n);
        for (int i = 0; i < n; i++) {
            y[i] = y_backward[nfact + i];
        }

        return y;
    }

    // 单通道滤波器 - 完全重写，精确匹配MATLAB的filter函数
    // MATLAB的filter实现: y[n] = (b[0]*x[n] + b[1]*x[n-1] + ... - a[1]*y[n-1] - ...) / a[0]
    static std::vector<double> filter(const std::vector<double>& b,
        const std::vector<double>& a,
        const std::vector<double>& x,
        const std::vector<double>& zi) {
        int n = x.size();
        int nb = b.size();
        int na = a.size();
        int nfilt = std::max(nb, na);
        std::vector<double> y(n, 0.0);
        std::vector<double> z = zi;

        // 确保z的大小正确
        if (z.size() < static_cast<size_t>(nfilt - 1)) {
            z.resize(nfilt - 1, 0.0);
        }

        // MATLAB的filter算法：
        // y[n] = b[0]*x[n] + z[0]
        // z[0] = b[1]*x[n] - a[1]*y[n] + z[1]
        // z[1] = b[2]*x[n] - a[2]*y[n] + z[2]
        // ...
        // z[m-2] = b[m-1]*x[n] - a[m-1]*y[n]

        for (int i = 0; i < n; i++) {
            // 计算输出
            y[i] = b[0] * x[i] + z[0];

            // 更新状态向量 - 关键：必须按正确顺序更新
            for (int j = 0; j < nfilt - 2; j++) {
                double b_term = (j + 1 < nb) ? b[j + 1] * x[i] : 0.0;
                double a_term = (j + 1 < na) ? a[j + 1] * y[i] : 0.0;
                z[j] = b_term - a_term + z[j + 1];
            }

            // 最后一个状态（没有z[j+1]项）
            if (nfilt > 1) {
                double b_term = (nfilt - 1 < nb) ? b[nfilt - 1] * x[i] : 0.0;
                double a_term = (nfilt - 1 < na) ? a[nfilt - 1] * y[i] : 0.0;
                z[nfilt - 2] = b_term - a_term;
            }
        }
        return y;
    }

    // 填充短零段函数
    static std::vector<bool> FillShortZeros(const std::vector<bool>& effSignal, int minL) {
        std::vector<bool> result = effSignal;
        if (result.empty()) return result;

        std::vector<int> padded(result.size() + 2);
        padded[0] = 1;
        for (size_t i = 0; i < result.size(); i++) {
            padded[i + 1] = result[i] ? 1 : 0;
        }
        padded[result.size() + 1] = 1;

        std::vector<int> diff_IDX(padded.size() - 1);
        for (size_t i = 0; i < diff_IDX.size(); i++) {
            diff_IDX[i] = padded[i + 1] - padded[i];
        }

        std::vector<int> starts, ends;
        for (size_t i = 0; i < diff_IDX.size(); i++) {
            if (diff_IDX[i] == -1) starts.push_back(i);
            if (diff_IDX[i] == 1) ends.push_back(i - 1);
        }

        for (size_t n = 0; n < starts.size(); n++) {
            int segment_length = ends[n] - starts[n] + 1;
            if (segment_length < minL) {
                for (int i = starts[n]; i <= ends[n]; i++) {
                    if (i >= 0 && i < (int)result.size()) {
                        result[i] = true;
                    }
                }
            }
        }

        return result;
    }

    // 找到所有1段
    static std::vector<std::vector<int>> FindOneSegments(const std::vector<bool>& signal) {
        std::vector<std::vector<int>> segments;
        if (signal.empty()) return segments;

        std::vector<int> padded(signal.size() + 2);
        padded[0] = 0;
        for (size_t i = 0; i < signal.size(); i++) {
            padded[i + 1] = signal[i] ? 1 : 0;
        }
        padded[signal.size() + 1] = 0;

        std::vector<int> diff_IDX(padded.size() - 1);
        for (size_t i = 0; i < diff_IDX.size(); i++) {
            diff_IDX[i] = padded[i + 1] - padded[i];
        }

        std::vector<int> one_starts, one_ends;
        for (size_t i = 0; i < diff_IDX.size(); i++) {
            if (diff_IDX[i] == 1) one_starts.push_back(i);
            if (diff_IDX[i] == -1) one_ends.push_back(i - 1);
        }

        for (size_t i = 0; i < one_starts.size(); i++) {
            segments.push_back({ one_starts[i], one_ends[i] });
        }

        return segments;
    }

    // 单粒子信号处理
    static std::vector<std::vector<float>> SingleParticleSignal(const std::vector<bool>& effSig_input,
        const std::vector<float>& stokes_I,
        size_t dataLen,
        const std::vector<std::vector<float>>& stokes,
        const std::vector<uint16_t>& ch5) {
        std::vector<bool> EffSig = effSig_input;
        std::vector<std::vector<int>> one_segments = FindOneSegments(EffSig);
        std::vector<std::vector<float>> parInfo;

        if (one_segments.empty()) return parInfo;

        int len_one_segments = one_segments.size();

        // 第1段 - 完全匹配MATLAB的逻辑
        if (len_one_segments >= 1) {
            int startn = one_segments[0][0];
            int endn = one_segments[0][1];

            // 向左扩展：startn != 1 在MATLAB中（C++中是startn != 0）
            while (startn != 0 && stokes_I[startn] > stokes_I[startn - 1]) {
                EffSig[startn - 1] = true;
                startn--;
            }
            // 向右扩展：MATLAB没有边界检查，但会在endn+1越界时自动停止
            // C++需要添加边界检查
            while (endn < (int)dataLen - 1 && stokes_I[endn] > stokes_I[endn + 1]) {
                EffSig[endn + 1] = true;
                endn++;
            }
        }

        // 最后1段 - 注意：即使只有1个段，MATLAB也会处理"最后1段"
        // 所以这里不需要 >= 2 的条件
        if (len_one_segments >= 1) {
            int startn = one_segments[len_one_segments - 1][0];
            int endn = one_segments[len_one_segments - 1][1];

            // 向左扩展
            while (startn > 0 && stokes_I[startn] > stokes_I[startn - 1]) {
                EffSig[startn - 1] = true;
                startn--;
            }
            // 向右扩展：endn != DataLen 在MATLAB中（C++中是endn != dataLen - 1）
            while (endn != (int)dataLen - 1 && stokes_I[endn] > stokes_I[endn + 1]) {
                EffSig[endn + 1] = true;
                endn++;
            }
        }

        // 2至end-1段
        for (int n1 = 1; n1 < len_one_segments - 1; n1++) {
            int startn = one_segments[n1][0];
            int endn = one_segments[n1][1];

            while (startn > 0 && stokes_I[startn] > stokes_I[startn - 1] &&
                !EffSig[startn - 1] && (startn < 2 || !EffSig[startn - 2])) {
                EffSig[startn - 1] = true;
                startn--;
            }
            while (endn < (int)dataLen - 1 && stokes_I[endn] > stokes_I[endn + 1] &&
                !EffSig[endn + 1] && (endn >= (int)dataLen - 2 || !EffSig[endn + 2])) {
                EffSig[endn + 1] = true;
                endn++;
            }
        }

        std::vector<std::vector<int>> extended_segments = FindOneSegments(EffSig);

        for (const auto& segment : extended_segments) {
            int start_idx = segment[0];
            int end_idx = segment[1];
            int segment_length = end_idx - start_idx + 1;

            if (segment_length <= 0) continue;

            std::vector<float> features(20, 0.0f);

            std::vector<std::vector<float>> segment_data(5, std::vector<float>(segment_length));
            for (int i = 0; i < segment_length; i++) {
                int idx = start_idx + i;
                for (int j = 0; j < 4; j++) {
                    segment_data[j][i] = stokes[j][idx];
                }
                segment_data[4][i] = static_cast<float>(ch5[idx]);
            }

            // 归一化：Tem(2:4,:) = Tem(2:4,:)./Tem(1,:)
            // 注意：MATLAB中索引从1开始，所以Tem(2:4,:)对应C++的索引1:3
            std::vector<std::vector<float>> normalized_data = segment_data;
            for (int i = 0; i < segment_length; i++) {
                float stokes_I_val = normalized_data[0][i];
                // 避免除以零，但MATLAB会产生Inf或NaN，我们也应该保持一致
                if (stokes_I_val != 0.0f) {
                    for (int j = 1; j < 4; j++) {
                        normalized_data[j][i] /= stokes_I_val;
                    }
                } else {
                    // 如果Stokes I为0，归一化结果应该是NaN或Inf（匹配MATLAB行为）
                    for (int j = 1; j < 4; j++) {
                        normalized_data[j][i] = std::numeric_limits<float>::quiet_NaN();
                    }
                }
            }

            for (int ch = 0; ch < 5; ch++) {
                // 过滤掉NaN和Inf值（MATLAB的统计函数会忽略这些值）
                std::vector<double> valid_data;
                for (int i = 0; i < segment_length; i++) {
                    float val = normalized_data[ch][i];
                    if (std::isfinite(val)) {  // 排除NaN和Inf
                        valid_data.push_back(static_cast<double>(val));
                    }
                }

                int valid_count = valid_data.size();
                if (valid_count == 0) {
                    // 如果没有有效数据，设置为NaN
                    features[ch] = std::numeric_limits<float>::quiet_NaN();
                    features[ch + 5] = std::numeric_limits<float>::quiet_NaN();
                    features[ch + 10] = std::numeric_limits<float>::quiet_NaN();
                    features[ch + 15] = std::numeric_limits<float>::quiet_NaN();
                    continue;
                }

                // 均值计算 - 使用double精度，匹配MATLAB的mean函数
                double mean_val = 0.0;
                for (int i = 0; i < valid_count; i++) {
                    mean_val += valid_data[i];
                }
                mean_val /= valid_count;
                features[ch] = static_cast<float>(mean_val);

                // 中值计算 - MATLAB的median函数
                std::vector<double> sorted_data = valid_data;
                std::sort(sorted_data.begin(), sorted_data.end());
                if (valid_count % 2 == 0) {
                    features[ch + 5] = static_cast<float>((sorted_data[valid_count / 2 - 1] + sorted_data[valid_count / 2]) / 2.0);
                }
                else {
                    features[ch + 5] = static_cast<float>(sorted_data[valid_count / 2]);
                }

                // 最大值计算 - MATLAB的max函数
                double max_val = *std::max_element(valid_data.begin(), valid_data.end());
                features[ch + 10] = static_cast<float>(max_val);

                // 标准差计算 - 完全匹配MATLAB的std(X,0,2)
                // MATLAB的std(X,0,2)中，0表示使用N-1作为分母（样本标准差）
                double variance = 0.0;
                for (int i = 0; i < valid_count; i++) {
                    double diff = valid_data[i] - mean_val;
                    variance += diff * diff;
                }
                // 使用N-1作为分母（样本方差），匹配MATLAB的std(X,0,2)
                if (valid_count > 1) {
                    variance /= (valid_count - 1);
                } else {
                    variance = 0.0;  // 只有1个数据点时，标准差为0
                }
                double std_val = std::sqrt(variance);
                features[ch + 15] = static_cast<float>(std_val);
            }

            parInfo.push_back(features);
        }

        return parInfo;
    }

    // 对比c++和matlab函数 

    // 数据处理主流程
    static bool ProcessDataAndGenerateCSV() {
        // 读取二进制文件
        std::vector<std::vector<uint16_t>> originalChannels(5);
        std::vector<std::string> filenames = {
            "data/Sun20251215124913/ch1.bin", "data/Sun20251215124913/ch2.bin", "data/Sun20251215124913/ch3.bin", "data/Sun20251215124913/ch4.bin", "data/Sun20251215124913/ch5.bin"
        };

        for (size_t i = 0; i < filenames.size(); ++i) {
            if (!ReadBinaryFile(filenames[i], originalChannels[i])) {
                std::cerr << "错误: 读取文件失败: " << filenames[i] << std::endl;
                return false;
            }
        }

        size_t dataSize = originalChannels[0].size();

        // 应用中值滤波
        std::vector<std::vector<float>> filteredChannels(5);
        for (int i = 0; i < 5; ++i) {
            std::vector<float> floatChannel(originalChannels[i].begin(), originalChannels[i].end());
            filteredChannels[i] = OptimizedMedfilt1_5(floatChannel);
        }

        // 计算Stokes参数
        std::vector<std::vector<float>> channelsForStokes(4);
        channelsForStokes[0] = filteredChannels[1];  // ch2
        channelsForStokes[1] = filteredChannels[2];  // ch3
        channelsForStokes[2] = filteredChannels[3];  // ch4
        channelsForStokes[3] = filteredChannels[4];  // ch5

        // 计算Stokes参数
        std::vector<std::vector<float>> stokesResults = CalculateStokes(channelsForStokes);
        std::vector<float> stokesI = stokesResults[0];

        // 应用巴特沃斯滤波
        std::vector<double> stokesI_double(stokesI.begin(), stokesI.end());
        std::vector<double> stokes_fI_double = ExactButterworthFilter(stokesI_double);
        std::vector<float> stokes_fI(stokes_fI_double.begin(), stokes_fI_double.end());

        // 生成最终结果
        std::vector<uint16_t> ch5_filtered(filteredChannels[0].size());
        for (size_t i = 0; i < filteredChannels[0].size(); i++) {
            ch5_filtered[i] = static_cast<uint16_t>(filteredChannels[0][i]);
        }

        return GenerateFinalDataCSV(stokes_fI, stokesResults, ch5_filtered, dataSize, "data.csv");
    }

    static bool GenerateFinalDataCSV(const std::vector<float>& stokes_fI,
        const std::vector<std::vector<float>>& stokes,
        const std::vector<uint16_t>& ch1,
        size_t dataLen,
        const std::string& filename) {

        // 阈值检测
        std::vector<bool> effSig_unprocessed(dataLen, false);
        for (size_t i = 0; i < dataLen; i++) {
            effSig_unprocessed[i] = (stokes_fI[i] > 1000.0f);
        }

        // 填充短零段
        std::vector<bool> effSig = FillShortZeros(effSig_unprocessed, 9);

        // 段扩展和特征提取
        std::vector<std::vector<float>> parInfo = SingleParticleSignal(effSig, stokes_fI, dataLen, stokes, ch1);

        // 保存结果到CSV
        std::ofstream file(filename);
        if (!file.is_open()) {
            std::cerr << "错误: 无法创建文件 " << filename << std::endl;
            return false;
        }

        file << std::fixed << std::setprecision(10);
        for (const auto& row : parInfo) {
            for (size_t i = 0; i < row.size(); i++) {
                if (i > 0) file << ",";
                file << row[i];
            }
            file << "\n";
        }
        file.close();

        return true;
    }

    static std::vector<std::vector<float>> CalculateStokes(const std::vector<std::vector<float>>& channels) {
        if (channels.size() < 4) {
            return std::vector<std::vector<float>>(4, std::vector<float>());
        }

        size_t dataSize = channels[0].size();
        std::vector<std::vector<float>> stokes(4, std::vector<float>(dataSize, 0.0f));

        for (size_t i = 0; i < dataSize; ++i) {
            for (int row = 0; row < 4; ++row) {
                float sum = 0.0f;
                for (int col = 0; col < 4; ++col) {
                    if (col < (int)channels.size() && i < channels[col].size()) {
                        sum += PINV_M[row][col] * channels[col][i];
                    }
                }
                stokes[row][i] = sum;
            }
        }

        return stokes;
    }

    static bool ReadBinaryFile(const std::string& filename, std::vector<uint16_t>& data) {
        std::ifstream file(filename, std::ios::binary | std::ios::ate);

        if (!file.is_open()) {
            std::cerr << "错误: 无法打开文件 " << filename << std::endl;
            return false;
        }

        std::streamsize size = file.tellg();
        file.seekg(0, std::ios::beg);

        if (size <= 0) {
            std::cerr << "错误: 文件为空 " << filename << std::endl;
            return false;
        }

        size_t numPoints = size / sizeof(uint16_t);
        data.resize(numPoints);
        file.read(reinterpret_cast<char*>(data.data()), size);

        if (!file) {
            std::cerr << "错误: 读取文件失败 " << filename << std::endl;
            return false;
        }

        return true;
    }
};

// 静态成员定义
const std::array<std::array<float, 4>, 4> ButterworthFix::PINV_M = { {
    {1.06313710415800,0.172321720531012,-1.04169954034527,-0.00269925519155252},
    {0.800983681993419,0.750845549814286,0.152517156467064,-0.140928983650618},
    {0.687561481866898,-0.166478697159463,0.620191022086993,0.109991480276014},
    {0.884953142578051,0.0863673297117593,-0.102836971456541,-0.848878547933411}
} };

// 巴特沃斯低频滤波器系数定义 - 使用MATLAB精确输出的系数
const std::vector<double> ButterworthFix::b_coeff = {
    9.1325817819283442e-06,
    4.5662908909641721e-05,
    9.1325817819283442e-05,
    9.1325817819283442e-05,
    4.5662908909641721e-05,
    9.1325817819283442e-06
};

const std::vector<double> ButterworthFix::a_coeff = {
    1.0000000000000000e+00,
    -4.3225961267531385e+00,
    7.5141824112853222e+00,
    -6.5626122970924854e+00,
    2.8782914218675835e+00,
    -5.0697316669025894e-01
};

int main() {
    std::cout << ("数据处理开始...");
    try {
        if (ButterworthFix::GenerateDataCSV()) {
            std::cout << "数据处理完成，结果已保存到 data.csv" << std::endl;
            return 0;
        }
        else {
            std::cerr << "数据处理失败" << std::endl;
            return 1;
        }
    }
    catch (const std::exception& e) {
        std::cerr << "程序异常: " << e.what() << std::endl;
        return 1;
    }
    catch (...) {
        std::cerr << "未知异常发生" << std::endl;
        return 1;
    }
}