#ifndef APPCONFIG_H
#define APPCONFIG_H

#include <chrono>
#include <string>

struct ProgramConfig {
	std::string modelPath;
	std::string pulseFolder;
	int startIndex = 1;
	int endIndex = 7;
};

bool parseCommandLine(
	int argc,
	char* argv[],
	ProgramConfig& config,
	std::string& error);

std::string makePulseFilePath(const ProgramConfig& config, int index);

std::string formatProcessingDurationValue(std::chrono::microseconds duration);

std::string formatProcessingDuration(std::chrono::microseconds duration);

#endif
