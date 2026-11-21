/* 1단원 스텁. units/01-return-2.md의 풀이 예제를 따라 채운다. */
#include <inttypes.h>

#include "codegen.h"

/* 0으로 나눌 경우 프로세스 중단시키는 레이블 */
static void emit_halt_process(const char* label, FILE *out) {
    fprintf(out, "%s:\n", label);
    fprintf(out, "\tbrk\t#0x1\n");
} 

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

static void emit_expression(const Node *n, FILE *out) {
    switch (n->kind) {
        case NODE_INT_LITERAL:
            emit_int_literal(n, out);
            break;
        case NODE_UNARY:
            emit_expression(n->as.unary.target, out);
            if (n->as.unary.op == UNARY_MINUS) {
                fprintf(out, "\tneg\tx0, x0\n");
            }
            break;
        case NODE_BINARY:
            emit_expression(n->as.binary.lhs, out);
            fputs("\tstr\tx0, [sp, #-16]!\n", out);
            emit_expression(n->as.binary.rhs, out);
            fputs("\tldr\tx1, [sp], #16\n", out);
            switch (n->as.binary.op) {
            case BINARY_PLUS:
                fputs("\tadd\tx0, x1, x0\n", out);
                break;
            case BINARY_MINUS:
                fputs("\tsub\tx0, x1, x0\n", out);
                break;
            case BINARY_MULTIPLY:
                fputs("\tmul\tx0, x1, x0\n", out);
                break;
            case BINARY_DIVIDE:
                fputs("\tcbz\tx0, Lrt_div0\n", out);
                fputs("\tsdiv\tx0, x1, x0\n", out);
                break;
            case BINARY_REM:
                fputs("\tcbz\tx0, Lrt_div0\n", out);
                fputs("\tsdiv\tx2, x1, x0\n", out);
                fputs("\tmsub\tx0, x2, x0, x1\n", out);
                break;
            }
            break;
        case NODE_FUNCTION:
        case NODE_RETURN:
            break;
    }
}

/* return 문: 값을 x0에 두고 호출자에게 돌아간다. */
static void emit_statement(const Node *n, FILE *out) {
    emit_expression(n->as.return_stmt.value, out);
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
    /* 레이블은 프로그램 전체에 한 번만 둔다. */
    emit_halt_process("Lrt_div0", out);
    return !ferror(out);
}