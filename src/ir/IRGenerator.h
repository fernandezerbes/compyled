#pragma once

#include "frontend/AST.h"
#include "frontend/Tokenizer.h"
#include <filesystem>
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
#include <unordered_map>

namespace compyled::ir {

void generateIRFile(llvm::Module &Module, const std::filesystem::path &FilePath);

class IRGenerator : public ast::visitor::Visitor {
public:
  explicit IRGenerator(const ast::Program *Program);
  ~IRGenerator() override = default;

  void generate();
  llvm::Module &getModule();

  void visit(const ast::Value<types::IntegerType> *Value) override;
  void visit(const ast::Value<types::FloatType> *Value) override;
  void visit(const ast::Value<types::BooleanType> *Value) override;
  void visit(const ast::Identifier *Identifier) override;
  void visit(const ast::FunctionDeclaration *FunctionDeclaration) override;
  void visit(const ast::FunctionCall *FunctionCall) override;
  void visit(const ast::BinaryOperation *BinaryOperation) override;
  void visit(const ast::UnaryOperation *UnaryOperation) override;
  void visit(const ast::Augassign *Augassign) override;
  void visit(const ast::TypedAssignment *TypedAssignment) override;
  void visit(const ast::Assignment *Assignment) override;
  void visit(const ast::IfExpr *IfExpr) override;
  void visit(const ast::IfStmt *IfStmt) override;
  void visit(const ast::ForStmt *ForStmt) override;
  void visit(const ast::WhileStmt *WhileStmt) override;
  void visit(const ast::PassStmt *PassStmt) override;
  void visit(const ast::ContinueStmt *ContinueStmt) override;
  void visit(const ast::BreakStmt *BreakStmt) override;
  void visit(const ast::ReturnStmt *ReturnStmt) override;
  void visit(const ast::Program *Program) override;

private:
  using SymbolTableTy = llvm::ScopedHashTable<llvm::StringRef, llvm::Value *>;
  using ScopeTy = SymbolTableTy::ScopeTy;

  llvm::Type *astToIrType(const lexer::BaseType Type);

  llvm::Function *makeMainFunction();
  // Create en external declaration for C's printf function.
  llvm::Function *makePrintFExternalFunction();

  llvm::Value *evaluate(const ast::Expr *Expr);
  llvm::Value *evaluateAddress(const ast::Expr *Expr);
  void allocateVariable(const std::string_view Name, llvm::Type *VariableType);
  llvm::Value *loadValue(llvm::Value *ValueAddr, const std::string_view Name);
  void storeValue(const ast::Expr *Lhs, llvm::Value *RhsValue);

  llvm::Value *createBinaryOperation(llvm::Value *Lhs, llvm::Value *Rhs,
                                     const lexer::OperatorType Operator);
  llvm::Value *selectValue(llvm::Value *ConditionValue, llvm::Value *IfThenValue,
                           llvm::Value *IfElseValue, llvm::BasicBlock *ExprEntryBB,
                           llvm::BasicBlock *IfThenBB, llvm::BasicBlock *IfElseBB,
                           llvm::BasicBlock *IfEndBB);

  // Create a multi-argument call for the Python's built-in print function.
  void createPrintCall(const ast::FunctionCall *FunctionCall);
  // Create True or False values for printing
  llvm::Value *createBooleanString(llvm::Value *BooleanValue);

  // Emit code for the condition and taken block of an if or elif stmt.
  void emitIfThen(const ast::Expr *Condition, const ast::Block *TakenBlock, const bool HasElseStmt,
                  llvm::BasicBlock *EndBB);
  // If a block in if/elif statements is not terminated, add a branch to the if-end block.
  void branchIfCurrentBBNotTerminated(llvm::BasicBlock *EndBB);

  const ast::Program *Program_;
  SymbolTableTy SymbolTable_;
  ScopeTy ModuleScope_;
  llvm::LLVMContext Context_;
  llvm::Module Module_;
  llvm::IRBuilder<> IRBuilder_;
  std::unordered_map<const llvm::Function *, const ast::FunctionDeclaration *> LLVMToASTFunction_;
  llvm::Value *LastValue_;
  bool ShouldLoad_;
  llvm::BasicBlock *ContinueTargetBB_;
  llvm::BasicBlock *BreakTargetBB_;
  bool IsFunctionPassed_;
};

} // namespace compyled::ir