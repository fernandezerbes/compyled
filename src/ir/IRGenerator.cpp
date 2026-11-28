#include "IRGenerator.h"

namespace compyled::ir {

using namespace ast;

IRGenerator::IRGenerator(const Program &Program)
    : Program_(Program), SymbolTable_(), GlobalScope_(SymbolTable_) {}

void IRGenerator::visit(const Value<types::IntegerType> *Value) {}

void IRGenerator::visit(const Value<types::FloatType> *Value) {}

void IRGenerator::visit(const Value<types::BooleanType> *Value) {}

void IRGenerator::visit(const ValueType *ValueType) {}

void IRGenerator::visit(const Identifier *Identifier) {}

void IRGenerator::visit(const Parameter *Parameter) {}

void IRGenerator::visit(const FunctionDeclaration *FunctionDeclaration) {
  auto FunctionScope = ScopeTy(SymbolTable_);
  Visitor::visit(FunctionDeclaration);
}

void IRGenerator::visit(const FunctionCall *FunctionCall) {}

void IRGenerator::visit(const BinaryOperation *BinaryOperation) {}

void IRGenerator::visit(const UnaryOperation *UnaryOperation) {}

void IRGenerator::visit(const Augassign *Augassign) {}

void IRGenerator::visit(const TypedAssignment *TypedAssignment) {}

void IRGenerator::visit(const Assignment *Assignment) {}

void IRGenerator::visit(const IfExpr *IfExpr) {}

void IRGenerator::visit(const Block *Block) {}

void IRGenerator::visit(const IfStmt *IfStmt) {}

void IRGenerator::visit(const ElifStmt *ElifStmt) {}

void IRGenerator::visit(const ForStmt *ForStmt) {
  auto ForStmtScope = ScopeTy(SymbolTable_);
  Visitor::visit(ForStmt);
}

void IRGenerator::visit(const WhileStmt *WhileStmt) {}

void IRGenerator::visit(const GlobalStmt *GlobalStmt) {
  // SymbolTable_.insertIntoScope(GlobalScope_)
}

void IRGenerator::visit(const ContinueStmt *ContinueStmt) {}

void IRGenerator::visit(const BreakStmt *BreakStmt) {}

void IRGenerator::visit(const PassStmt *PassStmt) {}

void IRGenerator::visit(const ReturnStmt *ReturnStmt) {}

void IRGenerator::visit(const Program *Program) {}

} // namespace compyled::ir