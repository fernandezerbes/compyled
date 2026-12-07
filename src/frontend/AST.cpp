#include "AST.h"
#include "Tokenizer.h"
#include "Types.h"
#include <memory>

namespace compyled::ast {

void ASTNode::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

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

const std::string_view Identifier::name() const { return Name_; }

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

bool Block::lacksReturnStmt() const {
  if (Statements_.empty())
    return false;
  auto *LastStmt = Statements_.back().get();
  return !dynamic_cast<ast::ReturnStmt *>(LastStmt) && !dynamic_cast<ast::PassStmt *>(LastStmt);
}

void Block::addReturnStmt() {
  if (lacksReturnStmt()) {
    Statements_.push_back(std::make_unique<ast::ReturnStmt>(nullptr));
  }
}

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

FunctionCall::FunctionCall(std::unique_ptr<Identifier> &&FunctionName,
                           std::vector<std::unique_ptr<Expr>> &&Arguments)
    : FunctionName_(std::move(FunctionName)), Arguments_(std::move(Arguments)) {}

void FunctionCall::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

Identifier *FunctionCall::functionName() const { return FunctionName_.get(); }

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

Expr *IfExpr::condition() const { return Condition_.get(); }

Expr *IfExpr::exprIfTrue() const { return ExprIfTrue_.get(); }

Expr *IfExpr::exprIfFalse() const { return ExprIfFalse_.get(); }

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

void GlobalStmt::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

std::span<const std::unique_ptr<Identifier>> GlobalStmt::names() const { return Names_; }

void ContinueStmt::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

void BreakStmt::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

void PassStmt::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

ReturnStmt::ReturnStmt(std::unique_ptr<Expr> &&Expression) : Expression_(std::move(Expression)) {}

void ReturnStmt::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

Expr *ReturnStmt::expression() const { return Expression_.get(); }

Program::Program(const std::string_view SourceFileName,
                 std::vector<std::unique_ptr<Stmt>> &&Statements)
    : SourceFileName_(SourceFileName), Statements_(std::move(Statements)) {}

void Program::accept(visitor::Visitor *Visitor) const { Visitor->visit(this); }

const std::string_view Program::sourceFileName() const { return SourceFileName_; }

std::span<const std::unique_ptr<Stmt>> Program::statements() const { return Statements_; }

// Explicit instantiations
template class Value<types::IntegerType>;
template class Value<types::FloatType>;
template class Value<types::BooleanType>;

namespace visitor {

void Visitor::visit(const ASTNode *Node) {}

void Visitor::visit(const Stmt *Stmt) {}

void Visitor::visit(const Expr *Expr) {}

void Visitor::visit(const Value<types::IntegerType> *Value) {}

void Visitor::visit(const Value<types::FloatType> *Value) {}

void Visitor::visit(const Value<types::BooleanType> *Value) {}

void Visitor::visit(const ValueType *ValueType) {}

void Visitor::visit(const Identifier *Identifier) {}

void Visitor::visit(const Parameter *Parameter) {
  visitChild(Parameter->name());
  visitChild(Parameter->type());
  if (Parameter->defaultValue()) {
    visitChild(Parameter->defaultValue());
  }
}

void Visitor::visit(const Block *Block) {
  for (const auto &Stmt : Block->statements()) {
    visitChild(Stmt.get());
  }
}

void Visitor::visit(const FunctionDeclaration *FunctionDeclaration) {
  visitChild(FunctionDeclaration->name());
  for (const auto &Parameter : FunctionDeclaration->parameters()) {
    visitChild(Parameter.get());
  }
  visitChild(FunctionDeclaration->returnType());
  visitChild(FunctionDeclaration->body());
}

void Visitor::visit(const FunctionCall *FunctionCall) {
  for (const auto &Argument : FunctionCall->arguments()) {
    visitChild(Argument.get());
  }
}

void Visitor::visit(const BinaryOperation *BinaryOperation) {
  visitChild(BinaryOperation->lhs());
  visitChild(BinaryOperation->rhs());
}

void Visitor::visit(const UnaryOperation *UnaryOperation) { visitChild(UnaryOperation->rhs()); }

void Visitor::visit(const Augassign *Augassign) {
  visitChild(Augassign->lhs());
  visitChild(Augassign->rhs());
}

void Visitor::visit(const TypedAssignment *TypedAssignment) {
  visitChild(TypedAssignment->lhs());
  visitChild(TypedAssignment->rhs());
  visitChild(TypedAssignment->type());
}

void Visitor::visit(const Assignment *Assignment) {
  for (const auto &Lhs : Assignment->lhss()) {
    visitChild(Lhs.get());
  }
  visitChild(Assignment->rhs());
}

void Visitor::visit(const IfExpr *IfExpr) {
  visitChild(IfExpr->condition());
  visitChild(IfExpr->exprIfTrue());
  visitChild(IfExpr->exprIfFalse());
}

void Visitor::visit(const ElifStmt *ElifStmt) {
  visitChild(ElifStmt->condition());
  visitChild(ElifStmt->elifBlock());
}

void Visitor::visit(const IfStmt *IfStmt) {
  visitChild(IfStmt->condition());
  visitChild(IfStmt->ifBlock());
  for (const auto &ElifStmt : IfStmt->elifStmts()) {
    visitChild(ElifStmt.get());
  }
  if (IfStmt->elseBlock()) {
    visitChild(IfStmt->elseBlock());
  }
}

void Visitor::visit(const ForStmt *ForStmt) {
  visitChild(ForStmt->loopVariable());
  if (ForStmt->start()) {
    visitChild(ForStmt->start());
  }
  visitChild(ForStmt->stop());
  if (ForStmt->step()) {
    visitChild(ForStmt->step());
  }
  visitChild(ForStmt->block());
  if (ForStmt->elseBlock()) {
    visitChild(ForStmt->elseBlock());
  }
}

void Visitor::visit(const WhileStmt *WhileStmt) {
  visitChild(WhileStmt->condition());
  visitChild(WhileStmt->block());
  if (WhileStmt->elseBlock()) {
    visitChild(WhileStmt->elseBlock());
  }
}

void Visitor::visit(const GlobalStmt *GlobalStmt) {
  for (const auto &Name : GlobalStmt->names()) {
    visitChild(Name.get());
  }
}

void Visitor::visit(const ContinueStmt *ContinueStmt) {}

void Visitor::visit(const BreakStmt *BreakStmt) {}

void Visitor::visit(const PassStmt *PassStmt) {}

void Visitor::visit(const ReturnStmt *ReturnStmt) {
  if (ReturnStmt->expression()) {
    visitChild(ReturnStmt->expression());
  }
}

void Visitor::visit(const Program *Program) {
  for (const auto &Stmt : Program->statements()) {
    visitChild(Stmt.get());
  }
}

void Visitor::visitChild(const ASTNode *Node) { Node->accept(this); }

} // namespace visitor

} // namespace compyled::ast
