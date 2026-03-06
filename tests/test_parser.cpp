#include <gtest/gtest.h>
#include "../src/lexer/lexer.h"
#include "../src/parser/parser.h"

using namespace lumen;

TEST(ParserTest, BasicLetDecl) {
    Lexer lexer("let x = 42;");
    auto tokens = lexer.tokenize();
    Parser parser(tokens);
    auto decls = parser.parse();

    ASSERT_FALSE(parser.has_error());
    ASSERT_EQ(decls.size(), 1);

    auto* let_decl = std::get_if<LetDecl>(&decls[0]->as);
    ASSERT_NE(let_decl, nullptr);
    EXPECT_EQ(let_decl->name.lexeme, "x");
    
    // Check if the initializer was parsed
    ASSERT_NE(let_decl->initializer, nullptr);
    auto* val = std::get_if<LiteralExpr>(&let_decl->initializer->as);
    ASSERT_NE(val, nullptr);
    EXPECT_EQ(val->token.lexeme, "42");
}

TEST(ParserTest, BasicFunctionDecl) {
    Lexer lexer("fn add(a, b) { return a + b; }");
    auto tokens = lexer.tokenize();
    Parser parser(tokens);
    auto decls = parser.parse();

    ASSERT_FALSE(parser.has_error()) << "Parser had error but shouldn't have been. Tokens size: " << tokens.size();
    if (decls.size() != 1) {
        for (const auto& t : tokens) std::cerr << "Token: " << t.to_string() << "\n";
    }
    ASSERT_EQ(decls.size(), 1);

    auto* fn_decl = std::get_if<FnDecl>(&decls[0]->as);
    ASSERT_NE(fn_decl, nullptr);
    EXPECT_EQ(fn_decl->name.lexeme, "add");
    ASSERT_EQ(fn_decl->params.size(), 2);
    EXPECT_EQ(fn_decl->params[0].lexeme, "a");
    EXPECT_EQ(fn_decl->params[1].lexeme, "b");
}
