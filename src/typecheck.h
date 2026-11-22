#ifndef TYPECHECK_H
#define TYPECHECK_H

#include <stdbool.h>

#include "ast.h"
#include "diag.h"

/* program(parse가 돌려준 AST)이 LANGUAGE.md 6절의 타입 규칙을 지키는지 검사한다.
   모두 지키면 true. 규칙을 어긴 곳을 만나면 diag에 STAGE_TYPE으로 보고하고 false.
   AST는 읽기만 한다. */
bool typecheck(const Node *program, Diag *diag);

#endif
