#include <vector>
#include "utils.h"
#include "modelLayerSize.h"

std::vector<float> utils::fullyConnected(const std::vector<float>& input,
	const std::vector<std::vector<float>>& weights,
	const std::vector<float>& biases) {
	std::vector<float> output(biases.size());
	for (size_t i = 0; i < biases.size(); ++i) {
		output[i] = biases[i];
		for (size_t j = 0; j < input.size(); ++j) {
			output[i] += input[j] * weights[i][j];
		}
	}
	return output;
}
std::vector<std::vector<std::vector<std::vector<float>>>> utils::padInput(
	const std::vector<std::vector<std::vector<std::vector<float>>>>& input,
	int padding_height, int padding_width) {

	int batch_size = input.size();
	int input_channels = input[0].size();
	int input_height = input[0][0].size();
	int input_width = input[0][0][0].size();

	int padded_height = input_height + 2 * padding_height;
	int padded_width = input_width + 2 * padding_width;

	std::vector<std::vector<std::vector<std::vector<float>>>> padded_input(batch_size,
		std::vector<std::vector<std::vector<float>>>(input_channels,
			std::vector<std::vector<float>>(padded_height, std::vector<float>(padded_width, 0.0f))));

	for (int b = 0; b < batch_size; ++b) {
		for (int c = 0; c < input_channels; ++c) {
			for (int h = 0; h < input_height; ++h) {
				for (int w = 0; w < input_width; ++w) {
					padded_input[b][c][h + padding_height][w + padding_width] = input[b][c][h][w];
				}
			}
		}
	}

	return padded_input;
}

std::vector<std::vector<std::vector<std::vector<float>>>> utils::conv2D(
	const std::vector<std::vector<std::vector<std::vector<float>>>>& input,
	const std::vector<std::vector<std::vector<std::vector<float>>>>& filters,
	const std::vector<float>& biases, int padding_height, int padding_width) {

	// 先对输入进行padding
	auto padded_input = padInput(input, padding_height, padding_width);

	int batch_size = padded_input.size();
	int input_channels = padded_input[0].size();
	int padded_height = padded_input[0][0].size();
	int padded_width = padded_input[0][0][0].size();

	int output_channels = filters.size();
	int filter_height = filters[0][0].size();
	int filter_width = filters[0][0][0].size();

	int output_height = padded_height - filter_height + 1;
	int output_width = padded_width - filter_width + 1;

	std::vector<std::vector<std::vector<std::vector<float>>>> output(batch_size,
		std::vector<std::vector<std::vector<float>>>(output_channels,
			std::vector<std::vector<float>>(output_height, std::vector<float>(output_width, 0.0f))));

	// 卷积操作
	for (int b = 0; b < batch_size; ++b) {
		for (int oc = 0; oc < output_channels; ++oc) {
			for (int oh = 0; oh < output_height; ++oh) {
				for (int ow = 0; ow < output_width; ++ow) {
					float sum = 0.0f;
					for (int ic = 0; ic < input_channels; ++ic) {
						for (int kh = 0; kh < filter_height; ++kh) {
							for (int kw = 0; kw < filter_width; ++kw) {
								int ih = oh + kh;
								int iw = ow + kw;
								sum += padded_input[b][ic][ih][iw] * filters[oc][ic][kh][kw];
							}
						}
					}
					output[b][oc][oh][ow] = sum + biases[oc];
				}
			}
		}
	}

	return output;
}

// 平均池化层前向传播
std::vector<std::vector<std::vector<std::vector<float>>>> utils::avgPool(
	const std::vector<std::vector<std::vector<std::vector<float>>>>& input,
	int pool_height, int pool_width) {

	int batch_size = input.size();  // 批量大小
	int input_channels = input[0].size();  // 输入通道数
	int input_height = input[0][0].size();  // 输入高度
	int input_width = input[0][0][0].size();  // 输入宽度

	int output_height = input_height / pool_height;  // 输出高度
	int output_width = input_width / pool_width;  // 输出宽度

	// 初始化输出张量
	std::vector<std::vector<std::vector<std::vector<float>>>> output(batch_size,
		std::vector<std::vector<std::vector<float>>>(input_channels,
			std::vector<std::vector<float>>(output_height, std::vector<float>(output_width, 0.0f))));

	// 执行平均池化操作
	for (int b = 0; b < batch_size; ++b) {
		for (int c = 0; c < input_channels; ++c) {
			for (int oh = 0; oh < output_height; ++oh) {
				for (int ow = 0; ow < output_width; ++ow) {
					float sum = 0.0f;
					for (int kh = 0; kh < pool_height; ++kh) {
						for (int kw = 0; kw < pool_width; ++kw) {
							int ih = oh * pool_height + kh;  // 对应的输入高度索引
							int iw = ow * pool_width + kw;  // 对应的输入宽度索引
							sum += input[b][c][ih][iw];  // 累加池化窗口内的值
						}
					}
					output[b][c][oh][ow] = sum / (pool_height * pool_width);  // 计算平均值
				}
			}
		}
	}

	return output;
}

// 展平层 (将4D Tensor展平为2D Tensor)
std::vector<float> utils::flatten(const std::vector<std::vector<std::vector<std::vector<float>>>>& input) {
	std::vector<float> output;
	for (const auto& batch : input) {
		for (const auto& channel : batch) {
			for (const auto& row : channel) {
				output.insert(output.end(), row.begin(), row.end());
			}
		}
	}
	return output;
}

// 激活函数ReLU
float utils::relu(float x) {
	return MY_MAX(0.0, x);
}

// SoftMax
int utils::softmax(const std::vector<float>& output, float*prob) {
	int max_idx = -1;
	float max_value = -9999.0;
	for (int i = 0; i < output.size(); ++i) {
		if (output[i] > max_value) {
			max_value = output[i];
			max_idx = i;
		}
	}

	if (prob) {
		float sum = 0.F;
		for (const auto &score : output)
			sum += std::exp(score - max_value);
		*prob = std::exp(output[max_idx] - max_value) / sum;
	}
	return max_idx;
}

uint32_t utils::analysis_model_info(const uint8_t* data, uint32_t length, uint32_t flag) {
	// 找到对应模型标志所在的起始位置
	uint32_t position = 0;
	// 遍历内存中的数据
	while (position + sizeof(uint32_t) <= length) {
		uint32_t current_flag;
		std::memcpy(&current_flag, data + position, sizeof(current_flag));

		position += sizeof(uint32_t);  // 更新当前位置
		// 检查是否等于目标标志
		if (current_flag == flag) {
			//std::cout << "Found model start at memory position: " << position << std::endl;
			return position;  // 返回模型起始位置
		}
	}

	throw std::runtime_error("Target model flag not found in memory data");
}

std::vector<uint32_t> utils::analysis_model_info1(const uint8_t* data, uint32_t length, uint32_t flag) {
	std::vector<uint32_t> positions;
	uint32_t position = 0;

	// 遍历内存中的数据
	while (position + sizeof(uint32_t) <= length) {
		uint32_t current_flag;
		std::memcpy(&current_flag, data + position, sizeof(current_flag));

		// 检查是否等于目标标志
		if (current_flag == flag) {
			positions.push_back(position + 4);  // 保存匹配的起始位置
		}

		position += 1;  // 更新当前位置
	}

	if (positions.empty()) {
		throw std::runtime_error("Target model flag not found in memory data");
	}

	return positions;  // 返回包含所有匹配位置的向量
}


uint32_t utils::upgrade_layer_size(const uint8_t*data, uint32_t& model_current_position) {
	for (size_t i = 0; i < 4; ++i) {
		uint32_t weight_size = 0;
		unsigned short bias_size = 0;
		std::string conv_weight_name = "conv" + std::to_string(i) + "_weight";
		std::string conv_bias_name = "conv" + std::to_string(i) + "_bias";
		std::string bn_weight_name = "batchnorm" + std::to_string(i) + "_weight";
		std::string bn_bias_name = "batchnorm" + std::to_string(i) + "_bias";

		std::memcpy(&weight_size, data + model_current_position, sizeof(weight_size));
		layer_sizes.find(conv_weight_name)->second = weight_size;
		model_current_position += sizeof(weight_size);

		std::memcpy(&bias_size, data + model_current_position, sizeof(bias_size));
		layer_sizes.find(conv_bias_name)->second = bias_size;
		model_current_position += sizeof(bias_size);

		std::memcpy(&weight_size, data + model_current_position, sizeof(weight_size));
		layer_sizes.find(bn_weight_name)->second = weight_size;
		model_current_position += sizeof(weight_size);

		std::memcpy(&bias_size, data + model_current_position, sizeof(bias_size));
		layer_sizes.find(bn_bias_name)->second = bias_size;
		model_current_position += sizeof(bias_size);
	}
	//加载全连接层
	//fc1
	for (size_t i = 1; i < 3; ++i) {
		uint32_t weight_size = 0;
		unsigned short bias_size = 0;
		std::string fc_weight_name = "fc" + std::to_string(i) + "_weight";
		std::string fc_bias_name = "fc" + std::to_string(i) + "_bias";
		std::memcpy(&weight_size, data + model_current_position, sizeof(weight_size));
		layer_sizes.find(fc_weight_name)->second = weight_size;
		model_current_position += sizeof(weight_size);
		std::memcpy(&bias_size, data + model_current_position, sizeof(bias_size));
		layer_sizes.find(fc_bias_name)->second = bias_size;
		model_current_position += sizeof(bias_size);
	}
	// 加载batchnorm的mean和var
	for (size_t i = 0; i < 4; ++i) {
		unsigned short bias_size = 0;
		std::string bn_mean_name = "batchnorm" + std::to_string(i) + "_mean";
		std::string bn_var_name = "batchnorm" + std::to_string(i) + "_var";
		std::memcpy(&bias_size, data + model_current_position, sizeof(bias_size));
		layer_sizes.find(bn_mean_name)->second = bias_size;
		model_current_position += sizeof(bias_size);
		std::memcpy(&bias_size, data + model_current_position, sizeof(bias_size));
		layer_sizes.find(bn_var_name)->second = bias_size;
		model_current_position += sizeof(bias_size);
	}
	uint32_t ModelSize = 0;
	for (const auto& pair : layer_sizes) {
		//printf("Layer:%s, Size:%s\n",pair.first,pair.second);
		//std::cout << "Layer: " << pair.first << ", Size: " << pair.second << std::endl;
		ModelSize += pair.second;
	}
	return ModelSize;
}



// 加载权重和偏置的函数
void utils::loadWeightsOrBiases(const std::string& filename, std::vector<float>& params) {
	std::ifstream file(filename);
	if (!file.is_open()) {
		std::cerr << "Error opening file: " << filename << std::endl;
		return;
	}

	float value;
	while (file >> value) {
		params.push_back(value);
	}
	file.close();
}
void utils::loadWeightsOrBiases(const std::vector<float>& all_params, size_t& current_position, size_t num, std::vector<float>& params) {
	// 检查是否还有足够的元素
	if (current_position + num > all_params.size()) {
		std::cerr << "Error: Not enough elements in all_params to extract " << std::endl;
	}
	params.resize(num);
	std::copy(all_params.begin() + current_position,
		all_params.begin() + current_position + num,
		params.begin());
	current_position += num;
}
void utils::printDimensions(const std::vector<std::vector<std::vector<std::vector<float>>>>& vec) {
	std::cout << "Dimensions: ";

	std::cout << vec.size() << " x ";  // 第一维度
	if (!vec.empty()) {
		std::cout << vec[0].size() << " x ";  // 第二维度
		if (!vec[0].empty()) {
			std::cout << vec[0][0].size() << " x ";  // 第三维度
			if (!vec[0][0].empty()) {
				std::cout << vec[0][0][0].size();  // 第四维度
			}
		}
	}

	std::cout << std::endl;
}
