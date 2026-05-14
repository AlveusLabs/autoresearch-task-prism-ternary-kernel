#include "kernel.h"

namespace autoresearch_kernel {

void run_kernel(
    const float* inputs,
    const int8_t* weights,
    float* outputs,
    KernelShape shape,
    float weight_scale
) {
    for (int row = 0; row < shape.rows; ++row) {
        for (int out = 0; out < shape.outputs; ++out) {
            float acc = 0.0f;
            for (int col = 0; col < shape.cols; ++col) {
                const float x = inputs[row * shape.cols + col];
                const float w = static_cast<float>(weights[col * shape.outputs + out]) * weight_scale;
                acc += x * w;
            }
            outputs[row * shape.outputs + out] = acc;
        }
    }
}

}  // namespace autoresearch_kernel

