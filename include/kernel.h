#pragma once

#include <cstdint>

namespace autoresearch_kernel {

struct KernelShape {
    int rows;
    int cols;
    int outputs;
};

void run_kernel(
    const float* inputs,
    const int8_t* weights,
    float* outputs,
    KernelShape shape,
    float weight_scale
);

}  // namespace autoresearch_kernel

