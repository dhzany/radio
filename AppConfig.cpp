#include "AppConfig.h"

#include <filesystem>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {

constexpr const char* kUsage =
	"Usage: main.exe [--model <path>] [--folder <path>] "
	"[--start <index>] [--end <index>]";

} // namespace

bool parseCommandLine(
	int argc,
	char* argv[],
	ProgramConfig& config,
	std::string& error) {
	error.clear();

	if (argc < 0 || (argc > 0 && argv == nullptr)) {
		error = "Invalid command-line arguments. " + std::string(kUsage);
		return false;
	}

	for (int i = 1; i < argc; ++i) {
		const std::string option = argv[i] == nullptr ? "" : argv[i];
		if (option == "--model" || option == "--folder" ||
			option == "--start" || option == "--end") {
			if (i + 1 >= argc || argv[i + 1] == nullptr || std::string(argv[i + 1]).empty()) {
				error = "Missing value for " + option + ". " + kUsage;
				return false;
			}

			const std::string value = argv[++i];
			if (option == "--model") {
				config.modelPath = value;
			}
			else if (option == "--folder") {
				config.pulseFolder = value;
			}
			else {
				try {
					size_t parsedLength = 0;
					const int parsedValue = std::stoi(value, &parsedLength);
					if (parsedLength != value.size()) {
						throw std::invalid_argument("index contains non-numeric characters");
					}
					if (option == "--start") {
						config.startIndex = parsedValue;
					}
					else {
						config.endIndex = parsedValue;
					}
				}
				catch (const std::exception&) {
					error = "Invalid index value for " + option + ": " + value + ". " + kUsage;
					return false;
				}
			}
		}
		else {
			error = "Unknown option: " + option + ". " + kUsage;
			return false;
		}
	}

	if (config.startIndex < 0 || config.endIndex < 0 || config.startIndex > config.endIndex) {
		error = "Invalid index range: start must be non-negative and no greater than end. " +
			std::string(kUsage);
		return false;
	}

	return true;
}

std::string makePulseFilePath(const ProgramConfig& config, int index) {
	return (std::filesystem::path(config.pulseFolder) /
		("pulse_" + std::to_string(index) + ".bin")).string();
}

std::string formatProcessingDuration(std::chrono::microseconds duration) {
	std::ostringstream output;
	output << formatProcessingDurationValue(duration) << " s";
	return output.str();
}

std::string formatProcessingDurationValue(std::chrono::microseconds duration) {
	std::ostringstream output;
	output << std::fixed << std::setprecision(6)
		<< duration.count() / 1000000.0;
	return output.str();
}
