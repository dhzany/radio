#include "Model.h"
#include "Utils.h"
#include "ModelLayerSize.h"

using namespace utils;

// 模型初始化
CNNModel::CNNModel(const std::vector<std::pair<int, int>>& conv_archs, int num_classes, int fc1_in_channel, int fc1_out_channel, int input_channels)
	: conv_arch(conv_archs), input_channels(input_channels) {

	// 初始化卷积层参数
	initConvLayers();

	// 初始化全连接层参数
	fc1_weights = std::vector<std::vector<float>>(fc1_out_channel, std::vector<float>(fc1_in_channel));
	fc1_biases = std::vector<float>(fc1_out_channel);
	fc2_weights = std::vector<std::vector<float>>(num_classes, std::vector<float>(fc1_out_channel));
	fc2_biases = std::vector<float>(num_classes);

	// 随机初始化全连接层权重
	initFullyConnectedLayers();
}
// 前向传播
std::vector<float> CNNModel::forward(const std::vector<std::vector<std::vector<std::vector<float>>>>& input) {
	auto x = convForward(input);
	x = avgPool(x, 1, 16);
	auto flat_x = flatten(x);
	auto fc1_output = fullyConnected(flat_x, fc1_weights, fc1_biases);
	auto relu_output = reluLayer(fc1_output);
	auto fc2_output = fullyConnected(relu_output, fc2_weights, fc2_biases);
	return fc2_output;
}
// 加载参数
void CNNModel::load_params(const uint8_t* data, uint32_t length) {
	// 从内存中读取参数到model_params
	std::vector<float> model_params;
	size_t num_elements = length / sizeof(float);
	model_params.resize(num_elements);
	std::memcpy(model_params.data(), data, length);

	size_t current_position = 0;
	// 加载卷积层和batchnorm2d
	for (size_t i = 0; i < conv_filters.size(); ++i) {
		std::vector<float> conv_weight;
		std::vector<float> conv_bias;
		std::vector<float> bn_weight;
		std::vector<float> bn_bias;
		//模型参数名称
			// convlayer
		std::string conv_weight_name = "conv" + std::to_string(i) + "_weight";
		std::string conv_bias_name = "conv" + std::to_string(i) + "_bias";
		//bn layer
		std::string bn_weight_name = "batchnorm" + std::to_string(i) + "_weight";
		std::string bn_bias_name = "batchnorm" + std::to_string(i) + "_bias";

		//获取权重长度
		size_t conv_weight_num = layer_sizes.find(conv_weight_name)->second;
		size_t conv_bias_num = layer_sizes.find(conv_bias_name)->second;
		size_t bn_weight_num = layer_sizes.find(bn_weight_name)->second;
		size_t bn_bias_num = layer_sizes.find(bn_bias_name)->second;
		//读取权重和偏置
			//load convlayer
		loadWeightsOrBiases(model_params, current_position, conv_weight_num, conv_weight);
		loadWeightsOrBiases(model_params, current_position, conv_bias_num, conv_bias);
		//load bnlayer
		loadWeightsOrBiases(model_params, current_position, bn_weight_num, bn_weight);
		loadWeightsOrBiases(model_params, current_position, bn_bias_num, bn_bias);
		//加载权重和偏置
			//load convlayer
		setConvLayerWeights(conv_filters[i], conv_weight);
		setConvLayerBiases(conv_biases[i], conv_bias);
		//load bnlayer
		setBNLayerWeights(bn_gammas[i], bn_weight);
		setBNLayerBiases(bn_betas[i], bn_bias);
	}
	//加载全连接层
	//fc1
	for (size_t i = 1; i < 3; ++i) {
		std::vector<float> fc_weight;
		std::vector<float> fc_bias;
		//模型参数位置
		std::string fc_weight_name = "fc" + std::to_string(i) + "_weight";
		std::string fc_bias_name = "fc" + std::to_string(i) + "_bias";

		size_t fc_weight_num = layer_sizes.find(fc_weight_name)->second;
		size_t fc_bias_num = layer_sizes.find(fc_bias_name)->second;

		//读取权重和偏置
		loadWeightsOrBiases(model_params, current_position, fc_weight_num, fc_weight);
		loadWeightsOrBiases(model_params, current_position, fc_bias_num, fc_bias);
		//加载全连接层参数
		if (i == 1) {
			setFullyConnectedLayerWeights(fc1_weights, fc_weight);
			setFullyConnectedLayerBiases(fc1_biases, fc_bias);
		}
		else {
			setFullyConnectedLayerWeights(fc2_weights, fc_weight);
			setFullyConnectedLayerBiases(fc2_biases, fc_bias);
		}
	}
	// 加载batchnorm的mean和var
	for (size_t i = 0; i < bn_means.size(); ++i) {
		std::vector<float> bn_mean;
		std::vector<float> bn_var;
		std::string bn_mean_name = "batchnorm" + std::to_string(i) + "_mean";
		std::string bn_var_name = "batchnorm" + std::to_string(i) + "_var";
		size_t bn_mean_num = layer_sizes.find(bn_mean_name)->second;
		size_t bn_var_num = layer_sizes.find(bn_var_name)->second;
		loadWeightsOrBiases(model_params, current_position, bn_mean_num, bn_mean);
		loadWeightsOrBiases(model_params, current_position, bn_var_num, bn_var);
		setBNLayerMeans(bn_means[i], bn_mean);
		setBNLayerVars(bn_vars[i], bn_var);
	}
}
// 初始化卷积层
void CNNModel::initConvLayers() {
	for (const auto& conv : conv_arch) {
		int num_convs = conv.first;
		int out_channels = conv.second;
		for (int i = 0; i < num_convs; ++i) {  // 创建num_convs个卷积层
			std::vector<std::vector<std::vector<std::vector<float>>>> filter_group;
			for (int oc = 0; oc < out_channels; ++oc) {
				std::vector<std::vector<std::vector<float>>> filter;
				for (int ic = 0; ic < input_channels; ++ic) {
					filter.push_back(std::vector<std::vector<float>>(1, std::vector<float>(3)));
				}
				filter_group.push_back(filter);
			}
			conv_filters.push_back(filter_group);
			conv_biases.push_back(std::vector<float>(out_channels, 0.0f));
			//创建BatchNorm的weight和bias
			bn_gammas.push_back(std::vector<float>(out_channels, 0.0f));
			bn_betas.push_back(std::vector<float>(out_channels, 0.0f));
			bn_means.push_back(std::vector<float>(out_channels, 0.0f));
			bn_vars.push_back(std::vector<float>(out_channels, 0.0f));

			input_channels = out_channels;
		}
	}
}
// 初始化全连接层
void CNNModel::initFullyConnectedLayers() {
	for (auto& row : fc1_weights) {
		for (auto& weight : row) {
			weight = static_cast<float>(rand()) / RAND_MAX;
		}
	}
	for (auto& bias : fc1_biases) {
		bias = static_cast<float>(rand()) / RAND_MAX;
	}
	for (auto& row : fc2_weights) {
		for (auto& weight : row) {
			weight = static_cast<float>(rand()) / RAND_MAX;
		}
	}
	for (auto& bias : fc2_biases) {
		bias = static_cast<float>(rand()) / RAND_MAX;
	}
}

// 设置卷积层权重
void CNNModel::setConvLayerWeights(std::vector<std::vector<std::vector<std::vector<float>>>>& filters, const std::vector<float>& weights) {
	int index = 0;
	for (int oc = 0; oc < filters.size(); ++oc) {
		for (int ic = 0; ic < filters[oc].size(); ++ic) {
			for (int h = 0; h < filters[oc][ic].size(); ++h) {
				for (int w = 0; w < filters[oc][ic][h].size(); ++w) {
					filters[oc][ic][h][w] = weights[index++];
				}
			}
		}
	}
}

// 设置卷积层偏置
void CNNModel::setConvLayerBiases(std::vector<float>& biases, const std::vector<float>& loaded_biases) {
	biases = loaded_biases;
}

// 设置BN层权重
void CNNModel::setBNLayerWeights(std::vector<float>& weights, const std::vector<float>& loaded_weights) {
	weights = loaded_weights;
}

// 设置BN层偏置
void CNNModel::setBNLayerBiases(std::vector<float>& biases, const std::vector<float>& loaded_biases) {
	biases = loaded_biases;
}

// 设置BN层偏置
void CNNModel::setBNLayerMeans(std::vector<float>& means, const std::vector<float>& loaded_means) {
	means = loaded_means;
}

// 设置BN层偏置
void CNNModel::setBNLayerVars(std::vector<float>& vars, const std::vector<float>& loaded_vars) {
	vars = loaded_vars;
}

// 设置全连接层权重
void CNNModel::setFullyConnectedLayerWeights(std::vector<std::vector<float>>& weights, const std::vector<float>& loaded_weights) {
	int index = 0;
	for (int i = 0; i < weights.size(); ++i) {
		for (int j = 0; j < weights[i].size(); ++j) {
			weights[i][j] = loaded_weights[index++];
		}
	}
}

// 设置全连接层偏置
void CNNModel::setFullyConnectedLayerBiases(std::vector<float>& biases, const std::vector<float>& loaded_biases) {
	biases = loaded_biases;
}
// 卷积层前向
std::vector<std::vector<std::vector<std::vector<float>>>> CNNModel::convForward(
	const std::vector<std::vector<std::vector<std::vector<float>>>>& input) {

	auto x = input;
	for (size_t i = 0; i < conv_filters.size(); ++i) {
		x = conv2D(x, conv_filters[i], conv_biases[i], 0, 1);
		// Batch Normalization 操作
		x = batchNorm2d(x, bn_gammas[i], bn_betas[i], bn_means[i], bn_vars[i]);
		// ReLU 激活函数
		x = reluLayer(x);
		if (i != 0) {
			x = maxPool(x, 1, 2); // 池化
		}
	}
	return x;
}
// 批归一化函数前向
std::vector<std::vector<std::vector<std::vector<float>>>> CNNModel::batchNorm2d(
	const std::vector<std::vector<std::vector<std::vector<float>>>>& input,
	const std::vector<float>& gamma,  // 对应 weight
	const std::vector<float>& beta,
	const std::vector<float>& mean,
	const std::vector<float>& variance) { // 对应 bias

	int batch_size = input.size();
	int channels = input[0].size();
	int height = input[0][0].size();
	int width = input[0][0][0].size();

	// 初始化输出张量
	std::vector<std::vector<std::vector<std::vector<float>>>> output(batch_size,
		std::vector<std::vector<std::vector<float>>>(channels,
			std::vector<std::vector<float>>(height, std::vector<float>(width, 0.0f))));

	// 执行批归一化操作
	for (int c = 0; c < channels; ++c) {
		for (int b = 0; b < batch_size; ++b) {
			for (int h = 0; h < height; ++h) {
				for (int w = 0; w < width; ++w) {
					output[b][c][h][w] = gamma[c] * ((input[b][c][h][w] - mean[c]) / std::sqrt(variance[c] + 1e-5)) + beta[c];
				}
			}
		}
	}

	return output;
}
// 最大池化层前向传播
std::vector<std::vector<std::vector<std::vector<float>>>> CNNModel::maxPool(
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

	// 执行最大池化操作
	for (int b = 0; b < batch_size; ++b) {
		for (int c = 0; c < input_channels; ++c) {
			for (int oh = 0; oh < output_height; ++oh) {
				for (int ow = 0; ow < output_width; ++ow) {
					float max_value = -std::numeric_limits<float>::infinity();
					for (int kh = 0; kh < pool_height; ++kh) {
						for (int kw = 0; kw < pool_width; ++kw) {
							int ih = oh * pool_height + kh;  // 对应的输入高度索引
							int iw = ow * pool_width + kw;  // 对应的输入宽度索引
							max_value = MY_MAX(max_value, input[b][c][ih][iw]);  // 取池化窗口内的最大值
						}
					}
					output[b][c][oh][ow] = max_value;
				}
			}
		}
	}

	return output;
}
// 1d Relu 前向
std::vector<float> CNNModel::reluLayer(const std::vector<float>& input) {
	std::vector<float> output(input.size());
	for (size_t i = 0; i < input.size(); ++i) {
		output[i] = relu(input[i]);
	}
	return output;
}
//4d Relu 前向
std::vector<std::vector<std::vector<std::vector<float>>>> CNNModel::reluLayer(
	const std::vector<std::vector<std::vector<std::vector<float>>>>& input) {

	std::vector<std::vector<std::vector<std::vector<float>>>> output = input;
	for (int b = 0; b < input.size(); ++b) {
		for (int c = 0; c < input[0].size(); ++c) {
			for (int h = 0; h < input[0][0].size(); ++h) {
				for (int w = 0; w < input[0][0][0].size(); ++w) {
					output[b][c][h][w] = relu(input[b][c][h][w]);
				}
			}
		}
	}
	return output;
}