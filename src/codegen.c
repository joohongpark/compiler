/* 1단원 스텁. units/01-return-2.md의 풀이 예제를 따라 채운다. */
#include <inttypes.h>

#include "codegen.h"

/* 식 하나의 값을 x0에 둔다. 1단원의 식은 정수 리터럴 하나뿐이다. */
static void emit_int_literal(const Node *n, FILE *out) {
    int64_t val = n->as.int_literal.value;
    /* 0xffff 이하면 mov 명령 하나로 처리 */
    if (0xffff >= val) {
        fprintf(out, "\tmov\tx0, #%" PRId64 "\n", val);
    } else {
        fprintf(out, "\tmovz\tx0, #%" PRId64 "\n", val & 0xffff);
        for (int i = 16; i  <= 48; i += 16) {
            int partial = (val >> i) & 0xffff;
            if (partial > 0) {
                fprintf(out, "\tmovk\tx0, #%d, lsl #%d\n", partial, i);
            }
        }
    }
}

/* 단항연산 */
static void emit_unary(const Node *n, FILE *out) {
    switch (n->kind) {
        case NODE_INT_LITERAL:
            emit_int_literal(n, out);
            break;
        case NODE_UNARY:
            emit_unary(n->as.unary.target, out);
            if (n->as.unary.unary == UNARY_MINUS) {
                fprintf(out, "\tneg\tx0, x0\n");
            }
            break;
        case NODE_FUNCTION:
        case NODE_RETURN:
            break;
    }
}

/* return 문: 값을 x0에 두고 호출자에게 돌아간다. */
static void emit_statement(const Node *n, FILE *out) {
    emit_unary(n->as.return_stmt.value, out);
    fputs("\tret\n", out);
}

/* macOS에서 C의 함수 이름 f는 어셈블리 기호 _f가 된다. */
static void emit_function(const Node *n, FILE *out) {
    int len = (int)n->as.function.name.length;
    const char *name = n->as.function.name.data;
    fprintf(out, "\t.globl\t_%.*s\n", len, name);
    fputs("\t.p2align\t2\n", out);
    fprintf(out, "_%.*s:\n", len, name);
    emit_statement(n->as.function.body, out);
}

bool codegen(const Node *program, FILE *out) {
    emit_function(program, out);
    return !ferror(out);
}