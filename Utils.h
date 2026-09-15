#ifndef UTILS_H
#define UTILS_H
#include <fstream>
#include <iostream>
#include <algorithm>
#include <string>
#include "dirent.h"
#include <vector>
#include <cstring>  // 对应 memcpy
#include <cmath>    // 对应 sqrt

namespace utils {
	// 全连接层前向传播
	std::vector<float> fullyConnected(const std::vector<float>& input,
		const std::vector<std::vector<float>>& weights,
		const std::vector<float>& biases);
	std::vector<std::vector<std::vector<std::vector<float>>>> padInput(
		const std::vector<std::vector<std::vector<std::vector<float>>>>& input,
		int padding_height, int padding_width);

	std::vector<std::vector<std::vector<std::vector<float>>>> conv2D(
		const std::vector<std::vector<std::vector<std::vector<float>>>>& input,
		const std::vector<std::vector<std::vector<std::vector<float>>>>& filters,
		const std::vector<float>& biases, int padding_height, int padding_width);

	// 平均池化层前向传播
	std::vector<std::vector<std::vector<std::vector<float>>>> avgPool(
		const std::vector<std::vector<std::vector<std::vector<float>>>>& input,
		int pool_height, int pool_width);
	// 展平层 (将4D Tensor展平为2D Tensor)
	std::vector<float> flatten(const std::vector<std::vector<std::vector<std::vector<float>>>>& input);
	// 激活函数ReLU
	float relu(float x);

	// SoftMax
	int softmax(const std::vector<float>& output, float*prob = nullptr);

	//寻找对应模型
	std::vector<uint32_t> analysis_model_info1(const uint8_t* data, uint32_t length, uint32_t flag);
	uint32_t analysis_model_info(const uint8_t* data, uint32_t length, uint32_t flag);
	//更新模型参数
	uint32_t upgrade_layer_size(const uint8_t*data, uint32_t& model_current_position);


	// 加载权重和偏置的函数
	void loadWeightsOrBiases(const std::string& filename, std::vector<float>& params);
	void loadWeightsOrBiases(const std::vector<float>& filename, size_t& current_position, size_t num, std::vector<float>& params);
	void printDimensions(const std::vector<std::vector<std::vector<std::vector<float>>>>& vec);
}

#define MY_MAX(a,b) (((a) > (b)) ? (a) : (b))

#endif 
