module.exports = grammar({
    name: 'lumen',
    rules: {
        source_file: $ => repeat($._statement),

        _statement: $ => choice(
            $.expression_statement,
            $.function_definition
        ),

        expression_statement: $ => seq(
            $._expression,
            ';'
        ),

        function_definition: $ => seq(
            'fn',
            $.identifier,
            '(',
            ')',
            '{',
            repeat($._statement),
            '}'
        ),

        _expression: $ => choice(
            $.identifier,
            $.number,
            $.string
        ),

        identifier: $ => /[a-zA-Z_]\w*/,
        number: $ => /\d+/,
        string: $ => /"[^"]*"/
    }
});
