#include "IRGenerator.h"
#include "frontend/AST.h"
#include "frontend/Tokenizer.h"
#include <cassert>
#include <filesystem>
#include <format>
#include <llvm/ADT/ArrayRef.h>
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constant.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Value.h>
#include <llvm/IR/Verifier.h>
#include <llvm/Support/raw_os_ostream.h>
#include <llvm/Support/raw_ostream.h>
#include <ranges>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

namespace compyled::ir {

namespace detail {

std::string sourceToModuleName(const std::string_view SourceFileName) {
  return std::filesystem::path(SourceFileName).stem().string();
}

} // namespace detail

using namespace ast;

IRGenerator::IRGenerator(const Program *Program)
    : Program_(Program), SymbolTable_(), GlobalScope_(SymbolTable_), Context_(),
      Module_(detail::sourceToModuleName(Program->sourceFileName()), Context_),
      IRBuilder_(Context_), ST_(), LastValue_() {
  Module_.setSourceFileName(Program->sourceFileName());
}

void IRGenerator::generate() { visitChild(Program_); }

void IRGenerator::printIR(std::ostream &OStream) const {
  auto LLVMOStream = llvm::raw_os_ostream(OStream);
  Module_.print(LLVMOStream, nullptr);
}

void IRGenerator::visit(const Value<types::IntegerType> *Value) {
  LastValue_ = {.Node = Value, .Value = IRBuilder_.getInt64(Value->get())};
}

void IRGenerator::visit(const Value<types::FloatType> *Value) {
  auto *FPType = llvm::Type::getDoubleTy(Context_);
  LastValue_ = {.Node = Value, .Value = llvm::ConstantFP::get(FPType, Value->get())};
}

void IRGenerator::visit(const Value<types::BooleanType> *Value) {
  LastValue_ = {.Node = Value, .Value = IRBuilder_.getInt1(Value->get())};
}

// void IRGenerator::visit(const ValueType *ValueType) {}

void IRGenerator::visit(const Identifier *Identifier) { LastValue_ = ST_.at(Identifier->name()); }

// void IRGenerator::visit(const Parameter *Parameter) {}

void IRGenerator::visit(const FunctionDeclaration *FunctionDeclaration) {
  auto FunctionScope = ScopeTy(SymbolTable_);

  auto ParamTypes = std::vector<llvm::Type *>{};
  ParamTypes.reserve(FunctionDeclaration->parameters().size());
  for (const auto &Parameter : FunctionDeclaration->parameters()) {
    ParamTypes.push_back(astToIrType(Parameter->type()->get()));
  }

  auto *ReturnType = astToIrType(FunctionDeclaration->returnType()->get());
  auto *FunctionType = llvm::FunctionType::get(ReturnType, ParamTypes, /*isVarArg*/ false);
  const auto FunctionName = FunctionDeclaration->name()->name();
  auto *Function = llvm::Function::Create(
      FunctionType, llvm::Function::LinkageTypes::ExternalLinkage, FunctionName, Module_);

  auto *EntryBB =
      llvm::BasicBlock::Create(Context_, std::format("{}-entry", FunctionName), Function);
  IRBuilder_.SetInsertPoint(EntryBB);

  for (const auto &[index, Parameter] : FunctionDeclaration->parameters() | std::views::enumerate) {
    auto *Argument = Function->getArg(index);
    const auto &ParameterName = Parameter->name()->name();
    Argument->setName(ParameterName);
    auto *AllocInst =
        IRBuilder_.CreateAlloca(ParamTypes[index], /*ArraySize=*/nullptr, ParameterName);
    ST_.emplace(ParameterName, NodeAndValue{.Node = Parameter.get(), .Value = AllocInst});
    IRBuilder_.CreateStore(Argument, AllocInst);
  }

  visitChild(FunctionDeclaration->body());

  const auto HasErrors = llvm::verifyFunction(*Function, &llvm::errs());
  if (HasErrors) {
    throw std::runtime_error("Function has errors");
  }
}

// void IRGenerator::visit(const FunctionCall *FunctionCall) {}

void IRGenerator::visit(const BinaryOperation *BinaryOperation) {
  visitChild(BinaryOperation->rhs());
  auto [RhsNode, RhsValue] = evaluate(BinaryOperation->lhs());
  auto [LhsNode, LhsValue] = evaluate(BinaryOperation->rhs());
  LastValue_ = {.Node = BinaryOperation, .Value = IRBuilder_.CreateAdd(LhsValue, RhsValue)};
}

// void IRGenerator::visit(const UnaryOperation *UnaryOperation) {}

// void IRGenerator::visit(const Augassign *Augassign) {}

// void IRGenerator::visit(const TypedAssignment *TypedAssignment) {}

void IRGenerator::visit(const Assignment *Assignment) {
  auto [RhsNode, RhsValue] = evaluate(Assignment->rhs());
  for (const auto &Lhs : Assignment->lhss()) {
    auto [LhsNode, LhsValue] = evaluate(Lhs.get());
    IRBuilder_.CreateStore(RhsValue, LhsValue);
  }
}

// void IRGenerator::visit(const IfExpr *IfExpr) {}

// void IRGenerator::visit(const Block *Block) {}

// void IRGenerator::visit(const IfStmt *IfStmt) {}

// void IRGenerator::visit(const ElifStmt *ElifStmt) {}

// void IRGenerator::visit(const ForStmt *ForStmt) {
//   auto ForStmtScope = ScopeTy(SymbolTable_);
//   Visitor::visit(ForStmt);
// }

// void IRGenerator::visit(const WhileStmt *WhileStmt) {}

// void IRGenerator::visit(const GlobalStmt *GlobalStmt) {
//   // SymbolTable_.insertIntoScope(GlobalScope_)
// }

// void IRGenerator::visit(const ContinueStmt *ContinueStmt) {}

// void IRGenerator::visit(const BreakStmt *BreakStmt) {}

// void IRGenerator::visit(const PassStmt *PassStmt) {}

void IRGenerator::visit(const ReturnStmt *ReturnStmt) {
  if (ReturnStmt->expression()) {
    auto [ExprNode, ExprValue] = evaluate(ReturnStmt->expression());
    // Important: the load type must be the type of the allocated value.
    // ReturnValue->getType() returns the value of the pointer to the allocation.
    // TODO: Return value is not always an allocation!
    auto *LoadedValue = IRBuilder_.CreateLoad(
        static_cast<llvm::AllocaInst *>(ExprValue)->getAllocatedType(), ExprValue);
    IRBuilder_.CreateRet(LoadedValue);
  } else {
    IRBuilder_.CreateRetVoid();
  }
}

// void IRGenerator::visit(const Program *Program) {}

llvm::Type *IRGenerator::astToIrType(const lexer::BaseType Type) {
  switch (Type) {
  case lexer::BaseType::Boolean:
    return llvm::Type::getInt1Ty(Context_);
  case lexer::BaseType::Integer:
    return llvm::Type::getInt64Ty(Context_);
  case lexer::BaseType::Float:
    return llvm::Type::getDoubleTy(Context_);
  case lexer::BaseType::None:
    return llvm::Type::getVoidTy(Context_);
  default:
    throw std::runtime_error("Unsupported base type");
  }

  std::unreachable();
}

IRGenerator::NodeAndValue IRGenerator::evaluate(const ast::Expr *Expr) {
  LastValue_ = {};
  visitChild(Expr);
  return LastValue_;
}

} // namespace compyled::ir