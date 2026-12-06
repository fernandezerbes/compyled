#pragma once

#include "frontend/AST.h"
#include "frontend/Tokenizer.h"
#include <llvm/ADT/ScopedHashTable.h>
#include <llvm/ADT/StringRef.h>
#include <llvm/IR/Attributes.h>
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Use.h>
#include <llvm/IR/Value.h>
#include <ostream>

namespace compyled::ir {

class IRGenerator : public ast::visitor::Visitor {
  struct NodeAndValue {
    const ast::ASTNode *Node;
    llvm::Value *Value;
  };

  using SymbolTableTy = llvm::ScopedHashTable<llvm::StringRef, NodeAndValue>;
  using ScopeTy = SymbolTableTy::ScopeTy;

  const ast::Program *Program_;
  SymbolTableTy SymbolTable_;
  ScopeTy ModuleScope_;
  llvm::LLVMContext Context_;
  llvm::Module Module_;
  llvm::IRBuilder<> IRBuilder_;
  NodeAndValue LastValue_;
  bool ShouldLoad_;
  llvm::BasicBlock *ContinueTargetBB_;
  llvm::BasicBlock *BreakTargetBB_;

  llvm::Type *astToIrType(const lexer::BaseType Type);
  NodeAndValue evaluate(const ast::Expr *Expr);
  NodeAndValue evaluateAddress(const ast::Expr *Expr);
  void allocateVariable(const ast::Identifier *Identifier, const lexer::BaseType Type);
  llvm::Value *loadValue(llvm::Value *ValueAddr, const std::string_view Name);
  void storeValue(const ast::Expr *Lhs, llvm::Value *RhsValue);
  llvm::Function *makeMainFunction();
  llvm::Value *createBinaryOperation(llvm::Value *Lhs, llvm::Value *Rhs,
                                     const lexer::OperatorType Operator);

  // Emit code for the condition and taken block of an if or elif stmt.
  void emitIfThen(const ast::Expr *Condition, const ast::Block *TakenBlock, const bool HasElseStmt,
                  llvm::BasicBlock *EndBB);
  // If a block in if/elif statements is not terminated, add a branch to the if-end block.
  void branchIfCurrentBBNotTerminated(llvm::BasicBlock *EndBB);

public:
  explicit IRGenerator(const ast::Program *Program);
  ~IRGenerator() override = default;

  void generate();
  void printIR(std::ostream &OStream) const;

  void visit(const ast::Value<types::IntegerType> *Value) override;
  void visit(const ast::Value<types::FloatType> *Value) override;
  void visit(const ast::Value<types::BooleanType> *Value) override;
  // void visit(const ast::ValueType *ValueType) override;
  void visit(const ast::Identifier *Identifier) override;
  // void visit(const ast::Parameter *Parameter) override;
  void visit(const ast::FunctionDeclaration *FunctionDeclaration) override;
  void visit(const ast::FunctionCall *FunctionCall) override;
  void visit(const ast::BinaryOperation *BinaryOperation) override;
  // void visit(const ast::UnaryOperation *UnaryOperation) override;
  void visit(const ast::Augassign *Augassign) override;
  void visit(const ast::TypedAssignment *TypedAssignment) override;
  void visit(const ast::Assignment *Assignment) override;
  // void visit(const ast::IfExpr *IfExpr) override;
  // void visit(const ast::Block *Block) override;
  void visit(const ast::IfStmt *IfStmt) override;
  // void visit(const ast::ElifStmt *ElifStmt) override;
  void visit(const ast::ForStmt *ForStmt) override;
  // void visit(const ast::WhileStmt *WhileStmt) override;
  // void visit(const ast::GlobalStmt *GlobalStmt) override;
  void visit(const ast::ContinueStmt *ContinueStmt) override;
  void visit(const ast::BreakStmt *BreakStmt) override;
  // void visit(const ast::PassStmt *PassStmt) override;
  void visit(const ast::ReturnStmt *ReturnStmt) override;
  void visit(const ast::Program *Program) override;
};

} // namespace compyled::ir