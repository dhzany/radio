#include "DataProcess.h"
#include <cstdint>
#include <bitset>
void printBinary(uint8_t value) {
	// 使用 std::bitset 将 uint8_t 转换为二进制字符串
	std::bitset<8> binary(value);
	std::cout << binary << std::endl; // 输出二进制形式
}

//1-数据解析
PulseData parsePulseData(const uint8_t* data, uint32_t length) {

	PulseData pulseData;
	// 第5个元素为幅度
	pulseData.amplitude = data[0];


	// 第6个和第7个元素为频率高字节和低字节
	uint8_t freqLow = data[1];
	uint8_t  freqHigh = data[2];
	uint16_t frequency = static_cast<int>(freqHigh) * 256 + static_cast<int>(freqLow);
	pulseData.frequency = frequency;

	// 第8到第11个元素为保留字节
	pulseData.reserved =
		(static_cast<uint32_t>(data[3]) << 24) |
		(static_cast<uint32_t>(data[4]) << 16) |
		(static_cast<uint32_t>(data[5]) << 8) |
		static_cast<uint32_t>(data[6]);

	// 第12到第15个元素为到达时间
	pulseData.arrivalTime =
		(static_cast<uint32_t>(data[7]) << 24) |
		(static_cast<uint32_t>(data[8]) << 16) |
		(static_cast<uint32_t>(data[9]) << 8) |
		static_cast<uint32_t>(data[10]);

	// 剩余的元素为信号脉冲数据(包含噪声)
	pulseData.pulses.assign(data + 11, data + length);

	return pulseData;
}
//2-均值
float mean(const std::vector<float>& v) {
	return std::accumulate(v.begin(), v.end(), 0.0) / v.size();
}

// 4-去除直流分量
void subtractMean(std::vector<float>& v) {
	float v_mean = mean(v);
	for (float& element : v) {
		element -= v_mean;
	}
}

// 计算信号的均方值
float calculateMeanSquare(const std::vector<float>& signal) {
	float sum = 0.0;
	for (float val : signal) {
		sum += val * val;
	}
	return sum / signal.size();
}

//4-脉冲提取
float* processSignal(const std::vector<int>& pulseValues, size_t frameSize, size_t inc, int& pulseLen) {
	// 提取噪声和信号
	std::vector<float> X(pulseValues.begin(), pulseValues.end());
	size_t middleIndex = pulseValues.size() / 2;
	std::vector<float> signal(pulseValues.begin() + middleIndex - 5, pulseValues.begin() + middleIndex + 5);
	std::vector<float> noise(pulseValues.begin(), pulseValues.begin() + 10);

	// 计算信号和噪声的均方值
	float signalPower = calculateMeanSquare(signal);
	float noisePower = calculateMeanSquare(noise);

	// 计算信噪比（SNR）
	float snrValue = 10 * std::log10(signalPower / noisePower);

	// 分帧
	std::vector<float> win = hamming(frameSize);
	auto frames = enframe_s(X, win, inc);
	size_t numFrames = (pulseValues.size() - frameSize) / inc + 1;



	std::vector<float> AZv(numFrames, 0.0);

	for (size_t j = 0; j < numFrames; ++j) {
		std::vector<float> frame = frames[j];
		subtractMean(frame);
		float energy = calculateMeanSquare(frame);
		AZv[j] = 10 * std::log10(energy / noisePower);
	}

	// 找到第一个大于snrValue的点
	auto itAbove = std::find_if(AZv.begin(), AZv.end(), [snrValue](float val) { return val > snrValue * 0.5; });
	if (itAbove != AZv.end()) {
		size_t firstAboveSNRIdx = std::distance(AZv.begin(), itAbove);

		// 从最后一个点开始，找到第一个大于snrValue的点
		auto itBelowReverse = std::find_if(AZv.rbegin(), AZv.rend(), [snrValue](float val) { return val > snrValue * 0.5; });
		size_t firstBelowSNRIdx = (itBelowReverse != AZv.rend()) ? std::distance(AZv.begin(), itBelowReverse.base()) - 1 : 0;

		int first = (firstAboveSNRIdx + 1) * inc;
		int last = (firstBelowSNRIdx + 2) * inc;

		pulseLen = last - first + 1;
		float* outputArray = new float[pulseLen];
		for (int i = first - 1; i < last; i++) {
			outputArray[i - first + 1] = pulseValues[i];
		}
		return outputArray;

	}
	else {
		std::cout << "No pulse detected." << std::endl;
		pulseLen = 0;
		return nullptr;
	}
}

//5-查找数组中的最小值和最大值
void findMinMax(const float* data, int len, float& minValue, float& maxValue) {
	// 检查输入有效性
	if (len <= 0 || data == nullptr) {
		std::cerr << "无效输入：数据为空或长度非正。" << std::endl;
		minValue = std::numeric_limits<float>::quiet_NaN(); // 使用 NaN 表示错误
		maxValue = std::numeric_limits<float>::quiet_NaN(); // 使用 NaN 表示错误
		return;
	}

	// 初始化最小值和最大值为数组中的第一个元素
	minValue = data[0];
	maxValue = data[0];

	// 遍历数组以查找最小值和最大值
	for (int i = 1; i < len; ++i) {
		if (data[i] < minValue) {
			minValue = data[i]; // 更新最小值
		}
		if (data[i] > maxValue) {
			maxValue = data[i]; // 更新最大值
		}
	}
}

//7-离散傅里叶变换
vector<complex<float>> dft(const vector<float>& x) {
	int N = x.size();
	vector<complex<float>> X(N);

	for (int k = 0; k < N; ++k) {
		X[k] = 0;
		for (int n = 0; n < N; ++n) {
			float theta = -2.0 * M_PI * k * n / N; // 角度
			X[k] += x[n] * complex<float>(cos(theta), sin(theta)); // DFT公式
		}
	}

	return X;
}

//8-生成海明窗
vector<float> hamming(int frameSize) {
	vector<float> win(frameSize);
	for (int i = 0; i < frameSize; ++i) {
		win[i] = 0.54 - 0.46 * cos(2 * M_PI * i / (frameSize - 1));

	}
	return win;
}
//9-复数相除函数
vector<complex<float>> complexDivide(const vector<complex<float>>& a, const vector<complex<float>>& b) {
	if (a.size() != b.size()) {
		throw invalid_argument("Vectors must be of the same size.");
	}

	vector<complex<float>> result(a.size());
	for (size_t i = 0; i < a.size(); ++i) {
		result[i] = a[i] / b[i]; // 逐元素除法
	}
	return result;
}

//10-复数相减函数
vector<complex<float>> subtractComplexVectors(const vector<complex<float>>& xFrame, const vector<complex<float>>& yFrame) {
	if (xFrame.size() != yFrame.size()) {
		throw invalid_argument("Vectors must be of the same length.");
	}

	vector<complex<float>> result(xFrame.size());
	for (size_t i = 0; i < xFrame.size(); ++i) {
		result[i] = xFrame[i] - yFrame[i]; // 逐元素相减
	}
	return result;
}

//11-分帧函数
std::vector<std::vector<std::complex<float>>> enframe_f(
	const std::vector<std::complex<float>>& x,
	const std::vector<float>& win,
	int inc) {

	int nx = x.size();
	int len = win.size() == 1 ? win[0] : win.size(); // Use the length of win if it's an array

	if (inc < 1) {
		inc = len; // Default increment to the length of the window if inc is not valid
	}

	int nf = (nx - len + inc) / inc; // Number of frames
	std::vector<std::vector<std::complex<float>>> f(nf, std::vector<std::complex<float>>(len));

	for (int i = 0; i < nf; ++i) {
		int start_index = i * inc;
		for (int j = 0; j < len; ++j) {
			f[i][j] = x[start_index + j];
		}
	}

	return f;
}
//12-时域分帧
std::vector<std::vector<float>> enframe_s(
	const std::vector<float>& x,
	const std::vector<float>& win,
	int inc) {

	int nx = x.size();
	int len = win.size() == 1 ? win[0] : win.size(); // Use the length of win if it's an array

	if (inc < 1) {
		inc = len; // Default increment to the length of the window if inc is not valid
	}

	int nf = (nx - len + inc) / inc; // Number of frames
	std::vector<std::vector<float>> f(nf, std::vector<float>(len));

	for (int i = 0; i < nf; ++i) {
		int start_index = i * inc;
		for (int j = 0; j < len; ++j) {
			f[i][j] = x[start_index + j];
		}
	}
	return f;
}

// 13-归一化函数
vector<float> normalize(const vector<float>& rff) {
	float min_val = *min_element(rff.begin(), rff.end());
	float max_val = *max_element(rff.begin(), rff.end());
	vector<float> normalized_rff(rff.size());

	for (size_t i = 0; i < rff.size(); ++i) {
		normalized_rff[i] = (rff[i] - min_val) / (max_val - min_val);
	}
	return normalized_rff;
}

//14-特征提取方法2
vector<float> RffExtration_2(const vector<int>& input) {
	if (input.size() < 192) {
		return { 0 }; // 如果信号长度小于192，返回0
	}

	// 1. 转换频域 (DFT)
	vector<float> z(input.begin(), input.end());
	vector<float> X(z.begin(), z.end());

	// 2. 特征长度
	int frameSize = 128;
	int inc = 64;
	vector<float> win = hamming(frameSize);
	auto frames = enframe_s(X, win, inc);

	// 4. 获取第一帧和最后一帧
	vector<complex<float>> xFrame = dft(frames[0]);
	vector<complex<float>> yFrame = dft(frames.back());


	// 5. 频域相除
	vector<complex<float>> V = complexDivide(xFrame, yFrame);

	// 6. 取对数
	vector<complex<float>> V_log(V.size());
	for (size_t i = 0; i < V.size(); ++i) {
		V_log[i] = log(V[i]);
	}

	// 7. 频域相减
	vector<complex<float>> C = subtractComplexVectors(xFrame, yFrame);


	// 8. 计算 rff
	vector<float> rff(C.size());
	for (size_t i = 0; i < C.size(); ++i) {
		if (abs(V_log[i]) == 0) {
			rff[i] = 0;
		}
		else {
			rff[i] = abs(C[i] / V_log[i]);
		}


	}

	// 9. 归一化
	return normalize(rff);
}
//15-特征提取方法3
vector<float> RffExtration_3(const vector<int>& input) {
	if (input.size() < 191) {
		return { 0 }; // 如果信号长度小于192，返回0
	}

	// 1. 转换频域 (DFT)
	vector<float> z(input.begin(), input.end());
	vector<complex<float>> X;
	X = dft(z);

	// 2. 特征长度
	int frameSize = 128;
	int inc = 64;
	vector<float> win = hamming(frameSize);
	auto frames = enframe_f(X, win, inc);

	// 4. 获取第一帧和最后一帧
	vector<complex<float>> xFrame = frames[0];
	vector<complex<float>> yFrame = frames.back();

	// 5. 频域相除
	vector<complex<float>> V = complexDivide(xFrame, yFrame);

	// 6. 取对数
	vector<complex<float>> V_log(V.size());
	for (size_t i = 0; i < V.size(); ++i) {
		V_log[i] = log(V[i]);
	}

	// 7. 频域相减
	vector<complex<float>> C = subtractComplexVectors(xFrame, yFrame);

	// 8. 计算 rff
	vector<float> rff(C.size());
	for (size_t i = 0; i < C.size(); ++i) {
		if (abs(V_log[i]) == 0) {
			rff[i] = 0;
		}
		else {
			rff[i] = abs(C[i] / V_log[i]);
		}
	}

	// 9. 归一化
	return normalize(rff);
}
//6-特征提取方法1
float* RffExtration_1(int& len, float* pulse) {

	//---------------------------------------数据扩展----------------------------------------

	float* data = nullptr;
	if (len < 256 && len > 192) {
		data = new float[256];
		for (int i = 0; i < 128; i++) {
			data[i] = pulse[i];

		}
		for (int i = 128; i < 256; i++) {
			data[i] = pulse[len - 256 + i];

		}
		len = 256;

	}
	else {
		data = pulse;
	}

	//--------------------------------------------------------------------------------------


	if (len % 2 != 0) {
		len = len - 1;
	}


	// 存储相除结果的向量
	float* rff = new float[len];
	int halfLen = len / 2;
	const float epsilon = 1e-5;
	// 首尾依次相除并存储结果
	for (int i = 0; i < halfLen; i++) {
		if (data[len - 1 - i] == 0)
			data[len - 1 - i] = epsilon;
		rff[i] = data[i] / data[len - 1 - i];
		//cout << pulse[i] << "-----" << pulse[len - 1 - i] << "-----" << rff[i] << endl;
	}

	float min_val = 0;
	float max_val = 0;
	findMinMax(rff, halfLen, min_val, max_val);
	//std::cout << "最小值: " << min_val << std::endl;
	//std::cout << "最大值: " << max_val << std::endl;

	// 防止除以零
	if (max_val == min_val) {
		cout << "最大值和最小值相等，无法进行归一化。" << endl;
		return 0;
	}

	// 归一化
	for (int i = 0; i < halfLen; i++) {
		rff[i] = (rff[i] - min_val) / (max_val - min_val);
		//cout << rff[i] << endl;
	}
	len = halfLen;
	return rff;
}
//14-特征提取方法2
float* RffExtration_2(int& len, float* pulse) {
	vector<int> pulses;
	pulses.assign(pulse, pulse + len);
	vector<float> rff = RffExtration_2(pulses);
	len = rff.size();
	float* rff_ = new float[len];
	for (int i = 0; i < len; i++) {
		rff_[i] = rff[i];

	}
	return rff_;
}
//15-特征提取方法3
float* RffExtration_3(int& len, float* pulse) {
	vector<int> pulses;
	pulses.assign(pulse, pulse + len);
	vector<float> rff = RffExtration_3(pulses);
	if (rff.size() == 1) {
		len = 0;
	}
	len = rff.size();
	float* rff_ = new float[len];
	for (int i = 0; i < len; i++) {
		rff_[i] = rff[i];

	}
	return rff_;
}

//16-特征提取方法0
float* RffExtration_0(float* rff, int& len) {
	// 找到最小值和最大值
	float min_val = rff[0];
	float max_val = rff[0];
	for (int i = 1; i < len; ++i) {
		if (rff[i] < min_val) min_val = rff[i];
		if (rff[i] > max_val) max_val = rff[i];
	}
	// 为归一化后的数组分配内存
	float* normalized_rff = new float[len];
	// 进行归一化
	for (int i = 0; i < len; ++i) {
		normalized_rff[i] = ((rff[i] - min_val) / (max_val - min_val)) * 2 - 1;
	}
	// 返回归一化后的数组
	return normalized_rff;
}
/*
// 离散傅里叶变换
vector<complex<float>> dft(const vector<complex<float>>& x) {
	int N = x.size();
	vector<complex<float>> X(N);

	for (int k = 0; k < N; ++k) {
		complex<float> sum(0.0f, 0.0f);
		for (int n = 0; n < N; ++n) {
			float angle = -2 * M_PI * k * n / N;
			sum += x[n] * complex<float>(cos(angle), sin(angle));
		}
		X[k] = sum;
	}
	return X;
}

// 逆离散傅里叶变换
vector<complex<float>> idft(const vector<complex<float>>& X) {
	int N = X.size();
	vector<complex<float>> x(N);

	for (int n = 0; n < N; ++n) {
		complex<float> sum(0.0f, 0.0f);
		for (int k = 0; k < N; ++k) {
			float angle = 2 * M_PI * k * n / N;
			sum += X[k] * complex<float>(cos(angle), sin(angle));
		}
		x[n] = sum / complex<float>(N, 0.0f);
	}
	return x;
}

// Hilbert变换虚部计算
vector<float> computeHilbert(const vector<float>& input) {
	int N = input.size();
	vector<complex<float>> x(N);
	// 转换为复数信号
	for (int i = 0; i < N; ++i) { x[i] = { input[i], 0.0f }; }
	// 执行DFT
	vector<complex<float>> X = dft(x);
	// 频域处理（生成解析信号）
	for (int k = 0; k < N; ++k) {
		if (k == 0) continue;  // 保持DC分量
		if (N % 2 == 0) {     // 偶数长度
			if (k == N / 2) continue;  // 保持Nyquist频率
			if (k > N / 2) X[k] = 0.0f;
			else if (k < N / 2) X[k] *= 2.0f;
		}
		else {              // 奇数长度
			if (k > (N - 1) / 2) X[k] = 0.0f;
			else X[k] *= 2.0f;
		}
	}
	// 执行逆DFT
	vector<complex<float>> analytic = idft(X);
	// 提取虚部
	vector<float> imag_part(N);
	for (int i = 0; i < N; ++i) { imag_part[i] = analytic[i].imag(); }
	return imag_part;
}

vector<float> toPolar(vector<float>& z) {
	// 归一化处理
	float max_abs = 0.0f;
	for (float val : z) {
		float abs_val = abs(val);
		if (abs_val > max_abs) max_abs = abs_val;
	}

	if (max_abs != 0.0f) {
		float scale = 80.0f / max_abs;
		for (float& val : z) val *= scale;
	}
	// 计算Hilbert变换虚部
	vector<float> imag_hilbert = computeHilbert(z);
	// 转换到极坐标
	vector<float> rho(z.size());
	for (size_t i = 0; i < z.size(); ++i) {
		float x = z[i];
		float y = imag_hilbert[i];
		//theta[i] = atan2(y, x);
		rho[i] = hypot(x, y);
	}
	// 归一化到[0,1]
	vector<float> rff = rho;
	auto minmax = minmax_element(rff.begin(), rff.end());
	float min_rff = *minmax.first;
	float max_rff = *minmax.second;
	if (max_rff != min_rff) {
		float range = max_rff - min_rff;
		for (float& val : rff) val = (val - min_rff) / range;
	}
	else { fill(rff.begin(), rff.end(), 0.0f); }
	return rff;
}
*/





// 位逆序置换函数
void bit_reverse_reorder(vector<complex<float>>& x) {
	int n = x.size();
	for (int i = 1, j = 0; i < n; ++i) {
		int bit = n >> 1;
		for (; j >= bit; bit >>= 1)
			j -= bit;
		j += bit;
		if (i < j)
			swap(x[i], x[j]);
	}
}
// 快速傅里叶变换
vector<complex<float>> fft(const vector<complex<float>>& input) {
	int N = input.size();

	// 检查是否为2的幂
	if ((N & (N - 1)) != 0)
		throw invalid_argument("Input size must be a power of two");

	vector<complex<float>> x = input;
	bit_reverse_reorder(x);

	for (int m = 1; m < N; m <<= 1) {
		float theta = -M_PI / m;
		complex<float> wm(cos(theta), sin(theta));

		for (int k = 0; k < N; k += (m << 1)) {
			complex<float> w(1, 0);
			for (int j = 0; j < m; ++j) {
				complex<float> t = w * x[k + j + m];
				complex<float> u = x[k + j];
				x[k + j] = u + t;
				x[k + j + m] = u - t;
				w *= wm;
			}
		}
	}
	return x;
}
// 逆FFT实现（修正版）
vector<complex<float>> ifft(const vector<complex<float>>& X) {
	int N = X.size();
	vector<complex<float>> temp(N);

	// 取共轭并执行正向FFT
	for (int i = 0; i < N; ++i)
		temp[i] = conj(X[i]);

	temp = fft(temp);

	// 再次取共轭并缩放
	float scale = 1.0f / N;
	for (auto& val : temp)
		val = conj(val) * scale;

	return temp;
}
vector<float> computeHilbert(const vector<float>& input) {
	// 自动补零到2的幂长度
	int N = input.size();
	int M,m = 1;
	while (m < N) m <<= 1;
	M = m;


	// 转换复数序列并补零
	vector<complex<float>> x(M);
	for (int i = 0; i < M; ++i)
		x[i] = (i < N) ? complex<float>(input[i], 0.0f) : 0.0f;

	// FFT变换
	vector<complex<float>> X = fft(x);

	// 频域处理（优化版）
	const int mid = M / 2;
	for (int k = 1; k < mid; ++k)  // 仅处理正频率部分
		X[k] *= 2.0f;
	for (int k = mid + 1; k < M; ++k)  // 清除负频率
		X[k] = 0.0f;

	// 逆FFT
	vector<complex<float>> analytic = ifft(X);

	// 提取虚部（仅原始长度部分）
	vector<float> imag_part(N);
	for (int i = 0; i < N; ++i)
		imag_part[i] = analytic[i].imag();

	return imag_part;
}
vector<float> toPolar(vector<float>& z) {
	// 归一化处理
	float max_abs = 0.0f;
	for (float val : z) {
		float abs_val = abs(val);
		if (abs_val > max_abs) max_abs = abs_val;
	}

	if (max_abs != 0.0f) {
		float scale = 80.0f / max_abs;
		for (float& val : z) val *= scale;
	}
	// 计算Hilbert变换虚部
	vector<float> imag_hilbert = computeHilbert(z);
	// 转换到极坐标
	vector<float> rho(z.size());
	for (size_t i = 0; i < z.size(); ++i) {
		float x = z[i];
		float y = imag_hilbert[i];
		//theta[i] = atan2(y, x);
		rho[i] = hypot(x, y);
	}
	// 归一化到[0,1]
	vector<float> rff = rho;
	auto minmax = minmax_element(rff.begin(), rff.end());
	float min_rff = *minmax.first;
	float max_rff = *minmax.second;
	if (max_rff != min_rff) {
		float range = max_rff - min_rff;
		for (float& val : rff) val = (val - min_rff) / range;
	}
	else { fill(rff.begin(), rff.end(), 0.0f); }
	return rff;
}










//扩充函数
vector<float> copy(vector<float>& z) {
	//int flag = 0;
	////长度小于 1200 进行扩充
	//if (z.size() < 1200) { flag = 1; }
	//if (flag == 1) {
	//	while (z.size() < 1200) { z.insert(z.end(), z.begin(), z.end()); }
	//	z.resize(1200);
	//}
	//else {  //长度大于 1200 进行裁剪
	//	z.resize(1200);
	//}
	//return z;
	const int target = 1200;
	if (z.size() < target) {
		const std::vector<float> original = z; // 保存原始数据的快照
		const size_t original_size = original.size();

		if (original_size == 0) {
			z.resize(target); // 处理原始数据为空的情况
			return z;
		}

		z.reserve(target); // 预分配足够空间避免重复扩容
		size_t current_size = z.size();

		// 直接按需复制原始数据块
		while (current_size < target) {
			const size_t to_copy = std::min(original_size, target - current_size);
			z.insert(z.end(), original.begin(), original.begin() + to_copy);
			current_size += to_copy;
		}
	}
	else {
		z.resize(target);
	}
	return z;
}

//特征提取函数
//数据提取方式：全数据
vector<float> rff_feature_1(const vector<float>& z, int len) {
	if (z.size() < 191) {
		return { 0 }; // 如果信号长度小于192，返回0
	}
	vector<float> z1;
	for (int i = 0; i < len && i < z.size(); ++i) { z1.push_back(z[i]); }
	z1 = copy(z1);
	vector<float> rff = toPolar(z1);
	return rff;
}
//数据提取方式：前沿+后沿
vector<float> rff_feature_2(const vector<float>& z, int len) {
	if (z.size() < 191) {
		return { 0 }; // 如果信号长度小于192，返回0
	}
	int frontier_len = 1200 / 2; // 前后沿取一半
	if (frontier_len <= 0 || frontier_len > z.size()) {
		return { 0 };
	}
	vector<float> z1;
	// 获取 z 的前 frontier_len 个元素
	for (int i = 0; i < frontier_len && i < z.size(); ++i) { z1.push_back(z[i]); }
	// 获取 z 的后 frontier_len 个元素
	for (int i = z.size() - frontier_len; i < z.size(); ++i) { if (i >= 0) { z1.push_back(z[i]); } }
	z1 = copy(z1);
	vector<float> rff = toPolar(z1);
	return rff;
}
//数据提取方式：前沿
vector<float> rff_feature_3(const vector<float>& z, int len) {
	if (z.size() < 191) {
		return { 0 }; // 如果信号长度小于192，返回0
	}
	vector<float> z1;
	// 获取 z 的前 frontier_len 个元素
	for (int i = 0; i < len && i < z.size(); ++i) { z1.push_back(z[i]); }
	vector<float> rff = toPolar(z1);
	return rff;
}

float* rff_feature_1(int& len, float* pulse) {
	vector<float> pulses;
	pulses.assign(pulse, pulse + len);
	vector<float> rff = rff_feature_1(pulses, len);
	len = rff.size();
	float* rff_ = new float[len];
	for (int i = 0; i < len; i++) { rff_[i] = rff[i]; }
	return rff_;
}float* rff_feature_2(int& len, float* pulse) {
	vector<float> pulses;
	pulses.assign(pulse, pulse + len);
	vector<float> rff = rff_feature_2(pulses, len);
	len = rff.size();
	float* rff_ = new float[len];
	for (int i = 0; i < len; i++) { rff_[i] = rff[i]; }
	return rff_;
}float* rff_feature_3(int& len, float* pulse) {
	vector<float> pulses;
	pulses.assign(pulse, pulse + len);
	vector<float> rff = rff_feature_3(pulses, len);
	len = rff.size();
	float* rff_ = new float[len];
	for (int i = 0; i < len; i++) { rff_[i] = rff[i]; }
	return rff_;
}
