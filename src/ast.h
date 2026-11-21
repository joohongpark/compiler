#ifndef AST_H
#define AST_H

#include <stdint.h>

#include "diag.h"
#include "slice.h"

/* 단항연산자 */
typedef enum { UNARY_PLUS, UNARY_MINUS } UnaryOp;
/* 이항연산자 */
typedef enum { BINARY_PLUS, BINARY_MINUS, BINARY_MULTIPLY, BINARY_DIVIDE, BINARY_REM } BinaryOp;

/* AST 노드 종류. NODE_ 접두어는 이 프로젝트의 이름이다. 단원마다 늘어난다. */
typedef enum {
    NODE_FUNCTION,
    NODE_RETURN,
    NODE_INT_LITERAL,
    NODE_UNARY,
    NODE_BINARY,
} NodeKind;

/* 모든 노드는 아레나에 할당한다. 노드끼리 서로를 가리키는 포인터는
   아레나가 해제될 때까지 유효하다. kind가 as의 어느 멤버가 유효한지 정한다. */
typedef struct Node Node;
struct Node {
    NodeKind kind;
    SourcePos pos;
    union {
        struct {
            StringSlice name;   /* 소스 버퍼를 빌린다 */
            Node *body;
        } function;
        struct {
            Node *value;
        } return_stmt;
        struct {
            int64_t value;
        } int_literal;
        struct {
            UnaryOp op;
            Node *target;
        } unary;
        struct {
            BinaryOp op;
            Node *lhs;
            Node *rhs;
        } binary;
    } as;
};

#endif
