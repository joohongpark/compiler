#ifndef DUMP_H
#define DUMP_H

#include <stdio.h>

#include "ast.h"
#include "dynarray.h"

/* 각 단계의 출력을 사람이 읽을 수 있게 찍는다. 예측한 모양과 비교할 때 쓴다. */
void dump_tokens(const DynArray *tokens, FILE *out);

/* 새 노드 종류를 추가하면 dump.c의 dump_node에도 한 갈래를 추가한다. */
void dump_ast(const Node *node, FILE *out);

#endif
