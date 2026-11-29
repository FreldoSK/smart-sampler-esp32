#include "random_utils.h"

#include <cmath>

#include "esp_random.h"

float random_uniform() {
    constexpr float TWO_POW_24 = 16777216.0f;
    return ((esp_random() >> 8) + 0.5f) / TWO_POW_24;
}

// Box-Muller transform.
float random_gauss(float sigma) {
    constexpr float TWO_PI = 6.2831853f;
    return sigma * sqrtf(-2.0f * logf(random_uniform())) * cosf(TWO_PI * random_uniform());
}
