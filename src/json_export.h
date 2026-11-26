#ifndef JSON_EXPORT_H
#define JSON_EXPORT_H

#include "ast.h"

/* Compiler ke tamam phases ka data JSON file mein export karta hai */
void export_compiler_json(const char *json_path, const char *source_code, ASTNode *ast_root);

#endif
