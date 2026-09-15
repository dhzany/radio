#include "AppConfig.h"

#include <chrono>
#include <filesystem>
#include <iostream>
#include <iterator>
#include <string>

std::string formatProcessingDurationValue(std::chrono::microseconds duration);

namespace {

bool expect(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << std::endl;
        return false;
    }
    return true;
}

} // namespace

int main() {
    bool passed = true;

    char noOptionProgramName[] = "main";
    char* noOptions[] = { noOptionProgramName };
    ProgramConfig mainDefaults{"main-model.bin", "main-pulses", 4, 8};
    std::string preservedError;
    passed &= expect(
        parseCommandLine(1, noOptions, mainDefaults, preservedError),
        "no command-line options should keep the configuration supplied by main");
    passed &= expect(
        mainDefaults.modelPath == "main-model.bin" &&
        mainDefaults.pulseFolder == "main-pulses" &&
        mainDefaults.startIndex == 4 && mainDefaults.endIndex == 8,
        "command-line parsing should not replace main defaults");

    ProgramConfig config;
    config.pulseFolder = "input";
    passed &= expect(
        makePulseFilePath(config, 7) == (std::filesystem::path("input") / "pulse_7.bin").string(),
        "pulse file path should insert a separator when the folder has none");

    config.pulseFolder = "input\\";
    passed &= expect(
        makePulseFilePath(config, 8) == (std::filesystem::path("input") / "pulse_8.bin").string(),
        "pulse file path should not duplicate a trailing separator");

    char modelOption[] = "--model";
    char modelPath[] = "model.bin";
    char folderOption[] = "--folder";
    char folderPath[] = "pulses";
    char startOption[] = "--start";
    char startValue[] = "3";
    char endOption[] = "--end";
    char endValue[] = "9";
    char programName[] = "main";
    char* arguments[] = {
        programName, modelOption, modelPath, folderOption, folderPath,
        startOption, startValue, endOption, endValue
    };
    ProgramConfig parsed;
    std::string error;
    passed &= expect(
        parseCommandLine(static_cast<int>(std::size(arguments)), arguments, parsed, error),
        "valid command-line options should be accepted");
    passed &= expect(parsed.modelPath == "model.bin", "model path should be parsed");
    passed &= expect(parsed.pulseFolder == "pulses", "pulse folder should be parsed");
    passed &= expect(parsed.startIndex == 3 && parsed.endIndex == 9, "index range should be parsed");

    char invalidStartOption[] = "--start";
    char invalidStartValue[] = "9";
    char invalidEndOption[] = "--end";
    char invalidEndValue[] = "3";
    char invalidProgramName[] = "main";
    char* invalidArguments[] = {
        invalidProgramName, invalidStartOption, invalidStartValue,
        invalidEndOption, invalidEndValue
    };
    error.clear();
    passed &= expect(
        !parseCommandLine(static_cast<int>(std::size(invalidArguments)), invalidArguments, parsed, error),
        "an inverted index range should be rejected");
    passed &= expect(!error.empty(), "invalid command-line options should report an error");

    passed &= expect(
        formatProcessingDuration(std::chrono::microseconds(1250)) == "0.001250 s",
        "processing duration should be formatted in seconds");
    passed &= expect(
        formatProcessingDurationValue(std::chrono::microseconds(1250)) == "0.001250",
        "duration value should omit the seconds unit");

    return passed ? 0 : 1;
}
