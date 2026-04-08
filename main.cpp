#include <iostream>
#include "SEI.h"

int main() {

	uint32_t sampRate = 0;//输入，采样率，           
	uint8_t* ifData = nullptr;//输入，数据地址
	uint32_t dataLen = 0;//输入，数据长度	
	uint8_t* modeLib = nullptr;//输入，模型库地址
	uint32_t modelLibLen;//输入，模型库长度
	uint16_t signalNo = 0;//输入，个体编号，         
	uint16_t pulseSeqNum = 0;//输入，脉冲序号，      
	//uint16_t* pulseMop = nullptr;//输入，脉内调制参数类型   
	char* idName = new char[20];//输出，脉冲识别结果            
	uint16_t* pulseCon = new uint16_t;//输出，脉冲可信度        
	uint16_t* sigCon = nullptr;//输出，个体可信度   

	uint16_t* pulseMop = new uint16_t;
	*pulseMop = 3;



	std::string file_path_model = "D:\\桌面\\PyToC\\model_params_0509.bin";

	try {
		// 从文件加载到内存
		modeLib = load_file_to_memory(file_path_model, modelLibLen);
	}
	catch (const std::runtime_error& e) {
		std::cerr << "Error: " << e.what() << std::endl;
	}


	std::string folderPath = "D:\\桌面\\PyToC\\data0\\";
	// 定义要处理的文件编号区间
	int startIdx = 1;  // 开始编号
	int endIdx = 7;    // 结束编号


	// 使用 for 循环生成文件路径并处理
	for (int i = startIdx; i <= endIdx; ++i) {
		// 生成文件路径
		std::string file_path_pulse = folderPath + "pulse_" + std::to_string(i) + ".bin";

		// 加载脉冲文件到内存
		try {
			ifData = readBinaryFile(file_path_pulse, dataLen);
		}
		catch (const std::runtime_error& e) {
			std::cerr << "Error loading file " << file_path_pulse << ": " << e.what() << std::endl;
			continue; // 跳过错误文件，继续处理下一个文件
		}




		// 处理信号
		RadarSignalSEI(sampRate, ifData, dataLen, modeLib, modelLibLen, signalNo, pulseSeqNum, pulseMop, idName, pulseCon, sigCon);

		// 输出结果
		std::cout << "Processing file: " << file_path_pulse << std::endl;
		std::cout << "idName: " << idName << std::endl;
		std::cout << "pulseCon: " << *pulseCon << std::endl; // 示例输出，第一个脉冲内容
		std::cout << "-------------------------------end-------------------------------" << std::endl;
	}


	delete[] idName;
	delete[] pulseCon;
	delete[] ifData;
	delete[] modeLib;


	return 0;
}