#include "DataProcess.h"

#include <iostream>
#include <vector>

int main() {
    const std::vector<int> noPulse(192, 0);
    int pulseLength = -1;
    float* pulse = processSignal(noPulse, 12, 6, pulseLength);

    if (pulse != nullptr) {
        std::cerr << "FAIL: no-pulse input should return nullptr" << std::endl;
        delete[] pulse;
        return 1;
    }
    if (pulseLength != 0) {
        std::cerr << "FAIL: no-pulse input should set pulse length to zero" << std::endl;
        return 1;
    }

    return 0;
}
