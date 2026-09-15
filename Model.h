#ifndef MODEL_H
#define MODEL_H
#include <vector>
#include <sstream>
#include <cstdint>
#include <limits>

class CNNModel {
public:
	CNNModel(const std::vector<std::pair<int, int>>& conv_archs, int num_classes, int fc1_in_channel, int fc1_out_channel, int input_channels = 1);
	std::vector<float> forward(const std::vector<std::vector<std::vector<std::vector<float>>>>& input);
	void load_params(const uint8_t* data, uint32_t length);
private:
	void initConvLayers();

	void initFullyConnectedLayers();

	// 设置卷积层权重
	void setConvLayerWeights(std::vector<std::vector<std::vector<std::vector<float>>>>& filters, const std::vector<float>& weights);
	// 设置卷积层偏置
	void setConvLayerBiases(std::vector<float>& biases, const std::vector<float>& loaded_biases);
	// 设置BN层权重
	void setBNLayerWeights(std::vector<float>& weights, const std::vector<float>& loaded_weights);
	// 设置BN层偏置
	void setBNLayerBiases(std::vector<float>& biases, const std::vector<float>& loaded_biases);
	// 设置BN层偏置
	void setBNLayerMeans(std::vector<float>& means, const std::vector<float>& loaded_means);
	// 设置BN层偏置
	void setBNLayerVars(std::vector<float>& vars, const std::vector<float>& loaded_vars);
	// 设置全连接层权重
	void setFullyConnectedLayerWeights(std::vector<std::vector<float>>& weights, const std::vector<float>& loaded_weights);
	// 设置全连接层偏置
	void setFullyConnectedLayerBiases(std::vector<float>& biases, const std::vector<float>& loaded_biases);
	// 卷积层前向
	std::vector<std::vector<std::vector<std::vector<float>>>> convForward(
		const std::vector<std::vector<std::vector<std::vector<float>>>>& input);
	// 批归一化函数前向
	std::vector<std::vector<std::vector<std::vector<float>>>> batchNorm2d(
		const std::vector<std::vector<std::vector<std::vector<float>>>>& input,
		const std::vector<float>& gamma,  // 对应 weight
		const std::vector<float>& beta,
		const std::vector<float>& mean,
		const std::vector<float>& variance);
	// 最大池化层前向传播
	std::vector<std::vector<std::vector<std::vector<float>>>> maxPool(
		const std::vector<std::vector<std::vector<std::vector<float>>>>& input,
		int pool_height, int pool_width);
	// 1d relu
	std::vector<float> reluLayer(const std::vector<float>& input);
	// 4d relu
	std::vector<std::vector<std::vector<std::vector<float>>>> reluLayer(
		const std::vector<std::vector<std::vector<std::vector<float>>>>& input);

	// 卷积层参数
	std::vector<std::pair<int, int>> conv_arch;
	int input_channels;
	std::vector<std::vector<std::vector<std::vector<std::vector<float>>>>> conv_filters;
	std::vector<std::vector<float>> conv_biases;

	//卷积层的BatchNorm参数
	std::vector<std::vector<float>> bn_gammas;
	std::vector<std::vector<float>> bn_betas;
	std::vector<std::vector<float>> bn_means;
	std::vector<std::vector<float>> bn_vars;

	// 全连接层参数
	std::vector<std::vector<float>> fc1_weights;
	std::vector<float> fc1_biases;
	std::vector<std::vector<float>> fc2_weights;
	std::vector<float> fc2_biases;

};
#endif 