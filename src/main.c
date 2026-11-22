/* 제공물. 컴파일러 드라이버.

   사용법:
     minic <input.mc> [-o <output.s>]   어셈블리를 output.s(없으면 표준 출력)에 쓴다
     minic --tokens <input.mc>          렉서 결과를 찍고 끝낸다
     minic --ast <input.mc>             파서 결과를 찍고 끝낸다

   단계 순서: lex -> parse -> typecheck -> codegen. --tokens는 lex 뒤에,
   --ast는 parse 뒤에 끝나므로 타입 검사를 거치지 않는다.

   종료 코드: 성공 0, 입력 프로그램의 오류 1, 사용법·파일 오류 2. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "arena.h"
#include "codegen.h"
#include "diag.h"
#include "dump.h"
#include "dynarray.h"
#include "lexer.h"
#include "parser.h"
#include "typecheck.h"

typedef enum { MODE_COMPILE, MODE_TOKENS, MODE_AST } Mode;

/* path 전체를 읽어 *out_data(호출자가 free)와 *out_length에 둔다. */
static bool read_file(const char *path, char **out_data, size_t *out_length) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return false;
    }
    size_t capacity = 4096, length = 0;
    char *data = malloc(capacity);
    while (data != NULL) {
        length += fread(data + length, 1, capacity - length, f);
        if (length < capacity) {
            break;
        }
        char *bigger = capacity <= SIZE_MAX / 2 ? realloc(data, capacity * 2) : NULL;
        if (bigger == NULL) {
            free(data);
            data = NULL;
            break;
        }
        data = bigger;
        capacity *= 2;
    }
    bool ok = data != NULL && !ferror(f);
    fclose(f);
    if (!ok) {
        free(data);
        return false;
    }
    *out_data = data;
    *out_length = length;
    return true;
}

static int usage(void) {
    fputs("usage: minic <input.mc> [-o <output.s>]\n"
          "       minic --tokens <input.mc>\n"
          "       minic --ast <input.mc>\n", stderr);
    return 2;
}

int main(int argc, char **argv) {
    Mode mode = MODE_COMPILE;
    const char *input = NULL, *output = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--tokens") == 0) {
            mode = MODE_TOKENS;
        } else if (strcmp(argv[i], "--ast") == 0) {
            mode = MODE_AST;
        } else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            output = argv[++i];
        } else if (input == NULL && argv[i][0] != '-') {
            input = argv[i];
        } else {
            return usage();
        }
    }
    if (input == NULL) {
        return usage();
    }

    char *data = NULL;
    size_t length = 0;
    if (!read_file(input, &data, &length)) {
        fprintf(stderr, "minic: cannot read %s\n", input);
        return 2;
    }
    StringSlice source = { data, length };

    Diag diag;
    DynArray tokens;
    Arena arena;
    diag_init(&diag, input);
    da_init(&tokens, sizeof(Token));
    arena_init(&arena, 0);

    int status = 1;
    Node *program = NULL;
    if (!lex(source, &tokens, &diag)) {
        goto done;
    }
    if (mode == MODE_TOKENS) {
        dump_tokens(&tokens, stdout);
        status = 0;
        goto done;
    }
    program = parse(&tokens, &arena, &diag);
    if (program == NULL) {
        goto done;
    }
    if (mode == MODE_AST) {
        dump_ast(program, stdout);
        status = 0;
        goto done;
    }
    if (!typecheck(program, &diag)) {
        goto done;
    }

    FILE *out = output ? fopen(output, "w") : stdout;
    if (out == NULL) {
        fprintf(stderr, "minic: cannot write %s\n", output);
        status = 2;
        goto done;
    }
    bool written = codegen(program, out);
    if (fflush(out) != 0 || ferror(out)) {
        written = false;
    }
    if (output) {
        fclose(out);
        if (!written) {
            remove(output);
        }
    }
    status = written ? 0 : 1;

done:
    if (status == 1 && diag.error_count == 0) {
        fprintf(stderr, "%s: error: compilation failed without a diagnostic\n", input);
    }
    arena_destroy(&arena);
    da_destroy(&tokens);
    free(data);
    return status;
}
