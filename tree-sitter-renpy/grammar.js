/**
 * Tree-sitter grammar for Ren'Py script.
 *
 * Deliberately loose: most statements are parsed as a line of tokens with an
 * optional indented block, and the highlight queries decide what each word
 * means from its position. Only the places where Python is embedded get their
 * own rules, so that it can be injected.
 */

module.exports = grammar({
  name: "renpy",

  externals: ($) => [
    $._newline,
    $._indent,
    $._dedent,
    $._python_block,
    $._python_line,
    $._error_sentinel,
  ],

  extras: ($) => [$.comment, /[\s\uFEFF]/, /\\\r?\n/],

  word: ($) => $.identifier,

  conflicts: ($) => [[$._first_item, $.python_statement]],

  rules: {
    source_file: ($) => repeat($._statement),

    _statement: ($) =>
      choice(
        $.statement,
        $.python_statement,
        $.python_line,
        $.define_statement,
      ),

    statement: ($) =>
      seq(
        $._first_item,
        repeat($._item),
        $._newline,
        optional($.block),
      ),

    block: ($) => seq($._indent, repeat1($._statement), $._dedent),

    // `init:` and `init offset = 1` are ordinary statements.
    _first_item: ($) => choice($._item, alias("init", $.identifier)),

    _item: ($) =>
      choice(
        $.identifier,
        $.number,
        $.string,
        $.operator,
        $.parentheses,
        $.list,
        $.braces,
        ":",
        ",",
        ".",
      ),

    parentheses: ($) => seq("(", repeat($._item), ")"),
    list: ($) => seq("[", repeat($._item), "]"),
    braces: ($) => seq("{", repeat($._item), "}"),

    // `python:`, `init python:`, `init -1 python in store:` ...
    python_statement: ($) =>
      seq(
        optional(seq("init", optional(seq(optional("-"), $.number)))),
        "python",
        repeat(choice($.identifier, ".")),
        ":",
        $._newline,
        optional(seq(alias($._python_block, $.python_code), $._newline)),
      ),

    // `$ points += 1`
    python_line: ($) =>
      seq("$", alias($._python_line, $.python_code), $._newline),

    // `define e = Character("Eileen")`, `default persistent.seen = False`
    define_statement: ($) =>
      seq(
        choice("define", "default"),
        optional(seq(optional("-"), $.number)),
        field("name", $.dotted_name),
        optional($.list),
        choice("=", "+=", "|="),
        alias($._python_line, $.python_code),
        $._newline,
      ),

    dotted_name: ($) => seq($.identifier, repeat(seq(".", $.identifier))),

    operator: (_) =>
      choice(
        "=", "==", "!=", "<", ">", "<=", ">=", "+", "-", "*", "/", "//",
        "**", "%", "+=", "-=", "*=", "/=", "|=", "&", "|", "^", "~", "!",
        "@", "?", ";",
      ),

    identifier: (_) => /[\p{L}_][\p{L}\p{N}_]*/,

    number: (_) => /\d+(\.\d*)?|\.\d+/,

    string: ($) =>
      choice(
        quoted($, '"""', '"', true),
        quoted($, "'''", "'", true),
        quoted($, '"', '"', false),
        quoted($, "'", "'", false),
        quoted($, "`", "`", false),
      ),

    comment: (_) => token(seq("#", /.*/)),
  },
});

/** A string with Ren'Py `[interpolation]` and `{text tags}`. */
function quoted($, delimiter, quote, triple) {
  const content = new RegExp(`[^${quote}\\\\\\[\\{]+`);
  const interpolation = new RegExp(
    `\\[([^\\[\\]\\n${quote}]|\\[[^\\]\\n]*\\])+\\]`,
  );
  const tag = new RegExp(`\\{[^\\{\\}\\n${quote}]*\\}`);

  const parts = [
    token.immediate(prec(1, content)),
    alias(token.immediate(prec(2, choice("[[", "{{", /\\(.|\r?\n)/))), $.escape_sequence),
    alias(token.immediate(interpolation), $.interpolation),
    alias(token.immediate(tag), $.text_tag),
    token.immediate(/[\[\{]/),
  ];
  // Lone quote characters inside a triple-quoted string.
  if (triple) parts.push(token.immediate(quote), token.immediate(quote + quote));

  return seq(delimiter, repeat(choice(...parts)), token.immediate(delimiter));
}
