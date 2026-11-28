// NOVA ALTERACAO [M02, B01, B02, A09]: testa a API diretamente nos limites.
#include "symbols.h"
#include <assert.h>
extern type_symbol_table_func symbol_table_func;
static type_symbol_table_variables vars;
int main(void)
{
    type_symbol_table_entry params[MAX_PARAMS] = {0};
    assert(!sym_find("x", &vars));
    for (int i = 0; i < MAX_SYMBOLS; i++)
        assert(sym_declare("x", INT, NULL, &vars) == &vars.variable[i]);
    assert(sym_find("x", &vars) && !sym_declare("y", INT, NULL, &vars));
    assert(!sym_func_declare("f", INT, params, -1));
    assert(!sym_func_declare("f", INT, params, MAX_PARAMS+1));
    assert(!sym_func_find("f") && !symbol_table_func.n_funcs);
    strcpy(params[0].name,"primeiro");
    for (int i = 0; i < MAX_FUNCS; i++)
        assert(sym_func_declare("f", INT, params, i ? 0 : MAX_PARAMS));
    assert(!sym_func_declare("g", INT, params, 0));
    printSTFunc();
    initSymbolTableFunc();
    assert(!sym_func_find("f") && !symbol_table_func.funcs[0].label[0]);
    assert(!symbol_table_func.funcs[0].params[0].name[0]);
    for (int i = 0; i < MAX_STRINGS; i++)
        assert(sym_string_declare("x"));
    assert(!sym_string_declare("y"));
    initSymbolTableString();
    assert(!sym_string_find("x"));
    return 0;
}
