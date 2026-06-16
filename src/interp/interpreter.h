#pragma once



#include "../parser/ast.h"
#include "../runtime/gc.h"
#include "../runtime/heap.h"
#include "../runtime/value.h"

#include <cstdint>
#include <string>
#include <vector>

namespace envoi::sema { 
    class ClassTable; 
    struct ClassInfo; 
}

namespace envoi::interp {

class Env;

class Interpreter : public run_time::Heap::PrimordialRoots {
public:
    Interpreter(std::string filename, sema::ClassTable& ct);

    int run();

    run_time::Value call_block(run_time::Block* blk, std::vector<run_time::Value>& args);
    run_time::Value call_block_checked(run_time::Block* blk, std::vector<run_time::Value>& args,const char* who);

    run_time::Value builtin_while_true(run_time::Block* cond, run_time::Block* body);

    run_time::Heap& heap() { 
        return heap_; 
    }

    void trace_roots(run_time::Marker& marker) override;

private:
    std::string filename_;
    sema::ClassTable& class_table_;
    run_time::Heap heap_;

    Env* env_ = nullptr;
    run_time::Value self_;

    std::uint64_t method_id_ = 0;
    std::uint64_t loop_id_ = 0;

    std::uint64_t next_id_ = 0; 

    run_time::Value eval_expr(Expr& expr);
    void exec_stmt(Stmt& stmts);

    run_time::Value exec_stmt_list(std::vector<std::unique_ptr<Stmt>>& stmts);


    run_time::Value exec_inline_body(std::vector<std::unique_ptr<Stmt>>& stmts);

    run_time::Value dispatch_method(run_time::Value recv, const std::string& name,std::vector<run_time::Value>& args);
    run_time::Value call_user_method(run_time::Object* obj, MethodDecl* m,sema::ClassInfo* defining_class,std::vector<run_time::Value>& args);
    run_time::Value create_from_new(const std::string& class_name, std::vector<run_time::Value>& args);
    run_time::Value new_user_object(sema::ClassInfo* cls, std::vector<run_time::Value>& args);

    void run_init_chain(run_time::Object* obj, sema::ClassInfo* cls,std::vector<run_time::Value>& args);
    void run_init(run_time::Object* obj, sema::ClassInfo* defining_class,InitDecl* node, std::vector<run_time::Value>& args);

    run_time::Value eval_identifier(Identifier& expr);
    run_time::Value eval_self(SelfExpr& expr);
    run_time::Value eval_field_read(FieldRead& expr);
    run_time::Value eval_self_call(SelfCall& expr);
    run_time::Value eval_method_call(MethodCall& expr);
    run_time::Value eval_index_get(IndexGet& expr);
    run_time::Value eval_unary(UnaryExpr& expr);
    run_time::Value eval_binary(BinaryExpr& expr);
    run_time::Value eval_is(IsExpr& expr);
    run_time::Value eval_new(NewExpr& expr);
    run_time::Value eval_if(IfExpr& expr);
    run_time::Value eval_array_lit(ArrayLit& expr);
    run_time::Value eval_block_lit(BlockLit& expr);



    void exec_var_decl(VarDecl& stmts);
    void exec_while(WhileStmt& stmts);
    void exec_return(ReturnStmt& stmts);
    void exec_stop(StopStmt& stmts);
    void exec_again(AgainStmt& stmts);
    void exec_expr_stmt(ExprStmt& stmts);
    void exec_assign(AssignStmt& stmts);
    void exec_unlink(UnlinkStmt& stmts);


    void run_loop(Expr& cond, std::vector<std::unique_ptr<Stmt>>& body);


    struct FrameContex {
        Env* env;
        run_time::Value self;
        std::uint64_t method_id;
        std::uint64_t loop_id;
    };
    
    FrameContex snapshot() const;
    void restore(const FrameContex& a);

    std::vector<FrameContex> frame_stack_;

    class SaveScope {
    public:
        explicit SaveScope(Interpreter& interp) : I_(interp) {
            I_.frame_stack_.push_back(I_.snapshot());
        }
        ~SaveScope() {
            I_.restore(I_.frame_stack_.back());
            I_.frame_stack_.pop_back();
        }
        SaveScope(const SaveScope&) = delete;
        SaveScope& operator=(const SaveScope&) = delete;
    private:
        Interpreter& I_;
    };
};

}
