#include "ast_print.h"

#include <iostream>

namespace envoi {

static void print_expr(const Expr* e, int lvl);
static void print_stmt(const Stmt* s, int lvl);
static void print_member(const ClassMember* m, int lvl);

static void print_expr(const Expr* e, int lvl) {

    for (int i = 0; i < lvl; ++i) {
        std::cout << "  ";
    }

    switch (e->node_type) {
        case Node::NodeType::IntLit: {
            const IntLit* x = static_cast<const IntLit*>(e);
            std::cout << "Int " << x->value << "\n";
            break;
        }
        case Node::NodeType::FloatLit: {
            const FloatLit* x = static_cast<const FloatLit*>(e);
            std::cout << "Float " << x->value << "\n";
            break;
        }
        case Node::NodeType::StringLit: {
            const StringLit* x = static_cast<const StringLit*>(e);
            std::cout << "String " << x->value << "\n";
            break;
        }
        case Node::NodeType::BoolLit: {
            const BoolLit* x = static_cast<const BoolLit*>(e);
            std::cout << "Bool " << (x->value ? "true" : "false") << "\n";
            break;
        }
        case Node::NodeType::NilLit:
            std::cout << "Nil\n";
            break;
        case Node::NodeType::SelfExpr:
            std::cout << "self\n";
            break;
        case Node::NodeType::Identifier: {
            const Identifier* x = static_cast<const Identifier*>(e);
            std::cout << "Ident " << x->name << "\n";
            break;
        }
        case Node::NodeType::FieldRead: {
            const FieldRead* x = static_cast<const FieldRead*>(e);
            std::cout << "Field " << x->name << "\n";
            break;
        }
        case Node::NodeType::ArrayLit: {
            const ArrayLit* x = static_cast<const ArrayLit*>(e);
            std::cout << "Array\n";
            for (auto& el : x->elements) {
                print_expr(el.get(), lvl + 1);
            }
            break;
        }
        case Node::NodeType::BlockLit: {
            const BlockLit* x = static_cast<const BlockLit*>(e);
            std::cout << "Block";
            for (auto& p : x->params) {
                std::cout << " " << p;
            }
            std::cout << "\n";
            for (auto& s : x->body) {
                print_stmt(s.get(), lvl + 1);
            }
            break;
        }
        case Node::NodeType::SelfCall: {
            const SelfCall* x = static_cast<const SelfCall*>(e);
            std::cout << "SelfCall " << x->name << "\n";
            for (auto& a : x->args) {
                print_expr(a.get(), lvl + 1);
            }
            break;
        }
        case Node::NodeType::MethodCall: {
            const MethodCall* x = static_cast<const MethodCall*>(e);
            std::cout << "Call ." << x->method << "\n";
            print_expr(x->receiver.get(), lvl + 1);
            for (auto& a : x->args) {
                print_expr(a.get(), lvl + 1);
            }
            break;
        }
        case Node::NodeType::IndexGet: {
            const IndexGet* x = static_cast<const IndexGet*>(e);
            std::cout << "Index\n";
            print_expr(x->receiver.get(), lvl + 1);
            print_expr(x->index.get(), lvl + 1);
            break;
        }
        case Node::NodeType::UnaryExpr: {
            const UnaryExpr* x = static_cast<const UnaryExpr*>(e);
            std::cout << "Unary " << x->op << "\n";
            print_expr(x->operand.get(), lvl + 1);
            break;
        }
        case Node::NodeType::BinaryExpr: {
            const BinaryExpr* x = static_cast<const BinaryExpr*>(e);
            std::cout << "Binary " << x->op << "\n";
            print_expr(x->left.get(),  lvl + 1);
            print_expr(x->right.get(), lvl + 1);
            break;
        }
        case Node::NodeType::IsExpr: {
            const IsExpr* x = static_cast<const IsExpr*>(e);
            std::cout << "Is " << x->class_name << "\n";
            print_expr(x->value.get(), lvl + 1);
            break;
        }
        case Node::NodeType::NewExpr: {
            const NewExpr* x = static_cast<const NewExpr*>(e);
            std::cout << "New " << x->class_name << "\n";
            for (auto& a : x->args) {
                print_expr(a.get(), lvl + 1);
            }
            break;
        }
        case Node::NodeType::IfExpr: {
            const IfExpr* x = static_cast<const IfExpr*>(e);
            std::cout << "If\n";
            print_expr(x->cond.get(), lvl + 1);
            for (auto& s : x->then_body) {
                print_stmt(s.get(), lvl + 1);
            }
            if (x->has_else) {
                for (auto& s : x->else_body) {
                    print_stmt(s.get(), lvl + 1);
                }
            }
            break;
        }
        default:
            std::cout << "?\n";
            break;
    }
}

static void print_stmt(const Stmt* s, int lvl) {
    for (int i = 0; i < lvl; ++i) {
        std::cout << "  ";
    }

    switch (s->node_type) {
        case Node::NodeType::VarDecl: {
            const VarDecl* x = static_cast<const VarDecl*>(s);
            std::cout << "Var " << x->name << "\n";
            print_expr(x->init.get(), lvl + 1);
            break;
        }
        case Node::NodeType::WhileStmt: {
            const WhileStmt* x = static_cast<const WhileStmt*>(s);
            std::cout << "While\n";
            print_expr(x->cond.get(), lvl + 1);
            for (auto& st : x->body) {
                print_stmt(st.get(), lvl + 1);
            }
            break;
        }
        case Node::NodeType::ReturnStmt: {
            const ReturnStmt* x = static_cast<const ReturnStmt*>(s);
            std::cout << "Return\n";
            if (x->value) print_expr(x->value.get(), lvl + 1);
            break;
        }
        case Node::NodeType::StopStmt:
            std::cout << "Stop\n";
            break;
        case Node::NodeType::AgainStmt:
            std::cout << "Again\n";
            break;
        case Node::NodeType::UnlinkStmt: {
            const UnlinkStmt* x = static_cast<const UnlinkStmt*>(s);
            std::cout << "Unlink\n";
            if (x->target) print_expr(x->target.get(), lvl + 1);
            break;
        }
        case Node::NodeType::ExprStmt: {
            const ExprStmt* x = static_cast<const ExprStmt*>(s);
            std::cout << "Expr\n";
            print_expr(x->expr.get(), lvl + 1);
            break;
        }
        case Node::NodeType::AssignStmt: {
            const AssignStmt* x = static_cast<const AssignStmt*>(s);
            std::cout << "Assign\n";
            print_expr(x->target.get(), lvl + 1);
            print_expr(x->value.get(),  lvl + 1);
            break;
        }
        default:
            std::cout << "?\n";
            break;
    }
}

static void print_member(const ClassMember* m, int lvl) {
    for (int i = 0; i < lvl; ++i) {
        std::cout << "  ";
    }

    switch (m->node_type) {
        case Node::NodeType::FieldDecl: {
            const FieldDecl* x = static_cast<const FieldDecl*>(m);
            std::cout << "Field " << x->name << "\n";
            break;
        }
        case Node::NodeType::MethodDecl: {
            const MethodDecl* x = static_cast<const MethodDecl*>(m);
            std::cout << "Method " << x->name;
            for (auto& p : x->params) {
                std::cout << " " << p;
            }
            std::cout << "\n";
            for (auto& st : x->body) {
                print_stmt(st.get(), lvl + 1);
            }
            break;
        }
        case Node::NodeType::InitDecl: {
            const InitDecl* x = static_cast<const InitDecl*>(m);
            std::cout << "Init";
            for (auto& p : x->params) {
                std::cout << " " << p;
            }
            if (x->has_super) std::cout << " : super";
            std::cout << "\n";
            if (x->has_super) {
                for (auto& a : x->super_args) {
                    print_expr(a.get(), lvl + 1);
                }
            }
            for (auto& st : x->body) {
                print_stmt(st.get(), lvl + 1);
            }
            break;
        }
        default:
            std::cout << "?\n";
            break;
    }
}

void print_module(const Programm& mod) {
    std::cout << "Module\n";
    for (auto& c : mod.classes) {
        std::cout << "  Class " << c->name;
        if (c->has_parent) std::cout << " : " << c->parent_name;
        std::cout << "\n";
        for (auto& m : c->members) {
            print_member(m.get(), 2);
        }
    }
}

}
