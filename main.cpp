#include <chrono>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

#include "AppConfig.h"
#include "SEI.h"

int main(int argc, char* argv[]) {
#ifdef _WIN32
	SetConsoleOutputCP(CP_UTF8);
#endif

	// ==================== 用户配置区 ====================
	// 修改下面四项即可更换模型、数据目录和处理文件范围。
	ProgramConfig config{
		R"(D:\研究所数据处理\SEIClassification_1.0\ModelSave\BIN\model_params_0324_LFM_high.bin)",
		R"(C:\Users\dhzan\Desktop\test\LFM\24004)",
		1,   //起始编号
		14    //终止编号
	};
	// ====================================================
	std::string configError;
	if (!parseCommandLine(argc, argv, config, configError)) {
		std::cerr << "配置错误: " << configError << std::endl;
		return EXIT_FAILURE;
	}

	uint32_t sampRate = 0; // 输入，采样率
	uint16_t signalNo = 0; // 输入，个体编号
	uint16_t pulseSeqNum = 0; // 输入，脉冲序号
	std::unique_ptr<uint16_t> pulseMop(new uint16_t(3)); // 输入，脉内调制参数类型
	std::unique_ptr<char[]> idName(new char[20]{}); // 输出，脉冲识别结果
	std::unique_ptr<uint16_t> pulseCon(new uint16_t(0)); // 输出，脉冲可信度
	uint16_t* sigCon = nullptr; // 输出，个体可信度

	uint32_t modelLibLen = 0;
	std::unique_ptr<uint8_t[]> modeLib;
	try {
		modeLib.reset(load_file_to_memory(config.modelPath, modelLibLen));
	}
	catch (const std::runtime_error& e) {
		std::cerr << "模型文件加载失败 [" << config.modelPath << "]: "
			<< e.what() << std::endl;
		return EXIT_FAILURE;
	}

	if (!modeLib || modelLibLen == 0) {
		std::cerr << "模型文件为空或无法读取: " << config.modelPath << std::endl;
		return EXIT_FAILURE;
	}

	int processedFileCount = 0;
	struct FileProcessingRecord {
		std::string path;
		std::chrono::microseconds duration;
	};
	std::vector<FileProcessingRecord> fileProcessingRecords;
	const auto processingStart = std::chrono::steady_clock::now();

	for (int i = config.startIndex; i <= config.endIndex; ++i) {
		const std::string filePath = makePulseFilePath(config, i);
		const auto fileStart = std::chrono::steady_clock::now();
		uint32_t dataLen = 0;
		std::unique_ptr<uint8_t[]> ifData;

		try {
			ifData.reset(readBinaryFile(filePath, dataLen));
		}
		catch (const std::runtime_error& e) {
			std::cerr << "文件加载失败 [" << filePath << "]: " << e.what() << std::endl;
			continue;
		}

		if (!ifData || dataLen == 0) {
			std::cerr << "跳过空文件或无法读取的文件: " << filePath << std::endl;
			continue;
		}

		try {
			RadarSignalSEI(
				sampRate,
				ifData.get(),
				dataLen,
				modeLib.get(),
				modelLibLen,
				signalNo,
				pulseSeqNum,
				pulseMop.get(),
				idName.get(),
				pulseCon.get(),
				sigCon);
		}
		catch (const std::exception& e) {
			std::cerr << "处理文件失败 [" << filePath << "]: " << e.what() << std::endl;
			continue;
		}

		const auto fileEnd = std::chrono::steady_clock::now();
		const auto fileDuration = std::chrono::duration_cast<std::chrono::microseconds>(
			fileEnd - fileStart);
		fileProcessingRecords.push_back({ filePath, fileDuration });
		std::cout << "Processing file: " << filePath << std::endl;
		std::cout << "idName: " << idName.get() << std::endl;
		std::cout << "pulseCon: " << *pulseCon << std::endl;
		std::cout << "文件处理耗时: " << formatProcessingDuration(fileDuration) << std::endl;
		std::cout << "-------------------------------end-------------------------------" << std::endl;
		++processedFileCount;
	}

	const auto processingEnd = std::chrono::steady_clock::now();
	const auto processingDuration = std::chrono::duration_cast<std::chrono::microseconds>(
		processingEnd - processingStart);
	std::cout << "处理文件总时长: " << formatProcessingDuration(processingDuration) << std::endl;
	std::cout << "每个文件处理时长:" << std::endl;
	for (const auto& record : fileProcessingRecords) {
		std::cout << record.path << ": "
			<< formatProcessingDurationValue(record.duration) << std::endl;
	}

	return processedFileCount > 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
