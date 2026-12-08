// Tests for the base AST visitor (ast::visitor::Visitor in frontend/AST.h).
//
// The base visitor is expected to perform a pre-order walk of the tree: every node reaches the
// `visit` overload for its dynamic type, and the default implementation of each overload descends
// into the node's children in source order. Optional children that are absent (null) are skipped.
//
// The trees are built by hand rather than parsed so that these tests depend on the AST interface
// only. A RecordingVisitor logs every node it reaches and then defers to the base implementation,
// so the log is the traversal order.

#include "frontend/AST.h"
#include "frontend/Tokenizer.h"
#include "frontend/Types.h"

#include <gtest/gtest.h>

#include <format>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace compyled;
using namespace compyled::ast;
using compyled::lexer::BaseType;
using compyled::lexer::OperatorType;

namespace {

// -------------------------------------------------------------------------------------------------
// Recording visitor
// -------------------------------------------------------------------------------------------------
//
// Log entries:
//
//   Value<int>/<float>/<bool>  int:42 / float:1.5 / bool:true
//   ValueType                  type
//   Identifier                 id:x
//   any other node             its lowercase kind (binop, block, if, ...)
//
// `Stmt` and `Expr` are abstract in practice: reaching their overloads means a child was visited
// through its static type instead of its dynamic one, so they log `<stmt>` / `<expr>`.

class RecordingVisitor : public visitor::Visitor {
public:
  std::vector<std::string> Log;

  using Visitor::visit;

  void visit(const Stmt *N) override {
    Log.emplace_back("<stmt>");
    Visitor::visit(N);
  }
  void visit(const Expr *N) override {
    Log.emplace_back("<expr>");
    Visitor::visit(N);
  }
  void visit(const Value<types::IntegerType> *N) override {
    Log.push_back(std::format("int:{}", N->get()));
    Visitor::visit(N);
  }
  void visit(const Value<types::FloatType> *N) override {
    Log.push_back(std::format("float:{}", N->get()));
    Visitor::visit(N);
  }
  void visit(const Value<types::BooleanType> *N) override {
    Log.push_back(std::format("bool:{}", N->get()));
    Visitor::visit(N);
  }
  void visit(const ValueType *N) override {
    Log.emplace_back("type");
    Visitor::visit(N);
  }
  void visit(const Identifier *N) override {
    Log.push_back(std::format("id:{}", N->name()));
    Visitor::visit(N);
  }
  void visit(const Parameter *N) override {
    Log.emplace_back("param");
    Visitor::visit(N);
  }
  void visit(const Block *N) override {
    Log.emplace_back("block");
    Visitor::visit(N);
  }
  void visit(const FunctionDeclaration *N) override {
    Log.emplace_back("def");
    Visitor::visit(N);
  }
  void visit(const FunctionCall *N) override {
    Log.emplace_back("call");
    Visitor::visit(N);
  }
  void visit(const BinaryOperation *N) override {
    Log.emplace_back("binop");
    Visitor::visit(N);
  }
  void visit(const UnaryOperation *N) override {
    Log.emplace_back("unop");
    Visitor::visit(N);
  }
  void visit(const Augassign *N) override {
    Log.emplace_back("augassign");
    Visitor::visit(N);
  }
  void visit(const TypedAssignment *N) override {
    Log.emplace_back("decl");
    Visitor::visit(N);
  }
  void visit(const Assignment *N) override {
    Log.emplace_back("assign");
    Visitor::visit(N);
  }
  void visit(const IfExpr *N) override {
    Log.emplace_back("ifexpr");
    Visitor::visit(N);
  }
  void visit(const ElifStmt *N) override {
    Log.emplace_back("elif");
    Visitor::visit(N);
  }
  void visit(const IfStmt *N) override {
    Log.emplace_back("if");
    Visitor::visit(N);
  }
  void visit(const ForStmt *N) override {
    Log.emplace_back("for");
    Visitor::visit(N);
  }
  void visit(const WhileStmt *N) override {
    Log.emplace_back("while");
    Visitor::visit(N);
  }
  void visit(const GlobalStmt *N) override {
    Log.emplace_back("global");
    Visitor::visit(N);
  }
  void visit(const ContinueStmt *N) override {
    Log.emplace_back("continue");
    Visitor::visit(N);
  }
  void visit(const BreakStmt *N) override {
    Log.emplace_back("break");
    Visitor::visit(N);
  }
  void visit(const PassStmt *N) override {
    Log.emplace_back("pass");
    Visitor::visit(N);
  }
  void visit(const ReturnStmt *N) override {
    Log.emplace_back("return");
    Visitor::visit(N);
  }
  void visit(const Program *N) override {
    Log.emplace_back("program");
    Visitor::visit(N);
  }
};

// A visitor that relies entirely on the default traversal.
class DefaultVisitor : public visitor::Visitor {};

std::vector<std::string> record(const ASTNode &Node) {
  RecordingVisitor V;
  Node.accept(&V);
  return V.Log;
}

// -------------------------------------------------------------------------------------------------
// Tree builders
// -------------------------------------------------------------------------------------------------

template <typename T> std::vector<std::unique_ptr<T>> list() { return {}; }

template <typename T, typename... Ts>
std::vector<std::unique_ptr<T>> list(std::unique_ptr<Ts>... Nodes) {
  std::vector<std::unique_ptr<T>> Result;
  (Result.push_back(std::move(Nodes)), ...);
  return Result;
}

std::unique_ptr<Identifier> id(std::string Name) {
  return std::make_unique<Identifier>(std::move(Name));
}
std::unique_ptr<Value<types::IntegerType>> integer(types::IntegerType V) {
  return std::make_unique<Value<types::IntegerType>>(V);
}
std::unique_ptr<Value<types::FloatType>> flt(types::FloatType V) {
  return std::make_unique<Value<types::FloatType>>(V);
}
std::unique_ptr<Value<types::BooleanType>> boolean(types::BooleanType V) {
  return std::make_unique<Value<types::BooleanType>>(V);
}
std::unique_ptr<ValueType> type(BaseType T = BaseType::Integer) {
  return std::make_unique<ValueType>(T);
}
std::unique_ptr<BinaryOperation> binop(std::unique_ptr<Expr> Lhs, std::unique_ptr<Expr> Rhs,
                                       OperatorType Op = OperatorType::Add) {
  return std::make_unique<BinaryOperation>(std::move(Lhs), std::move(Rhs), Op);
}
std::unique_ptr<PassStmt> pass() { return std::make_unique<PassStmt>(); }

template <typename... Ts> std::unique_ptr<Block> block(std::unique_ptr<Ts>... Stmts) {
  return std::make_unique<Block>(list<Stmt>(std::move(Stmts)...));
}

// -------------------------------------------------------------------------------------------------
// Leaves
// -------------------------------------------------------------------------------------------------

TEST(VisitorLeaves, IntegerValue) {
  EXPECT_EQ(record(*integer(42)), (std::vector<std::string>{"int:42"}));
}

TEST(VisitorLeaves, FloatValue) {
  EXPECT_EQ(record(*flt(1.5)), (std::vector<std::string>{"float:1.5"}));
}

TEST(VisitorLeaves, BooleanValue) {
  EXPECT_EQ(record(*boolean(true)), (std::vector<std::string>{"bool:true"}));
}

TEST(VisitorLeaves, ValueType) { EXPECT_EQ(record(*type()), (std::vector<std::string>{"type"})); }

TEST(VisitorLeaves, Identifier) { EXPECT_EQ(record(*id("x")), (std::vector<std::string>{"id:x"})); }

TEST(VisitorLeaves, PassBreakContinue) {
  EXPECT_EQ(record(PassStmt{}), (std::vector<std::string>{"pass"}));
  EXPECT_EQ(record(BreakStmt{}), (std::vector<std::string>{"break"}));
  EXPECT_EQ(record(ContinueStmt{}), (std::vector<std::string>{"continue"}));
}

// -------------------------------------------------------------------------------------------------
// Dispatch
// -------------------------------------------------------------------------------------------------

TEST(VisitorDispatch, AcceptThroughABaseReferenceReachesTheDynamicType) {
  std::unique_ptr<ASTNode> Node = binop(id("a"), integer(1));
  EXPECT_EQ(record(*Node), (std::vector<std::string>{"binop", "id:a", "int:1"}));
}

TEST(VisitorDispatch, ExprChildrenAreVisitedByTheirDynamicType) {
  // The children are stored as `Expr`; they must not land in visit(const Expr *).
  auto Tree = binop(id("a"), binop(id("b"), flt(2.0), OperatorType::Multiply));
  EXPECT_EQ(record(*Tree), (std::vector<std::string>{"binop", "id:a", "binop", "id:b", "float:2"}));
}

TEST(VisitorDispatch, StmtChildrenAreVisitedByTheirDynamicType) {
  // The children are stored as `Stmt`; they must not land in visit(const Stmt *).
  auto Tree = block(pass(), std::make_unique<BreakStmt>(), std::make_unique<ContinueStmt>());
  EXPECT_EQ(record(*Tree), (std::vector<std::string>{"block", "pass", "break", "continue"}));
}

TEST(VisitorDispatch, OverrideThatDoesNotCallTheBaseStopsTheDescent) {
  class StopAtBinop : public RecordingVisitor {
  public:
    using RecordingVisitor::visit;
    void visit(const BinaryOperation *) override { Log.emplace_back("binop"); }
  };

  auto Tree = std::make_unique<UnaryOperation>(binop(id("a"), id("b")), OperatorType::Subtract);
  StopAtBinop V;
  Tree->accept(&V);
  EXPECT_EQ(V.Log, (std::vector<std::string>{"unop", "binop"}));
}

// -------------------------------------------------------------------------------------------------
// Expressions
// -------------------------------------------------------------------------------------------------

TEST(VisitorExpressions, UnaryOperation) {
  auto Tree = std::make_unique<UnaryOperation>(boolean(false), OperatorType::LogicalNot);
  EXPECT_EQ(record(*Tree), (std::vector<std::string>{"unop", "bool:false"}));
}

TEST(VisitorExpressions, BinaryOperationVisitsLhsThenRhs) {
  auto Tree = binop(integer(1), integer(2), OperatorType::Less);
  EXPECT_EQ(record(*Tree), (std::vector<std::string>{"binop", "int:1", "int:2"}));
}

TEST(VisitorExpressions, IfExprVisitsConditionThenBothBranches) {
  auto Tree = std::make_unique<IfExpr>(id("c"), integer(1), integer(2));
  EXPECT_EQ(record(*Tree), (std::vector<std::string>{"ifexpr", "id:c", "int:1", "int:2"}));
}

TEST(VisitorExpressions, FunctionCallVisitsArgumentsInOrder) {
  auto Tree = std::make_unique<FunctionCall>(
      id("foo"), list<Expr>(id("a"), integer(1), binop(id("b"), id("c"))));
  EXPECT_EQ(record(*Tree),
            (std::vector<std::string>{"call", "id:a", "int:1", "binop", "id:b", "id:c"}));
}

TEST(VisitorExpressions, FunctionCallWithoutArguments) {
  auto Tree = std::make_unique<FunctionCall>(id("foo"), list<Expr>());
  EXPECT_EQ(record(*Tree), (std::vector<std::string>{"call"}));
}

// -------------------------------------------------------------------------------------------------
// Simple statements
// -------------------------------------------------------------------------------------------------

TEST(VisitorSimpleStmts, AssignmentVisitsTargetsThenValue) {
  auto Tree =
      std::make_unique<Assignment>(list<Expr>(id("a"), id("b")), binop(id("c"), integer(1)));
  EXPECT_EQ(record(*Tree),
            (std::vector<std::string>{"assign", "id:a", "id:b", "binop", "id:c", "int:1"}));
}

TEST(VisitorSimpleStmts, TypedAssignmentVisitsTargetValueThenType) {
  auto Tree = std::make_unique<TypedAssignment>(id("x"), integer(1), type());
  EXPECT_EQ(record(*Tree), (std::vector<std::string>{"decl", "id:x", "int:1", "type"}));
}

TEST(VisitorSimpleStmts, AugassignVisitsTargetThenValue) {
  auto Tree = std::make_unique<Augassign>(id("x"), integer(1), OperatorType::AugassignAdd);
  EXPECT_EQ(record(*Tree), (std::vector<std::string>{"augassign", "id:x", "int:1"}));
}

TEST(VisitorSimpleStmts, ReturnWithValue) {
  auto Tree = std::make_unique<ReturnStmt>(binop(id("a"), id("b")));
  EXPECT_EQ(record(*Tree), (std::vector<std::string>{"return", "binop", "id:a", "id:b"}));
}

TEST(VisitorSimpleStmts, ReturnWithoutValueSkipsTheMissingExpression) {
  auto Tree = std::make_unique<ReturnStmt>(nullptr);
  EXPECT_EQ(record(*Tree), (std::vector<std::string>{"return"}));
}

TEST(VisitorSimpleStmts, GlobalVisitsNamesInOrder) {
  auto Tree = std::make_unique<GlobalStmt>(list<Identifier>(id("a"), id("b")));
  EXPECT_EQ(record(*Tree), (std::vector<std::string>{"global", "id:a", "id:b"}));
}

// -------------------------------------------------------------------------------------------------
// Compound statements
// -------------------------------------------------------------------------------------------------

TEST(VisitorCompoundStmts, EmptyBlock) {
  EXPECT_EQ(record(*block()), (std::vector<std::string>{"block"}));
}

TEST(VisitorCompoundStmts, IfWithElifsAndElse) {
  auto Tree = std::make_unique<IfStmt>(
      id("a"), block(pass()),
      list<ElifStmt>(std::make_unique<ElifStmt>(id("b"), block(std::make_unique<BreakStmt>())),
                     std::make_unique<ElifStmt>(id("c"), block(std::make_unique<ContinueStmt>()))),
      block(std::make_unique<ReturnStmt>(integer(0))));
  EXPECT_EQ(record(*Tree), (std::vector<std::string>{"if", "id:a", "block", "pass", "elif", "id:b",
                                                     "block", "break", "elif", "id:c", "block",
                                                     "continue", "block", "return", "int:0"}));
}

TEST(VisitorCompoundStmts, IfWithoutElifsOrElseSkipsTheMissingElse) {
  auto Tree = std::make_unique<IfStmt>(id("a"), block(pass()), list<ElifStmt>(), nullptr);
  EXPECT_EQ(record(*Tree), (std::vector<std::string>{"if", "id:a", "block", "pass"}));
}

TEST(VisitorCompoundStmts, Elif) {
  auto Tree = std::make_unique<ElifStmt>(id("a"), block(pass()));
  EXPECT_EQ(record(*Tree), (std::vector<std::string>{"elif", "id:a", "block", "pass"}));
}

TEST(VisitorCompoundStmts, WhileWithElse) {
  auto Tree =
      std::make_unique<WhileStmt>(id("a"), block(pass()), block(std::make_unique<BreakStmt>()));
  EXPECT_EQ(record(*Tree),
            (std::vector<std::string>{"while", "id:a", "block", "pass", "block", "break"}));
}

TEST(VisitorCompoundStmts, WhileWithoutElseSkipsTheMissingElse) {
  auto Tree = std::make_unique<WhileStmt>(id("a"), block(pass()), nullptr);
  EXPECT_EQ(record(*Tree), (std::vector<std::string>{"while", "id:a", "block", "pass"}));
}

TEST(VisitorCompoundStmts, ForWithStepAndElse) {
  auto Tree = std::make_unique<ForStmt>(id("i"), integer(0), integer(10), integer(2), block(pass()),
                                        block(std::make_unique<BreakStmt>()));
  EXPECT_EQ(record(*Tree), (std::vector<std::string>{"for", "id:i", "int:0", "int:10", "int:2",
                                                     "block", "pass", "block", "break"}));
}

TEST(VisitorCompoundStmts, ForWithoutStepOrElseSkipsTheMissingChildren) {
  auto Tree =
      std::make_unique<ForStmt>(id("i"), integer(0), integer(10), nullptr, block(pass()), nullptr);
  EXPECT_EQ(record(*Tree),
            (std::vector<std::string>{"for", "id:i", "int:0", "int:10", "block", "pass"}));
}

// -------------------------------------------------------------------------------------------------
// Functions
// -------------------------------------------------------------------------------------------------

TEST(VisitorFunctions, ParameterWithDefault) {
  auto Tree = std::make_unique<Parameter>(id("x"), type(), integer(1));
  EXPECT_EQ(record(*Tree), (std::vector<std::string>{"param", "id:x", "type", "int:1"}));
}

TEST(VisitorFunctions, ParameterWithoutDefaultSkipsTheMissingDefault) {
  auto Tree = std::make_unique<Parameter>(id("x"), type(), nullptr);
  EXPECT_EQ(record(*Tree), (std::vector<std::string>{"param", "id:x", "type"}));
}

TEST(VisitorFunctions, FunctionDeclarationVisitsNameParametersReturnTypeThenBody) {
  auto Tree = std::make_unique<FunctionDeclaration>(
      id("f"),
      list<Parameter>(std::make_unique<Parameter>(id("a"), type(), nullptr),
                      std::make_unique<Parameter>(id("b"), type(BaseType::Float), flt(0.5))),
      type(BaseType::Boolean), block(std::make_unique<ReturnStmt>(boolean(true))));
  EXPECT_EQ(record(*Tree), (std::vector<std::string>{"def", "id:f", "param", "id:a", "type",
                                                     "param", "id:b", "type", "float:0.5", "type",
                                                     "block", "return", "bool:true"}));
}

// -------------------------------------------------------------------------------------------------
// Programs
// -------------------------------------------------------------------------------------------------

TEST(VisitorProgram, EmptyProgram) {
  EXPECT_EQ(record(Program{}), (std::vector<std::string>{"program"}));
}

TEST(VisitorProgram, VisitsStatementsInOrder) {
  Program Tree{
      "source.py",
      list<Stmt>(std::make_unique<Assignment>(list<Expr>(id("x")), integer(1)),
                 std::make_unique<WhileStmt>(binop(id("x"), integer(10), OperatorType::Less),
                                             block(std::make_unique<Augassign>(
                                                 id("x"), integer(1), OperatorType::AugassignAdd)),
                                             nullptr))};
  EXPECT_EQ(record(Tree),
            (std::vector<std::string>{"program", "assign", "id:x", "int:1", "while", "binop",
                                      "id:x", "int:10", "block", "augassign", "id:x", "int:1"}));
}

TEST(VisitorProgram, DefaultVisitorWalksAProgramWithMissingOptionalChildren) {
  Program Tree{
      "source.py",
      list<Stmt>(std::make_unique<FunctionDeclaration>(
                     id("f"),
                     list<Parameter>(std::make_unique<Parameter>(id("a"), type(), nullptr)), type(),
                     block(std::make_unique<ReturnStmt>(nullptr))),
                 std::make_unique<IfStmt>(id("c"), block(pass()), list<ElifStmt>(), nullptr),
                 std::make_unique<WhileStmt>(id("c"), block(pass()), nullptr),
                 std::make_unique<ForStmt>(id("i"), integer(0), integer(1), nullptr, block(pass()),
                                           nullptr))};
  DefaultVisitor V;
  Tree.accept(&V);
  SUCCEED();
}

} // namespace
