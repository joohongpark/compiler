CC ?= cc

CPPFLAGS :=
COMMON_CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -Werror \
	-Wconversion -Wshadow -Wstrict-prototypes -Wmissing-prototypes
DEBUG_CFLAGS := -O0 -g3
SANITIZER_FLAGS := -fsanitize=address,undefined -fno-omit-frame-pointer

BUILD_DIR := build
SMOKE_BIN := $(BUILD_DIR)/toolchain-smoke
SANITIZED_SMOKE_BIN := $(BUILD_DIR)/toolchain-smoke-sanitized

.PHONY: all check check-env sanitize clean

all: check

check: $(SMOKE_BIN)
	$(SMOKE_BIN)

check-env:
	@uname -srm
	@$(CC) --version | sed -n '1,2p'

sanitize: $(SANITIZED_SMOKE_BIN)
	$(SANITIZED_SMOKE_BIN)

$(SMOKE_BIN): tests/toolchain_smoke.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(COMMON_CFLAGS) $(DEBUG_CFLAGS) $< -o $@

$(SANITIZED_SMOKE_BIN): tests/toolchain_smoke.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(COMMON_CFLAGS) $(DEBUG_CFLAGS) \
		$(SANITIZER_FLAGS) $< -o $@

$(BUILD_DIR):
	mkdir -p $@

clean:
	rm -rf -- $(BUILD_DIR)

