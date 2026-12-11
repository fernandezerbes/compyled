#include "IRGenerator.h"
#include "frontend/AST.h"
#include "frontend/Tokenizer.h"
#include <cassert>
#include <filesystem>
#include <format>
#include <llvm/ADT/ArrayRef.h>
#include <llvm/ADT/StringRef.h>
#include <llvm/ADT/Twine.h>
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constant.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/GlobalVariable.h>
#include <llvm/IR/InstrTypes.h>
#include <llvm/IR/Instruction.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/Intrinsics.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Value.h>
#include <llvm/IR/Verifier.h>
#include <llvm/Support/raw_os_ostream.h>
#include <llvm/Support/raw_ostream.h>
#include <ranges>
#include <stdexcept>
#include <string>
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
  bool anyFloat;
};

ConsistentValues makeConsistentValuesForArithmeticOp(llvm::Value *Lhs, llvm::Value *Rhs,
                                                     llvm::IRBuilder<> &IRBuilder) {
  auto Result = ConsistentValues{.Lhs = Lhs, .Rhs = Rhs, .anyFloat = true};
  if (Lhs->getType()->isIntegerTy() && Rhs->getType()->isIntegerTy()) {
    Result.anyFloat = false;
    if (Lhs->getType()->isIntegerTy(BOOLEAN_WIDTH) && Rhs->getType()->isIntegerTy(INTEGER_WIDTH)) {
      Result.Lhs = IRBuilder.CreateZExt(Lhs, Rhs->getType(), Lhs->getName() + ".zext");
    } else if (Lhs->getType()->isIntegerTy(INTEGER_WIDTH) &&
               Rhs->getType()->isIntegerTy(BOOLEAN_WIDTH)) {
      Result.Rhs = IRBuilder.CreateZExt(Rhs, Lhs->getType(), Rhs->getName() + ".zext");
    }
  } else if (Lhs->getType()->isFloatingPointTy()) {
    if (Rhs->getType()->isIntegerTy(INTEGER_WIDTH)) {
      Result.Rhs = IRBuilder.CreateSIToFP(Rhs, Lhs->getType(), Rhs->getName() + ".fp");
    } else if (Rhs->getType()->isIntegerTy(BOOLEAN_WIDTH)) {
      Result.Rhs = IRBuilder.CreateUIToFP(Rhs, Lhs->getType(), Rhs->getName() + ".fp");
    } else if (!Rhs->getType()->isFloatingPointTy()) {
      assert(false && "Unsupported Rhs type.");
    }
  } else if (Rhs->getType()->isFloatingPointTy()) {
    if (Lhs->getType()->isIntegerTy(INTEGER_WIDTH)) {
      Result.Lhs = IRBuilder.CreateSIToFP(Lhs, Rhs->getType(), Lhs->getName() + ".fp");
    } else if (Lhs->getType()->isIntegerTy(BOOLEAN_WIDTH)) {
      Result.Lhs = IRBuilder.CreateUIToFP(Lhs, Rhs->getType(), Lhs->getName() + ".fp");
    } else if (!Lhs->getType()->isFloatingPointTy()) {
      assert(false && "Unsupported Lhs type.");
    }
  } else {
    assert(false && "Unsupported types.");
  }
  return Result;
}

ConsistentValues makeConsistentValuesForFloatOp(llvm::Value *Lhs, llvm::Value *Rhs,
                                                llvm::IRBuilder<> &IRBuilder) {
  auto Result = ConsistentValues{.Lhs = Lhs, .Rhs = Rhs, .anyFloat = true};
  if (Lhs->getType()->isIntegerTy()) {
    Result.Lhs = IRBuilder.CreateSIToFP(Lhs, llvm::Type::getDoubleTy(IRBuilder.getContext()),
                                        Lhs->getName() + ".fp");
  }
  if (Rhs->getType()->isIntegerTy()) {
    Result.Rhs = IRBuilder.CreateSIToFP(Rhs, llvm::Type::getDoubleTy(IRBuilder.getContext()),
                                        Lhs->getName() + ".fp");
  }
  return Result;
}

} // namespace

using namespace ast;

void generateIRFile(llvm::Module &Module, const std::filesystem::path &FilePath) {
  auto ErrorCode = std::error_code();
  auto LLVMFileStream = llvm::raw_fd_ostream(FilePath.c_str(), ErrorCode);
  if (ErrorCode) {
    throw std::runtime_error("Could not create LLVM IR file");
  }
  Module.print(LLVMFileStream, nullptr);
  LLVMFileStream.flush();
}

IRGenerator::IRGenerator(const Program *Program)
    : Program_(Program), SymbolTable_(), ModuleScope_(SymbolTable_), Context_(),
      Module_(sourceToModuleName(Program->sourceFileName()), Context_), IRBuilder_(Context_),
      LLVMToASTFunction_(), LastValue_(), ShouldLoad_(true), ContinueTargetBB_(nullptr),
      BreakTargetBB_(nullptr), IsFunctionPassed_(false) {
  Module_.setSourceFileName(Program->sourceFileName());
}

void IRGenerator::generate() {
  visitChild(Program_);
  const auto HasErrors = llvm::verifyModule(Module_, &llvm::errs());
  if (HasErrors) {
    throw std::runtime_error("Module has errors");
  }
}

llvm::Module &IRGenerator::getModule() { return Module_; }

void IRGenerator::visit(const Value<types::IntegerType> *Value) {
  LastValue_ = IRBuilder_.getInt64(Value->get());
}

void IRGenerator::visit(const Value<types::FloatType> *Value) {
  auto *FPType = llvm::Type::getDoubleTy(Context_);
  LastValue_ = llvm::ConstantFP::get(FPType, Value->get());
}

void IRGenerator::visit(const Value<types::BooleanType> *Value) {
  LastValue_ = IRBuilder_.getInt1(Value->get());
}

void IRGenerator::visit(const Identifier *Identifier) {
  auto *IdentifierAddr = SymbolTable_.lookup(Identifier->name());
  LastValue_ = ShouldLoad_ ? loadValue(IdentifierAddr, Identifier->name()) : IdentifierAddr;
}

void IRGenerator::visit(const FunctionDeclaration *FunctionDeclaration) {
  auto *StartInsertionPoint = IRBuilder_.GetInsertBlock();
  auto FunctionScope = ScopeTy(SymbolTable_);

  auto ParamTypes = std::vector<llvm::Type *>{};
  ParamTypes.reserve(FunctionDeclaration->parameters().size());
  for (const auto &Parameter : FunctionDeclaration->parameters()) {
    ParamTypes.push_back(astToIrType(Parameter->type()->get()));
  }

  auto *ReturnType = astToIrType(FunctionDeclaration->returnType()->get());
  auto *FunctionType = llvm::FunctionType::get(ReturnType, ParamTypes, /*isVarArg*/ false);
  const auto &FunctionName = FunctionDeclaration->name()->name();
  auto *Function = llvm::Function::Create(
      FunctionType, llvm::Function::LinkageTypes::ExternalLinkage, FunctionName, Module_);
  SymbolTable_.insertIntoScope(FunctionScope.getParentScope(), FunctionName, Function);
  LLVMToASTFunction_.emplace(Function, FunctionDeclaration);

  auto *EntryBB =
      llvm::BasicBlock::Create(Context_, llvm::StringRef(FunctionName) + ".entry", Function);
  IRBuilder_.SetInsertPoint(EntryBB);

  for (const auto &[index, Parameter] : FunctionDeclaration->parameters() | std::views::enumerate) {
    auto *Argument = Function->getArg(index);
    const auto &ParameterName = Parameter->name()->name();
    Argument->setName(ParameterName);
    auto *AllocInst = IRBuilder_.CreateAlloca(ParamTypes[index], /*ArraySize=*/nullptr,
                                              llvm::StringRef(ParameterName) + ".addr");
    SymbolTable_.insert(ParameterName, AllocInst);
    IRBuilder_.CreateStore(Argument, AllocInst);
  }

  visitChild(FunctionDeclaration->body());

  auto *ReturnBB = IRBuilder_.GetInsertBlock();
  if (EntryBB != ReturnBB) {
    ReturnBB->setName("return");
  }

  if (IsFunctionPassed_) {
    // If the function has a pass, it's just a declaration.
    // Deleting the body makes it a declaration.
    Function->deleteBody();
  }

  const auto HasErrors = llvm::verifyFunction(*Function, &llvm::errs());
  if (HasErrors) {
    throw std::runtime_error(std::format("{} function has errors", FunctionName));
  }

  IRBuilder_.SetInsertPoint(StartInsertionPoint);
  IsFunctionPassed_ = false;
}

void IRGenerator::visit(const FunctionCall *FunctionCall) {
  const auto &FunctionName = FunctionCall->functionName()->name();
  if (FunctionName == "print") {
    createPrintCall(FunctionCall);
  } else {
    auto *FunctionValue = static_cast<llvm::Function *>(SymbolTable_.lookup(FunctionName));
    const auto *FunctionDeclaration = LLVMToASTFunction_.at(FunctionValue);
    assert(FunctionValue->arg_size() == FunctionDeclaration->parameters().size() &&
           "Function value and declaration must have the same number of arguments");

    std::vector<llvm::Value *> Args(FunctionDeclaration->parameters().size());
    for (const auto [Index, Parameter] :
         FunctionDeclaration->parameters() | std::views::enumerate) {
      auto *ArgType = astToIrType(Parameter->type()->get());
      if (Index < FunctionCall->arguments().size()) {
        auto *ArgValue = evaluate(FunctionCall->arguments()[Index].get());
        if (ArgValue->getType()->isIntegerTy() && ArgType->isFloatingPointTy()) {
          if (ArgValue->getType()->isIntegerTy(BOOLEAN_WIDTH)) {
            ArgValue = IRBuilder_.CreateUIToFP(ArgValue, ArgType);
          } else if (ArgValue->getType()->isIntegerTy(INTEGER_WIDTH)) {
            ArgValue = IRBuilder_.CreateSIToFP(ArgValue, ArgType);
          } else {
            assert(false);
          }
        } else if (ArgValue->getType()->isFloatingPointTy() && ArgType->isIntegerTy()) {
          if (ArgType->isIntegerTy(BOOLEAN_WIDTH)) {
            ArgValue = IRBuilder_.CreateFPToUI(ArgValue, ArgType);
          } else if (ArgType->isIntegerTy(INTEGER_WIDTH)) {
            ArgValue = IRBuilder_.CreateFPToSI(ArgValue, ArgType);
          } else {
            assert(false);
          }
        }
        Args[Index] = ArgValue;
      } else {
        assert(Parameter->defaultValue() &&
               "Caller must provide arguments for all non-default parameters");
        Args[Index] = evaluate(Parameter->defaultValue());
      }
    }

    // If a call instruction has a name it must return a value.
    if (FunctionValue->getReturnType() == llvm::Type::getVoidTy(Context_)) {
      LastValue_ = IRBuilder_.CreateCall(FunctionValue, Args);
    } else {
      LastValue_ =
          IRBuilder_.CreateCall(FunctionValue, Args, llvm::StringRef(FunctionName) + ".ret");
    }
  }
}

void IRGenerator::visit(const BinaryOperation *BinaryOperation) {
  auto *LhsValue = evaluate(BinaryOperation->lhs());
  auto *RhsValue = evaluate(BinaryOperation->rhs());
  LastValue_ = createBinaryOperation(LhsValue, RhsValue, BinaryOperation->operatorType());
}

void IRGenerator::visit(const UnaryOperation *UnaryOperation) {
  auto *RhsValue = evaluate(UnaryOperation->rhs());

  switch (UnaryOperation->operatorType()) {
  case lexer::OperatorType::BitwiseInvert: {
    assert(RhsValue->getType()->isIntegerTy() && "Bitwise inversion needs an integral type");
    LastValue_ = IRBuilder_.CreateNot(RhsValue, RhsValue->getName() + ".inv");
    break;
  }
  case lexer::OperatorType::Add: {
    LastValue_ = RhsValue;
    break;
  }
  case lexer::OperatorType::Subtract: {
    llvm::Twine Name = RhsValue->getName() + ".neg";
    if (RhsValue->getType()->isFloatingPointTy()) {
      LastValue_ = IRBuilder_.CreateFNeg(RhsValue, Name);
    } else {
      LastValue_ =
          IRBuilder_.CreateSub(llvm::ConstantInt::get(RhsValue->getType(), 0), RhsValue, Name);
    }
    break;
  }
  case lexer::OperatorType::LogicalNot: {
    // Python semantics for logical not:
    // x > 0 -> False
    // x == 0 -> True
    // x < 0 -> False
    llvm::Twine Name = RhsValue->getName() + ".not";
    if (RhsValue->getType()->isIntegerTy(BOOLEAN_WIDTH)) {
      LastValue_ = IRBuilder_.CreateNot(RhsValue, Name);
    } else if (RhsValue->getType()->isIntegerTy(INTEGER_WIDTH)) {
      LastValue_ = IRBuilder_.CreateICmpEQ(RhsValue, IRBuilder_.getInt64(0), Name);
    } else {
      LastValue_ =
          IRBuilder_.CreateFCmpUEQ(RhsValue, llvm::ConstantFP::get(RhsValue->getType(), 0.0), Name);
    }
    break;
  }
  default:
    throw std::runtime_error("Invalid unary operator type");
  }
}

void IRGenerator::visit(const Augassign *Augassign) {
  auto *LhsValue = evaluate(Augassign->lhs());
  auto *RhsValue = evaluate(Augassign->rhs());
  LastValue_ = createBinaryOperation(LhsValue, RhsValue, Augassign->operatorType());
  storeValue(Augassign->lhs(), LastValue_);
}

void IRGenerator::visit(const TypedAssignment *TypedAssignment) {
  auto *Lhs = static_cast<Identifier *>(TypedAssignment->lhs());
  allocateVariable(Lhs->name(), astToIrType(TypedAssignment->type()->get()));
  auto *RhsValue = evaluate(TypedAssignment->rhs());
  storeValue(Lhs, RhsValue);
}

void IRGenerator::visit(const Assignment *Assignment) {
  auto *RhsValue = evaluate(Assignment->rhs());
  for (const auto &Lhs : Assignment->lhss()) {
    storeValue(Lhs.get(), RhsValue);
  }
}

void IRGenerator::visit(const IfExpr *IfExpr) {
  auto *ExprEntryBB = IRBuilder_.GetInsertBlock();

  // Defer setting the parent so that they appear in top-down order with intermediate blocks.
  auto *IfThenBB = llvm::BasicBlock::Create(Context_, "ifexpr.then");
  auto *IfElseBB = llvm::BasicBlock::Create(Context_, "ifexpr.else");
  auto *IfEndBB = llvm::BasicBlock::Create(Context_, "ifexpr.end");

  // We evaluate the condition but do not create the branch just yet.
  // First we need to create the allocation of the temporary result variable and then insert the
  // branch, because we need to ensure that the entry block ends with a branch.
  auto *ConditionValue = evaluate(IfExpr->condition());

  // Emit the if.then and if.else expressions, but do not branch to the if.end block yet.
  // We first need to have both expressions evaluated so that we know the type of the temporary
  // variable where we store the result.
  auto *Function = ExprEntryBB->getParent();
  Function->insert(Function->end(), IfThenBB);
  IRBuilder_.SetInsertPoint(IfThenBB);
  auto *IfThenValue = evaluate(IfExpr->exprIfTrue());

  Function->insert(Function->end(), IfElseBB);
  IRBuilder_.SetInsertPoint(IfElseBB);
  auto *IfElseValue = evaluate(IfExpr->exprIfFalse());

  LastValue_ = selectValue(ConditionValue, IfThenValue, IfElseValue, ExprEntryBB, IfThenBB,
                           IfElseBB, IfEndBB);
}

/*
For an if.elif.else stmt like the following

```python
if cond1:
  block1
elif cond2:
  block2
else:
  block3
end:
  block4
```

We emit IR with the following properties:
- The end block is always present, even if unreachable. The optimization pass will remove it if
necessary.
- When block1-3 have terminators (i.e. branch, ret, etc.), they fall through the next elif/else,
i.e. they don't jump to the end.
- When block1-3 don't have terminators, they jump to the end, i.e. a branch instruction is added
after block1-3.
*/
void IRGenerator::visit(const IfStmt *IfStmt) {
  auto *Function = IRBuilder_.GetInsertBlock()->getParent();
  // Create the end BB unparented and set it at the end of the if.stmt.
  // If we set the parent now, the end block will appear earlier in the IR, which is valid but less
  // readable.
  auto *EndBB = llvm::BasicBlock::Create(Context_, "if.end");

  auto HasElifOrElse = !IfStmt->elifStmts().empty() || IfStmt->elseBlock();
  emitIfThen(IfStmt->condition(), IfStmt->ifBlock(), HasElifOrElse, EndBB);

  for (const auto &[Index, ElifStmt] : IfStmt->elifStmts() | std::views::enumerate) {
    HasElifOrElse = (Index < IfStmt->elifStmts().size() - 1) || IfStmt->elseBlock();
    emitIfThen(ElifStmt->condition(), ElifStmt->elifBlock(), HasElifOrElse, EndBB);
  }

  if (IfStmt->elseBlock()) {
    visitChild(IfStmt->elseBlock());
    branchIfCurrentBBNotTerminated(EndBB);
  }

  Function->insert(Function->end(), EndBB);
  IRBuilder_.SetInsertPoint(EndBB);
}

void IRGenerator::visit(const ForStmt *ForStmt) {
  auto *LoopVariable = ForStmt->loopVariable();
  allocateVariable(LoopVariable->name(), llvm::Type::getInt64Ty(Context_));
  auto *StartValue = ForStmt->start() ? evaluate(ForStmt->start()) : IRBuilder_.getInt64(0);
  storeValue(ForStmt->loopVariable(), StartValue);
  auto *Step = ForStmt->step() ? evaluate(ForStmt->step()) : IRBuilder_.getInt64(1);
  auto *Stop = evaluate(ForStmt->stop());
  auto *LoopVariableAddr = evaluateAddress(ForStmt->loopVariable());

  auto *Function = IRBuilder_.GetInsertBlock()->getParent();
  auto *ForCondBB = llvm::BasicBlock::Create(Context_, "for.cond", Function);
  auto *ForBodyBB = llvm::BasicBlock::Create(Context_, "for.body", Function);
  auto *ForIncBB = llvm::BasicBlock::Create(Context_, "for.inc", Function);

  // Defer setting the parent of for.else and for.end so that they appear after the body blocks in
  // the IR.
  llvm::BasicBlock *ForElseBB = nullptr;
  if (ForStmt->elseBlock()) {
    ForElseBB = llvm::BasicBlock::Create(Context_, "for.else");
  }
  auto *ForEndBB = llvm::BasicBlock::Create(Context_, "for.end");
  auto *NotTakenBB = ForElseBB ? ForElseBB : ForEndBB;
  auto *PrevBreakTargetBB = BreakTargetBB_;
  BreakTargetBB_ = ForEndBB;
  auto *PrevContinueTargetBB = ContinueTargetBB_;
  ContinueTargetBB_ = ForIncBB;

  IRBuilder_.CreateBr(ForCondBB);
  IRBuilder_.SetInsertPoint(ForCondBB);
  auto *LoopVariableValue = loadValue(LoopVariableAddr, ForStmt->loopVariable()->name());
  auto *ConditionValue = IRBuilder_.CreateICmpSLT(LoopVariableValue, Stop, "cmp");
  IRBuilder_.CreateCondBr(ConditionValue, ForBodyBB, NotTakenBB);

  IRBuilder_.SetInsertPoint(ForBodyBB);
  visitChild(ForStmt->block());
  if (!IRBuilder_.GetInsertBlock()->getTerminator()) {
    // Only create a branch if the body hasn't terminated already, e.g. by a return statement.
    IRBuilder_.CreateBr(ForIncBB);
  }

  IRBuilder_.SetInsertPoint(ForIncBB);
  LoopVariableValue = loadValue(LoopVariableAddr, ForStmt->loopVariable()->name());
  LoopVariableValue = IRBuilder_.CreateAdd(LoopVariableValue, Step, "inc");
  storeValue(ForStmt->loopVariable(), LoopVariableValue);
  IRBuilder_.CreateBr(ForCondBB);

  if (ForElseBB) {
    Function->insert(Function->end(), ForElseBB);
    IRBuilder_.SetInsertPoint(ForElseBB);

    // The loop variable must be adjusted. Python leaves the value of the last iteration before the
    // increment. We do a subtraction to bring it back to that value.
    LoopVariableValue = loadValue(LoopVariableAddr, ForStmt->loopVariable()->name());
    LoopVariableValue = IRBuilder_.CreateSub(LoopVariableValue, Step, "inc");
    storeValue(ForStmt->loopVariable(), LoopVariableValue);

    visitChild(ForStmt->elseBlock());
    IRBuilder_.CreateBr(ForEndBB);
  }

  Function->insert(Function->end(), ForEndBB);
  IRBuilder_.SetInsertPoint(ForEndBB);

  if (!ForElseBB) {
    // If there's no for-else block, we still need to adjust the loop variable.
    LoopVariableValue = loadValue(LoopVariableAddr, ForStmt->loopVariable()->name());
    LoopVariableValue = IRBuilder_.CreateSub(LoopVariableValue, Step, "inc");
    storeValue(ForStmt->loopVariable(), LoopVariableValue);
  }

  BreakTargetBB_ = PrevBreakTargetBB;
  ContinueTargetBB_ = PrevContinueTargetBB;
}

void IRGenerator::visit(const WhileStmt *WhileStmt) {
  auto *Function = IRBuilder_.GetInsertBlock()->getParent();
  auto *WhileCondBB = llvm::BasicBlock::Create(Context_, "while.cond", Function);
  auto *WhileBodyBB = llvm::BasicBlock::Create(Context_, "while.body", Function);

  // Defer setting the parent of while.else and while.end so that they appear after the body blocks
  // in the IR.
  llvm::BasicBlock *WhileElseBB = nullptr;
  if (WhileStmt->elseBlock()) {
    WhileElseBB = llvm::BasicBlock::Create(Context_, "while.else");
  }
  auto *WhileEndBB = llvm::BasicBlock::Create(Context_, "while.end");
  auto *NotTakenBB = WhileElseBB ? WhileElseBB : WhileEndBB;
  auto *PrevBreakTargetBB = BreakTargetBB_;
  BreakTargetBB_ = WhileEndBB;
  auto *PrevContinueTargetBB = ContinueTargetBB_;
  ContinueTargetBB_ = WhileCondBB;

  IRBuilder_.CreateBr(WhileCondBB);
  IRBuilder_.SetInsertPoint(WhileCondBB);
  auto *ConditionValue = evaluate(WhileStmt->condition());
  IRBuilder_.CreateCondBr(ConditionValue, WhileBodyBB, NotTakenBB);

  IRBuilder_.SetInsertPoint(WhileBodyBB);
  visitChild(WhileStmt->block());
  IRBuilder_.CreateBr(WhileCondBB);

  if (WhileElseBB) {
    Function->insert(Function->end(), WhileElseBB);
    IRBuilder_.SetInsertPoint(WhileElseBB);
    visitChild(WhileStmt->elseBlock());
    IRBuilder_.CreateBr(WhileEndBB);
  }

  Function->insert(Function->end(), WhileEndBB);
  IRBuilder_.SetInsertPoint(WhileEndBB);
  BreakTargetBB_ = PrevBreakTargetBB;
  ContinueTargetBB_ = PrevContinueTargetBB;
}

void IRGenerator::visit(const PassStmt *GlobalStmt) { IsFunctionPassed_ = true; }

void IRGenerator::visit(const ContinueStmt *ContinueStmt) {
  IRBuilder_.CreateBr(ContinueTargetBB_);
}

void IRGenerator::visit(const BreakStmt *BreakStmt) { IRBuilder_.CreateBr(BreakTargetBB_); }

void IRGenerator::visit(const ReturnStmt *ReturnStmt) {
  if (ReturnStmt->expression()) {
    auto *ExprValue = evaluate(ReturnStmt->expression());
    IRBuilder_.CreateRet(ExprValue);
  } else {
    IRBuilder_.CreateRetVoid();
  }
}

void IRGenerator::visit(const Program *Program) {
  auto *MainFunction = makeMainFunction();
  visitor::Visitor::visit(Program);
  IRBuilder_.CreateRet(IRBuilder_.getInt32(0));
  const auto HasErrors = llvm::verifyFunction(*MainFunction, &llvm::errs());
  if (HasErrors) {
    throw std::runtime_error("main function has errors");
  }
}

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

llvm::Function *IRGenerator::makeMainFunction() {
  auto *ReturnType = llvm::Type::getInt32Ty(Context_);
  auto *FunctionType = llvm::FunctionType::get(ReturnType, /*isVarArg*/ false);
  static constexpr auto FunctionName = "main";
  auto *Function = llvm::Function::Create(
      FunctionType, llvm::Function::LinkageTypes::ExternalLinkage, FunctionName, Module_);
  SymbolTable_.insertIntoScope(&ModuleScope_, FunctionName, Function);
  auto *EntryBB =
      llvm::BasicBlock::Create(Context_, llvm::StringRef(FunctionName) + ".entry", Function);
  IRBuilder_.SetInsertPoint(EntryBB);
  return Function;
}

llvm::Function *IRGenerator::makePrintFExternalFunction() {
  // Matches printf definition in https://man7.org/linux/man-pages/man3/printf.3.html
  auto *ReturnType = llvm::Type::getInt32Ty(Context_);
  // The only mandatory argument to printf is the format string, which is an opaque pointer.
  std::vector<llvm::Type *> ArgTypes = {llvm::PointerType::get(Context_, 0)};
  auto *FunctionType = llvm::FunctionType::get(ReturnType, ArgTypes, /*isVarArg*/ true);
  static constexpr auto FunctionName = "printf";
  auto *Function = llvm::Function::Create(
      FunctionType, llvm::Function::LinkageTypes::ExternalLinkage, FunctionName, Module_);
  SymbolTable_.insertIntoScope(&ModuleScope_, FunctionName, Function);
  return Function;
}

llvm::Value *IRGenerator::evaluate(const Expr *Expr) {
  LastValue_ = nullptr;
  visitChild(Expr);
  return LastValue_;
}

llvm::Value *IRGenerator::evaluateAddress(const Expr *Expr) {
  ShouldLoad_ = false;
  evaluate(Expr);
  ShouldLoad_ = true;
  return LastValue_;
}

void IRGenerator::allocateVariable(const std::string_view Name, llvm::Type *VariableType) {
  auto *Function = IRBuilder_.GetInsertBlock()->getParent();
  auto &EntryBlock = Function->getEntryBlock();
  auto *AllocInst =
      IRBuilder_.CreateAlloca(VariableType, /*ArraySize=*/nullptr, llvm::StringRef(Name) + ".addr");
  SymbolTable_.insert(Name, AllocInst);
}

llvm::Value *IRGenerator::loadValue(llvm::Value *ValueAddr, const std::string_view Name) {
  auto *ValueAlloc = static_cast<llvm::AllocaInst *>(ValueAddr);
  return IRBuilder_.CreateLoad(ValueAlloc->getAllocatedType(), ValueAddr,
                               /*isVolatile=*/false, Name);
}

void IRGenerator::storeValue(const Expr *Lhs, llvm::Value *Value) {
  auto *LhsValue = evaluateAddress(Lhs);
  auto *LhsAllocInst = static_cast<llvm::AllocaInst *>(LhsValue);
  if (LhsAllocInst->getAllocatedType()->isFloatingPointTy()) {
    if (Value->getType()->isIntegerTy(BOOLEAN_WIDTH)) {
      Value = IRBuilder_.CreateUIToFP(Value, LhsAllocInst->getAllocatedType(),
                                      Value->getName() + ".fp");
    } else if (Value->getType()->isIntegerTy(INTEGER_WIDTH)) {
      Value = IRBuilder_.CreateSIToFP(Value, LhsAllocInst->getAllocatedType(),
                                      Value->getName() + ".fp");
    }
  }
  assert(LhsAllocInst->getAllocatedType() == Value->getType() &&
         "Lhs and Rhs must have the same type");
  IRBuilder_.CreateStore(Value, LhsValue);
}

llvm::Value *IRGenerator::createBinaryOperation(llvm::Value *LhsValue, llvm::Value *RhsValue,
                                                const lexer::OperatorType Operator) {
  llvm::Value *Value = nullptr;

  switch (Operator) {
  case lexer::OperatorType::AugassignBitwiseAnd:
  case lexer::OperatorType::BitwiseAnd: {
    auto ConsistentValues = makeConsistentValuesForArithmeticOp(LhsValue, RhsValue, IRBuilder_);
    assert(!ConsistentValues.anyFloat && "Both operands to bitwise and must be integer types");
    Value = IRBuilder_.CreateAnd(ConsistentValues.Lhs, ConsistentValues.Rhs, "and");
    break;
  }
  case lexer::OperatorType::AugassignBitwiseOr:
  case lexer::OperatorType::BitwiseOr: {
    auto ConsistentValues = makeConsistentValuesForArithmeticOp(LhsValue, RhsValue, IRBuilder_);
    assert(!ConsistentValues.anyFloat && "Both operands to bitwise or must be integer types");
    Value = IRBuilder_.CreateOr(ConsistentValues.Lhs, ConsistentValues.Rhs, "or");
    break;
  }
  case lexer::OperatorType::AugassignBitwiseXor:
  case lexer::OperatorType::BitwiseXor: {
    auto ConsistentValues = makeConsistentValuesForArithmeticOp(LhsValue, RhsValue, IRBuilder_);
    assert(!ConsistentValues.anyFloat && "Both operands to bitwise xor must be integer types");
    Value = IRBuilder_.CreateXor(ConsistentValues.Lhs, ConsistentValues.Rhs, "xor");
    break;
  }
  case lexer::OperatorType::AugassignLeftShift:
  case lexer::OperatorType::LeftShift: {
    auto ConsistentValues = makeConsistentValuesForArithmeticOp(LhsValue, RhsValue, IRBuilder_);
    assert(!ConsistentValues.anyFloat && "Both operands to bitwise xor must be integer types");
    Value = IRBuilder_.CreateShl(ConsistentValues.Lhs, ConsistentValues.Rhs, "shl");
    break;
  }
  case lexer::OperatorType::AugassignRightShift:
  case lexer::OperatorType::RightShift: {
    auto ConsistentValues = makeConsistentValuesForArithmeticOp(LhsValue, RhsValue, IRBuilder_);
    assert(!ConsistentValues.anyFloat && "Both operands to bitwise xor must be integer types");
    Value = IRBuilder_.CreateAShr(ConsistentValues.Lhs, ConsistentValues.Rhs, "shr");
    break;
  }
  // Comparison of floats must be ordered: if any operand is NaN the result is False, as per
  // Python's semantics. See https://llvm.org/docs/LangRef.html#id330
  case lexer::OperatorType::LessOrEqual: {
    auto ConsistentValues = makeConsistentValuesForArithmeticOp(LhsValue, RhsValue, IRBuilder_);
    const auto Pred = ConsistentValues.anyFloat ? llvm::CmpInst::Predicate::FCMP_OLE
                                                : llvm::CmpInst::Predicate::ICMP_SLE;
    Value = IRBuilder_.CreateCmp(Pred, ConsistentValues.Lhs, ConsistentValues.Rhs, "cmp");
    break;
  }
  case lexer::OperatorType::GreaterOrEqual: {
    auto ConsistentValues = makeConsistentValuesForArithmeticOp(LhsValue, RhsValue, IRBuilder_);
    const auto Pred = ConsistentValues.anyFloat ? llvm::CmpInst::Predicate::FCMP_OGE
                                                : llvm::CmpInst::Predicate::ICMP_SGE;
    Value = IRBuilder_.CreateCmp(Pred, ConsistentValues.Lhs, ConsistentValues.Rhs, "cmp");
    break;
  }
  case lexer::OperatorType::Less: {
    auto ConsistentValues = makeConsistentValuesForArithmeticOp(LhsValue, RhsValue, IRBuilder_);
    const auto Pred = ConsistentValues.anyFloat ? llvm::CmpInst::Predicate::FCMP_OLT
                                                : llvm::CmpInst::Predicate::ICMP_SLT;
    Value = IRBuilder_.CreateCmp(Pred, ConsistentValues.Lhs, ConsistentValues.Rhs, "cmp");
    break;
  }
  case lexer::OperatorType::Greater: {
    auto ConsistentValues = makeConsistentValuesForArithmeticOp(LhsValue, RhsValue, IRBuilder_);
    const auto Pred = ConsistentValues.anyFloat ? llvm::CmpInst::Predicate::FCMP_OGT
                                                : llvm::CmpInst::Predicate::ICMP_SGT;
    Value = IRBuilder_.CreateCmp(Pred, ConsistentValues.Lhs, ConsistentValues.Rhs, "cmp");
    break;
  }
  case lexer::OperatorType::Equal: {
    auto ConsistentValues = makeConsistentValuesForArithmeticOp(LhsValue, RhsValue, IRBuilder_);
    const auto Pred = ConsistentValues.anyFloat ? llvm::CmpInst::Predicate::FCMP_OEQ
                                                : llvm::CmpInst::Predicate::ICMP_EQ;
    Value = IRBuilder_.CreateCmp(Pred, ConsistentValues.Lhs, ConsistentValues.Rhs, "cmp");
    break;
  }
  case lexer::OperatorType::NotEqual: {
    auto ConsistentValues = makeConsistentValuesForArithmeticOp(LhsValue, RhsValue, IRBuilder_);
    const auto Pred = ConsistentValues.anyFloat ? llvm::CmpInst::Predicate::FCMP_ONE
                                                : llvm::CmpInst::Predicate::ICMP_NE;
    Value = IRBuilder_.CreateCmp(Pred, ConsistentValues.Lhs, ConsistentValues.Rhs, "cmp");
    break;
  }
  case lexer::OperatorType::AugassignAdd:
  case lexer::OperatorType::Add: {
    auto ConsistentValues = makeConsistentValuesForArithmeticOp(LhsValue, RhsValue, IRBuilder_);
    const auto Op = ConsistentValues.anyFloat ? llvm::Instruction::FAdd : llvm::Instruction::Add;
    Value = IRBuilder_.CreateBinOp(Op, ConsistentValues.Lhs, ConsistentValues.Rhs, "add");
    break;
  }
  case lexer::OperatorType::AugassignSubtract:
  case lexer::OperatorType::Subtract: {
    auto ConsistentValues = makeConsistentValuesForArithmeticOp(LhsValue, RhsValue, IRBuilder_);
    const auto Op = ConsistentValues.anyFloat ? llvm::Instruction::FSub : llvm::Instruction::Sub;
    Value = IRBuilder_.CreateBinOp(Op, ConsistentValues.Lhs, ConsistentValues.Rhs, "sub");
    break;
  }
  case lexer::OperatorType::AugassignExponentiate:
  case lexer::OperatorType::Exponentiate: {
    // LLVM doesn't have an intrinsic pow that works with integral bases.
    // So, if we have an integral base we cast to a double first.
    llvm::Value *Base = LhsValue;
    if (LhsValue->getType()->isIntegerTy(INTEGER_WIDTH)) {
      Base = IRBuilder_.CreateSIToFP(LhsValue, llvm::Type::getDoubleTy(Context_),
                                     LhsValue->getName() + ".fp");
    } else if (LhsValue->getType()->isIntegerTy(BOOLEAN_WIDTH)) {
      Base = IRBuilder_.CreateUIToFP(LhsValue, llvm::Type::getDoubleTy(Context_),
                                     LhsValue->getName() + ".fp");
    }

    if (RhsValue->getType()->isIntegerTy()) {
      // The powi intrinsic doeesn't work with a 64-bit integer.
      // As a workaround, we cast the integer to a double, compute the power, and cast it back.
      // See https://llvm.org/docs/LangRef.html#llvm-powi-intrinsic
      auto *Exponent = IRBuilder_.CreateSIToFP(RhsValue, llvm::Type::getDoubleTy(Context_),
                                               RhsValue->getName() + ".fp");
      auto *PowerFP =
          IRBuilder_.CreateIntrinsic(Base->getType(), llvm::Intrinsic::pow, {Base, Exponent},
                                     /*FMFSource=*/{}, "pow.fp");
      Value = IRBuilder_.CreateFPToSI(PowerFP, RhsValue->getType(), "pow");
    } else {
      // See https://llvm.org/docs/LangRef.html#llvm-pow-intrinsic
      Value = IRBuilder_.CreateIntrinsic(Base->getType(), llvm::Intrinsic::pow, {Base, RhsValue},
                                         /*FMFSource=*/{}, "pow");
    }

    if (LhsValue->getType()->isIntegerTy() && RhsValue->getType()->isIntegerTy()) {
      // When both the base and the exponent are integral types, the result must be an integral type
      // per Python semantics. Therefore, we do a cast here to the original type of the Lhs.
      // Even if the Lhs is a boolean (int1) type this is enough, because the result of a boolean to
      // the power of any integral exponent will be 0 or 1, which fits in a boolean.
      Value = IRBuilder_.CreateFPToSI(Value, LhsValue->getType(), Value->getName() + ".si");
    }
    break;
  }
  case lexer::OperatorType::AugassignMultiply:
  case lexer::OperatorType::Multiply: {
    auto ConsistentValues = makeConsistentValuesForArithmeticOp(LhsValue, RhsValue, IRBuilder_);
    const auto Op = ConsistentValues.anyFloat ? llvm::Instruction::FMul : llvm::Instruction::Mul;
    Value = IRBuilder_.CreateBinOp(Op, ConsistentValues.Lhs, ConsistentValues.Rhs, "mul");
    break;
  }
  case lexer::OperatorType::AugassignIntegerDivide:
  case lexer::OperatorType::IntegerDivide: {
    auto ConsistentValues = makeConsistentValuesForArithmeticOp(LhsValue, RhsValue, IRBuilder_);
    if (ConsistentValues.anyFloat) {
      // When any of the left and right values are floats, the integer division in python behaves
      // like lhs // rhs == (lhs - lhs % rhs) / rhs. We emulate that behavior by generating
      // instructions for the expression on the right.
      // LLVM's frem works like libm's fmod function, which is not the same as the modulus.
      // The modulus can be computed with: lhs % rhs = fmod(fmod(lhs, rhs) + rhs, rhs).
      // See https://llvm.org/docs/LangRef.html#frem-instruction and
      // https://man7.org/linux/man-pages/man3/fmod.3.html
      auto *Remainder =
          IRBuilder_.CreateFRem(ConsistentValues.Lhs, ConsistentValues.Rhs, "div.rem");
      auto *RemainderPlusRhs = IRBuilder_.CreateFAdd(Remainder, ConsistentValues.Rhs, "div.remrhs");
      auto *Modulus = IRBuilder_.CreateFRem(RemainderPlusRhs, ConsistentValues.Rhs, "div.mod");
      auto *Subtraction = IRBuilder_.CreateFSub(ConsistentValues.Lhs, Modulus, "div.sub");
      Value = IRBuilder_.CreateFDiv(Subtraction, ConsistentValues.Rhs, "div");
    } else {
      // Both are integers, just use normal integer division.
      Value = IRBuilder_.CreateSDiv(ConsistentValues.Lhs, ConsistentValues.Rhs, "div");
    }
    break;
  }
  case lexer::OperatorType::AugassignFloatDivide:
  case lexer::OperatorType::FloatDivide: {
    auto ConsistentValues = makeConsistentValuesForFloatOp(LhsValue, RhsValue, IRBuilder_);
    Value = IRBuilder_.CreateFDiv(ConsistentValues.Lhs, ConsistentValues.Rhs, "div");
    break;
  }
  case lexer::OperatorType::AugassignModulo:
  case lexer::OperatorType::Modulo: {
    auto ConsistentValues = makeConsistentValuesForArithmeticOp(LhsValue, RhsValue, IRBuilder_);
    if (ConsistentValues.anyFloat) {
      // LLVM's frem works like libm's fmod function, which is not the same as the modulus.
      // The modulus can be computed with: lhs % rhs = fmod(fmod(lhs, rhs) + rhs, rhs).
      // See https://llvm.org/docs/LangRef.html#frem-instruction and
      // https://man7.org/linux/man-pages/man3/fmod.3.html
      auto *Remainder =
          IRBuilder_.CreateFRem(ConsistentValues.Lhs, ConsistentValues.Rhs, "mod.rem");
      auto *RemainderPlusRhs = IRBuilder_.CreateFAdd(Remainder, ConsistentValues.Rhs, "mod.remrhs");
      Value = IRBuilder_.CreateFRem(RemainderPlusRhs, ConsistentValues.Rhs, "mod");
    } else {
      // Both are integers, just use normal remainder.
      Value = IRBuilder_.CreateSRem(ConsistentValues.Lhs, ConsistentValues.Rhs, "div");
    }
    break;
  }
  // TODO: Implement
  case lexer::OperatorType::LogicalAnd:
  case lexer::OperatorType::LogicalOr:
  default:
    throw std::runtime_error("Invalid binary operator type");
  }

  return Value;
}

llvm::Value *IRGenerator::selectValue(llvm::Value *ConditionValue, llvm::Value *IfThenValue,
                                      llvm::Value *IfElseValue, llvm::BasicBlock *ExprEntryBB,
                                      llvm::BasicBlock *IfThenBB, llvm::BasicBlock *IfElseBB,
                                      llvm::BasicBlock *IfEndBB) {
  // We evaluated both expressions and now know the type of the result, so we can allocate it and
  // then branch.
  assert(IfThenValue->getType() == IfElseValue->getType() &&
         "Left and right types of the if expression must be the same");
  IRBuilder_.SetInsertPoint(ExprEntryBB);
  constexpr auto TEMP_VAR_NAME = "ifexpr.res";
  allocateVariable(TEMP_VAR_NAME, IfElseValue->getType());
  IRBuilder_.CreateCondBr(ConditionValue, IfThenBB, IfElseBB);

  // Now that the result temporary is allocated, we can store the result of both branches into it.
  auto *TempAddr = SymbolTable_.lookup(TEMP_VAR_NAME);
  IRBuilder_.SetInsertPoint(IfThenBB);
  IRBuilder_.CreateStore(IfThenValue, TempAddr);
  IRBuilder_.CreateBr(IfEndBB);

  IRBuilder_.SetInsertPoint(IfElseBB);
  IRBuilder_.CreateStore(IfElseValue, TempAddr);
  IRBuilder_.CreateBr(IfEndBB);

  // Finally, we load the result from the allocated address.
  auto *Function = ExprEntryBB->getParent();
  Function->insert(Function->end(), IfEndBB);
  IRBuilder_.SetInsertPoint(IfEndBB);
  return loadValue(TempAddr, TEMP_VAR_NAME);
}

void IRGenerator::createPrintCall(const FunctionCall *FunctionCall) {
  const auto ArgsCount = FunctionCall->arguments().size();
  auto ArgValues = std::vector<llvm::Value *>(ArgsCount + 1uz);
  // Python's print function prints whitespace-separated values.
  // floats are formated with %.17g, ints with %lld, and bools with %s with 'True' and 'False'
  // values.
  auto FormatString = std::string();
  for (const auto &[Index, Arg] : FunctionCall->arguments() | std::views::enumerate) {
    auto *ArgValue = evaluate(Arg.get());
    FormatString += '%';
    if (ArgValue->getType()->isFloatingPointTy()) {
      FormatString += ".17g";
    } else if (ArgValue->getType()->isIntegerTy(INTEGER_WIDTH)) {
      FormatString += "lld";
    } else if (ArgValue->getType()->isIntegerTy(BOOLEAN_WIDTH)) {
      // Python prints boolean values as 'True' or 'False'
      ArgValue = createBooleanString(ArgValue);
      FormatString += 's';
    }
    if (Index < ArgsCount - 1) {
      FormatString += ' ';
    }
    ArgValues[Index + 1] = ArgValue;
  }
  // Python's print function always prints a newline at the end
  FormatString += '\n';
  // The first argument to printf is the formatting string
  ArgValues.front() = IRBuilder_.CreateGlobalString(FormatString, "print.fmt");

  // Create the printf declaration only when the function doesn't exist.
  // As a result, we only create the printf declaration if the program has at least one call to
  // print.
  auto *PrintFFunction = static_cast<llvm::Function *>(SymbolTable_.lookup("printf"));
  if (!PrintFFunction) {
    PrintFFunction = makePrintFExternalFunction();
  }

  LastValue_ = IRBuilder_.CreateCall(PrintFFunction, ArgValues);
}

llvm::Value *IRGenerator::createBooleanString(llvm::Value *BooleanValue) {
  auto *ExprEntryBB = IRBuilder_.GetInsertBlock();

  // Defer setting the parent so that they appear in top-down order with intermediate blocks.
  auto *IfThenBB = llvm::BasicBlock::Create(Context_, "ifexpr.then");
  auto *IfElseBB = llvm::BasicBlock::Create(Context_, "ifexpr.else");
  auto *IfEndBB = llvm::BasicBlock::Create(Context_, "ifexpr.end");

  // Emit the if.then and if.else expressions, but do not branch to the if.end block yet.
  // We first need to have both expressions evaluated so that we know the type of the temporary
  // variable where we store the result.
  auto *Function = ExprEntryBB->getParent();
  Function->insert(Function->end(), IfThenBB);
  IRBuilder_.SetInsertPoint(IfThenBB);
  auto *IfThenValue = IRBuilder_.CreateGlobalString("True");

  Function->insert(Function->end(), IfElseBB);
  IRBuilder_.SetInsertPoint(IfElseBB);
  auto *IfElseValue = IRBuilder_.CreateGlobalString("False");

  return selectValue(BooleanValue, IfThenValue, IfElseValue, ExprEntryBB, IfThenBB, IfElseBB,
                     IfEndBB);
}

void IRGenerator::emitIfThen(const Expr *Condition, const Block *TakenBlock, const bool HasElseStmt,
                             llvm::BasicBlock *EndBB) {
  auto *ConditionBlock = IRBuilder_.GetInsertBlock();
  auto *ConditionValue = evaluate(Condition);
  auto *TakenBB = llvm::BasicBlock::Create(Context_, "if.then", ConditionBlock->getParent());
  auto *NotTakenBB = EndBB;
  if (HasElseStmt) {
    NotTakenBB = llvm::BasicBlock::Create(Context_, "if.else", ConditionBlock->getParent());
  }
  IRBuilder_.CreateCondBr(ConditionValue, TakenBB, NotTakenBB);

  // Emit instructions in the taken block
  IRBuilder_.SetInsertPoint(TakenBB);
  visitChild(TakenBlock);
  branchIfCurrentBBNotTerminated(EndBB);

  // We finished the taken block, the next instructions go to the non-taken block
  IRBuilder_.SetInsertPoint(NotTakenBB);
}

void IRGenerator::branchIfCurrentBBNotTerminated(llvm::BasicBlock *EndBB) {
  if (!IRBuilder_.GetInsertBlock()->getTerminator()) {
    IRBuilder_.CreateBr(EndBB);
  }
}

} // namespace compyled::ir