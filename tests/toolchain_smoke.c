#include <stdint.h>
#include <stdio.h>

static uint32_t checksum(const uint8_t *bytes, size_t length);

static uint32_t checksum(const uint8_t *bytes, size_t length) {
    uint32_t result = UINT32_C(2166136261);

    for (size_t index = 0; index < length; ++index) {
        result ^= bytes[index];
        result *= UINT32_C(16777619);
    }

    return result;
}

int main(void) {
    static const uint8_t input[] = {'m', 'i', 'n', 'i', 'c'};
    const uint32_t actual = checksum(input, sizeof(input));
    const uint32_t expected = UINT32_C(272599035);

    if (actual != expected) {
        (void)fprintf(stderr,
                      "toolchain smoke test failed: expected %u, got %u\n",
                      expected,
                      actual);
        return 1;
    }

    (void)puts("C11 toolchain smoke test passed");
    return 0;
}
