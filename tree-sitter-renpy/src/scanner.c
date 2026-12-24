#include "tree_sitter/alloc.h"
#include "tree_sitter/array.h"
#include "tree_sitter/parser.h"

#include <string.h>

enum TokenType {
    NEWLINE,
    INDENT,
    DEDENT,
    PYTHON_BLOCK,
    PYTHON_LINE,
    ERROR_SENTINEL,
};

typedef struct {
    Array(uint16_t) indents;
} Scanner;

static inline void advance(TSLexer *lexer) { lexer->advance(lexer, false); }
static inline void skip(TSLexer *lexer) { lexer->advance(lexer, true); }

static inline bool is_blank(int32_t c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == 0xFEFF;
}

/*
 * Consume one logical line of Python: up to, not including, the first newline
 * that is outside brackets and triple-quoted strings.
 */
static void python_logical_line(TSLexer *lexer) {
    unsigned depth = 0;
    int32_t quote = 0; /* open string delimiter, or 0 */
    bool triple = false;

    while (!lexer->eof(lexer)) {
        int32_t c = lexer->lookahead;

        if (quote) {
            if (c == '\\') {
                advance(lexer);
                if (!lexer->eof(lexer)) advance(lexer);
                continue;
            }
            if (c == '\n' && !triple) {
                quote = 0; /* unterminated string */
                continue;
            }
            advance(lexer);
            if (c != quote) continue;
            if (!triple) {
                quote = 0;
            } else if (lexer->lookahead == quote) {
                advance(lexer);
                if (lexer->lookahead == quote) {
                    advance(lexer);
                    quote = 0;
                }
            }
            continue;
        }

        if (c == '\n') {
            if (depth == 0) return;
        } else if (c == '#') {
            while (!lexer->eof(lexer) && lexer->lookahead != '\n') advance(lexer);
            continue;
        } else if (c == '\\') {
            advance(lexer);
            if (lexer->lookahead == '\r') advance(lexer);
            if (!lexer->eof(lexer)) advance(lexer);
            continue;
        } else if (c == '"' || c == '\'') {
            quote = c;
            triple = false;
            advance(lexer);
            if (lexer->lookahead == c) {
                advance(lexer);
                if (lexer->lookahead == c) {
                    advance(lexer);
                    triple = true;
                } else {
                    quote = 0; /* empty string */
                }
            }
            continue;
        } else if (c == '(' || c == '[' || c == '{') {
            depth++;
        } else if ((c == ')' || c == ']' || c == '}') && depth > 0) {
            depth--;
        }
        advance(lexer);
    }
}

/* The indented body of a `python:` block, as one token. */
static bool scan_python_block(Scanner *scanner, TSLexer *lexer) {
    uint16_t parent = *array_back(&scanner->indents);

    while (is_blank(lexer->lookahead) || lexer->lookahead == '\n') skip(lexer);
    if (lexer->eof(lexer) || lexer->get_column(lexer) <= parent) return false;

    for (;;) {
        python_logical_line(lexer);
        lexer->mark_end(lexer);

        /* Look ahead for another line that belongs to the block. */
        for (;;) {
            if (lexer->eof(lexer)) return true;
            advance(lexer); /* newline */
            uint32_t column = 0;
            while (is_blank(lexer->lookahead)) {
                advance(lexer);
                column++;
            }
            if (lexer->eof(lexer)) return true;
            if (lexer->lookahead == '\n') continue;
            if (column > parent) break;
            if (lexer->lookahead != '#') return true;
            while (!lexer->eof(lexer) && lexer->lookahead != '\n') advance(lexer);
        }
    }
}

void *tree_sitter_renpy_external_scanner_create(void) {
    Scanner *scanner = ts_calloc(1, sizeof(Scanner));
    array_init(&scanner->indents);
    array_push(&scanner->indents, 0);
    return scanner;
}

void tree_sitter_renpy_external_scanner_destroy(void *payload) {
    Scanner *scanner = payload;
    array_delete(&scanner->indents);
    ts_free(scanner);
}

unsigned tree_sitter_renpy_external_scanner_serialize(void *payload, char *buffer) {
    Scanner *scanner = payload;
    size_t size = scanner->indents.size * sizeof(uint16_t);
    if (size > TREE_SITTER_SERIALIZATION_BUFFER_SIZE) {
        size = TREE_SITTER_SERIALIZATION_BUFFER_SIZE;
    }
    memcpy(buffer, scanner->indents.contents, size);
    return size;
}

void tree_sitter_renpy_external_scanner_deserialize(void *payload, const char *buffer,
                                                    unsigned length) {
    Scanner *scanner = payload;
    array_clear(&scanner->indents);
    if (length == 0) {
        array_push(&scanner->indents, 0);
        return;
    }
    for (unsigned i = 0; i + 1 < length; i += sizeof(uint16_t)) {
        uint16_t indent;
        memcpy(&indent, buffer + i, sizeof(uint16_t));
        array_push(&scanner->indents, indent);
    }
}

bool tree_sitter_renpy_external_scanner_scan(void *payload, TSLexer *lexer,
                                             const bool *valid_symbols) {
    Scanner *scanner = payload;

    /* During error recovery every symbol is marked valid. */
    if (valid_symbols[ERROR_SENTINEL]) return false;

    if (valid_symbols[PYTHON_BLOCK]) {
        lexer->result_symbol = PYTHON_BLOCK;
        return scan_python_block(scanner, lexer);
    }

    if (valid_symbols[PYTHON_LINE]) {
        while (is_blank(lexer->lookahead)) skip(lexer);
        if (lexer->eof(lexer) || lexer->lookahead == '\n') return false;
        python_logical_line(lexer);
        lexer->result_symbol = PYTHON_LINE;
        return true;
    }

    if (valid_symbols[NEWLINE]) {
        while (is_blank(lexer->lookahead)) skip(lexer);
        if (lexer->lookahead == '\n') {
            advance(lexer);
        } else if (!lexer->eof(lexer)) {
            return false;
        }
        lexer->result_symbol = NEWLINE;
        return true;
    }

    if (valid_symbols[INDENT] || valid_symbols[DEDENT]) {
        /* Zero width: everything below is lookahead only. */
        lexer->mark_end(lexer);
        for (;;) {
            if (is_blank(lexer->lookahead) || lexer->lookahead == '\n') {
                advance(lexer);
            } else if (lexer->lookahead == '#') {
                while (!lexer->eof(lexer) && lexer->lookahead != '\n') advance(lexer);
            } else {
                break;
            }
        }
        uint32_t column = lexer->eof(lexer) ? 0 : lexer->get_column(lexer);
        uint16_t current = *array_back(&scanner->indents);

        if (valid_symbols[INDENT] && column > current) {
            array_push(&scanner->indents, (uint16_t)column);
            lexer->result_symbol = INDENT;
            return true;
        }
        if (valid_symbols[DEDENT] && column < current) {
            array_pop(&scanner->indents);
            lexer->result_symbol = DEDENT;
            return true;
        }
    }

    return false;
}
