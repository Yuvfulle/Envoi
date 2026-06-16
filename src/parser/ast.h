#pragma once

// AST это дерево после парсера. Тут почти нет логики, только данные.
// Парсер строит эти структуры, sema проверяет, интерпретатор выполняет.

#include <memory>
#include <string>
#include <vector>

namespace envoi {


struct Node {
    enum class NodeType {
        IntLit, FloatLit, StringLit, BoolLit, NilLit,
        ArrayLit, BlockLit,
        SelfExpr, Identifier, FieldRead,
        SelfCall, MethodCall, IndexGet,
        UnaryExpr, BinaryExpr,
        IsExpr, NewExpr, IfExpr,

        VarDecl, WhileStmt,
        ReturnStmt, StopStmt, AgainStmt,
        ExprStmt, AssignStmt,
        UnlinkStmt,

        FieldDecl, MethodDecl, InitDecl,
    };

    NodeType node_type;
    int line = 0;
    int column = 0;

    explicit Node(NodeType type) : node_type(type) {}
    virtual ~Node() = default;
};

struct Expr:Node {
    explicit Expr(NodeType node_type) : Node(node_type) {}
};

struct Stmt:Node {
    explicit Stmt(NodeType node_type) : Node(node_type) {}
};

struct ClassMember:Node {
    explicit ClassMember(NodeType node_type) : Node(node_type) {}
};

struct ClassDecl {
    int line = 0;
    int column = 0;
    std::string name;
    bool has_parent = false;
    std::string parent_name;
    std::vector<std::unique_ptr<ClassMember>> members;
};

struct Programm {
    std::vector<std::unique_ptr<ClassDecl>> classes;
};

using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;

struct IntLit : Expr{ 
    IntLit() : Expr(NodeType::IntLit) {} 
    long long value = 0; 
};

struct FloatLit : Expr { 
    FloatLit() : Expr(NodeType::FloatLit) {} 
    double value = 0.0; 
};


struct StringLit : Expr { 
    StringLit() : Expr(NodeType::StringLit) {} 
    std::string value; 
};

struct BoolLit : Expr { 
    BoolLit() : Expr(NodeType::BoolLit) {} 
    bool value = false; 
};

struct NilLit : Expr { 
    NilLit() : Expr(NodeType::NilLit) {} 
};

struct ArrayLit : Expr {
    ArrayLit() : Expr(NodeType::ArrayLit) {}
    std::vector< ExprPtr > elements;
};

struct BlockLit : Expr {
    BlockLit() : Expr(NodeType::BlockLit) {}
    std::vector<std::string> params;
    std::vector< StmtPtr > body;
};

struct SelfExpr : Expr { 
    SelfExpr() :Expr(NodeType::SelfExpr) {} 
};

struct Identifier : Expr {
    Identifier() : Expr(NodeType::Identifier) {}
    std::string name;
};

struct FieldRead : Expr {
    FieldRead() : Expr(NodeType::FieldRead) {}
    std::string name;
};

struct SelfCall : Expr {
    SelfCall() : Expr(NodeType::SelfCall) {}
    std::string name;
    std::vector<ExprPtr> args;
};

struct MethodCall : Expr {
    MethodCall() : Expr(NodeType::MethodCall) {}
    ExprPtr receiver;
    std::string method;
    std::vector<ExprPtr> args;
};

struct IndexGet : Expr {
    IndexGet() : Expr(NodeType::IndexGet) {}
    ExprPtr receiver;
    ExprPtr index;
};

struct UnaryExpr : Expr {
    UnaryExpr() : Expr(NodeType::UnaryExpr) {}
    std::string op;
    ExprPtr operand;
};

struct BinaryExpr : Expr {
    BinaryExpr() : Expr(NodeType::BinaryExpr) {}
    std::string op;
    ExprPtr left;
    ExprPtr right;
};

struct IsExpr : Expr {
    IsExpr() : Expr(NodeType::IsExpr) {}
    ExprPtr value;
    std::string class_name;
};

struct NewExpr : Expr {
    NewExpr() : Expr(NodeType::NewExpr) {}
    std::string class_name;
    bool has_args = false;
    std::vector<ExprPtr> args;
};

struct IfExpr : Expr {
    IfExpr() : Expr(NodeType::IfExpr) {}
    ExprPtr cond;
    std::vector<StmtPtr> then_body;
    bool has_else = false;
    std::vector<StmtPtr> else_body;
};

struct VarDecl : Stmt {
    VarDecl() : Stmt(NodeType::VarDecl) {}
    std::string name;
    ExprPtr init;
};

struct WhileStmt : Stmt {
    WhileStmt() : Stmt(NodeType::WhileStmt) {}
    ExprPtr cond;
    std::vector<StmtPtr> body;
};

struct ReturnStmt : Stmt {
    ReturnStmt() : Stmt(NodeType::ReturnStmt) {}
    ExprPtr value;
};

struct StopStmt: Stmt { 
    StopStmt() : Stmt(NodeType::StopStmt) {} 
};

struct AgainStmt :Stmt { 
    AgainStmt() : Stmt(NodeType::AgainStmt) {} 
};

struct UnlinkStmt :Stmt { 
    UnlinkStmt() : Stmt(NodeType::UnlinkStmt) {} 
    ExprPtr target;
};

struct ExprStmt : Stmt {
    ExprStmt() : Stmt(NodeType::ExprStmt) {}
    ExprPtr expr;
};

struct AssignStmt : Stmt {
    AssignStmt() : Stmt(NodeType::AssignStmt) {}
    ExprPtr target;
    ExprPtr value;
};

struct FieldDecl : ClassMember {
    FieldDecl() : ClassMember(NodeType::FieldDecl) {}
    std::string name;
};

struct MethodDecl : ClassMember {
    MethodDecl() : ClassMember(NodeType::MethodDecl) {}
    std::string name;
    std::vector<std::string> params;
    std::vector<StmtPtr> body;
};

struct InitDecl : ClassMember {
    InitDecl() : ClassMember(NodeType::InitDecl) {}
    std::vector<std::string> params;
    bool has_super = false;
    std::vector<ExprPtr> super_args;
    std::vector<StmtPtr> body;
};

}
