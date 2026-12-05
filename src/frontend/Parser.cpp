#include "Parser.h"
#include "AST.h"
#include "Error.h"
#include "Tokenizer.h"
#include "Types.h"
#include <cassert>
#include <iterator>
#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace compyled::parser {

bool isDelimiter(const lexer::Token &Token, const lexer::DelimiterType ExpectedType) {
  return Token.Type == lexer::TokenType::Delimiter &&
         std::get<lexer::DelimiterType>(Token.Value) == ExpectedType;
}

bool isOperator(const lexer::Token &Token, const lexer::OperatorType ExpectedType) {
  return Token.Type == lexer::TokenType::Operator &&
         std::get<lexer::OperatorType>(Token.Value) == ExpectedType;
}

bool isKeyword(const lexer::Token &Token, const lexer::KeywordType ExpectedType) {
  return Token.Type == lexer::TokenType::Keyword &&
         std::get<lexer::KeywordType>(Token.Value) == ExpectedType;
}

bool isAugassign(const lexer::Token &Token) {
  if (Token.Type != lexer::TokenType::Operator)
    return false;

  switch (std::get<lexer::OperatorType>(Token.Value)) {
  case lexer::OperatorType::AugassignAdd:
  case lexer::OperatorType::AugassignSubtract:
  case lexer::OperatorType::AugassignMultiply:
  case lexer::OperatorType::AugassignFloatDivide:
  case lexer::OperatorType::AugassignModulo:
  case lexer::OperatorType::AugassignBitwiseAnd:
  case lexer::OperatorType::AugassignBitwiseOr:
  case lexer::OperatorType::AugassignBitwiseXor:
  case lexer::OperatorType::AugassignLeftShift:
  case lexer::OperatorType::AugassignRightShift:
  case lexer::OperatorType::AugassignExponentiate:
  case lexer::OperatorType::AugassignIntegerDivide:
    return true;
  default:
    return false;
  }

  return false;
}

lexer::OperatorType getOperator(const lexer::Token &Token) {
  return std::get<lexer::OperatorType>(Token.Value);
}

std::unique_ptr<ast::Program> parseFile(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.peekNextToken();
  auto Stmts = std::vector<std::unique_ptr<ast::Stmt>>{};
  while (Token.Type != lexer::TokenType::Eof) {
    auto OtherStatements = parseStatement(Tokenizer);
    std::ranges::move(OtherStatements, std::back_inserter(Stmts));
    Token = Tokenizer.peekNextToken();
  }

  return std::make_unique<ast::Program>(Tokenizer.sourceFileName(), std::move(Stmts));
}

std::vector<std::unique_ptr<ast::Stmt>> parseStatement(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.peekNextToken();
  if (isKeyword(Token, lexer::KeywordType::Def) || isKeyword(Token, lexer::KeywordType::If) ||
      isKeyword(Token, lexer::KeywordType::For) || isKeyword(Token, lexer::KeywordType::While)) {
    auto Stmts = std::vector<std::unique_ptr<ast::Stmt>>{};
    auto Stmt = parseCompoundStmt(Tokenizer);
    Stmts.push_back(std::move(Stmt));
    return Stmts;
  }

  return parseSimpleStmts(Tokenizer);
}

std::vector<std::unique_ptr<ast::Stmt>> parseSimpleStmts(lexer::Tokenizer &Tokenizer) {
  auto Stmts = std::vector<std::unique_ptr<ast::Stmt>>{};
  auto SimpleStmt = parseSimpleStmt(Tokenizer);
  Stmts.push_back(std::move(SimpleStmt));
  auto Token = Tokenizer.peekNextToken();
  if (Token.Type == lexer::TokenType::NewLine) {
    Tokenizer.consumeNextToken();
    return Stmts;
  }

  if (!isDelimiter(Token, lexer::DelimiterType::Semicolon)) {
    throw error::CompyledException("Expected '\n' or ';' tokens", Token.Location);
  }

  Tokenizer.consumeNextToken();

  Token = Tokenizer.peekNextToken();
  if (Token.Type == lexer::TokenType::NewLine) {
    Tokenizer.consumeNextToken();
    return Stmts;
  }

  auto AdditionalStmts = parseSimpleStmts(Tokenizer);
  std::ranges::move(AdditionalStmts, std::back_inserter(Stmts));
  return Stmts;
}

std::unique_ptr<ast::Stmt> parseSimpleStmt(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.peekNextToken();
  if (isKeyword(Token, lexer::KeywordType::Return)) {
    return parseReturnStmt(Tokenizer);
  }

  if (isKeyword(Token, lexer::KeywordType::Pass)) {
    return parsePassStmt(Tokenizer);
  }

  if (isKeyword(Token, lexer::KeywordType::Break)) {
    return parseBreakStmt(Tokenizer);
  }

  if (isKeyword(Token, lexer::KeywordType::Continue)) {
    return parseContinueStmt(Tokenizer);
  }

  if (isKeyword(Token, lexer::KeywordType::Global)) {
    return parseGlobalStmt(Tokenizer);
  }

  return parseAssignment(Tokenizer);
}

std::unique_ptr<ast::Stmt> parseCompoundStmt(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.peekNextToken();
  if (isKeyword(Token, lexer::KeywordType::Def)) {
    return parseFunctionDef(Tokenizer);
  }

  if (isKeyword(Token, lexer::KeywordType::If)) {
    return parseIfStmt(Tokenizer);
  }

  if (isKeyword(Token, lexer::KeywordType::For)) {
    return parseForStmt(Tokenizer);
  }

  if (isKeyword(Token, lexer::KeywordType::While)) {
    return parseWhileStmt(Tokenizer);
  }

  throw error::CompyledException("Expected 'def', 'if', 'for', or 'while' tokens", Token.Location);
}

std::unique_ptr<ast::Stmt> parseAssignment(lexer::Tokenizer &Tokenizer) {
  auto Lhs = parseExpression(Tokenizer);

  auto Token = Tokenizer.peekNextToken();
  if (isAugassign(Token)) {
    Tokenizer.consumeNextToken();
    const auto Operator = getOperator(Token);
    auto Rhs = parseExpression(Tokenizer);
    return std::make_unique<ast::Augassign>(std::move(Lhs), std::move(Rhs), Operator);
  }

  if (isDelimiter(Token, lexer::DelimiterType::Colon)) {
    auto Type = parseAnnotation(Tokenizer);

    Token = Tokenizer.peekNextToken();
    auto Rhs = std::unique_ptr<ast::Expr>{nullptr};
    if (isOperator(Token, lexer::OperatorType::Assign)) {
      Tokenizer.consumeNextToken();
      Rhs = parseExpression(Tokenizer);
    }

    return std::make_unique<ast::TypedAssignment>(std::move(Lhs), std::move(Rhs), std::move(Type));
  }

  if (!isOperator(Token, lexer::OperatorType::Assign)) {
    return Lhs;
  }

  Tokenizer.consumeNextToken();

  auto Lhss = std::vector<std::unique_ptr<ast::Expr>>{};
  Lhss.push_back(std::move(Lhs));
  auto Rhs = parseExpression(Tokenizer);
  Token = Tokenizer.peekNextToken();
  while (isOperator(Token, lexer::OperatorType::Assign)) {
    Tokenizer.consumeNextToken();
    // For multi-assignment, what was previously on the lhs goes to the rhs.
    Lhss.push_back(std::move(Rhs));
    Rhs = parseExpression(Tokenizer);
    Token = Tokenizer.peekNextToken();
  }

  return std::make_unique<ast::Assignment>(std::move(Lhss), std::move(Rhs));
}

std::unique_ptr<ast::ReturnStmt> parseReturnStmt(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.consumeNextToken();
  if (!isKeyword(Token, lexer::KeywordType::Return))
    throw error::CompyledException("Expected 'return' token", Token.Location);

  Token = Tokenizer.peekNextToken();
  auto Expression = std::unique_ptr<ast::Expr>{nullptr};
  if (Token.Type != lexer::TokenType::NewLine && Token.Type != lexer::TokenType::Eof) {
    Expression = parseExpression(Tokenizer);
  }
  return std::make_unique<ast::ReturnStmt>(std::move(Expression));
}

std::unique_ptr<ast::PassStmt> parsePassStmt(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.consumeNextToken();
  if (!isKeyword(Token, lexer::KeywordType::Pass))
    throw error::CompyledException("Expected 'pass' token", Token.Location);

  return std::make_unique<ast::PassStmt>();
}

std::unique_ptr<ast::BreakStmt> parseBreakStmt(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.consumeNextToken();
  if (!isKeyword(Token, lexer::KeywordType::Break))
    throw error::CompyledException("Expected 'break' token", Token.Location);

  return std::make_unique<ast::BreakStmt>();
}

std::unique_ptr<ast::ContinueStmt> parseContinueStmt(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.consumeNextToken();
  if (!isKeyword(Token, lexer::KeywordType::Continue))
    throw error::CompyledException("Expected 'continue' token", Token.Location);

  return std::make_unique<ast::ContinueStmt>();
}

std::unique_ptr<ast::GlobalStmt> parseGlobalStmt(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.consumeNextToken();
  if (!isKeyword(Token, lexer::KeywordType::Global))
    throw error::CompyledException("Expected 'global' token", Token.Location);

  auto Name = parseIdentifier(Tokenizer);
  auto Names = std::vector<std::unique_ptr<ast::Identifier>>{};
  Names.push_back(std::move(Name));
  Token = Tokenizer.peekNextToken();
  while (isDelimiter(Token, lexer::DelimiterType::Comma)) {
    Tokenizer.consumeNextToken();
    Name = parseIdentifier(Tokenizer);
    Names.push_back(std::move(Name));
    Token = Tokenizer.peekNextToken();
  }

  return std::make_unique<ast::GlobalStmt>(std::move(Names));
}

std::unique_ptr<ast::Block> parseBlock(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.peekNextToken();
  if (Token.Type != lexer::TokenType::NewLine) {
    auto Statements = parseSimpleStmts(Tokenizer);
    return std::make_unique<ast::Block>(std::move(Statements));
  }

  Tokenizer.consumeNextToken();
  Token = Tokenizer.consumeNextToken();
  if (Token.Type != lexer::TokenType::Indent)
    throw error::CompyledException("Expected indent token", Token.Location);

  auto Statements = std::vector<std::unique_ptr<ast::Stmt>>{};
  Token = Tokenizer.peekNextToken();
  while (Token.Type != lexer::TokenType::Dedent) {
    auto OtherStatements = parseStatement(Tokenizer);
    std::ranges::move(OtherStatements, std::back_inserter(Statements));
    Token = Tokenizer.peekNextToken();
  }
  Tokenizer.consumeNextToken();

  if (Token.Type != lexer::TokenType::Dedent)
    throw error::CompyledException("Expected dedent token", Token.Location);

  return std::make_unique<ast::Block>(std::move(Statements));
}

std::unique_ptr<ast::FunctionDeclaration> parseFunctionDef(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.consumeNextToken();
  if (!isKeyword(Token, lexer::KeywordType::Def))
    throw error::CompyledException("Expected 'def' token", Token.Location);

  auto Name = parseIdentifier(Tokenizer);

  Token = Tokenizer.consumeNextToken();
  if (!isDelimiter(Token, lexer::DelimiterType::LeftParenthesis))
    throw error::CompyledException("Expected '(' token", Token.Location);

  Token = Tokenizer.peekNextToken();
  auto Parameters = std::vector<std::unique_ptr<ast::Parameter>>{};
  if (!isDelimiter(Token, lexer::DelimiterType::RightParenthesis)) {
    auto Parameter = parseParameter(Tokenizer);
    Parameters.push_back(std::move(Parameter));
    Token = Tokenizer.peekNextToken();
    while (isDelimiter(Token, lexer::DelimiterType::Comma)) {
      Tokenizer.consumeNextToken();
      Token = Tokenizer.peekNextToken();
      if (isDelimiter(Token, lexer::DelimiterType::RightParenthesis)) {
        // Parameters can end with a trailing comma.
        break;
      }
      Parameter = parseParameter(Tokenizer);
      Parameters.push_back(std::move(Parameter));
      Token = Tokenizer.peekNextToken();
    }

    Token = Tokenizer.peekNextToken();
    if (!isDelimiter(Token, lexer::DelimiterType::RightParenthesis))
      throw error::CompyledException("Expected ')' token", Token.Location);
  }
  Tokenizer.consumeNextToken();

  Token = Tokenizer.consumeNextToken();
  if (!isDelimiter(Token, lexer::DelimiterType::Arrow))
    throw error::CompyledException("Expected '->' token", Token.Location);

  auto ReturnType = parseReturnAnnotation(Tokenizer);

  Token = Tokenizer.consumeNextToken();
  if (!isDelimiter(Token, lexer::DelimiterType::Colon))
    throw error::CompyledException("Expected ':' token", Token.Location);

  auto Body = parseBlock(Tokenizer);
  if (Body->lacksReturnStmt()) {
    Body->addReturnStmt();
  }

  return std::make_unique<ast::FunctionDeclaration>(std::move(Name), std::move(Parameters),
                                                    std::move(ReturnType), std::move(Body));
}

std::unique_ptr<ast::Parameter> parseParameter(lexer::Tokenizer &Tokenizer) {
  auto Name = parseIdentifier(Tokenizer);
  auto Type = parseAnnotation(Tokenizer);
  auto Default = std::unique_ptr<ast::Expr>{nullptr};
  auto Token = Tokenizer.peekNextToken();
  if (isOperator(Token, lexer::OperatorType::Assign)) {
    Default = parseDefault(Tokenizer);
  }

  return std::make_unique<ast::Parameter>(std::move(Name), std::move(Type), std::move(Default));
};

std::unique_ptr<ast::ValueType> parseAnnotation(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.consumeNextToken();
  if (!isDelimiter(Token, lexer::DelimiterType::Colon))
    throw error::CompyledException("Expected ':' token", Token.Location);

  return parseTypeExpression(Tokenizer);
}

std::unique_ptr<ast::Expr> parseDefault(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.consumeNextToken();
  if (!isOperator(Token, lexer::OperatorType::Assign))
    throw error::CompyledException("Expected '=' token", Token.Location);

  return parseExpression(Tokenizer);
}

std::unique_ptr<ast::IfStmt> parseIfStmt(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.consumeNextToken();
  if (!isKeyword(Token, lexer::KeywordType::If))
    throw error::CompyledException("Expected 'if' token", Token.Location);

  auto Condition = parseExpression(Tokenizer);

  Token = Tokenizer.consumeNextToken();
  if (!isDelimiter(Token, lexer::DelimiterType::Colon))
    throw error::CompyledException("Expected ':' token", Token.Location);

  auto IfBlock = parseBlock(Tokenizer);

  auto ElifStmts = std::vector<std::unique_ptr<ast::ElifStmt>>{};
  Token = Tokenizer.peekNextToken();
  while (isKeyword(Token, lexer::KeywordType::Elif)) {
    ElifStmts.push_back(parseElifStmt(Tokenizer));
    Token = Tokenizer.peekNextToken();
  }

  auto ElseBlock = std::unique_ptr<ast::Block>{nullptr};
  if (isKeyword(Token, lexer::KeywordType::Else)) {
    ElseBlock = parseElseBlock(Tokenizer);
  }

  return std::make_unique<ast::IfStmt>(std::move(Condition), std::move(IfBlock),
                                       std::move(ElifStmts), std::move(ElseBlock));
}

std::unique_ptr<ast::ElifStmt> parseElifStmt(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.consumeNextToken();
  if (!isKeyword(Token, lexer::KeywordType::Elif))
    throw error::CompyledException("Expected 'elif' token", Token.Location);

  auto Condition = parseExpression(Tokenizer);

  Token = Tokenizer.consumeNextToken();
  if (!isDelimiter(Token, lexer::DelimiterType::Colon))
    throw error::CompyledException("Expected ':' token", Token.Location);

  auto ElifBlock = parseBlock(Tokenizer);

  return std::make_unique<ast::ElifStmt>(std::move(Condition), std::move(ElifBlock));
}

std::unique_ptr<ast::Block> parseElseBlock(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.consumeNextToken();
  if (!isKeyword(Token, lexer::KeywordType::Else))
    throw error::CompyledException("Expected 'else' token", Token.Location);

  Token = Tokenizer.consumeNextToken();
  if (!isDelimiter(Token, lexer::DelimiterType::Colon))
    throw error::CompyledException("Expected ':' token", Token.Location);

  return parseBlock(Tokenizer);
}

std::unique_ptr<ast::WhileStmt> parseWhileStmt(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.consumeNextToken();
  if (!isKeyword(Token, lexer::KeywordType::While))
    throw error::CompyledException("Expected 'while' token", Token.Location);

  auto Condition = parseExpression(Tokenizer);

  Token = Tokenizer.consumeNextToken();
  if (!isDelimiter(Token, lexer::DelimiterType::Colon))
    throw error::CompyledException("Expected ':' token", Token.Location);

  auto Block = parseBlock(Tokenizer);

  Token = Tokenizer.peekNextToken();
  auto ElseBlock = std::unique_ptr<ast::Block>{nullptr};
  if (isKeyword(Token, lexer::KeywordType::Else)) {
    ElseBlock = parseElseBlock(Tokenizer);
  }

  return std::make_unique<ast::WhileStmt>(std::move(Condition), std::move(Block),
                                          std::move(ElseBlock));
}

std::unique_ptr<ast::ForStmt> parseForStmt(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.consumeNextToken();
  if (!isKeyword(Token, lexer::KeywordType::For))
    throw error::CompyledException("Expected 'for' token", Token.Location);

  auto LoopVariableToken = Tokenizer.peekNextToken();
  if (LoopVariableToken.Type != lexer::TokenType::Identifier)
    throw error::CompyledException("Expected identifier token", Token.Location);

  auto Identifier = parseIdentifier(Tokenizer);

  Token = Tokenizer.consumeNextToken();
  if (!isKeyword(Token, lexer::KeywordType::In))
    throw error::CompyledException("Expected 'in' token", Token.Location);

  Token = Tokenizer.consumeNextToken();
  if (!isKeyword(Token, lexer::KeywordType::Range))
    throw error::CompyledException("Expected 'range' token", Token.Location);

  Token = Tokenizer.consumeNextToken();
  if (!isDelimiter(Token, lexer::DelimiterType::LeftParenthesis))
    throw error::CompyledException("Expected '(' token", Token.Location);

  auto StartExpr = std::unique_ptr<ast::Expr>{nullptr};
  auto StopExpr = parseExpression(Tokenizer);
  auto StepExpr = std::unique_ptr<ast::Expr>{nullptr};
  Token = Tokenizer.peekNextToken();
  if (isDelimiter(Token, lexer::DelimiterType::Comma)) {
    Tokenizer.consumeNextToken();
    StartExpr = std::move(StopExpr);
    StopExpr = parseExpression(Tokenizer);
    Token = Tokenizer.peekNextToken();
    if (isDelimiter(Token, lexer::DelimiterType::Comma)) {
      Tokenizer.consumeNextToken();
      StepExpr = parseExpression(Tokenizer);
    }
  }

  Token = Tokenizer.consumeNextToken();
  if (!isDelimiter(Token, lexer::DelimiterType::RightParenthesis))
    throw error::CompyledException("Expected ')' token", Token.Location);

  Token = Tokenizer.consumeNextToken();
  if (!isDelimiter(Token, lexer::DelimiterType::Colon))
    throw error::CompyledException("Expected ':' token", Token.Location);

  auto Block = parseBlock(Tokenizer);

  Token = Tokenizer.peekNextToken();
  auto ElseBlock = std::unique_ptr<ast::Block>{nullptr};
  if (isKeyword(Token, lexer::KeywordType::Else)) {
    ElseBlock = parseElseBlock(Tokenizer);
  }

  return std::make_unique<ast::ForStmt>(std::move(Identifier), std::move(StartExpr),
                                        std::move(StopExpr), std::move(StepExpr), std::move(Block),
                                        std::move(ElseBlock));
}

std::unique_ptr<ast::ValueType> parseReturnAnnotation(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.peekNextToken();
  if (isKeyword(Token, lexer::KeywordType::None)) {
    Tokenizer.consumeNextToken();
    return std::make_unique<ast::ValueType>(lexer::BaseType::None);
  }

  return parseTypeExpression(Tokenizer);
}

std::unique_ptr<ast::ValueType> parseTypeExpression(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.consumeNextToken();
  if (Token.Type != lexer::TokenType::BaseType) {
    throw error::CompyledException("Expected type token", Token.Location);
  }

  return std::make_unique<ast::ValueType>(std::get<lexer::BaseType>(Token.Value));
};

std::unique_ptr<ast::Expr> parseExpression(lexer::Tokenizer &Tokenizer) {
  auto ExprIfTrue = parseDisjunction(Tokenizer);

  auto IfToken = Tokenizer.peekNextToken();
  if (!isKeyword(IfToken, lexer::KeywordType::If))
    return ExprIfTrue;

  Tokenizer.consumeNextToken();

  auto Condition = parseDisjunction(Tokenizer);
  auto ElseToken = Tokenizer.peekNextToken();
  if (!isKeyword(ElseToken, lexer::KeywordType::Else))
    throw error::CompyledException("Expected 'else' token", ElseToken.Location);

  Tokenizer.consumeNextToken();

  auto ExprIfFalse = parseExpression(Tokenizer);
  return std::make_unique<ast::IfExpr>(std::move(Condition), std::move(ExprIfTrue),
                                       std::move(ExprIfFalse));
}

std::unique_ptr<ast::Expr> parseDisjunction(lexer::Tokenizer &Tokenizer) {
  auto Lhs = parseConjunction(Tokenizer);

  auto Token = Tokenizer.peekNextToken();
  while (isOperator(Token, lexer::OperatorType::LogicalOr)) {
    Tokenizer.consumeNextToken();
    auto Rhs = parseConjunction(Tokenizer);
    Lhs = std::make_unique<ast::BinaryOperation>(std::move(Lhs), std::move(Rhs),
                                                 std::get<lexer::OperatorType>(Token.Value));
    Token = Tokenizer.peekNextToken();
  }

  return Lhs;
}

std::unique_ptr<ast::Expr> parseConjunction(lexer::Tokenizer &Tokenizer) {
  auto Lhs = parseInversion(Tokenizer);

  auto Token = Tokenizer.peekNextToken();
  while (isOperator(Token, lexer::OperatorType::LogicalAnd)) {
    Tokenizer.consumeNextToken();
    auto Rhs = parseInversion(Tokenizer);
    Lhs = std::make_unique<ast::BinaryOperation>(std::move(Lhs), std::move(Rhs),
                                                 std::get<lexer::OperatorType>(Token.Value));
    Token = Tokenizer.peekNextToken();
  }

  return Lhs;
}

std::unique_ptr<ast::Expr> parseInversion(lexer::Tokenizer &Tokenizer) {
  auto NotToken = Tokenizer.peekNextToken();
  if (isOperator(NotToken, lexer::OperatorType::LogicalNot)) {
    Tokenizer.consumeNextToken();
    auto Rhs = parseInversion(Tokenizer);
    return std::make_unique<ast::UnaryOperation>(std::move(Rhs), getOperator(NotToken));
  }

  return parseComparison(Tokenizer);
}

std::unique_ptr<ast::Expr> parseComparison(lexer::Tokenizer &Tokenizer) {
  auto Lhs = parseBitwiseOr(Tokenizer);

  auto Token = Tokenizer.peekNextToken();
  while (isOperator(Token, lexer::OperatorType::Equal) ||
         isOperator(Token, lexer::OperatorType::NotEqual) ||
         isOperator(Token, lexer::OperatorType::LessOrEqual) ||
         isOperator(Token, lexer::OperatorType::Less) ||
         isOperator(Token, lexer::OperatorType::GreaterOrEqual) ||
         isOperator(Token, lexer::OperatorType::Greater)) {
    Tokenizer.consumeNextToken();
    auto Rhs = parseBitwiseOr(Tokenizer);
    Lhs = std::make_unique<ast::BinaryOperation>(std::move(Lhs), std::move(Rhs),
                                                 std::get<lexer::OperatorType>(Token.Value));
    Token = Tokenizer.peekNextToken();
  }

  return Lhs;
}

std::unique_ptr<ast::Expr> parseBitwiseOr(lexer::Tokenizer &Tokenizer) {
  auto Lhs = parseBitwiseXor(Tokenizer);

  auto Token = Tokenizer.peekNextToken();
  while (isOperator(Token, lexer::OperatorType::BitwiseOr)) {
    Tokenizer.consumeNextToken();
    auto Rhs = parseBitwiseXor(Tokenizer);
    Lhs = std::make_unique<ast::BinaryOperation>(std::move(Lhs), std::move(Rhs),
                                                 std::get<lexer::OperatorType>(Token.Value));
    Token = Tokenizer.peekNextToken();
  }

  return Lhs;
}

std::unique_ptr<ast::Expr> parseBitwiseXor(lexer::Tokenizer &Tokenizer) {
  auto Lhs = parseBitwiseAnd(Tokenizer);

  auto Token = Tokenizer.peekNextToken();
  while (isOperator(Token, lexer::OperatorType::BitwiseXor)) {
    Tokenizer.consumeNextToken();
    auto Rhs = parseBitwiseAnd(Tokenizer);
    Lhs = std::make_unique<ast::BinaryOperation>(std::move(Lhs), std::move(Rhs),
                                                 std::get<lexer::OperatorType>(Token.Value));
    Token = Tokenizer.peekNextToken();
  }

  return Lhs;
}

std::unique_ptr<ast::Expr> parseBitwiseAnd(lexer::Tokenizer &Tokenizer) {
  auto Lhs = parseShiftExpr(Tokenizer);

  auto Token = Tokenizer.peekNextToken();
  while (isOperator(Token, lexer::OperatorType::BitwiseAnd)) {
    Tokenizer.consumeNextToken();
    auto Rhs = parseShiftExpr(Tokenizer);
    Lhs = std::make_unique<ast::BinaryOperation>(std::move(Lhs), std::move(Rhs),
                                                 std::get<lexer::OperatorType>(Token.Value));
    Token = Tokenizer.peekNextToken();
  }

  return Lhs;
}

std::unique_ptr<ast::Expr> parseShiftExpr(lexer::Tokenizer &Tokenizer) {
  auto Lhs = parseSum(Tokenizer);

  auto Token = Tokenizer.peekNextToken();
  while (isOperator(Token, lexer::OperatorType::LeftShift) ||
         isOperator(Token, lexer::OperatorType::RightShift)) {
    Tokenizer.consumeNextToken();
    auto Rhs = parseSum(Tokenizer);
    Lhs = std::make_unique<ast::BinaryOperation>(std::move(Lhs), std::move(Rhs),
                                                 std::get<lexer::OperatorType>(Token.Value));
    Token = Tokenizer.peekNextToken();
  }

  return Lhs;
}

std::unique_ptr<ast::Expr> parseSum(lexer::Tokenizer &Tokenizer) {
  auto Lhs = parseTerm(Tokenizer);

  auto Token = Tokenizer.peekNextToken();
  while (isOperator(Token, lexer::OperatorType::Add) ||
         isOperator(Token, lexer::OperatorType::Subtract)) {
    Tokenizer.consumeNextToken();
    auto Rhs = parseTerm(Tokenizer);
    Lhs = std::make_unique<ast::BinaryOperation>(std::move(Lhs), std::move(Rhs),
                                                 std::get<lexer::OperatorType>(Token.Value));
    Token = Tokenizer.peekNextToken();
  }

  return Lhs;
}

std::unique_ptr<ast::Expr> parseTerm(lexer::Tokenizer &Tokenizer) {
  auto Lhs = parseFactor(Tokenizer);

  auto Token = Tokenizer.peekNextToken();
  while (isOperator(Token, lexer::OperatorType::Multiply) ||
         isOperator(Token, lexer::OperatorType::FloatDivide) ||
         isOperator(Token, lexer::OperatorType::IntegerDivide) ||
         isOperator(Token, lexer::OperatorType::Modulo)) {
    Tokenizer.consumeNextToken();
    auto Rhs = parseFactor(Tokenizer);
    Lhs = std::make_unique<ast::BinaryOperation>(std::move(Lhs), std::move(Rhs),
                                                 std::get<lexer::OperatorType>(Token.Value));
    Token = Tokenizer.peekNextToken();
  }

  return Lhs;
}

std::unique_ptr<ast::Expr> parseFactor(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.peekNextToken();
  if (isOperator(Token, lexer::OperatorType::Add) ||
      isOperator(Token, lexer::OperatorType::Subtract) ||
      isOperator(Token, lexer::OperatorType::BitwiseInvert)) {
    Tokenizer.consumeNextToken();
    auto Factor = parseFactor(Tokenizer);
    return std::make_unique<ast::UnaryOperation>(std::move(Factor), getOperator(Token));
  }

  return parsePower(Tokenizer);
}

std::unique_ptr<ast::Expr> parsePower(lexer::Tokenizer &Tokenizer) {
  auto Primary = parsePrimary(Tokenizer);
  if (!isOperator(Tokenizer.peekNextToken(), lexer::OperatorType::Exponentiate)) {
    return Primary;
  }
  Tokenizer.consumeNextToken();
  auto Factor = parseFactor(Tokenizer);
  return std::make_unique<ast::BinaryOperation>(std::move(Primary), std::move(Factor),
                                                lexer::OperatorType::Exponentiate);
}

std::unique_ptr<ast::Expr> parsePrimary(lexer::Tokenizer &Tokenizer) {
  auto Atom = parseAtom(Tokenizer);
  // TODO: Support chained calls, e.g. f(x, y)(r, s)
  if (isDelimiter(Tokenizer.peekNextToken(), lexer::DelimiterType::LeftParenthesis)) {
    Tokenizer.consumeNextToken();
    auto Token = Tokenizer.peekNextToken();
    auto Arguments = std::vector<std::unique_ptr<ast::Expr>>();
    if (!isDelimiter(Token, lexer::DelimiterType::RightParenthesis)) {
      Arguments = parseArguments(Tokenizer);
    }
    Token = Tokenizer.consumeNextToken();
    if (!isDelimiter(Token, lexer::DelimiterType::RightParenthesis)) {
      throw error::CompyledException("Expected ')' token", Token.Location);
    }
    assert(dynamic_cast<ast::Identifier *>(Atom.get()) && "Function name must be an identifier");
    auto Identifier =
        std::unique_ptr<ast::Identifier>(static_cast<ast::Identifier *>(Atom.release()));
    return std::make_unique<ast::FunctionCall>(std::move(Identifier), std::move(Arguments));
  }

  return Atom;
}

std::unique_ptr<ast::Identifier> parseIdentifier(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.consumeNextToken();
  if (Token.Type != lexer::TokenType::Identifier) {
    throw error::CompyledException("Expected a token identifier.", Token.Location);
  }
  return std::make_unique<ast::Identifier>(std::move(std::get<std::string>(Token.Value)));
}

std::unique_ptr<ast::Expr> parseAtom(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.peekNextToken();
  switch (Token.Type) {
  case compyled::lexer::TokenType::Value: {
    Tokenizer.consumeNextToken();
    if (std::holds_alternative<types::IntegerType>(Token.Value)) {
      return std::make_unique<ast::Value<types::IntegerType>>(
          std::get<types::IntegerType>(Token.Value));
    } else if (std::holds_alternative<types::FloatType>(Token.Value)) {
      return std::make_unique<ast::Value<types::FloatType>>(
          std::get<types::FloatType>(Token.Value));
    } else if (std::holds_alternative<types::BooleanType>(Token.Value)) {
      return std::make_unique<ast::Value<types::BooleanType>>(
          std::get<types::BooleanType>(Token.Value));
    }
    throw error::CompyledException("Unexpected value type", Token.Location);
  }
  case compyled::lexer::TokenType::Identifier:
    return parseIdentifier(Tokenizer);
  case compyled::lexer::TokenType::Delimiter:
    return parseGroup(Tokenizer);
  default:
    throw error::CompyledException("Expected an identifier, literal, or '(' token.",
                                   Token.Location);
  }

  std::unreachable();
}

std::unique_ptr<ast::Expr> parseGroup(lexer::Tokenizer &Tokenizer) {
  auto Token = Tokenizer.consumeNextToken();
  if (!isDelimiter(Token, lexer::DelimiterType::LeftParenthesis)) {
    throw error::CompyledException("Expected '(' token", Token.Location);
  }

  auto Expression = parseExpression(Tokenizer);

  Token = Tokenizer.consumeNextToken();
  if (!isDelimiter(Token, lexer::DelimiterType::RightParenthesis)) {
    throw error::CompyledException("Expected ')' token", Token.Location);
  }

  return Expression;
}

std::vector<std::unique_ptr<ast::Expr>> parseArguments(lexer::Tokenizer &Tokenizer) {
  auto Expression = parseExpression(Tokenizer);
  auto Arguments = std::vector<std::unique_ptr<ast::Expr>>{};
  Arguments.push_back(std::move(Expression));

  while (isDelimiter(Tokenizer.peekNextToken(), lexer::DelimiterType::Comma)) {
    Tokenizer.consumeNextToken();

    const auto IsTrailingComma =
        isDelimiter(Tokenizer.peekNextToken(), lexer::DelimiterType::RightParenthesis);
    if (IsTrailingComma) {
      break;
    }

    Expression = parseExpression(Tokenizer);
    Arguments.push_back(std::move(Expression));
  }

  return Arguments;
}

} // namespace compyled::parser
