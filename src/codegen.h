#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdbool.h>
#include <stdio.h>

#include "ast.h"

/* program의 AArch64 어셈블리(macOS 형식)를 out에 쓴다. 쓰기 실패 시 false. */
bool codegen(const Node *program, FILE *out);

#endif
