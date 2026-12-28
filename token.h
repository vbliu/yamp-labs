enum TokenKind {
    TOKEN_EOF,
    TOKEN_ERROR,

    TOKEN_ID,
    TOKEN_INTEGER,
    TOKEN_REAL,

    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_LBRACE,
    TOKEN_RBRACE,

    TOKEN_COMMA,
    TOKEN_SEMICOLON,

    TOKEN_ASSIGN,
    TOKEN_ADD,
    TOKEN_SUB,

    TOKEN_KW_INT,
    TOKEN_KW_DOUBLE,
    TOKEN_KW_ITOD,
    TOKEN_KW_DTOI,
    TOKEN_KW_RETURN,

    TOKEN_COUNT
};

const char* TTT[] = {
    [TOKEN_EOF]       = "TOKEN_EOF",
    [TOKEN_ERROR]     = "TOKEN_ERROR",
    [TOKEN_ID]        = "TOKEN_ID",
    [TOKEN_INTEGER]   = "TOKEN_INTEGER",
    [TOKEN_REAL]      = "TOKEN_REAL",
    [TOKEN_LPAREN]    = "TOKEN_LPAREN",
    [TOKEN_RPAREN]    = "TOKEN_RPAREN",
    [TOKEN_LBRACE]    = "TOKEN_LBRACE",
    [TOKEN_RBRACE]    = "TOKEN_RBRACE",
    [TOKEN_COMMA]     = "TOKEN_COMMA",
    [TOKEN_SEMICOLON] = "TOKEN_SEMICOLON",
    [TOKEN_ASSIGN]    = "TOKEN_ASSIGN",
    [TOKEN_ADD]       = "TOKEN_ADD",
    [TOKEN_SUB]       = "TOKEN_SUB",
    [TOKEN_KW_INT]    = "TOKEN_KW_INT",
    [TOKEN_KW_DOUBLE] = "TOKEN_KW_DOUBLE",
    [TOKEN_KW_ITOD]   = "TOKEN_KW_ITOD",
    [TOKEN_KW_DTOI]   = "TOKEN_KW_DTOI",
    [TOKEN_KW_RETURN] = "TOKEN_KW_RETURN",
};

// token to representation
const char* TTR[] = {
    [TOKEN_EOF]       = "<EOF>",
    [TOKEN_ERROR]     = "<ERROR>",
    [TOKEN_ID]        = "<IDENTIFIER>",
    [TOKEN_INTEGER]   = "<INTEGER>",
    [TOKEN_REAL]      = "<REAL_NUMBER>",
    [TOKEN_LPAREN]    = "(",
    [TOKEN_RPAREN]    = ")",
    [TOKEN_LBRACE]    = "{",
    [TOKEN_RBRACE]    = "}",
    [TOKEN_COMMA]     = ",",
    [TOKEN_SEMICOLON] = ";",
    [TOKEN_ASSIGN]    = "=",
    [TOKEN_ADD]       = "+",
    [TOKEN_SUB]       = "-",
    [TOKEN_KW_INT]    = "int",
    [TOKEN_KW_DOUBLE] = "double",
    [TOKEN_KW_ITOD]   = "itod",
    [TOKEN_KW_DTOI]   = "dtoi",
    [TOKEN_KW_RETURN] = "return",
};

const char* TTREGEX[] = {
    [TOKEN_EOF]       = "\0",
    [TOKEN_ERROR]     = "\0",
    [TOKEN_ID]        = "[a-zA-Z][a-zA-Z0-9]*",
    [TOKEN_INTEGER]   = "([1-9][0-9]*|0)",
    [TOKEN_REAL]      = "([1-9][0-9]*|0).[0-9]+",
    [TOKEN_LPAREN]    = "[(]",
    [TOKEN_RPAREN]    = "[)]",
    [TOKEN_LBRACE]    = "[{]",
    [TOKEN_RBRACE]    = "[}]",
    [TOKEN_COMMA]     = ",",
    [TOKEN_SEMICOLON] = ";",
    [TOKEN_ASSIGN]    = "=",
    [TOKEN_ADD]       = "+",
    [TOKEN_SUB]       = "-",
    [TOKEN_KW_INT]    = "int",
    [TOKEN_KW_DOUBLE] = "double",
    [TOKEN_KW_ITOD]   = "itod",
    [TOKEN_KW_DTOI]   = "dtoi",
    [TOKEN_KW_RETURN] = "return",
};
