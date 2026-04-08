#ifndef SIMULATION_H
#define SIMULATION_H

#include <iostream>
#include <vector>
#include <sstream>
#include <cstdint>
#include <stdexcept>
#include <cassert>
#include "Utils.h"


using namespace std;

uint8_t* load_file_to_memory(const std::string& file_path, uint32_t& length);
uint8_t* readBinaryFile(const std::string& filePath, uint32_t& length);
void Simulation(const std::string& file_path_pulse, const std::string& file_path_model, uint8_t* ifData, uint32_t& dataLen, uint8_t* modeLib, uint32_t& modelLibLen);

#endif
