#include <iostream>
#include <cstring>
#include <cstdint>
#include <cassert>

#define u128 __uint128_t
#define NO_MID_INFO

#include "string_v.cpp"
const StringV SOURCE = read_file("file2.in");

#include "da.h"
#include "v_state.h"
#include "hash_map.h"

// all arguments are relative to *the very beginning of SOURCE*
void blame_range(size_t L, size_t R, size_t l, size_t r) {
    printf("   | %.*s\n", R - L, SOURCE.string + L);
    printf("   | %*s", l - L, "");
    for (int i = l; i < r; ++i) printf("^");
    puts("");
}

#include "lexer.h"
#include "parser.cpp"
#include "type_checker.cpp"

int main() {
    Lexer l (SOURCE);

    // bool err = false;
    // da<Token> tokens;
    // Token tmp;
    // while (true) {
    //     tmp = l.get_next_token();
    //     print_token(tmp);
    //     if (tmp.kind == TOKEN_ERROR) { err = true; }
    //     tokens.append(tmp);
    //     if (tmp.kind == TOKEN_EOF) break;
    // }
    //
    // return 1;
    // if (err) {
    //     puts("LEXICAL ANALISYS FAILED...");
    //     return 1;
    // }

    Parser p { l };
    Function res = p.parse_function();

    if (p.err_count > 0) {
        puts("SYNTACTICAL ANALISYS FAILED...");
        return 1;
    }

    // print_tree(res);

    TypeChecker tc;
    tc.check(res);

    if (tc.err_count > 0) {
        puts("SEMANTICAL ANALISYS FAILED...");
        return 1;
    }

    print_backwards(res);
}
