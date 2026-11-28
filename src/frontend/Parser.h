#pragma once
#include "AST.h"
#include "Tokenizer.h"
#include <memory>

namespace compyled::parser {

bool isDelimiter(const lexer::Token &Token, const lexer::DelimiterType ExpectedType);
bool isOperator(const lexer::Token &Token, const lexer::OperatorType ExpectedType);
bool isKeyword(const lexer::Token &Token, const lexer::KeywordType ExpectedType);
bool isAugassign(const lexer::Token &Token);

std::unique_ptr<ast::Program> parseFile(lexer::Tokenizer &Tokenizer);
std::vector<std::unique_ptr<ast::Stmt>> parseStatement(lexer::Tokenizer &Tokenizer);
std::vector<std::unique_ptr<ast::Stmt>> parseSimpleStmts(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Stmt> parseSimpleStmt(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Stmt> parseCompoundStmt(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Stmt> parseAssignment(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::ReturnStmt> parseReturnStmt(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::PassStmt> parsePassStmt(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::BreakStmt> parseBreakStmt(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::ContinueStmt> parseContinueStmt(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::GlobalStmt> parseGlobalStmt(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Block> parseBlock(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::FunctionDeclaration> parseFunctionDef(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Parameter> parseParameter(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::ValueType> parseAnnotation(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Expr> parseDefault(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::IfStmt> parseIfStmt(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::ElifStmt> parseElifStmt(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Block> parseElseBlock(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::WhileStmt> parseWhileStmt(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::ForStmt> parseForStmt(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::ValueType> parseReturnAnnotation(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::ValueType> parseTypeExpression(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Expr> parseExpression(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Expr> parseDisjunction(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Expr> parseConjunction(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Expr> parseInversion(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Expr> parseComparison(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Expr> parseBitwiseOr(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Expr> parseBitwiseXor(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Expr> parseBitwiseAnd(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Expr> parseShiftExpr(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Expr> parseSum(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Expr> parseTerm(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Expr> parseFactor(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Expr> parsePower(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Expr> parsePrimary(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Identifier> parseIdentifier(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Expr> parseAtom(lexer::Tokenizer &Tokenizer);
std::unique_ptr<ast::Expr> parseGroup(lexer::Tokenizer &Tokenizer);
std::vector<std::unique_ptr<ast::Expr>> parseArguments(lexer::Tokenizer &Tokenizer);

} // namespace compyled::parser
