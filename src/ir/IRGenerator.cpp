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
#include <llvm/IR/Instruction.h>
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

namespace {

static constexpr unsigned BOOLEAN_WIDTH = 1;
static constexpr unsigned INTEGER_WIDTH = 64;

std::string sourceToModuleName(const std::string_view SourceFileName) {
  return std::filesystem::path(SourceFileName).stem().string();
}

bool isAnyValueFloat(const llvm::Value *Lhs, const llvm::Value *Rhs) {
  return Lhs->getType()->isFloatingPointTy() || Rhs->getType()->isFloatingPointTy();
}

struct ConsistentValues {
  llvm::Value *Lhs;
  llvm::Value *Rhs;
  bool isFloat;
};

ConsistentValues makeConsistentValuesForArithmeticOp(llvm::Value *Lhs, llvm::Value *Rhs,
                                                     llvm::IRBuilder<> &IRBuilder) {
  auto Result = ConsistentValues{.Lhs = Lhs, .Rhs = Rhs, .isFloat = true};
  if (Lhs->getType()->isIntegerTy() && Rhs->getType()->isIntegerTy()) {
    Result.isFloat = false;
    if (Lhs->getType()->isIntegerTy(BOOLEAN_WIDTH) && Rhs->getType()->isIntegerTy(INTEGER_WIDTH)) {
      Result.Lhs = IRBuilder.CreateZExt(Lhs, Rhs->getType());
    } else if (Lhs->getType()->isIntegerTy(INTEGER_WIDTH) &&
               Rhs->getType()->isIntegerTy(BOOLEAN_WIDTH)) {
      Result.Rhs = IRBuilder.CreateZExt(Rhs, Lhs->getType());
    }
  } else if (Lhs->getType()->isFloatingPointTy()) {
    Result.Rhs = IRBuilder.CreateSIToFP(Rhs, Lhs->getType());
  } else if (Rhs->getType()->isFloatingPointTy()) {
    Result.Lhs = IRBuilder.CreateSIToFP(Lhs, Rhs->getType());
  } else {
    throw std::runtime_error("Unexpected types");
  }
  return Result;
}

ConsistentValues makeConsistentValuesForFloatOp(llvm::Value *Lhs, llvm::Value *Rhs,
                                                llvm::IRBuilder<> &IRBuilder) {
  auto Result = ConsistentValues{.Lhs = Lhs, .Rhs = Rhs, .isFloat = true};
  if (Lhs->getType()->isIntegerTy()) {
    Result.Lhs = IRBuilder.CreateSIToFP(Rhs, llvm::Type::getDoubleTy(IRBuilder.getContext()));
  }
  if (Rhs->getType()->isIntegerTy()) {
    Result.Rhs = IRBuilder.CreateSIToFP(Rhs, llvm::Type::getDoubleTy(IRBuilder.getContext()));
  }
  return Result;
}

} // namespace

using namespace ast;

IRGenerator::IRGenerator(const Program *Program)
    : Program_(Program), SymbolTable_(), GlobalScope_(SymbolTable_), Context_(),
      Module_(sourceToModuleName(Program->sourceFileName()), Context_), IRBuilder_(Context_), ST_(),
      LastValue_(), ShouldLoad_(true) {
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

void IRGenerator::visit(const Identifier *Identifier) {
  auto [IdentifierNode, IdentifierAddr] = ST_.at(Identifier->name());
  LastValue_ = {.Node = Identifier,
                .Value = ShouldLoad_ ? loadValue(IdentifierAddr) : IdentifierAddr};
}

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
    auto *AllocInst = IRBuilder_.CreateAlloca(ParamTypes[index], /*ArraySize=*/nullptr,
                                              std::format("{}.addr", ParameterName));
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
  auto [LhsNode, LhsValue] = evaluate(BinaryOperation->lhs());
  auto [RhsNode, RhsValue] = evaluate(BinaryOperation->rhs());

  switch (BinaryOperation->operatorType()) {
  case lexer::OperatorType::BitwiseAnd:
  case lexer::OperatorType::BitwiseOr:
  case lexer::OperatorType::BitwiseXor:
  case lexer::OperatorType::BitwiseInvert:
  case lexer::OperatorType::LeftShift:
  case lexer::OperatorType::RightShift:
  case lexer::OperatorType::LessOrEqual:
  case lexer::OperatorType::GreaterOrEqual:
  case lexer::OperatorType::Less:
  case lexer::OperatorType::Greater:
  case lexer::OperatorType::Equal:
  case lexer::OperatorType::NotEqual:
  case lexer::OperatorType::Assign:
  case lexer::OperatorType::Add: {
    auto ConsistentValues = makeConsistentValuesForArithmeticOp(LhsValue, RhsValue, IRBuilder_);
    const auto Op = ConsistentValues.isFloat ? llvm::Instruction::FAdd : llvm::Instruction::Add;
    LastValue_ = {.Node = BinaryOperation,
                  .Value = IRBuilder_.CreateBinOp(Op, ConsistentValues.Lhs, ConsistentValues.Rhs)};
    break;
  }
  case lexer::OperatorType::Subtract: {
    auto ConsistentValues = makeConsistentValuesForArithmeticOp(LhsValue, RhsValue, IRBuilder_);
    const auto Op = ConsistentValues.isFloat ? llvm::Instruction::FSub : llvm::Instruction::Sub;
    LastValue_ = {.Node = BinaryOperation,
                  .Value = IRBuilder_.CreateBinOp(Op, ConsistentValues.Lhs, ConsistentValues.Rhs)};
    break;
  }
  case lexer::OperatorType::Exponentiate:
  case lexer::OperatorType::Multiply: {
    auto ConsistentValues = makeConsistentValuesForArithmeticOp(LhsValue, RhsValue, IRBuilder_);
    const auto Op = ConsistentValues.isFloat ? llvm::Instruction::FMul : llvm::Instruction::Mul;
    LastValue_ = {.Node = BinaryOperation,
                  .Value = IRBuilder_.CreateBinOp(Op, ConsistentValues.Lhs, ConsistentValues.Rhs)};
    break;
  }
  case lexer::OperatorType::IntegerDivide:
  case lexer::OperatorType::FloatDivide: {
    auto ConsistentValues = makeConsistentValuesForFloatOp(LhsValue, RhsValue, IRBuilder_);
    LastValue_ = {.Node = BinaryOperation,
                  .Value = IRBuilder_.CreateBinOp(llvm::Instruction::FDiv, ConsistentValues.Lhs,
                                                  ConsistentValues.Rhs)};
    break;
  }
  case lexer::OperatorType::Modulo:
  case lexer::OperatorType::LogicalAnd:
  case lexer::OperatorType::LogicalOr:
  default:
    throw std::runtime_error("Invalid binary operator type");
  }
}

// void IRGenerator::visit(const UnaryOperation *UnaryOperation) {
//   switch (UnaryOperation->operatorType()) {
//   case lexer::OperatorType::BitwiseInvert:
//   case lexer::OperatorType::Add:
//   case lexer::OperatorType::Subtract:
//   case lexer::OperatorType::LogicalNot:
//   default:
//     throw std::runtime_error("Invalid unary operator type");
//   }
// }

// void IRGenerator::visit(const Augassign *Augassign) {
//   switch (Augassign->operatorType()) {
//   case lexer::OperatorType::AugassignAdd:
//   case lexer::OperatorType::AugassignSubtract:
//   case lexer::OperatorType::AugassignMultiply:
//   case lexer::OperatorType::AugassignFloatDivide:
//   case lexer::OperatorType::AugassignModulo:
//   case lexer::OperatorType::AugassignBitwiseAnd:
//   case lexer::OperatorType::AugassignBitwiseOr:
//   case lexer::OperatorType::AugassignBitwiseXor:
//   case lexer::OperatorType::AugassignLeftShift:
//   case lexer::OperatorType::AugassignRightShift:
//   case lexer::OperatorType::AugassignExponentiate:
//   case lexer::OperatorType::AugassignIntegerDivide:
//   default:
//     throw std::runtime_error("Invalid augassign operator type");
//   }
// }

// void IRGenerator::visit(const TypedAssignment *TypedAssignment) {}

void IRGenerator::visit(const Assignment *Assignment) {
  auto [RhsNode, RhsValue] = evaluate(Assignment->rhs());
  for (const auto &Lhs : Assignment->lhss()) {
    auto [LhsNode, LhsValue] = evaluateAddress(Lhs.get());
    auto *LhsAllocInst = static_cast<llvm::AllocaInst *>(LhsValue);
    if (LhsAllocInst->getAllocatedType()->isFloatingPointTy() &&
        RhsValue->getType()->isIntegerTy()) {
      RhsValue = IRBuilder_.CreateSIToFP(RhsValue, LhsAllocInst->getAllocatedType());
    }
    assert(LhsAllocInst->getAllocatedType() == RhsValue->getType() &&
           "Lhs and Rhs must have the same type");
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
    IRBuilder_.CreateRet(ExprValue);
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

IRGenerator::NodeAndValue IRGenerator::evaluateAddress(const ast::Expr *Expr) {
  ShouldLoad_ = false;
  evaluate(Expr);
  ShouldLoad_ = true;
  return LastValue_;
}

llvm::Value *IRGenerator::loadValue(llvm::Value *ValueAddr) {
  return IRBuilder_.CreateLoad(static_cast<llvm::AllocaInst *>(ValueAddr)->getAllocatedType(),
                               ValueAddr, ValueAddr->getValueName());
}

} // namespace compyled::ir