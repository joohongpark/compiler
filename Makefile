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
TEST_ARENA_BIN := $(BUILD_DIR)/test-arena
SANITIZED_TEST_ARENA_BIN := $(BUILD_DIR)/test-arena-sanitized

# 컴파일러 본체. 새 모듈을 만들면 MINIC_SRCS와 MINIC_HDRS에 추가한다.
MINIC_SRCS := src/main.c src/diag.c src/dump.c src/lexer.c src/parser.c src/typecheck.c \
	src/codegen.c src/slice.c src/dynarray.c src/arena.c
MINIC_HDRS := $(wildcard src/*.h)
MINIC_BIN := $(BUILD_DIR)/minic
SANITIZED_MINIC_BIN := $(BUILD_DIR)/minic-sanitized
GOLDEN_DIRS := $(sort $(wildcard tests/golden/unit*/))

# 4단원 실습: 표 기반 DFA. minic에는 연결하지 않고 make check-dfa로만 시험한다.
SYMBOL_DFA_SRCS := src/symbol_dfa.c src/lexer.c src/diag.c src/slice.c src/dynarray.c \
	tests/test_symbol_dfa.c
TEST_SYMBOL_DFA_BIN := $(BUILD_DIR)/test-symbol-dfa
SANITIZED_TEST_SYMBOL_DFA_BIN := $(BUILD_DIR)/test-symbol-dfa-sanitized

.PHONY: all check check-env check-dfa sanitize golden clean

all: check

check: $(SMOKE_BIN) $(TEST_SLICE_BIN) $(TEST_DYNARRAY_BIN) $(TEST_ARENA_BIN) $(MINIC_BIN)
	$(SMOKE_BIN)
	$(TEST_SLICE_BIN)
	$(TEST_DYNARRAY_BIN)
	$(TEST_ARENA_BIN)
	tests/golden.sh $(MINIC_BIN) $(GOLDEN_DIRS)

golden: $(MINIC_BIN)
	tests/golden.sh $(MINIC_BIN) $(GOLDEN_DIRS)

check-dfa: $(TEST_SYMBOL_DFA_BIN) $(SANITIZED_TEST_SYMBOL_DFA_BIN)
	$(TEST_SYMBOL_DFA_BIN)
	$(SANITIZED_TEST_SYMBOL_DFA_BIN)

check-env:
	@uname -srm
	@$(CC) --version | sed -n '1,2p'

sanitize: $(SANITIZED_SMOKE_BIN) $(SANITIZED_TEST_SLICE_BIN) $(SANITIZED_TEST_DYNARRAY_BIN) $(SANITIZED_TEST_ARENA_BIN) $(SANITIZED_MINIC_BIN)
	$(SANITIZED_SMOKE_BIN)
	$(SANITIZED_TEST_SLICE_BIN)
	$(SANITIZED_TEST_DYNARRAY_BIN)
	$(SANITIZED_TEST_ARENA_BIN)
	tests/golden.sh $(SANITIZED_MINIC_BIN) $(GOLDEN_DIRS)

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

$(TEST_ARENA_BIN): src/arena.c src/arena.h tests/test_arena.c tests/test_runner.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(COMMON_CFLAGS) $(DEBUG_CFLAGS) src/arena.c tests/test_arena.c -o $@

$(SANITIZED_TEST_ARENA_BIN): src/arena.c src/arena.h tests/test_arena.c tests/test_runner.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(COMMON_CFLAGS) $(DEBUG_CFLAGS) \
		$(SANITIZER_FLAGS) src/arena.c tests/test_arena.c -o $@

$(TEST_SYMBOL_DFA_BIN): $(SYMBOL_DFA_SRCS) $(MINIC_HDRS) tests/test_runner.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(COMMON_CFLAGS) $(DEBUG_CFLAGS) $(SYMBOL_DFA_SRCS) -o $@

$(SANITIZED_TEST_SYMBOL_DFA_BIN): $(SYMBOL_DFA_SRCS) $(MINIC_HDRS) tests/test_runner.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(COMMON_CFLAGS) $(DEBUG_CFLAGS) \
		$(SANITIZER_FLAGS) $(SYMBOL_DFA_SRCS) -o $@

$(MINIC_BIN): $(MINIC_SRCS) $(MINIC_HDRS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(COMMON_CFLAGS) $(DEBUG_CFLAGS) $(MINIC_SRCS) -o $@

$(SANITIZED_MINIC_BIN): $(MINIC_SRCS) $(MINIC_HDRS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(COMMON_CFLAGS) $(DEBUG_CFLAGS) \
		$(SANITIZER_FLAGS) $(MINIC_SRCS) -o $@

$(SMOKE_BIN): tests/toolchain_smoke.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(COMMON_CFLAGS) $(DEBUG_CFLAGS) $< -o $@

$(SANITIZED_SMOKE_BIN): tests/toolchain_smoke.c | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(COMMON_CFLAGS) $(DEBUG_CFLAGS) \
		$(SANITIZER_FLAGS) $< -o $@

$(BUILD_DIR):
	mkdir -p $@

clean:
	rm -rf -- $(BUILD_DIR)

