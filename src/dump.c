/* 제공물. 노드 종류가 늘면 dump_node에 갈래를 추가하는 것은 학습자 몫이다. */
#include <inttypes.h>

#include "dump.h"
#include "lexer.h"
#include "ast.h"

void dump_tokens(const DynArray *tokens, FILE *out) {
    for (size_t i = 0; i < tokens->length; i++) {
        const Token *t = da_at(tokens, i);
        fprintf(out, "%zu:%zu\t%-12s\t\"%.*s\"\n", t->pos.line, t->pos.column,
                token_kind_name(t->kind), (int)t->text.length, t->text.data);
    }
}

static void indent(int depth, FILE *out) {
    for (int i = 0; i < depth; i++) {
        fputs("  ", out);
    }
}

static char binary_operator_to_char(BinaryOp op) {
    switch (op) {
        case BINARY_PLUS:
            return '+';
        case BINARY_MINUS:
            return '-';
        case BINARY_MULTIPLY:
            return '*';
        case BINARY_DIVIDE:
            return '/';
        case BINARY_REM:
            return '%';
        default:
            return '?';
    }
}

static void dump_node(const Node *n, int depth, FILE *out) {
    indent(depth, out);
    if (n == NULL) {
        fputs("(null)\n", out);
        return;
    }
    switch (n->kind) {
    case NODE_FUNCTION:
        fprintf(out, "Function %.*s\n", (int)n->as.function.name.length, n->as.function.name.data);
        dump_node(n->as.function.body, depth + 1, out);
        return;
    case NODE_RETURN:
        fputs("Return\n", out);
        dump_node(n->as.return_stmt.value, depth + 1, out);
        return;
    case NODE_INT_LITERAL:
        fprintf(out, "IntLiteral %" PRId64 "\n", n->as.int_literal.value);
        return;
    case NODE_UNARY:
        fprintf(out, "unary operator %c\n", n->as.unary.op == UNARY_PLUS ? '+' : '-');
        dump_node(n->as.unary.target, depth + 1, out);
        return;
    case NODE_BINARY:
        fprintf(out, "binary operator %c\n", binary_operator_to_char(n->as.binary.op));
        dump_node(n->as.binary.lhs, depth + 1, out);
        dump_node(n->as.binary.rhs, depth + 1, out);
        return;
    }
    fputs("(unknown node)\n", out);
}

void dump_ast(const Node *node, FILE *out) {
    dump_node(node, 0, out);
}
