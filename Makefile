CC ?= cc

CPPFLAGS :=
COMMON_CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -Werror \
	-Wconversion -Wshadow -Wstrict-prototypes -Wmissing-prototypes
DEBUG_CFLAGS := -O0 -g3
SANITIZER_FLAGS := -fsanitize=address,undefined -fno-sanitize-recover=all \
	-fno-omit-frame-pointer

BUILD_DIR := build
SMOKE_BIN := $(BUILD_DIR)/toolchain-smoke
SANITIZED_SMOKE_BIN := $(BUILD_DIR)/toolchain-smoke-sanitized
TEST_SLICE_BIN := $(BUILD_DIR)/test-slice
SANITIZED_TEST_SLICE_BIN := $(BUILD_DIR)/test-slice-sanitized
TEST_DYNARRAY_BIN := $(BUILD_DIR)/test-dynarray
SANITIZED_TEST_DYNARRAY_BIN := $(BUILD_DIR)/test-dynarray-sanitized

.PHONY: all check check-env sanitize clean

all: check

check: $(SMOKE_BIN) $(TEST_SLICE_BIN) $(TEST_DYNARRAY_BIN)
	$(SMOKE_BIN)
	$(TEST_SLICE_BIN)
	$(TEST_DYNARRAY_BIN)

check-env:
	@uname -srm
	@$(CC) --version | sed -n '1,2p'

sanitize: $(SANITIZED_SMOKE_BIN) $(SANITIZED_TEST_SLICE_BIN) $(SANITIZED_TEST_DYNARRAY_BIN)
	$(SANITIZED_SMOKE_BIN)
	$(SANITIZED_TEST_SLICE_BIN)
	$(SANITIZED_TEST_DYNARRAY_BIN)

$(TEST_SLICE_BIN): src/slice.c src/slice.h tests/test_slice.c tests/test_runner.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(COMMON_CFLAGS) $(DEBUG_CFLAGS) src/slice.c tests/test_slice.c -o $@

$(SANITIZED_TEST_SLICE_BIN): src/slice.c src/slice.h tests/test_slice.c tests/test_runner.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(COMMON_CFLAGS) $(DEBUG_CFLAGS) \
		$(SANITIZER_FLAGS) src/slice.c tests/test_slice.c -o $@

$(TEST_DYNARRAY_BIN): src/dynarray.c src/dynarray.h tests/test_dynarray.c tests/test_runner.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(COMMON_CFLAGS) $(DEBUG_CFLAGS) src/dynarray.c tests/test_dynarray.c -o $@

$(SANITIZED_TEST_DYNARRAY_BIN): src/dynarray.c src/dynarray.h tests/test_dynarray.c tests/test_runner.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(COMMON_CFLAGS) $(DEBUG_CFLAGS) \
		$(SANITIZER_FLAGS) src/dynarray.c tests/test_dynarray.c -o $@

$(SMOKE_BIN): tests/toolchain_smoke.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(COMMON_CFLAGS) $(DEBUG_CFLAGS) $< -o $@

$(SANITIZED_SMOKE_BIN): tests/toolchain_smoke.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(COMMON_CFLAGS) $(DEBUG_CFLAGS) \
		$(SANITIZER_FLAGS) $< -o $@

$(BUILD_DIR):
	mkdir -p $@

clean:
	rm -rf -- $(BUILD_DIR)

