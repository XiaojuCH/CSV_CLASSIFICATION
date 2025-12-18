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

#define NOMINMAX
#include <windows.h>

#ifdef _WIN32
    #define EXPORT __declspec(dllexport)
#else
    #define EXPORT
#endif

static std::wstring g_lastError;

static std::string WStringToString(const std::wstring& wstr) {
    if (wstr.empty()) return std::string();
    int size_needed = WideCharToMultiByte(CP_ACP, 0, wstr.c_str(), (int)wstr.length(), NULL, 0, NULL, NULL);
    std::string str(size_needed, 0);
    WideCharToMultiByte(CP_ACP, 0, wstr.c_str(), (int)wstr.length(), &str[0], size_needed, NULL, NULL);
    return str;
}

static std::wstring StringToWString(const std::string& str) {
    if (str.empty()) return std::wstring();
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.length(), NULL, 0);
    std::wstring wstr(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.length(), &wstr[0], size_needed);
    return wstr;
}

class ButterworthFix {
public:
    static bool GenerateDataCSV(const std::wstring& input_dir, const std::wstring& output_file) {
        try {
            std::string input_dir_str = WStringToString(input_dir);
            std::string output_file_str = WStringToString(output_file);
            return ProcessDataAndGenerateCSV(input_dir_str, output_file_str);
        } catch (const std::exception& e) {
            g_lastError = StringToWString(std::string("Exception: ") + e.what());
            return false;
        }
    }

private:
    static const std::array<std::array<float, 4>, 4> PINV_M;
    static const std::vector<double> b_coeff;
    static const std::vector<double> a_coeff;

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

    static bool ProcessDataAndGenerateCSV(const std::string& input_dir, const std::string& output_file) {
        std::vector<std::vector<uint16_t>> originalChannels(5);
        std::vector<std::string> filenames = {
            input_dir + "\\ch1.bin", input_dir + "\\ch2.bin", input_dir + "\\ch3.bin", input_dir + "\\ch4.bin", input_dir + "\\ch5.bin"
        };

        for (size_t i = 0; i < filenames.size(); ++i) {
            if (!ReadBinaryFile(filenames[i], originalChannels[i])) {
                g_lastError = StringToWString("Failed to read file: " + filenames[i]);
                return false;
            }
        }

        size_t dataSize = originalChannels[0].size();

        std::vector<std::vector<float>> filteredChannels(5);
        for (int i = 0; i < 5; ++i) {
            std::vector<float> floatChannel(originalChannels[i].begin(), originalChannels[i].end());
            filteredChannels[i] = OptimizedMedfilt1_5(floatChannel);
        }

        std::vector<std::vector<float>> stokesResults = CalculateStokes(filteredChannels);
        std::vector<float> stokesI = stokesResults[0];

        std::vector<double> stokesI_double(stokesI.begin(), stokesI.end());
        std::vector<double> stokes_fI_double = ExactButterworthFilter(stokesI_double);
        std::vector<float> stokes_fI(stokes_fI_double.begin(), stokes_fI_double.end());

        std::vector<uint16_t> ch5_filtered(filteredChannels[4].size());
        for (size_t i = 0; i < filteredChannels[4].size(); i++) {
            ch5_filtered[i] = static_cast<uint16_t>(filteredChannels[4][i]);
        }

        return GenerateFinalDataCSV(stokes_fI, stokesResults, ch5_filtered, dataSize, output_file);
    }

    static bool GenerateFinalDataCSV(const std::vector<float>& stokes_fI,
        const std::vector<std::vector<float>>& stokes,
        const std::vector<uint16_t>& ch5,
        size_t dataLen,
        const std::string& filename) {

        std::vector<bool> effSig_unprocessed(dataLen, false);
        for (size_t i = 0; i < dataLen; i++) {
            effSig_unprocessed[i] = (stokes_fI[i] > 400.0f);
        }

        std::vector<bool> effSig = FillShortZeros(effSig_unprocessed, 9);

        std::vector<std::vector<float>> parInfo = SingleParticleSignal(effSig, stokes_fI, dataLen, stokes, ch5);

        std::ofstream file(filename);
        if (!file.is_open()) {
            g_lastError = StringToWString("Failed to create file: " + filename);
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

        if (!file) {
            return false;
        }

        return true;
    }
};

const std::array<std::array<float, 4>, 4> ButterworthFix::PINV_M = { {
    {-0.0123f, -0.0970f, 0.2968f, 0.7872f},
    {-0.0166f, 1.0369f, -0.0981f, -0.8603f},
    {0.1645f, 0.6584f, -1.6150f, 0.6067f},
    {0.6838f, 0.4325f, -0.1570f, -0.4981f}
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

extern "C" {
    EXPORT int TransformData(const wchar_t* input_dir, const wchar_t* output_file) {
        if (input_dir == nullptr || output_file == nullptr) {
            g_lastError = L"Invalid parameters: input_dir or output_file is null";
            return 1;
        }

        std::wstring input_dir_wstr(input_dir);
        std::wstring output_file_wstr(output_file);

        bool success = ButterworthFix::GenerateDataCSV(input_dir_wstr, output_file_wstr);

        if (success) {
            g_lastError.clear();
            return 0;
        } else {
            if (g_lastError.empty()) {
                g_lastError = L"Unknown error occurred during data transformation";
            }
            return 2;
        }
    }

    EXPORT int GetLastErrorMessage(wchar_t* buffer, int buffer_size) {
        if (buffer == nullptr || buffer_size <= 0) {
            return -1;
        }

        size_t len = g_lastError.length();
        if (len >= static_cast<size_t>(buffer_size)) {
            len = buffer_size - 1;
        }

        wcsncpy_s(buffer, buffer_size, g_lastError.c_str(), len);
        buffer[len] = L'\0';

        return 0;
    }

    EXPORT void Cleanup() {
        g_lastError.clear();
    }
}
