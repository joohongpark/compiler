#ifndef PARSER_H
#define PARSER_H

#include "arena.h"
#include "ast.h"
#include "diag.h"
#include "dynarray.h"

/* tokens(원소 Token, 마지막은 TOK_EOF)를 읽어 프로그램의 AST를 만든다.
   노드는 arena에 할당한다. 성공하면 뿌리 노드, 구문 오류면 diag에
   STAGE_PARSE로 보고하고 NULL. tokens는 읽기만 한다. */
Node *parse(const DynArray *tokens, Arena *arena, Diag *diag);

#endif
