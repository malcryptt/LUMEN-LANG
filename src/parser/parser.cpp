#include "parser.h"
#include <iostream>

namespace lumen {

Parser::Parser(const std::vector<Token>& tokens) : tokens(tokens), current(0), had_error(false) {}

Token Parser::peek() const {
    return tokens[current];
}

Token Parser::previous() const {
    return tokens[current - 1];
}

bool Parser::is_at_end() const {
    return peek().type == TokenType::_EOF;
}

bool Parser::check(TokenType type) const {
    if (is_at_end()) return false;
    return peek().type == type;
}

Token Parser::advance() {
    if (!is_at_end()) current++;
    return previous();
}

bool Parser::match(const std::vector<TokenType>& types) {
    for (TokenType type : types) {
        if (check(type)) {
            advance();
            return true;
        }
    }
    return false;
}

Token Parser::consume(TokenType type, const std::string& message) {
    if (check(type)) return advance();
    error(peek(), message);
    throw ParseError(message, peek().loc);
}

void Parser::error(Token token, const std::string& message) {
    had_error = true;
    std::cerr << "error: " << message << "\n";
    std::cerr << "  --> line:" << token.loc.line << ":" << token.loc.column << "\n";
}

void Parser::synchronize() {
    advance();
    while (!is_at_end()) {
        if (previous().type == TokenType::SEMICOLON) return;

        switch (peek().type) {
            case TokenType::CLASS:
            case TokenType::FN:
            case TokenType::LET:
            case TokenType::FOR:
            case TokenType::IF:
            case TokenType::WHILE:
            case TokenType::PRINT:
            case TokenType::RETURN:
                return;
            default:
                break;
        }

        advance();
    }
}

std::vector<DeclPtr> Parser::parse() {
    std::vector<DeclPtr> declarations;
    while (!is_at_end()) {
        try {
            declarations.push_back(declaration());
        } catch (ParseError& error) {
            synchronize();
        }
    }
    return declarations;
}

DeclPtr Parser::declaration() {
    if (match({TokenType::CLASS})) return class_declaration();
    if (match({TokenType::FN})) return fn_declaration("function");
    if (match({TokenType::LET})) return let_declaration();
    return statement();
}

DeclPtr Parser::class_declaration() {
    Token name = consume(TokenType::IDENTIFIER, "Expect class name.");

    std::optional<VariableExpr> superclass;
    if (match({TokenType::COLON})) {
        consume(TokenType::IDENTIFIER, "Expect superclass name.");
        superclass = VariableExpr{previous()};
    }

    consume(TokenType::LEFT_BRACE, "Expect '{' before class body.");

    std::vector<std::unique_ptr<FnDecl>> methods;
    while (!check(TokenType::RIGHT_BRACE) && !is_at_end()) {
        consume(TokenType::FN, "Expect 'fn' for class methods.");
        DeclPtr decl = fn_declaration("method");
        if (std::holds_alternative<FnDecl>(decl->as)) {
            methods.push_back(std::make_unique<FnDecl>(std::get<FnDecl>(std::move(decl->as))));
        }
    }

    consume(TokenType::RIGHT_BRACE, "Expect '}' after class body.");

    return std::make_unique<Decl>(Decl{ClassDecl{name, superclass, std::move(methods)}});
}

DeclPtr Parser::fn_declaration(const std::string& kind) {
    Token name = consume(TokenType::IDENTIFIER, "Expect " + kind + " name.");
    consume(TokenType::LEFT_PAREN, "Expect '(' after " + kind + " name.");
    
    std::vector<Token> parameters;
    if (!check(TokenType::RIGHT_PAREN)) {
        do {
            if (parameters.size() >= 255) {
                error(peek(), "Can't have more than 255 parameters.");
            }
            parameters.push_back(consume(TokenType::IDENTIFIER, "Expect parameter name."));
        } while (match({TokenType::COMMA}));
    }
    consume(TokenType::RIGHT_PAREN, "Expect ')' after parameters.");
    
    consume(TokenType::LEFT_BRACE, "Expect '{' before " + kind + " body.");
    std::unique_ptr<BlockStmt> body = block();
    
    return std::make_unique<Decl>(Decl{FnDecl{name, parameters, std::move(body)}});
}

DeclPtr Parser::let_declaration() {
    Token name = consume(TokenType::IDENTIFIER, "Expect variable name.");

    ExprPtr initializer = nullptr;
    if (match({TokenType::EQUAL})) {
        initializer = expression();
    }

    match({TokenType::SEMICOLON});
    return std::make_unique<Decl>(Decl{LetDecl{name, std::move(initializer)}});
}

DeclPtr Parser::statement() {
    if (match({TokenType::FOR})) return for_statement();
    if (match({TokenType::IF})) return if_statement();
    if (match({TokenType::PRINT})) return print_statement();
    if (match({TokenType::RETURN})) return return_statement();
    if (match({TokenType::WHILE})) return while_statement();
    if (match({TokenType::BREAK})) {
        Token keyword = previous();
        match({TokenType::SEMICOLON});
        return std::make_unique<Decl>(Decl{std::make_unique<Stmt>(Stmt{BreakStmt{keyword}})});
    }
    if (match({TokenType::CONTINUE})) {
        Token keyword = previous();
        match({TokenType::SEMICOLON});
        return std::make_unique<Decl>(Decl{std::make_unique<Stmt>(Stmt{ContinueStmt{keyword}})});
    }
    if (match({TokenType::LEFT_BRACE})) {
        return std::make_unique<Decl>(Decl{std::make_unique<Stmt>(Stmt{std::move(*block())})});
    }

    return expression_statement();
}

DeclPtr Parser::print_statement() {
    ExprPtr value = nullptr;
    // Lumen `print(x)` looks like function call but here we parse explicitly as token
    // Actually, user spec says `print(x)`. If we parse it as statement, let's just parse the rest as expr
    if (check(TokenType::LEFT_PAREN)) {
        value = expression(); 
    } else {
        value = expression(); // legacy `print x`
    }
    match({TokenType::SEMICOLON});
    return std::make_unique<Decl>(Decl{std::make_unique<Stmt>(Stmt{PrintStmt{std::move(value)}})});
}

DeclPtr Parser::for_statement() {
    // for var in iter { body }
    Token var_name = consume(TokenType::IDENTIFIER, "Expect variable name after 'for'.");
    consume(TokenType::IN, "Expect 'in' after for variable.");
    ExprPtr iterable = expression();

    consume(TokenType::LEFT_BRACE, "Expect '{' before for body.");
    auto body = block();

    return std::make_unique<Decl>(Decl{std::make_unique<Stmt>(Stmt{ForStmt{var_name, std::move(iterable), std::move(body)}})});
}

DeclPtr Parser::if_statement() {
    ExprPtr condition = expression();

    consume(TokenType::LEFT_BRACE, "Expect '{' before if body.");
    auto then_branch = block();

    std::unique_ptr<Stmt> else_branch = nullptr;
    if (match({TokenType::ELSE})) {
        if (match({TokenType::IF})) {
            // `else if` chaining
            auto elseif = if_statement();
            if (std::holds_alternative<StmtPtr>(elseif->as)) {
                else_branch = std::move(std::get<StmtPtr>(elseif->as));
            }
        } else {
            consume(TokenType::LEFT_BRACE, "Expect '{' before else body.");
            auto else_block = block();
            else_branch = std::make_unique<Stmt>(Stmt{std::move(*else_block)});
        }
    }

    return std::make_unique<Decl>(Decl{std::make_unique<Stmt>(Stmt{IfStmt{std::move(condition), std::move(then_branch), std::move(else_branch)}})});
}

DeclPtr Parser::return_statement() {
    Token keyword = previous();
    ExprPtr value = nullptr;
    // We don't use semicolons strictly, so we infer no return value based on context
    // A return might be followed by '}' (end of block) or next statement on newline
    // Actually, our grammar might be tricky without semi-colons.
    // Let's assume expressions can parse properly and if check() says we're not at an expression start, it's null.
    // For now, if parser can parse an expression (it's not '}' and not a statement start), do it.
    if (!check(TokenType::RIGHT_BRACE) && !check(TokenType::LET) && !check(TokenType::FN) && !check(TokenType::CLASS) && !is_at_end()) {
        try {
            value = expression();
        } catch(...) {
            // Probably didn't parse an expression
        }
    }

    match({TokenType::SEMICOLON});
    return std::make_unique<Decl>(Decl{std::make_unique<Stmt>(Stmt{ReturnStmt{keyword, std::move(value)}})});
}

DeclPtr Parser::while_statement() {
    ExprPtr condition = expression();
    consume(TokenType::LEFT_BRACE, "Expect '{' before while body.");
    auto body = block();
    return std::make_unique<Decl>(Decl{std::make_unique<Stmt>(Stmt{WhileStmt{std::move(condition), std::move(body)}})});
}

std::unique_ptr<BlockStmt> Parser::block() {
    std::vector<DeclPtr> statements;

    while (!check(TokenType::RIGHT_BRACE) && !is_at_end()) {
        statements.push_back(declaration());
    }

    consume(TokenType::RIGHT_BRACE, "Expect '}' after block.");
    return std::make_unique<BlockStmt>(BlockStmt{std::move(statements)});
}

DeclPtr Parser::expression_statement() {
    ExprPtr expr = expression();
    match({TokenType::SEMICOLON});
    return std::make_unique<Decl>(Decl{std::make_unique<Stmt>(Stmt{ExprStmt{std::move(expr)}})});
}

ExprPtr Parser::expression() {
    return assignment();
}

ExprPtr Parser::assignment() {
    ExprPtr expr = logic_or();

    if (match({TokenType::EQUAL, TokenType::PLUS_EQUAL, TokenType::MINUS_EQUAL, TokenType::STAR_EQUAL, TokenType::SLASH_EQUAL})) {
        Token equals = previous();
        ExprPtr value = assignment();

        if (std::holds_alternative<VariableExpr>(expr->as)) {
            Token name = std::get<VariableExpr>(expr->as).name;
            return std::make_unique<Expr>(Expr{SetExpr{nullptr, name, std::move(value)}}); // null object implies local variable
        } else if (std::holds_alternative<GetExpr>(expr->as)) {
            GetExpr get = std::get<GetExpr>(std::move(expr->as));
            return std::make_unique<Expr>(Expr{SetExpr{std::move(get.object), get.name, std::move(value)}});
        }

        error(equals, "Invalid assignment target.");
    }

    return expr;
}

ExprPtr Parser::logic_or() {
    ExprPtr expr = logic_and();

    while (match({TokenType::OR_OR})) {
        Token op = previous();
        ExprPtr right = logic_and();
        expr = std::make_unique<Expr>(Expr{LogicalExpr{std::move(expr), op, std::move(right)}});
    }

    return expr;
}

ExprPtr Parser::logic_and() {
    ExprPtr expr = equality();

    while (match({TokenType::AND_AND})) {
        Token op = previous();
        ExprPtr right = equality();
        expr = std::make_unique<Expr>(Expr{LogicalExpr{std::move(expr), op, std::move(right)}});
    }

    return expr;
}

ExprPtr Parser::equality() {
    ExprPtr expr = comparison();

    while (match({TokenType::BANG_EQUAL, TokenType::EQUAL_EQUAL})) {
        Token op = previous();
        ExprPtr right = comparison();
        expr = std::make_unique<Expr>(Expr{BinaryExpr{std::move(expr), op, std::move(right)}});
    }

    return expr;
}

ExprPtr Parser::comparison() {
    ExprPtr expr = term();

    while (match({TokenType::GREATER, TokenType::GREATER_EQUAL, TokenType::LESS, TokenType::LESS_EQUAL})) {
        Token op = previous();
        ExprPtr right = term();
        expr = std::make_unique<Expr>(Expr{BinaryExpr{std::move(expr), op, std::move(right)}});
    }

    return expr;
}

ExprPtr Parser::term() {
    ExprPtr expr = factor();

    while (match({TokenType::MINUS, TokenType::PLUS})) {
        Token op = previous();
        ExprPtr right = factor();
        expr = std::make_unique<Expr>(Expr{BinaryExpr{std::move(expr), op, std::move(right)}});
    }

    return expr;
}

ExprPtr Parser::factor() {
    ExprPtr expr = unary();

    while (match({TokenType::SLASH, TokenType::STAR, TokenType::MODULO})) {
        Token op = previous();
        ExprPtr right = unary();
        expr = std::make_unique<Expr>(Expr{BinaryExpr{std::move(expr), op, std::move(right)}});
    }

    return expr;
}

ExprPtr Parser::unary() {
    if (match({TokenType::BANG, TokenType::MINUS})) {
        Token op = previous();
        ExprPtr right = unary();
        return std::make_unique<Expr>(Expr{UnaryExpr{op, std::move(right)}});
    }

    return call();
}

ExprPtr Parser::call() {
    ExprPtr expr = primary();

    while (true) {
        if (match({TokenType::LEFT_PAREN})) {
            expr = finish_call(std::move(expr));
        } else if (match({TokenType::DOT})) {
            Token name = consume(TokenType::IDENTIFIER, "Expect property name after '.'.");
            expr = std::make_unique<Expr>(Expr{GetExpr{std::move(expr), name}});
        } else {
            break;
        }
    }

    return expr;
}

ExprPtr Parser::finish_call(ExprPtr callee) {
    std::vector<ExprPtr> args;
    if (!check(TokenType::RIGHT_PAREN)) {
        do {
            if (args.size() >= 255) {
                error(peek(), "Can't have more than 255 arguments.");
            }
            args.push_back(expression());
        } while (match({TokenType::COMMA}));
    }

    Token paren = consume(TokenType::RIGHT_PAREN, "Expect ')' after arguments.");

    return std::make_unique<Expr>(Expr{CallExpr{std::move(callee), paren, std::move(args)}});
}

ExprPtr Parser::primary() {
    if (match({TokenType::FALSE})) return std::make_unique<Expr>(Expr{LiteralExpr{previous()}});
    if (match({TokenType::TRUE})) return std::make_unique<Expr>(Expr{LiteralExpr{previous()}});
    if (match({TokenType::NIL})) return std::make_unique<Expr>(Expr{LiteralExpr{previous()}});

    if (match({TokenType::NUMBER, TokenType::STRING})) {
        return std::make_unique<Expr>(Expr{LiteralExpr{previous()}});
    }

    if (match({TokenType::IDENTIFIER})) {
        return std::make_unique<Expr>(Expr{VariableExpr{previous()}});
    }

    if (match({TokenType::LEFT_PAREN})) {
        ExprPtr expr = expression();
        consume(TokenType::RIGHT_PAREN, "Expect ')' after expression.");
        return expr; // We abstract away parenthesis grouping, the tree topology inherently maintains grouping
    }

    if (match({TokenType::LEFT_BRACKET})) {
        std::vector<ExprPtr> elements;
        if (!check(TokenType::RIGHT_BRACKET)) {
            do {
                elements.push_back(expression());
            } while (match({TokenType::COMMA}));
        }
        consume(TokenType::RIGHT_BRACKET, "Expect ']' after list elements.");
        return std::make_unique<Expr>(Expr{ListExpr{std::move(elements)}});
    }
    
    if (match({TokenType::LEFT_BRACE})) {
        std::vector<std::pair<ExprPtr, ExprPtr>> entries;
        if (!check(TokenType::RIGHT_BRACE)) {
            do {
                ExprPtr key;
                if (match({TokenType::IDENTIFIER})) { // Implicit string key notation like JS
                    Token t = previous();
                    t.type = TokenType::STRING;
                    key = std::make_unique<Expr>(Expr{LiteralExpr{t}});
                } else if (match({TokenType::LEFT_BRACKET})) { // Complex computed key
                    key = expression();
                    consume(TokenType::RIGHT_BRACKET, "Expect ']' after computed key.");
                } else {
                    key = expression(); // E.g. string literals
                }

                consume(TokenType::COLON, "Expect ':' separating Map key and value.");
                ExprPtr value = expression();
                entries.push_back({std::move(key), std::move(value)});
            } while (match({TokenType::COMMA}));
        }
        consume(TokenType::RIGHT_BRACE, "Expect '}' after map elements.");
        return std::make_unique<Expr>(Expr{MapExpr{std::move(entries)}});
    }

    error(peek(), "Expect expression.");
    throw ParseError("Expect expression.", peek().loc);
}

} // namespace lumen
