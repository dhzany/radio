#include "SEI.h"
#include "AppConfig.h"



//补码处理
void adjustPulses(PulseData& pulseData) {
	for (auto& value : pulseData.pulses) {
		if (value > 128) {
			value -= 256;
		}
	}
	// 去除零值
	pulseData.pulses.erase(
		std::remove(pulseData.pulses.begin(), pulseData.pulses.end(), 0),
		pulseData.pulses.end()
	);
}

//主函数
void RadarSignalSEI(uint32_t sampRate, uint8_t* ifData, uint32_t dataLen, uint8_t* modeLib, uint32_t modelLibLen, uint16_t signalNo, uint16_t pulseSeqNum, uint16_t* pulseMop, char* idName, uint16_t* pulseCon, uint16_t* sigCon) {

	//std::cout << "------------------------------start------------------------------" << std::endl;


	float* pulse;
	int pulseLen = 0;
	int rffLen;
	float Confidence;
	int Prediction;
	uint32_t ModelSize = 0;
	uint16_t pulseType = 0;
	pulseType = (uint16_t)*pulseMop;
	memset(idName, 0, 20);
	int data_selection_mode = 1;

	//------------------------------------------------------加载数据------------------------------------------------------
	//加载数据
	PulseData  pulsedata = parsePulseData(ifData, dataLen);
	adjustPulses(pulsedata);
	//去除噪声
	pulse = processSignal(pulsedata.pulses, 12, 6, pulseLen);
	/*cout << "pulse:" << endl;
	for (int i = 0; i < pulseLen; i++)
	{
		cout << pulse[i] << endl;
	}*/
	//异常报错
	if (pulseLen == 0) {
		uint16_t FaultCode = 101;
		pulseCon = &FaultCode;
		return;
	}
	if (pulseLen < 192) {
		uint16_t FaultCode = 102;
		pulseCon = &FaultCode;
		return;
	}

	printf("PulseExtration Length:%d\n", pulseLen);


	//估计脉宽，并确定数据选取方式（如果脉冲的长度小于1200，用全数据-1；如果大于1200，前沿+后沿-2）
	//float pluse_width = 0;
	//pluse_width = std::round((static_cast<double>(pulseLen) / sampRate * 1e6) * 10) / 10.0;
	if (pulseLen <= 1200)
		data_selection_mode = 1;
	else if (pulseLen > 1200)
		data_selection_mode = 2;



	//------------------------------------------------------选择模型------------------------------------------------------

	std::cout << "-------------选择模型------------- " << std::endl;
	uint32_t flag = 0x00000000;
	// 找到所有模型参数的起始位置
	std::vector<uint32_t> flag_positions = utils::analysis_model_info1(modeLib, modelLibLen, flag);
	printf("Nums of Models:%d\n", flag_positions.size());
	if (flag_positions.size() == 0) {
		uint16_t FaultCode = 103;
		pulseCon = &FaultCode;
		return;
	}


	//根据脉宽类型加载指定模型
	uint32_t model_current_position = 0;
	bool model_found = false;
	std::vector<uint32_t> model_positions;
	//std::vector<std::pair<unsigned short, uint32_t>> modulation_type;
	//std::vector<std::tuple<unsigned short, unsigned short, unsigned short, unsigned short, unsigned short, unsigned short>> model_params;

	for (const auto& p : flag_positions) {
		model_current_position = p;
		unsigned short test1 = 0;
		unsigned short test2 = 0;
		std::memcpy(&test1, modeLib + model_current_position, sizeof(test1));
		model_current_position += sizeof(test1);
		std::cout << "test1--- " << test1 << std::endl;
		std::memcpy(&test2, modeLib + model_current_position, sizeof(test2));
		model_current_position += sizeof(test2);
		std::cout << "test2--- " << test2 << std::endl;
		for(int i = 0;i<14;i++)model_current_position += sizeof(test2);   // 跳过 (4B起始标记+32B备用)
		unsigned short model_type = 0;         // 网络模型类型 (2B)
		unsigned short modulation_type = 0;    // 调制类型 (2B)
		unsigned short feature_extract = 0;    // 特征提取方式 (2B)
		unsigned short data_select = 0;        // 数据选取方式 (2B)
		unsigned short data_len = 0;           // 数据长度 (2B)
		unsigned short feature_len = 0;        // 特征长度 (2B)

		// 按顺序读取各参数
		// 网络模型类型 (2B)
		std::memcpy(&model_type, modeLib + model_current_position, sizeof(model_type));
		model_current_position += sizeof(model_type);
		std::cout << "model_type--- " << model_type << std::endl;
		// 调制类型 (2B)
		std::memcpy(&modulation_type, modeLib + model_current_position, sizeof(modulation_type));
		model_current_position += sizeof(modulation_type);
		std::cout << "modulation_type--- " << modulation_type << std::endl;
		// 特征提取方式 (2B)
		std::memcpy(&feature_extract, modeLib + model_current_position, sizeof(feature_extract));
		model_current_position += sizeof(feature_extract);
		std::cout << "feature_extract--- " << feature_extract << std::endl;
		// 数据选取方式 (2B)
		std::memcpy(&data_select, modeLib + model_current_position, sizeof(data_select));
		model_current_position += sizeof(data_select);
		std::cout << "data_select--- " << data_select << std::endl;
		// 数据长度 (2B)
		std::memcpy(&data_len, modeLib + model_current_position, sizeof(data_len));
		model_current_position += sizeof(data_len);
		std::cout << "data_len--- " << data_len << std::endl;
		// 特征长度 (2B)
		std::memcpy(&feature_len, modeLib + model_current_position, sizeof(feature_len));
		model_current_position += sizeof(feature_len);
		std::cout << "feature_len--- " << feature_len << std::endl;
		// 匹配模型
		if (data_selection_mode == data_select) {
			model_current_position = p;
			model_found = true;
			break;
		}
		else {
			if (flag_positions.size() > 1) {
				std::cout << "匹配失败 " << std::endl;
			}
		}
	}
	// 某些模型文件只包含一个模型，模型自身的数据选取方式可能不是
	// 根据脉冲长度推断出的 1/2（例如 0324 LFM 模型使用 3）。
	// 单模型文件可以直接使用该模型；多模型文件没有明确匹配时必须停止，
	// 避免从错误偏移读取并产生异常的类别数或网络参数。
	if (!model_found) {
		if (flag_positions.size() == 1) {
			model_current_position = flag_positions.front();
			model_found = true;
			std::cout << "模型文件仅包含一个模型，使用该模型的数据选取方式。" << std::endl;
		}
		else {
			std::cerr << "未找到与当前数据选取方式匹配的模型。" << std::endl;
			if (pulseCon != nullptr) {
				*pulseCon = 104;
			}
			return;
		}
	}
	/*if (modulation_type.size() == 0) {
		*pulseCon = 104;
		return;
	}*/


	//------------------------------------------------------加载模型------------------------------------------------------
	std::cout << "-------------Load Mode------------- " << std::endl;
	unsigned short model_type = 0;
	// 跳过 (4B起始标记+32B备用)
	for (int i = 0; i < 16; i++)model_current_position += sizeof(model_type);
	// 网络模型类型 (2B)
	
	std::memcpy(&model_type, modeLib + model_current_position, sizeof(model_type));
	model_current_position += sizeof(model_type);
	std::cout << "model_type--- " << model_type << std::endl;

	// 调制类型
	unsigned short modulation_type = 0;
	std::memcpy(&modulation_type, modeLib + model_current_position, sizeof(modulation_type));
	model_current_position += sizeof(modulation_type);
	printf("Model Type:%d\n", modulation_type);

	// 特征提取方式 (2B)
	unsigned short feature_extract = 0;
	std::memcpy(&feature_extract, modeLib + model_current_position, sizeof(feature_extract));
	model_current_position += sizeof(feature_extract);
	std::cout << "feature_extract--- " << feature_extract << std::endl;

	// 数据选取方式 (2B)
	unsigned short data_select = 0;
	std::memcpy(&data_select, modeLib + model_current_position, sizeof(data_select));
	model_current_position += sizeof(data_select);
	std::cout << "data_select--- " << data_select << std::endl;

	// 数据长度 (2B)
	unsigned short data_len = 0;
	std::memcpy(&data_len, modeLib + model_current_position, sizeof(data_len));
	model_current_position += sizeof(data_len);
	std::cout << "data_len--- " << data_len << std::endl;

	// 特征长度
	unsigned short rff_length = 0;
	std::memcpy(&rff_length, modeLib + model_current_position, sizeof(rff_length));
	model_current_position += sizeof(rff_length);
	rffLen = rff_length;
	printf("Model Rff Length:%d\n", rffLen);

	// 记录开始时间点
	auto start = std::chrono::steady_clock::now();

	//提取特征
	float* rff = nullptr;

	
	if (data_select == 1) {   //全数据
		rff = rff_feature_1(pulseLen, pulse);
		printf("Rff Length:%d\n", pulseLen);
	}
	else if (data_select == 2) {   //前沿+后沿
		rff = rff_feature_2(pulseLen, pulse);
	}
	else if (data_select == 3) {   //前沿
		rff = rff_feature_3(pulseLen, pulse);  
	}
    

	/*
	rff = rff_feature_2(pulseLen, pulse);
	cout << "rff:" << endl;
	for (int i = 0; i < pulseLen; i++)
	{
		cout << rff[i] << endl;
	}
	printf("Rff Length:%d\n", pulseLen);
	*/



	// 记录结束时间点
	auto end = std::chrono::steady_clock::now();

	// 计算时间差（支持不同时间单位）
	auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);

	// 输出耗时结果
	std::cout << "特征处理耗时: " << formatProcessingDuration(duration) << std::endl;

	// 分类数
	unsigned short num_classes = 0;
	std::memcpy(&num_classes, modeLib + model_current_position, sizeof(num_classes));
	model_current_position += sizeof(num_classes);
	printf("num_calsses:%d\n", num_classes);


	// 解析固定32B格式的个体类别 "RTX50_57", "RTX50_58", "RTX50_60"、“24001”“24004”
	std::vector<std::string> string_values;
	constexpr int FIXED_STR_LENGTH = 32;

	for (int i = 0; i < num_classes; ++i) {
		// 读取固定32字节数据
		std::vector<char> buffer(FIXED_STR_LENGTH);
		std::memcpy(buffer.data(), modeLib + model_current_position, FIXED_STR_LENGTH);
		model_current_position += FIXED_STR_LENGTH;

		// 转换字符串并移除右侧填充空格
		std::string raw_string(buffer.data(), FIXED_STR_LENGTH);
		size_t last_non_space = raw_string.find_last_not_of(' ');

		// 处理全空格或空字符串的情况
		if (last_non_space != std::string::npos) {
			string_values.push_back(raw_string.substr(0, last_non_space + 1));
		}
		else {
			string_values.push_back("");  // 空字符串表示无效数据
		}
	}
	for (size_t i = 0; i < string_values.size(); ++i) {
		std::cout << "Class " << i << ": [" << string_values[i] << "]\n";
	}
	for (int i = 0; i < 2; i++)model_current_position += sizeof(model_type);
	// 模型参数加载
	unsigned short fc1_in_channel = 0;
	unsigned short fc1_out_channel = 0;
	std::memcpy(&fc1_in_channel, modeLib + model_current_position, sizeof(fc1_in_channel));
	model_current_position += sizeof(fc1_in_channel);
	std::memcpy(&fc1_out_channel, modeLib + model_current_position, sizeof(fc1_out_channel));
	model_current_position += sizeof(fc1_out_channel);
	std::cout << "fc1_in_channel--- " << fc1_in_channel << std::endl;
	std::cout << "fc1_out_channel--- " << fc1_out_channel << std::endl;
	std::cout << "------------------------------ " << std::endl;


	// 更新模型各层长度参数
	ModelSize = utils::upgrade_layer_size(modeLib, model_current_position);


	// 定义模型
	CNNModel model({ {2, 32}, {1, 64}, {1, 128} }, num_classes, fc1_in_channel, fc1_out_channel);
	// 传 unit8* data和 unit32 length 和 标志0000

	model.load_params(modeLib + model_current_position, ModelSize * 4);




	//------------------------------------------------------执行预测------------------------------------------------------



	// 构造输入数据 (batch_size, channels, height, width)
	std::vector<std::vector<std::vector<std::vector<float>>>> input(1,
		std::vector<std::vector<std::vector<float>>>(1,
			std::vector<std::vector<float>>(1, std::vector<float>(rffLen))));
	std::copy(rff, rff + rffLen, input[0][0][0].begin());
	// 执行推理，得到预测类别和对应置信度
	std::vector<float> output = model.forward(input);
	Prediction = utils::softmax(output, &Confidence);
	// 输出结果
	printf("Prediction:%d\n", Prediction);
	printf("Confidence:%f\n", Confidence);



	strcpy_s(idName, 20, string_values[Prediction].c_str());
	//strncpy(idName, string_values[Prediction].c_str(), 20);
	float* address = &Confidence;
	*pulseCon = static_cast<uint16_t>(Confidence * 100);
	delete[] rff;
	printf("idName:%80s\n", idName);

}


//外部接口
/*extern "C" {

	void CRDRadarSignalSEI(uint32_t sampRate, uint8_t* ifData, uint32_t dataLen, uint8_t* modeLib, uint32_t modelLibLen, uint16_t signalNo,
		uint16_t pulseSeqNum, uint16_t* pulseMop, char* idName, uint16_t* pulseCon, uint16_t* sigCon)
	{
		RadarSignalSEI(sampRate, ifData, dataLen, modeLib, modelLibLen, signalNo, pulseSeqNum, pulseMop, idName, pulseCon, sigCon);
		return;
	}
}*/
