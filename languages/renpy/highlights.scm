; When several patterns match the same node, Zed uses the last one,
; so these go from general to specific.

(identifier) @variable
(number) @number
(comment) @comment
(operator) @operator

[":" "," "."] @punctuation.delimiter
["(" ")" "[" "]" "{" "}"] @punctuation.bracket

((identifier) @boolean
  (#any-of? @boolean "True" "False"))
((identifier) @constant.builtin
  (#eq? @constant.builtin "None"))

; Calls and keyword arguments
((identifier) @function . (parentheses))
(parentheses
  (identifier) @variable.parameter . (operator) @_eq
  (#eq? @_eq "="))

; Strings
(string) @string
((string) @string.special
  (#match? @string.special "^[\"']#([0-9a-fA-F]{3,4}|[0-9a-fA-F]{6}|[0-9a-fA-F]{8})[\"']$"))
(escape_sequence) @string.escape
(interpolation) @variable.special
(text_tag) @tag

; Dialogue: `e happy "Hello"`. Keywords below override the first word.
(statement . (identifier) @type (identifier)* . (string))

; Statements
(statement . (identifier) @keyword
  (#any-of? @keyword
    "animation" "attribute" "at" "auto" "block" "call" "camera" "choice"
    "contains" "elif" "else" "event" "for" "function" "group" "has" "hide"
    "if" "image" "init" "jump" "label" "layeredimage" "menu" "nvl" "old" "new"
    "on" "parallel" "pass" "pause" "play" "queue" "repeat" "return" "rpy"
    "scene" "screen" "show" "stop" "style" "style_prefix" "tag" "testcase"
    "testsuite" "transclude" "transform" "translate" "use" "voice" "while"
    "window" "with"))

; ATL warpers
(statement . (identifier) @keyword
  (#match? @keyword "^(linear|ease|easein|easeout|instant|warp|ease(in|out)?_[a-z]+)$"))

; Clauses later in a line: `show eileen at left with dissolve`
(statement (_) (identifier) @keyword
  (#any-of? @keyword
    "and" "as" "at" "behind" "expression" "fadein" "fadeout" "from" "if" "in" "is"
    "loop" "noloop" "nopredict" "not" "onlayer" "or" "pass" "take" "with" "zorder"))

; Screen language displayables
(statement . (identifier) @function
  (#any-of? @function
    "add" "bar" "button" "drag" "draggroup" "fixed" "frame" "grid" "hbar"
    "hbox" "hotbar" "hotspot" "imagebutton" "imagemap" "input" "key"
    "mousearea" "null" "side" "text" "textbutton" "timer" "vbar" "vbox"
    "viewport" "vpgrid"))

; Properties of screens, styles and transforms
(statement . (identifier) @property
  (#match? @property "^((hover|idle|insensitive|selected|selected_hover|selected_idle|activate)_)?([xy](pos|anchor|align|center|offset|size|fill|maximum|minimum|padding|margin|zoom|tile|initial|spacing|adjustment|fit)|[lr]_margin|(top|bottom|left|right)_(padding|margin|bar|gutter|thumb)|pos|anchor|align|offset|xysize|area|maximum|minimum|padding|margin|background|foreground|child|color|font|size|bold|italic|underline|outlines|kerning|line_spacing|line_leading|text_align|textalign|layout|justify|slow_cps|spacing|first_spacing|box_wrap|box_reverse|order_reverse|zoom|alpha|additive|rotate|rotate_pad|crop|corner1|corner2|nearest|matrixcolor|matrixtransform|blur|fit|delay|sound|focus|mouse|style|style_group|style_suffix|id|action|alternate|hovered|unhovered|sensitive|selected|default|default_focus|keysym|idle|hover|ground|insensitive|auto|cols|rows|draggable|mousewheel|scrollbars|value|range|thumb|thumb_offset|length|allow|exclude|pixel_width|prefix|suffix|modal|zorder|variant|predict|layer|key_events|tooltip|alt|arguments|properties)$"))

(statement . (identifier) @property
  (#match? @property "^((text|hover|idle|insensitive|selected)_[a-z_]+|[a-z_]+_(color|font|size|style|prefix|background|foreground|sound))$"))

; Further properties on one line: `xalign 0.5 yalign 1.0`
(statement (_) (identifier) @property
  (#match? @property "^([xy](pos|anchor|align|center|offset|size|zoom)|alpha|zoom|rotate)$"))

; Declared names
(statement . (identifier) @_keyword . (identifier) @function
  (#any-of? @_keyword "label" "screen" "transform" "jump" "call" "use"))
(statement . (identifier) @_call . (identifier) @keyword . (identifier) @function
  (#eq? @_call "call")
  (#eq? @keyword "screen"))
(statement . (identifier) @_keyword (identifier) @type
  (#any-of? @_keyword "style" "image")
  (#not-any-of? @type "is" "take"))
(statement . (identifier) @_call . (identifier) @keyword
  (#any-of? @_call "call" "jump")
  (#any-of? @keyword "expression" "screen"))

; Python entry points
["init" "python" "define" "default"] @keyword
(python_statement (identifier) @keyword
  (#any-of? @keyword "early" "hide" "in"))
"$" @punctuation.special
(define_statement name: (dotted_name (identifier) @constant))
(define_statement ["=" "+=" "|="] @operator)
