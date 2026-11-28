#include "AST.h"
#include "Tokenizer.h"
#include "Types.h"

namespace compyled::ast {

void Stmt::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); };

void Expr::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); };

template <typename T> Value<T>::Value(T Value) : Value_(Value) {}

template <typename T> void Value<T>::accept(visitor::Visitor *Visitor) const {
  Visitor->visit(this);
}

template <typename T> T Value<T>::get() const { return Value_; }

ValueType::ValueType(const lexer::BaseType Type) : Type_(Type) {}

void ValueType::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

lexer::BaseType ValueType::get() const { return Type_; }

Identifier::Identifier(std::string &&Name) : Name_(std::move(Name)) {}

void Identifier::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

std::string Identifier::name() const { return Name_; }

Parameter::Parameter(std::unique_ptr<Identifier> &&Name, std::unique_ptr<ValueType> &&Type,
                     std::unique_ptr<Expr> &&Default)
    : Name_(std::move(Name)), Type_(std::move(Type)), Default_(std::move(Default)) {}

void Parameter::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

const Identifier *Parameter::name() const { return Name_.get(); }

const ValueType *Parameter::type() const { return Type_.get(); }

const Expr *Parameter::defaultValue() const { return Default_.get(); }

Block::Block(std::vector<std::unique_ptr<Stmt>> &&Statements)
    : Statements_(std::move(Statements)) {}

void Block::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

std::span<const std::unique_ptr<Stmt>> Block::statements() const { return Statements_; }

FunctionDeclaration::FunctionDeclaration(std::unique_ptr<Identifier> &&Name,
                                         std::vector<std::unique_ptr<Parameter>> &&Parameters,
                                         std::unique_ptr<ValueType> &&ReturnType,
                                         std::unique_ptr<Block> &&Body)
    : Name_(std::move(Name)), Parameters_(std::move(Parameters)),
      ReturnType_(std::move(ReturnType)), Body_(std::move(Body)) {}

void FunctionDeclaration::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

Identifier *FunctionDeclaration::name() const { return Name_.get(); }

std::span<const std::unique_ptr<Parameter>> FunctionDeclaration::parameters() const {
  return Parameters_;
}

ValueType *FunctionDeclaration::returnType() const { return ReturnType_.get(); }

Block *FunctionDeclaration::body() const { return Body_.get(); }

FunctionCall::FunctionCall(std::vector<std::unique_ptr<Expr>> &&Arguments)
    : Arguments_(std::move(Arguments)) {}

void FunctionCall::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

std::span<const std::unique_ptr<Expr>> FunctionCall::arguments() const { return Arguments_; }

BinaryOperation::BinaryOperation(std::unique_ptr<Expr> &&Lhs, std::unique_ptr<Expr> &&Rhs,
                                 const lexer::OperatorType Operator)
    : Lhs_(std::move(Lhs)), Rhs_(std::move(Rhs)), Operator_(Operator) {}

void BinaryOperation::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

Expr *BinaryOperation::lhs() const { return Lhs_.get(); }

Expr *BinaryOperation::rhs() const { return Rhs_.get(); }

lexer::OperatorType BinaryOperation::operatorType() const { return Operator_; }

UnaryOperation::UnaryOperation(std::unique_ptr<Expr> &&Rhs, const lexer::OperatorType Operator)
    : Rhs_(std::move(Rhs)), Operator_(Operator) {}

void UnaryOperation::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

Expr *UnaryOperation::rhs() const { return Rhs_.get(); }

lexer::OperatorType UnaryOperation::operatorType() const { return Operator_; }

Augassign::Augassign(std::unique_ptr<Expr> &&Lhs, std::unique_ptr<Expr> &&Rhs,
                     const lexer::OperatorType Operator)
    : Lhs_(std::move(Lhs)), Rhs_(std::move(Rhs)), Operator_(Operator) {}

void Augassign::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

Expr *Augassign::lhs() const { return Lhs_.get(); }

Expr *Augassign::rhs() const { return Rhs_.get(); }

lexer::OperatorType Augassign::operatorType() const { return Operator_; }

TypedAssignment::TypedAssignment(std::unique_ptr<Expr> &&Lhs, std::unique_ptr<Expr> &&Rhs,
                                 std::unique_ptr<ValueType> &&Type)
    : Lhs_(std::move(Lhs)), Rhs_(std::move(Rhs)), Type_(std::move(Type)) {}

void TypedAssignment::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

Expr *TypedAssignment::lhs() const { return Lhs_.get(); }

Expr *TypedAssignment::rhs() const { return Rhs_.get(); }

ValueType *TypedAssignment::type() const { return Type_.get(); }

Assignment::Assignment(std::vector<std::unique_ptr<Expr>> &&Lhss, std::unique_ptr<Expr> &&Rhs)
    : Lhss_(std::move(Lhss)), Rhs_(std::move(Rhs)) {}

void Assignment::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

std::span<const std::unique_ptr<Expr>> Assignment::lhss() const { return Lhss_; }

Expr *Assignment::rhs() const { return Rhs_.get(); }

IfExpr::IfExpr(std::unique_ptr<Expr> &&Condition, std::unique_ptr<Expr> &&ExprIfTrue,
               std::unique_ptr<Expr> &&ExprIfFalse)
    : Condition_(std::move(Condition)), ExprIfTrue_(std::move(ExprIfTrue)),
      ExprIfFalse_(std::move(ExprIfFalse)) {}

void IfExpr::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

Expr *IfExpr::exprIfTrue() const { return ExprIfTrue_.get(); }

Expr *IfExpr::exprIfFalse() const { return ExprIfFalse_.get(); }

Expr *IfExpr::condition() const { return Condition_.get(); }

ElifStmt::ElifStmt(std::unique_ptr<Expr> &&Condition, std::unique_ptr<Block> &&ElifBlock)
    : Condition_(std::move(Condition)), ElifBlock_(std::move(ElifBlock)) {}

void ElifStmt::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

Expr *ElifStmt::condition() const { return Condition_.get(); }

Block *ElifStmt::elifBlock() const { return ElifBlock_.get(); }

IfStmt::IfStmt(std::unique_ptr<Expr> &&Condition, std::unique_ptr<Block> &&IfBlock,
               std::vector<std::unique_ptr<ElifStmt>> &&ElifStmts,
               std::unique_ptr<Block> &&ElseBlock)
    : Condition_(std::move(Condition)), IfBlock_(std::move(IfBlock)),
      ElifStmts_(std::move(ElifStmts)), ElseBlock_(std::move(ElseBlock)) {}

void IfStmt::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

Expr *IfStmt::condition() const { return Condition_.get(); }

Block *IfStmt::ifBlock() const { return IfBlock_.get(); }

std::span<const std::unique_ptr<ElifStmt>> IfStmt::elifStmts() const { return ElifStmts_; }

Block *IfStmt::elseBlock() const { return ElseBlock_.get(); }

ForStmt::ForStmt(std::unique_ptr<Identifier> &&LoopVariable, std::unique_ptr<Expr> &&Start,
                 std::unique_ptr<Expr> &&Stop, std::unique_ptr<Expr> &&Step,
                 std::unique_ptr<Block> &&MainBlock, std::unique_ptr<Block> &&ElseBlock)
    : LoopVariable_(std::move(LoopVariable)), Start_(std::move(Start)), Stop_(std::move(Stop)),
      Step_(std::move(Step)), MainBlock_(std::move(MainBlock)), ElseBlock_(std::move(ElseBlock)) {}

void ForStmt::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

Identifier *ForStmt::loopVariable() const { return LoopVariable_.get(); }

Expr *ForStmt::start() const { return Start_.get(); }

Expr *ForStmt::stop() const { return Stop_.get(); }

Expr *ForStmt::step() const { return Step_.get(); }

Block *ForStmt::block() const { return MainBlock_.get(); }

Block *ForStmt::elseBlock() const { return ElseBlock_.get(); }

WhileStmt::WhileStmt(std::unique_ptr<Expr> &&Condition, std::unique_ptr<Block> &&MainBlock,
                     std::unique_ptr<Block> &&ElseBlock)
    : Condition_(std::move(Condition)), MainBlock_(std::move(MainBlock)),
      ElseBlock_(std::move(ElseBlock)) {}

void WhileStmt::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

Expr *WhileStmt::condition() const { return Condition_.get(); }

Block *WhileStmt::block() const { return MainBlock_.get(); }

Block *WhileStmt::elseBlock() const { return ElseBlock_.get(); }

GlobalStmt::GlobalStmt(std::vector<std::unique_ptr<Identifier>> Names) : Names_(std::move(Names)) {}

std::span<const std::unique_ptr<Identifier>> GlobalStmt::names() const { return Names_; }

void GlobalStmt::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

void PassStmt::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

void BreakStmt::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

void ContinueStmt::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

ReturnStmt::ReturnStmt(std::unique_ptr<Expr> &&Expression) : Expression_(std::move(Expression)) {}

Expr *ReturnStmt::expression() const { return Expression_.get(); }

void ReturnStmt::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

Program::Program(std::vector<std::unique_ptr<Stmt>> &&Statements)
    : Statements_(std::move(Statements)) {}

void Program::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

std::span<const std::unique_ptr<Stmt>> Program::statements() const { return Statements_; }

// Explicit instantiations
template class Value<types::IntegerType>;
template class Value<types::FloatType>;
template class Value<types::BooleanType>;

namespace visitor {

void Visitor::visit(const Stmt *Stmt) {}

void Visitor::visit(const Expr *Expr) {}

void Visitor::visit(const Value<types::IntegerType> *Value) {}

void Visitor::visit(const Value<types::FloatType> *Value) {}

void Visitor::visit(const Value<types::BooleanType> *Value) {}

void Visitor::visit(const ValueType *ValueType) {}

void Visitor::visit(const Identifier *Identifier) {}

void Visitor::visit(const Parameter *Parameter) {
  Parameter->name()->accept(this);
  Parameter->type()->accept(this);
  if (Parameter->defaultValue()) {
    Parameter->defaultValue()->accept(this);
  }
}

void Visitor::visit(const FunctionDeclaration *FunctionDeclaration) {
  FunctionDeclaration->name()->accept(this);
  for (const auto &Parameter : FunctionDeclaration->parameters()) {
    Parameter->accept(this);
  }
  FunctionDeclaration->returnType()->accept(this);
  FunctionDeclaration->body()->accept(this);
}

void Visitor::visit(const FunctionCall *FunctionCall) {
  for (const auto &Argument : FunctionCall->arguments()) {
    Argument->accept(this);
  }
}

void Visitor::visit(const BinaryOperation *BinaryOperation) {
  BinaryOperation->lhs()->accept(this);
  BinaryOperation->rhs()->accept(this);
}

void Visitor::visit(const UnaryOperation *UnaryOperation) { UnaryOperation->rhs()->accept(this); }

void Visitor::visit(const Augassign *Augassign) {
  Augassign->lhs()->accept(this);
  Augassign->rhs()->accept(this);
}

void Visitor::visit(const TypedAssignment *TypedAssignment) {
  TypedAssignment->lhs()->accept(this);
  TypedAssignment->rhs()->accept(this);
  TypedAssignment->type()->accept(this);
}

void Visitor::visit(const Assignment *Assignment) {
  for (const auto &Lhs : Assignment->lhss()) {
    Lhs.get()->accept(this);
  }
  Assignment->rhs()->accept(this);
}

void Visitor::visit(const IfExpr *IfExpr) {
  IfExpr->condition()->accept(this);
  IfExpr->exprIfTrue()->accept(this);
  IfExpr->exprIfFalse()->accept(this);
}

void Visitor::visit(const Block *Block) {
  for (const auto &Stmt : Block->statements()) {
    Stmt.get()->accept(this);
  }
}

void Visitor::visit(const IfStmt *IfStmt) {
  IfStmt->condition()->accept(this);
  IfStmt->ifBlock()->accept(this);
  for (const auto &ElifStmt : IfStmt->elifStmts()) {
    ElifStmt.get()->accept(this);
  }
  if (IfStmt->elseBlock()) {
    IfStmt->elseBlock()->accept(this);
  }
}

void Visitor::visit(const ElifStmt *ElifStmt) {
  ElifStmt->condition()->accept(this);
  ElifStmt->elifBlock()->accept(this);
}

void Visitor::visit(const ForStmt *ForStmt) {
  ForStmt->loopVariable()->accept(this);
  if (ForStmt->start()) {
    ForStmt->start()->accept(this);
  }
  ForStmt->stop()->accept(this);
  if (ForStmt->step()) {
    ForStmt->step()->accept(this);
  }
  ForStmt->block()->accept(this);
  if (ForStmt->elseBlock()) {
    ForStmt->elseBlock()->accept(this);
  }
}

void Visitor::visit(const WhileStmt *WhileStmt) {
  WhileStmt->condition()->accept(this);
  WhileStmt->block()->accept(this);
  if (WhileStmt->elseBlock()) {
    WhileStmt->elseBlock()->accept(this);
  }
}

void Visitor::visit(const GlobalStmt *GlobalStmt) {
  for (const auto &Name : GlobalStmt->names()) {
    Name.get()->accept(this);
  }
}

void Visitor::visit(const ContinueStmt *ContinueStmt) {}

void Visitor::visit(const BreakStmt *BreakStmt) {}

void Visitor::visit(const PassStmt *PassStmt) {}

void Visitor::visit(const ReturnStmt *ReturnStmt) {
  if (ReturnStmt->expression()) {
    ReturnStmt->expression()->accept(this);
  }
}

void Visitor::visit(const Program *Program) {
  for (const auto &Stmt : Program->statements()) {
    Stmt.get()->accept(this);
  }
}

} // namespace visitor

} // namespace compyled::ast
