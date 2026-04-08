#ifndef DATAPROCESS_H
#define DTATPROCESS_H
#include <iostream>
#include <fstream>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <complex>
#include <numeric>
#include <cmath>
#include <tuple>
#include <limits>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

using namespace std;

// 定义脉冲及参数结构体
struct PulseData {
	uint8_t amplitude;        // 幅度
	uint16_t frequency;       // 频率
	uint32_t reserved;        // 保留字节（第8到第11个元素）
	uint32_t arrivalTime;     // 到达时间（第12到第15个元素）
	vector<int> pulses;    // 信号脉冲数据
};

//解析二进制数据到PulseData结构体
PulseData parsePulseData(const uint8_t* data, uint32_t length);
//计算平均方差
float calculateMeanSquare(const std::vector<float>& signal);
//脉冲提取
float* processSignal(const std::vector<int>& pulseValues, size_t frameSize, size_t inc, int& pulseLen);
//特征提取
float* RffExtration_1(int& len, float* pulse);
//离散傅里叶变换
vector<complex<float>> dft(const vector<float>& x);
// 生成海明窗
vector<float> hamming(int frameSize);
// 复数相除函数
vector<complex<float>> complexDivide(const vector<complex<float>>& a, const vector<complex<float>>& b);
// 复数相减函数
vector<complex<float>> subtractComplexVectors(const vector<complex<float>>& xFrame, const vector<complex<float>>& yFrame);
// 频域分帧函数
std::vector<std::vector<std::complex<float>>> enframe_f(
	const std::vector<std::complex<float>>& x,
	const std::vector<float>& win,
	int inc);
// 时域分帧函数
std::vector<std::vector<float>> enframe_s(
	const std::vector<float>& x,
	const std::vector<float>& win,
	int inc);
// 归一化函数
vector<float> normalize(const vector<float>& rff);
// 归一化函数
float* RffExtration_0(float* rff, int& len);
// RFF提取函数
vector<float> RffExtration_2(const vector<int>& input);
vector<float> RffExtration_3(const vector<int>& input);
float* RffExtration_2(int& len, float* pulse);
float* RffExtration_3(int& len, float* pulse);
//均值函数
float mean(const std::vector<float>& v);
// 海明窗分帧函数
vector<float> hammingWindow(size_t frameSize);

/*
//希尔伯特
vector<complex<float>> dft(const vector<complex<float>>& x);
vector<complex<float>> idft(const vector<complex<float>>& X);
vector<float> computeHilbert(const vector<float>& input);

//极坐标转换
vector<float> toPolar(vector<float>& z);
*/





void bit_reverse_reorder(vector<complex<float>>& x);
vector<complex<float>> fft(const vector<complex<float>>& input);
vector<complex<float>> ifft(const vector<complex<float>>& X);
vector<float> computeHilbert(const vector<float>& input);
vector<float> toPolar(vector<float>& z);



//扩充函数
vector<float> copy(vector<float>& z);

//特征提取函数
vector<float> rff_feature_1(const vector<float>& z, int len);
vector<float> rff_feature_2(const vector<float>& z, int len);
vector<float> rff_feature_3(const vector<float>& z, int len);
float* rff_feature_1(int& len, float* pulse);
float* rff_feature_2(int& len, float* pulse);
float* rff_feature_3(int& len, float* pulse);

#endif
