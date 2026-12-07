#pragma once

#include "Tokenizer.h"
#include "frontend/Types.h"
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>
namespace compyled::ast {

namespace visitor {

class Visitor;

}

class ASTNode {
public:
  virtual ~ASTNode() = default;

  virtual void accept(visitor::Visitor *Visitor) const;
};

class Stmt : public ASTNode {
public:
  ~Stmt() override = default;

  void accept(visitor::Visitor *Visitor) const override;
};

class Expr : public Stmt {
public:
  ~Expr() override = default;

  void accept(visitor::Visitor *Visitor) const override;
};

template <typename T> class Value : public Expr {
public:
  using Type = T;

  explicit Value(T Value);
  ~Value() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  T get() const;

private:
  T Value_;
};

class ValueType : public ASTNode {
public:
  explicit ValueType(const lexer::BaseType Type);
  ~ValueType() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  lexer::BaseType get() const;

private:
  lexer::BaseType Type_;
};

class Identifier : public Expr {
public:
  explicit Identifier(std::string &&Name);
  ~Identifier() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  const std::string_view name() const;

private:
  std::string Name_;
};

class Parameter : public ASTNode {
public:
  Parameter(std::unique_ptr<Identifier> &&Name, std::unique_ptr<ValueType> &&Type,
            std::unique_ptr<Expr> &&Default);
  ~Parameter() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  const Identifier *name() const;
  const ValueType *type() const;
  const Expr *defaultValue() const;

private:
  std::unique_ptr<Identifier> Name_;
  std::unique_ptr<ValueType> Type_;
  std::unique_ptr<Expr> Default_;
};

class Block : public Stmt {
public:
  explicit Block(std::vector<std::unique_ptr<Stmt>> &&Statements);
  ~Block() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  std::span<const std::unique_ptr<Stmt>> statements() const;
  bool lacksReturnStmt() const;
  void addReturnStmt();

private:
  std::vector<std::unique_ptr<Stmt>> Statements_;
};

class FunctionDeclaration : public Stmt {
public:
  FunctionDeclaration(std::unique_ptr<Identifier> &&Name,
                      std::vector<std::unique_ptr<Parameter>> &&Parameters,
                      std::unique_ptr<ValueType> &&ReturnType, std::unique_ptr<Block> &&Body);
  ~FunctionDeclaration() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  Identifier *name() const;
  std::span<const std::unique_ptr<Parameter>> parameters() const;
  ValueType *returnType() const;
  Block *body() const;

private:
  std::unique_ptr<Identifier> Name_;
  std::vector<std::unique_ptr<Parameter>> Parameters_;
  std::unique_ptr<ValueType> ReturnType_;
  std::unique_ptr<Block> Body_;
};

class FunctionCall : public Expr {
public:
  FunctionCall(std::unique_ptr<Identifier> &&FunctionName,
               std::vector<std::unique_ptr<Expr>> &&Arguments);
  ~FunctionCall() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  Identifier *functionName() const;
  std::span<const std::unique_ptr<Expr>> arguments() const;

private:
  std::unique_ptr<Identifier> FunctionName_;
  std::vector<std::unique_ptr<Expr>> Arguments_;
};

class BinaryOperation : public Expr {
public:
  BinaryOperation(std::unique_ptr<Expr> &&Lhs, std::unique_ptr<Expr> &&Rhs,
                  const lexer::OperatorType Operator);
  ~BinaryOperation() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  Expr *lhs() const;
  Expr *rhs() const;
  lexer::OperatorType operatorType() const;

private:
  std::unique_ptr<Expr> Lhs_;
  std::unique_ptr<Expr> Rhs_;
  const lexer::OperatorType Operator_;
};

class UnaryOperation : public Expr {
public:
  UnaryOperation(std::unique_ptr<Expr> &&Rhs, const lexer::OperatorType Operator);
  ~UnaryOperation() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  Expr *rhs() const;
  lexer::OperatorType operatorType() const;

private:
  std::unique_ptr<Expr> Rhs_;
  const lexer::OperatorType Operator_;
};

class Augassign : public Stmt {
public:
  Augassign(std::unique_ptr<Expr> &&Lhs, std::unique_ptr<Expr> &&Rhs,
            const lexer::OperatorType Operator);
  ~Augassign() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  Expr *lhs() const;
  Expr *rhs() const;
  lexer::OperatorType operatorType() const;

private:
  std::unique_ptr<Expr> Lhs_;
  std::unique_ptr<Expr> Rhs_;
  const lexer::OperatorType Operator_;
};

class TypedAssignment : public Stmt {
public:
  TypedAssignment(std::unique_ptr<Expr> &&Lhs, std::unique_ptr<Expr> &&Rhs,
                  std::unique_ptr<ValueType> &&Type);
  ~TypedAssignment() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  Expr *lhs() const;
  Expr *rhs() const;
  ValueType *type() const;

private:
  std::unique_ptr<Expr> Lhs_;
  std::unique_ptr<Expr> Rhs_;
  std::unique_ptr<ValueType> Type_;
};

class Assignment : public Stmt {
public:
  Assignment(std::vector<std::unique_ptr<Expr>> &&Lhss, std::unique_ptr<Expr> &&Rhs);
  ~Assignment() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  std::span<const std::unique_ptr<Expr>> lhss() const;
  Expr *rhs() const;

private:
  std::vector<std::unique_ptr<Expr>> Lhss_;
  std::unique_ptr<Expr> Rhs_;
};

class IfExpr : public Expr {
public:
  IfExpr(std::unique_ptr<Expr> &&Condition, std::unique_ptr<Expr> &&ExprIfTrue,
         std::unique_ptr<Expr> &&ExprIfFalse);
  ~IfExpr() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  Expr *condition() const;
  Expr *exprIfTrue() const;
  Expr *exprIfFalse() const;

private:
  std::unique_ptr<Expr> Condition_;
  std::unique_ptr<Expr> ExprIfTrue_;
  std::unique_ptr<Expr> ExprIfFalse_;
};

class ElifStmt : public Stmt {
public:
  ElifStmt(std::unique_ptr<Expr> &&Condition, std::unique_ptr<Block> &&ElifBlock);
  ~ElifStmt() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  Expr *condition() const;
  Block *elifBlock() const;

private:
  std::unique_ptr<Expr> Condition_;
  std::unique_ptr<Block> ElifBlock_;
};

class IfStmt : public Stmt {
public:
  IfStmt(std::unique_ptr<Expr> &&Condition, std::unique_ptr<Block> &&IfBlock,
         std::vector<std::unique_ptr<ElifStmt>> &&ElifStmts, std::unique_ptr<Block> &&ElseBlock);
  ~IfStmt() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  Expr *condition() const;
  Block *ifBlock() const;
  std::span<const std::unique_ptr<ElifStmt>> elifStmts() const;
  Block *elseBlock() const;

private:
  std::unique_ptr<Expr> Condition_;
  std::unique_ptr<Block> IfBlock_;
  std::vector<std::unique_ptr<ElifStmt>> ElifStmts_;
  std::unique_ptr<Block> ElseBlock_;
};

class ForStmt : public Stmt {
public:
  ForStmt(std::unique_ptr<Identifier> &&LoopVariable, std::unique_ptr<Expr> &&Start,
          std::unique_ptr<Expr> &&Stop, std::unique_ptr<Expr> &&Step,
          std::unique_ptr<Block> &&MainBlock, std::unique_ptr<Block> &&ElseBlock);
  ~ForStmt() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  Identifier *loopVariable() const;
  Expr *start() const;
  Expr *stop() const;
  Expr *step() const;
  Block *block() const;
  Block *elseBlock() const;

private:
  std::unique_ptr<Identifier> LoopVariable_;
  std::unique_ptr<Expr> Start_;
  std::unique_ptr<Expr> Stop_;
  std::unique_ptr<Expr> Step_;
  std::unique_ptr<Block> MainBlock_;
  std::unique_ptr<Block> ElseBlock_;
};

class WhileStmt : public Stmt {
public:
  WhileStmt(std::unique_ptr<Expr> &&Condition, std::unique_ptr<Block> &&MainBlock,
            std::unique_ptr<Block> &&ElseBlock);
  ~WhileStmt() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  Expr *condition() const;
  Block *block() const;
  Block *elseBlock() const;

private:
  std::unique_ptr<Expr> Condition_;
  std::unique_ptr<Block> MainBlock_;
  std::unique_ptr<Block> ElseBlock_;
};

class GlobalStmt : public Stmt {
public:
  explicit GlobalStmt(std::vector<std::unique_ptr<Identifier>> Names);
  ~GlobalStmt() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  std::span<const std::unique_ptr<Identifier>> names() const;

private:
  std::vector<std::unique_ptr<Identifier>> Names_;
};

class ContinueStmt : public Stmt {
public:
  ~ContinueStmt() override = default;

  void accept(visitor::Visitor *Visitor) const override;
};

class BreakStmt : public Stmt {
public:
  ~BreakStmt() override = default;

  void accept(visitor::Visitor *Visitor) const override;
};

class PassStmt : public Stmt {
public:
  ~PassStmt() override = default;

  void accept(visitor::Visitor *Visitor) const override;
};

class ReturnStmt : public Stmt {
public:
  explicit ReturnStmt(std::unique_ptr<Expr> &&Expression);
  ~ReturnStmt() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  Expr *expression() const;

private:
  std::unique_ptr<Expr> Expression_;
};

class Program : public ASTNode {
public:
  Program() = default;
  Program(const std::string_view SourceFileName, std::vector<std::unique_ptr<Stmt>> &&Statements);
  ~Program() override = default;

  void accept(visitor::Visitor *Visitor) const override;

  const std::string_view sourceFileName() const;
  std::span<const std::unique_ptr<Stmt>> statements() const;

private:
  std::string SourceFileName_;
  std::vector<std::unique_ptr<Stmt>> Statements_;
};

namespace visitor {

class Visitor {
public:
  virtual ~Visitor() = default;
  virtual void visit(const ASTNode *Node);
  virtual void visit(const Stmt *Stmt);
  virtual void visit(const Expr *Expr);
  virtual void visit(const Value<types::IntegerType> *Value);
  virtual void visit(const Value<types::FloatType> *Value);
  virtual void visit(const Value<types::BooleanType> *Value);
  virtual void visit(const ValueType *ValueType);
  virtual void visit(const Identifier *Identifier);
  virtual void visit(const Parameter *Parameter);
  virtual void visit(const Block *Block);
  virtual void visit(const FunctionDeclaration *FunctionDeclaration);
  virtual void visit(const FunctionCall *FunctionCall);
  virtual void visit(const BinaryOperation *BinaryOperation);
  virtual void visit(const UnaryOperation *UnaryOperation);
  virtual void visit(const Augassign *Augassign);
  virtual void visit(const TypedAssignment *TypedAssignment);
  virtual void visit(const Assignment *Assignment);
  virtual void visit(const IfExpr *IfExpr);
  virtual void visit(const ElifStmt *ElifStmt);
  virtual void visit(const IfStmt *IfStmt);
  virtual void visit(const ForStmt *ForStmt);
  virtual void visit(const WhileStmt *WhileStmt);
  virtual void visit(const GlobalStmt *GlobalStmt);
  virtual void visit(const ContinueStmt *ContinueStmt);
  virtual void visit(const BreakStmt *BreakStmt);
  virtual void visit(const PassStmt *PassStmt);
  virtual void visit(const ReturnStmt *ReturnStmt);
  virtual void visit(const Program *Program);

protected:
  void visitChild(const ASTNode *Node);
};

} // namespace visitor

} // namespace compyled::ast
