(statement
  . (identifier) @context
  (#any-of? @context "label" "screen" "transform" "style" "image")
  . [(identifier) (string)] @name) @item

(source_file
  (define_statement
    ["define" "default"] @context
    name: (dotted_name) @name) @item)

(source_file
  (python_statement
    "python" @name) @item)
