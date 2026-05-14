#include "kernel.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {

struct Args {
    int rows = 24;
    int cols = 192;
    int outputs = 96;
    int repeats = 12;
    uint64_t seed = 20260514;
    std::string mode = "ternary";
};

uint64_t next_u64(uint64_t& state) {
    state += 0x9e3779b97f4a7c15ULL;
    uint64_t z = state;
    z = (z ^ (z >> 30U)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27U)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31U);
}

float next_float(uint64_t& state) {
    const uint64_t raw = next_u64(state);
    const double unit = static_cast<double>(raw >> 11U) * (1.0 / 9007199254740992.0);
    return static_cast<float>((unit * 2.0) - 1.0);
}

Args parse_args(int argc, char** argv) {
    Args args;
    for (int i = 1; i + 1 < argc; i += 2) {
        const std::string key = argv[i];
        const std::string value = argv[i + 1];
        if (key == "--rows") args.rows = std::stoi(value);
        else if (key == "--cols") args.cols = std::stoi(value);
        else if (key == "--outputs") args.outputs = std::stoi(value);
        else if (key == "--repeats") args.repeats = std::stoi(value);
        else if (key == "--seed") args.seed = static_cast<uint64_t>(std::stoull(value));
        else if (key == "--mode") args.mode = value;
    }
    return args;
}

void reference_kernel(
    const std::vector<float>& inputs,
    const std::vector<int8_t>& weights,
    std::vector<float>& outputs,
    autoresearch_kernel::KernelShape shape,
    float weight_scale
) {
    for (int row = 0; row < shape.rows; ++row) {
        for (int out = 0; out < shape.outputs; ++out) {
            float acc = 0.0f;
            for (int col = 0; col < shape.cols; ++col) {
                acc += inputs[row * shape.cols + col]
                    * static_cast<float>(weights[col * shape.outputs + out])
                    * weight_scale;
            }
            outputs[row * shape.outputs + out] = acc;
        }
    }
}

template <typename Fn>
double time_ns(Fn fn, int repeats, volatile double& checksum) {
    const auto started = std::chrono::steady_clock::now();
    for (int i = 0; i < repeats; ++i) {
        checksum += fn();
    }
    const auto ended = std::chrono::steady_clock::now();
    return static_cast<double>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(ended - started).count()
    ) / static_cast<double>(std::max(repeats, 1));
}

}  // namespace

int main(int argc, char** argv) {
    const Args args = parse_args(argc, argv);
    if (args.rows <= 0 || args.cols <= 0 || args.outputs <= 0 || args.repeats <= 0) {
        std::cerr << "invalid non-positive shape or repeats\n";
        return 2;
    }

    const autoresearch_kernel::KernelShape shape{args.rows, args.cols, args.outputs};
    std::vector<float> inputs(static_cast<size_t>(shape.rows) * shape.cols);
    std::vector<int8_t> weights(static_cast<size_t>(shape.cols) * shape.outputs);
    std::vector<float> reference(static_cast<size_t>(shape.rows) * shape.outputs, 0.0f);
    std::vector<float> candidate(static_cast<size_t>(shape.rows) * shape.outputs, 0.0f);

    uint64_t rng = args.seed;
    for (float& x : inputs) {
        x = next_float(rng);
    }
    for (int8_t& w : weights) {
        if (args.mode == "binary") {
            w = (next_u64(rng) & 1ULL) ? int8_t{1} : int8_t{-1};
        } else {
            const int v = static_cast<int>(next_u64(rng) % 3ULL) - 1;
            w = static_cast<int8_t>(v);
        }
    }

    constexpr float weight_scale = 0.03125f;
    volatile double checksum = 0.0;

    const double baseline_ns = time_ns(
        [&]() -> double {
            reference_kernel(inputs, weights, reference, shape, weight_scale);
            return reference.empty() ? 0.0 : reference[0];
        },
        args.repeats,
        checksum
    );

    const double candidate_ns = time_ns(
        [&]() -> double {
            std::fill(candidate.begin(), candidate.end(), 0.0f);
            autoresearch_kernel::run_kernel(
                inputs.data(),
                weights.data(),
                candidate.data(),
                shape,
                weight_scale
            );
            return candidate.empty() ? 0.0 : candidate[0];
        },
        args.repeats,
        checksum
    );

    reference_kernel(inputs, weights, reference, shape, weight_scale);
    autoresearch_kernel::run_kernel(inputs.data(), weights.data(), candidate.data(), shape, weight_scale);

    double max_abs_error = 0.0;
    double sum_abs_error = 0.0;
    for (size_t i = 0; i < reference.size(); ++i) {
        const double err = std::abs(static_cast<double>(reference[i] - candidate[i]));
        max_abs_error = std::max(max_abs_error, err);
        sum_abs_error += err;
    }
    const double mean_abs_error = reference.empty() ? 0.0 : sum_abs_error / static_cast<double>(reference.size());
    const bool finite = std::isfinite(max_abs_error) && std::isfinite(mean_abs_error);
    const bool valid = finite && max_abs_error <= 1.0e-3 && mean_abs_error <= 1.0e-4;
    const double heldout_ppl = valid ? (1.0 + mean_abs_error + (max_abs_error * 0.01)) : 1000000000.0;
    const double speedup = candidate_ns > 0.0 ? baseline_ns / candidate_ns : 0.0;

    std::cout
        << "{"
        << "\"heldout_ppl\":" << heldout_ppl << ","
        << "\"speedup\":" << speedup << ","
        << "\"valid\":" << (valid ? "true" : "false") << ","
        << "\"max_abs_error\":" << max_abs_error << ","
        << "\"mean_abs_error\":" << mean_abs_error << ","
        << "\"baseline_ns\":" << baseline_ns << ","
        << "\"candidate_ns\":" << candidate_ns << ","
        << "\"checksum\":" << checksum
        << "}\n";
    return valid ? 0 : 1;
}

