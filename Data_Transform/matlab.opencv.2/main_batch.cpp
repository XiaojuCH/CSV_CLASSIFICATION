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
#include <filesystem>

namespace fs = std::filesystem;

class ButterworthFix {
public:
    // 批处理多个文件夹
    static bool BatchProcessFolders(const std::string& mainFolder, const std::string& outputFile) {
        std::vector<std::vector<float>> all_ParInfo;

        try {
            // 检查主文件夹是否存在
            if (!fs::exists(mainFolder) || !fs::is_directory(mainFolder)) {
                std::cerr << "错误: 指定的路径不存在或不是文件夹: " << mainFolder << std::endl;
                return false;
            }

            // 查找所有 Sun 开头的子文件夹
            std::vector<std::string> subfolders;
            for (const auto& entry : fs::directory_iterator(mainFolder)) {
                if (entry.is_directory()) {
                    std::string folderName = entry.path().filename().string();
                    if (folderName.substr(0, 3) == "Sun") {
                        subfolders.push_back(entry.path().string());
                    }
                }
            }

            if (subfolders.empty()) {
                std::cerr << "错误: 在母路径下未找到以Sun开头的子文件夹" << std::endl;
                return false;
            }

            std::cout << "找到 " << subfolders.size() << " 个子文件夹" << std::endl;

            // 处理每个子文件夹
            int processed_count = 0;
            for (const auto& folder : subfolders) {
                std::string folderName = fs::path(folder).filename().string();
                std::cout << "处理文件夹 [" << (processed_count + 1) << "/" << subfolders.size() << "]: " << folderName << std::endl;

                try {
                    std::vector<std::vector<float>> parInfo = ProcessSingleFolder(folder);

                    if (!parInfo.empty()) {
                        all_ParInfo.insert(all_ParInfo.end(), parInfo.begin(), parInfo.end());
                        std::cout << "  提取了 " << parInfo.size() << " 个特征" << std::endl;
                    } else {
                        std::cout << "  未提取到特征" << std::endl;
                    }

                    processed_count++;
                } catch (const std::exception& e) {
                    std::cerr << "  警告: 处理文件夹 " << folderName << " 时出错: " << e.what() << std::endl;
                }
            }

            // 保存所有结果
            if (!all_ParInfo.empty()) {
                std::string outputPath = mainFolder + "/" + outputFile;
                if (SaveToCSV(all_ParInfo, outputPath)) {
                    std::cout << "\n处理完成，提取了 " << all_ParInfo.size() << " 个特征" << std::endl;
                    std::cout << "结果已保存到: " << outputPath << std::endl;
                    return true;
                } else {
                    std::cerr << "错误: 保存结果失败" << std::endl;
                    return false;
                }
            } else {
                std::cout << "未提取到任何特征" << std::endl;
                return false;
            }

        } catch (const std::exception& e) {
            std::cerr << "错误: " << e.what() << std::endl;
            return false;
        }
    }

private:
    static const std::array<std::array<float, 4>, 4> PINV_M;
    static const std::vector<double> b_coeff;
    static const std::vector<double> a_coeff;

    // 处理单个文件夹
    static std::vector<std::vector<float>> ProcessSingleFolder(const std::string& folderPath) {
        // 读取二进制文件
        std::vector<std::vector<uint16_t>> originalChannels(5);
        std::vector<std::string> filenames = {
            folderPath + "/ch1.bin",
            folderPath + "/ch2.bin",
            folderPath + "/ch3.bin",
            folderPath + "/ch4.bin",
            folderPath + "/ch5.bin"
        };

        for (size_t i = 0; i < filenames.size(); ++i) {
            if (!ReadBinaryFile(filenames[i], originalChannels[i])) {
                throw std::runtime_error("读取文件失败: " + filenames[i]);
            }
        }

        size_t dataSize = originalChannels[0].size();

        // 应用中值滤波
        std::vector<std::vector<float>> filteredChannels(5);
        for (int i = 0; i < 5; ++i) {
            std::vector<float> floatChannel(originalChannels[i].begin(), originalChannels[i].end());
            filteredChannels[i] = OptimizedMedfilt1_5(floatChannel);
        }

        // 使用 ch2, ch3, ch4, ch5 计算 Stokes 参数
        std::vector<std::vector<float>> channelsForStokes(4);
        channelsForStokes[0] = filteredChannels[1];  // ch2
        channelsForStokes[1] = filteredChannels[2];  // ch3
        channelsForStokes[2] = filteredChannels[3];  // ch4
        channelsForStokes[3] = filteredChannels[4];  // ch5

        // 计算 Stokes 参数
        std::vector<std::vector<float>> stokesResults = CalculateStokes(channelsForStokes);
        std::vector<float> stokesI = stokesResults[0];

        // 应用巴特沃斯滤波
        std::vector<double> stokesI_double(stokesI.begin(), stokesI.end());
        std::vector<double> stokes_fI_double = ExactButterworthFilter(stokesI_double);
        std::vector<float> stokes_fI(stokes_fI_double.begin(), stokes_fI_double.end());

        // 阈值检测
        std::vector<bool> effSig_unprocessed(dataSize, false);
        for (size_t i = 0; i < dataSize; i++) {
            effSig_unprocessed[i] = (stokes_fI[i] > 1000.0f);
        }

        // 填充短零段
        std::vector<bool> effSig = FillShortZeros(effSig_unprocessed, 9);

        // 使用 ch1 作为第5个通道
        std::vector<uint16_t> ch1_filtered(filteredChannels[0].size());
        for (size_t i = 0; i < filteredChannels[0].size(); i++) {
            ch1_filtered[i] = static_cast<uint16_t>(filteredChannels[0][i]);
        }

        // 段扩展和特征提取
        return SingleParticleSignal(effSig, stokes_fI, dataSize, stokesResults, ch1_filtered);
    }

    // 保存到 CSV
    static bool SaveToCSV(const std::vector<std::vector<float>>& data, const std::string& filename) {
        std::ofstream file(filename);
        if (!file.is_open()) {
            return false;
        }

        file << std::fixed << std::setprecision(10);
        for (const auto& row : data) {
            for (size_t i = 0; i < row.size(); i++) {
                if (i > 0) file << ",";
                file << row[i];
            }
            file << "\n";
        }
        file.close();
        return true;
    }

    // 中值滤波
    static std::vector<float> OptimizedMedfilt1_5(const std::vector<float>& signal) {
        if (signal.empty()) return signal;

        int n = signal.size();
        std::vector<float> result(n);

        for (int i = 0; i < n; i++) {
            std::vector<float> window(5);
            for (int j = 0; j < 5; j++) {
                int idx = i - 2 + j;
                if (idx >= 0 && idx < n) {
                    window[j] = signal[idx];
                } else {
                    window[j] = 0.0f;
                }
            }
            std::sort(window.begin(), window.end());
            result[i] = window[2];
        }

        return result;
    }

    // 巴特沃斯滤波
    static std::vector<double> ExactButterworthFilter(const std::vector<double>& x) {
        if (x.empty()) return std::vector<double>();
        return filtfilt(b_coeff, a_coeff, x);
    }

    static std::vector<double> compute_zi(const std::vector<double>& b, const std::vector<double>& a) {
        int nb = b.size();
        int na = a.size();
        int nfilt = std::max(nb, na);
        int nz = nfilt - 1;

        std::vector<double> zi(nz, 0.0);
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

    static std::vector<double> filtfilt(const std::vector<double>& b,
        const std::vector<double>& a,
        const std::vector<double>& x) {
        int n = x.size();
        int nb = b.size();
        int na = a.size();
        int nfilt = std::max(nb, na);
        int nfact = 3 * (nfilt - 1);

        if (n <= nfact) return x;

        std::vector<double> x_ext(n + 2 * nfact);

        for (int i = 0; i < nfact; i++) {
            x_ext[i] = 2.0 * x[0] - x[nfact - i];
        }

        for (int i = 0; i < n; i++) {
            x_ext[nfact + i] = x[i];
        }

        for (int i = 0; i < nfact; i++) {
            x_ext[n + nfact + i] = 2.0 * x[n - 1] - x[n - 2 - i];
        }

        std::vector<double> zi_base = compute_zi(b, a);
        std::vector<double> zi(zi_base.size());

        for (size_t i = 0; i < zi.size(); i++) {
            zi[i] = zi_base[i] * x_ext[0];
        }

        std::vector<double> y_forward = filter(b, a, x_ext, zi);
        std::reverse(y_forward.begin(), y_forward.end());

        for (size_t i = 0; i < zi.size(); i++) {
            zi[i] = zi_base[i] * y_forward[0];
        }

        std::vector<double> y_backward = filter(b, a, y_forward, zi);
        std::reverse(y_backward.begin(), y_backward.end());

        std::vector<double> y(n);
        for (int i = 0; i < n; i++) {
            y[i] = y_backward[nfact + i];
        }

        return y;
    }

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

        if (z.size() < static_cast<size_t>(nfilt - 1)) {
            z.resize(nfilt - 1, 0.0);
        }

        for (int i = 0; i < n; i++) {
            y[i] = b[0] * x[i] + z[0];

            for (int j = 0; j < nfilt - 2; j++) {
                double b_term = (j + 1 < nb) ? b[j + 1] * x[i] : 0.0;
                double a_term = (j + 1 < na) ? a[j + 1] * y[i] : 0.0;
                z[j] = b_term - a_term + z[j + 1];
            }

            if (nfilt > 1) {
                double b_term = (nfilt - 1 < nb) ? b[nfilt - 1] * x[i] : 0.0;
                double a_term = (nfilt - 1 < na) ? a[nfilt - 1] * y[i] : 0.0;
                z[nfilt - 2] = b_term - a_term;
            }
        }
        return y;
    }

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

        if (len_one_segments >= 1) {
            int startn = one_segments[0][0];
            int endn = one_segments[0][1];

            while (startn != 0 && stokes_I[startn] > stokes_I[startn - 1]) {
                EffSig[startn - 1] = true;
                startn--;
            }
            while (endn < (int)dataLen - 1 && stokes_I[endn] > stokes_I[endn + 1]) {
                EffSig[endn + 1] = true;
                endn++;
            }
        }

        if (len_one_segments >= 1) {
            int startn = one_segments[len_one_segments - 1][0];
            int endn = one_segments[len_one_segments - 1][1];

            while (startn > 0 && stokes_I[startn] > stokes_I[startn - 1]) {
                EffSig[startn - 1] = true;
                startn--;
            }
            while (endn != (int)dataLen - 1 && stokes_I[endn] > stokes_I[endn + 1]) {
                EffSig[endn + 1] = true;
                endn++;
            }
        }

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

            std::vector<std::vector<float>> normalized_data = segment_data;
            for (int i = 0; i < segment_length; i++) {
                float stokes_I_val = normalized_data[0][i];
                if (stokes_I_val != 0.0f) {
                    for (int j = 1; j < 4; j++) {
                        normalized_data[j][i] /= stokes_I_val;
                    }
                } else {
                    for (int j = 1; j < 4; j++) {
                        normalized_data[j][i] = std::numeric_limits<float>::quiet_NaN();
                    }
                }
            }

            for (int ch = 0; ch < 5; ch++) {
                std::vector<double> valid_data;
                for (int i = 0; i < segment_length; i++) {
                    float val = normalized_data[ch][i];
                    if (std::isfinite(val)) {
                        valid_data.push_back(static_cast<double>(val));
                    }
                }

                int valid_count = valid_data.size();
                if (valid_count == 0) {
                    features[ch] = std::numeric_limits<float>::quiet_NaN();
                    features[ch + 5] = std::numeric_limits<float>::quiet_NaN();
                    features[ch + 10] = std::numeric_limits<float>::quiet_NaN();
                    features[ch + 15] = std::numeric_limits<float>::quiet_NaN();
                    continue;
                }

                double mean_val = 0.0;
                for (int i = 0; i < valid_count; i++) {
                    mean_val += valid_data[i];
                }
                mean_val /= valid_count;
                features[ch] = static_cast<float>(mean_val);

                std::vector<double> sorted_data = valid_data;
                std::sort(sorted_data.begin(), sorted_data.end());
                if (valid_count % 2 == 0) {
                    features[ch + 5] = static_cast<float>((sorted_data[valid_count / 2 - 1] + sorted_data[valid_count / 2]) / 2.0);
                }
                else {
                    features[ch + 5] = static_cast<float>(sorted_data[valid_count / 2]);
                }

                double max_val = *std::max_element(valid_data.begin(), valid_data.end());
                features[ch + 10] = static_cast<float>(max_val);

                double variance = 0.0;
                for (int i = 0; i < valid_count; i++) {
                    double diff = valid_data[i] - mean_val;
                    variance += diff * diff;
                }
                if (valid_count > 1) {
                    variance /= (valid_count - 1);
                } else {
                    variance = 0.0;
                }
                double std_val = std::sqrt(variance);
                features[ch + 15] = static_cast<float>(std_val);
            }

            parInfo.push_back(features);
        }

        return parInfo;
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
            return false;
        }

        std::streamsize size = file.tellg();
        file.seekg(0, std::ios::beg);

        if (size <= 0) {
            return false;
        }

        size_t numPoints = size / sizeof(uint16_t);
        data.resize(numPoints);
        file.read(reinterpret_cast<char*>(data.data()), size);

        return file.good();
    }
};

// 静态成员定义
const std::array<std::array<float, 4>, 4> ButterworthFix::PINV_M = { {
    {1.06313710415800,0.172321720531012,-1.04169954034527,-0.00269925519155252},
    {0.800983681993419,0.750845549814286,0.152517156467064,-0.140928983650618},
    {0.687561481866898,-0.166478697159463,0.620191022086993,0.109991480276014},
    {0.884953142578051,0.0863673297117593,-0.102836971456541,-0.848878547933411}
} };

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

int main(int argc, char* argv[]) {
    std::cout << "=== 批处理数据转换程序 ===" << std::endl;
    std::cout << "用法: " << argv[0] << " <母文件夹路径>" << std::endl;
    std::cout << std::endl;

    std::string mainFolder;

    if (argc > 1) {
        mainFolder = argv[1];
    } else {
        std::cout << "请输入母路径（包含所有Sun开头的文件夹）: ";
        std::getline(std::cin, mainFolder);
    }

    if (mainFolder.empty()) {
        std::cerr << "错误: 未指定路径" << std::endl;
        return 1;
    }

    std::cout << "\n开始处理..." << std::endl;

    try {
        auto start = std::chrono::high_resolution_clock::now();

        if (ButterworthFix::BatchProcessFolders(mainFolder, "data.csv")) {
            auto end = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::seconds>(end - start);
            std::cout << "\n总耗时: " << duration.count() << " 秒" << std::endl;
            return 0;
        } else {
            std::cerr << "\n处理失败" << std::endl;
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
