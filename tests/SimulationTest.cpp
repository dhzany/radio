#include "Simulation.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

int main() {
    const std::filesystem::path filePath =
        std::filesystem::temp_directory_path() / "sei_中文路径_test.bin";
    const std::vector<uint8_t> expected{0x01, 0x02, 0x7F, 0x80, 0xFF};

    {
        std::ofstream output(filePath, std::ios::binary);
        output.write(reinterpret_cast<const char*>(expected.data()),
                     static_cast<std::streamsize>(expected.size()));
    }

    bool passed = true;
    const std::string utf8Path = filePath.u8string();

    uint32_t loadedLength = 0;
    uint8_t* loaded = nullptr;
    try {
        loaded = load_file_to_memory(utf8Path, loadedLength);
    }
    catch (const std::exception& e) {
        std::cerr << "FAIL: UTF-8 model path should be readable: " << e.what() << std::endl;
        passed = false;
    }
    if (loaded == nullptr || loadedLength != expected.size()) {
        std::cerr << "FAIL: load_file_to_memory returned incorrect data length" << std::endl;
        passed = false;
    }
    else {
        for (size_t i = 0; i < expected.size(); ++i) {
            if (loaded[i] != expected[i]) {
                std::cerr << "FAIL: load_file_to_memory returned incorrect data" << std::endl;
                passed = false;
                break;
            }
        }
    }
    delete[] loaded;

    uint32_t readLength = 0;
    uint8_t* read = readBinaryFile(utf8Path, readLength);
    if (read == nullptr || readLength != expected.size()) {
        std::cerr << "FAIL: readBinaryFile returned incorrect data length" << std::endl;
        passed = false;
    }
    delete[] read;

    std::filesystem::remove(filePath);
    return passed ? 0 : 1;
}
