#pragma once

#include "../parser/ast.h"
#include "class_table.h"

#include <string>
#include <unordered_set>
#include <vector>

namespace envoi { class Reporter; }

namespace envoi::sema {

class Resolver {
public:
    Resolver(std::string filename, Reporter& reporter, ClassTable& ct);

    void resolve_class(ClassInfo& cls);

private:
    enum class BindingType { 
        VarLocal, MethodParam, InitParam, BlockParam 
    };
    enum class ScopeType   { 
        MethodBody, InitBody, Block 
    };

    struct Binding {
        std::string name;
        BindingType kind;
        int line = 0;
        int column = 0;
    };

    struct ScopeCntxt {
        ScopeType kind;
        std::vector<Binding> bindings;
    };

    struct FunctionCntxt {
        bool is_init = false;
        ClassInfo* cls = nullptr;
    };

    std::string filename_;
    Reporter& reporter_;
    ClassTable& class_table_;
    std::vector<ScopeCntxt> scopes_;
    std::vector<FunctionCntxt> func_cntxts_;


    std::unordered_set<std::string> reported_undef_;
    std::unordered_set<std::string> reported_fields_;

    void error(int line, int col, std::string msg);

    void push_scope(ScopeType k);
    void pop_scope();

    struct CurrentScope {
        Resolver& resolver;

        CurrentScope(Resolver& resolver, ScopeType k) : resolver(resolver) { 
            resolver.push_scope(k); 
        }

        ~CurrentScope() { 
            resolver.pop_scope(); 
        }

        CurrentScope(const CurrentScope&) = delete;

        CurrentScope& operator=(const CurrentScope&) = delete;
    };

    struct CurrentFunction {
        Resolver& resolver;

        CurrentFunction(Resolver& resolver, bool is_init, ClassInfo* cls) : resolver(resolver) {
            resolver.func_cntxts_.push_back(FunctionCntxt{is_init, cls});
        }

        ~CurrentFunction() { 
            resolver.func_cntxts_.pop_back(); 
        }

        CurrentFunction(const CurrentFunction&) = delete;

        CurrentFunction& operator=(const CurrentFunction&) = delete;
    };

    const Binding* lookup(const std::string& name) const;
    const Binding* lookup_in_top_scope(const std::string& n) const;

    static const Binding* find_in_scope(const ScopeCntxt& scope, const std::string& name);

    void declare_var_local(const std::string& name, int line, int col);
    void add_method_param(const std::string& name, int line, int col);
    void add_init_param(const std::string& name, int line, int col);
    void add_block_param(const std::string& name, int line, int col);

    void check_user_name(const std::string& name, int line, int col);

    void resolve_method(MethodDecl&, ClassInfo&);
    void resolve_init (InitDecl&, ClassInfo&);

    void visit_stmt(Stmt&);
    void visit_expr(Expr&);

    void visit_var_decl (VarDecl&);
    void visit_while(WhileStmt& );
    void visit_return (ReturnStmt&);
    void visit_stop(StopStmt& );
    void visit_again(AgainStmt&);
    void visit_expr_stmt (ExprStmt&);
    void visit_assign (AssignStmt&);

    void check_assign_target_identifier(const Identifier&);
    void check_assign_target_field (const FieldRead&);
    void check_assign_target_index(const IndexGet& );

    void visit_identifier (Identifier&);
    void visit_field_read(FieldRead& );
    void visit_self_call(SelfCall&);
    void visit_method_call(MethodCall&);
    void visit_index_get (IndexGet& );
    void visit_unary (UnaryExpr&);
    void visit_binary(BinaryExpr&);
    void visit_is_expr(IsExpr&);
    void visit_new(NewExpr&);
    void visit_unlink(UnlinkStmt&);
    

    void check_class_for_is_or_new(const char* form, const std::string& class_name,int line, int col);
    void visit_if (IfExpr&);
    void visit_block_lit(BlockLit&);
    void visit_array_lit(ArrayLit& );

    void visit_inline_block(std::vector<std::unique_ptr<Stmt>>&);
};

}
