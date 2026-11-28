#pragma once

#include "frontend/AST.h"
#include <llvm/ADT/ScopedHashTable.h>
#include <llvm/ADT/StringRef.h>

namespace compyled::ir {

class IRGenerator : public ast::visitor::Visitor {
  using SymbolTableTy = llvm::ScopedHashTable<llvm::StringRef, ast::ASTNode *>;
  using ScopeTy = SymbolTableTy::ScopeTy;

  const ast::Program &Program_;
  SymbolTableTy SymbolTable_;
  ScopeTy GlobalScope_;

public:
  explicit IRGenerator(const ast::Program &Program);
  ~IRGenerator() override = default;

  void visit(const ast::Value<types::IntegerType> *Value) override;
  void visit(const ast::Value<types::FloatType> *Value) override;
  void visit(const ast::Value<types::BooleanType> *Value) override;
  void visit(const ast::ValueType *ValueType) override;
  void visit(const ast::Identifier *Identifier) override;
  void visit(const ast::Parameter *Parameter) override;
  void visit(const ast::FunctionDeclaration *FunctionDeclaration) override;
  void visit(const ast::FunctionCall *FunctionCall) override;
  void visit(const ast::BinaryOperation *BinaryOperation) override;
  void visit(const ast::UnaryOperation *UnaryOperation) override;
  void visit(const ast::Augassign *Augassign) override;
  void visit(const ast::TypedAssignment *TypedAssignment) override;
  void visit(const ast::Assignment *Assignment) override;
  void visit(const ast::IfExpr *IfExpr) override;
  void visit(const ast::Block *Block) override;
  void visit(const ast::IfStmt *IfStmt) override;
  void visit(const ast::ElifStmt *ElifStmt) override;
  void visit(const ast::ForStmt *ForStmt) override;
  void visit(const ast::WhileStmt *WhileStmt) override;
  void visit(const ast::GlobalStmt *GlobalStmt) override;
  void visit(const ast::ContinueStmt *ContinueStmt) override;
  void visit(const ast::BreakStmt *BreakStmt) override;
  void visit(const ast::PassStmt *PassStmt) override;
  void visit(const ast::ReturnStmt *ReturnStmt) override;
  void visit(const ast::Program *Program) override;
};

} // namespace compyled::ir