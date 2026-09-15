#include "Simulation.h"
#include <filesystem>


uint8_t* load_file_to_memory(const std::string& file_path, uint32_t& length) {
	// 打开二进制文件
	std::ifstream infile(std::filesystem::u8path(file_path), std::ios::binary | std::ios::ate);
	if (!infile.is_open()) {
		throw std::runtime_error("Could not open file");
	}

	// 获取文件大小并确保它不超过 uint32_t 的最大值
	std::streamsize file_size = infile.tellg();
	if (file_size > UINT32_MAX) {
		throw std::runtime_error("File size exceeds uint32_t maximum value");
	}
	length = static_cast<uint32_t>(file_size);
	infile.seekg(0, std::ios::beg);

	// 分配内存并读取文件内容
	uint8_t* buffer = new uint8_t[length];
	infile.read(reinterpret_cast<char*>(buffer), length);

	infile.close();
	return buffer;
}

// 读取二进制文件到uint8_t*并返回长度
uint8_t* readBinaryFile(const std::string& filePath, uint32_t& length) {
	ifstream inFile(std::filesystem::u8path(filePath), ios::binary | ios::ate);

	if (!inFile) {
		cerr << "无法打开文件: " << filePath << endl;
		length = 0;
		return nullptr;
	}

	// 获取文件大小
	length = static_cast<uint32_t>(inFile.tellg());
	inFile.seekg(0, ios::beg);

	// 分配内存并读取文件内容
	uint8_t* data = new uint8_t[length];
	inFile.read(reinterpret_cast<char*>(data), length);
	inFile.close();

	return data;
}

void Simulation(const std::string& file_path_pulse, const std::string& file_path_model, uint8_t* ifData, uint32_t& dataLen, uint8_t* modeLib, uint32_t& modelLibLen) {
	try {
		// 从文件加载到内存
		ifData = readBinaryFile(file_path_pulse, dataLen);
	}
	catch (const std::runtime_error& e) {
		std::cerr << "Error: " << e.what() << std::endl;
	}

	try {
		// 从文件加载到内存
		modeLib = load_file_to_memory(file_path_model, modelLibLen);
	}
	catch (const std::runtime_error& e) {
		std::cerr << "Error: " << e.what() << std::endl;
	}
}
