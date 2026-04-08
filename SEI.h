#ifndef SEI_H
#define SEI_H
#include <iostream>
#include <vector>
#include <sstream>
#include <cstdint>
#include <stdexcept>
#include <cassert>
#include <cstring>
#include <cmath>
#include "Model.h"
#include "Utils.h"
#include "DataProcess.h"
#include "Simulation.h"
#include <chrono>

//²¹Âë´¦Àí
void adjustPulses(PulseData& pulseData);
//void RadarSignalSEI(uint32_t sampRate, uint8_t* ifData, uint32_t dataLen, uint8_t* modeLib, uint32_t modelLibLen, uint16_t signalNo, uint16_t pulseSeqNum, uint16_t* pulseMop, char* idName, uint16_t* pulseCon, uint16_t* sigCon);
void RadarSignalSEI(uint32_t sampRate, uint8_t* ifData, uint32_t dataLen, uint8_t* modeLib, uint32_t modelLibLen, uint16_t signalNo, uint16_t pulseSeqNum, uint16_t* pulseMop, char* idName, uint16_t* pulseCon, uint16_t* sigCon);
/*extern "C" {
	void CRDRadarSignalSEI(uint32_t sampRate, uint8_t* ifData, uint32_t dataLen, uint8_t* modeLib, uint32_t modelLibLen, uint16_t signalNo,
		uint16_t pulseSeqNum, uint16_t* pulseMop, char* idName, uint16_t* pulseCon, uint16_t* sigCon);
}*/


#endif