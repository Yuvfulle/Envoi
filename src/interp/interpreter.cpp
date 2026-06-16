#include "interpreter.h"

#include "env.h"
#include "../runtime/builtins/builtins.h"
#include "../runtime/io.h"
#include "../runtime/heap.h"
#include "../runtime/signals.h"
#include "../sema/class_table.h"

#include <iostream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace envoi::interp {

using namespace envoi::run_time;


struct SaveLoop {
    std::uint64_t& active_id;
    std::uint64_t previous_id;

    SaveLoop(std::uint64_t& id, std::uint64_t new_id) : active_id(id), previous_id(id) { 
        active_id = new_id; 
    }

    ~SaveLoop() { 
        active_id = previous_id; 
    }

    SaveLoop(const SaveLoop&) = delete;
    SaveLoop& operator=(const SaveLoop&) = delete;
};



Interpreter::Interpreter(std::string filename, sema::ClassTable& ct): filename_(std::move(filename)), class_table_(ct) {
    heap_.set_roots(this);
}


Interpreter::FrameContex Interpreter::snapshot() const {
    return FrameContex{ env_, self_, method_id_, loop_id_ };
}

void Interpreter::restore(const FrameContex& frame) {
    env_ = frame.env;
    self_ = frame.self;
    method_id_ = frame.method_id;
    loop_id_ = frame.loop_id;
}

void Interpreter::trace_roots(Marker& marker) {
    for (FrameContex& frame : frame_stack_) {
        if (frame.env) {
            marker.mark(frame.env);
        }
        marker.mark_value(frame.self);
    }
    if (env_){ 
        marker.mark(env_);
    }
    marker.mark_value(self_);
}

int Interpreter::run() {
    sema::ClassInfo* main_cls = class_table_.find_user_class("Main");

    try {
        Value result;
        try {
            std::vector<Value> empty;
            Value main_obj = new_user_object(main_cls, empty);

            result = dispatch_method(main_obj, "run", empty);
        } catch (ReturnSig&) {
            raise_invalid_cf("non-local return targets an activation that has already finished");
        } catch (StopSig&) {
            raise_invalid_cf("stop targets a loop that has already finished");
        } catch (AgainSig&) {
            raise_invalid_cf("again targets a loop that has already finished");
        }

        if (result.is_int()) {
            return result.i % 256;
        }
        if (result.is_nil()){
            return 0;
        }
        return 1;
    } catch (const ExitSig& exit_signal) {

        return exit_signal.code;

    } catch (const RuntimeError& RUNTIME_ERROR) {
        if (RUNTIME_ERROR.type() == RuntimeError::Error_Type::Panic) {
            std::cerr << RUNTIME_ERROR.message() << "\n";
        } else {
            std::cerr << RUNTIME_ERROR.label() << ": " << RUNTIME_ERROR.message() << "\n";
        }
        return 1;
    }
}


Value Interpreter::dispatch_method(Value value, const std::string& name,std::vector<Value>& args) {
    PinValue pin_recv(heap_, value);

    if (value.tag == Tag::Console){
         return call_console_method(heap_, name, args);
    }
    if (value.tag == Tag::System) {
        return call_system_method(heap_, name, args);
    }

    if (value.tag == Tag::Object && value.obj && value.obj->cls) {
        sema::ClassInfo* cls = value.obj->cls;
        while (cls) {
            auto it = cls->methods.find(name);

            if (it != cls->methods.end()) {
                return call_user_method(value.obj, it->second.node, cls, args);
            }
            cls = cls->parent_info;
        }
    }

    return dispatch_builtin(*this, value, name, args);
}

Value Interpreter::call_user_method(Object* obj, MethodDecl* method,sema::ClassInfo* def_class,std::vector<Value>& args) {
    if (method->params.size() != args.size()) {
        raise_argument(std::string("method '") + method->name + "' on '" + (def_class ? def_class->name : std::string("?")) +"' expects " + std::to_string(method->params.size()) +" arg(s), got " + std::to_string(args.size()));
    }

    SaveScope activ_scope(*this);
    std::uint64_t my_id = ++next_id_;


    Env* new_env = heap_.alloc<Env>(heap_, nullptr);
    env_ = new_env;
    self_ = Value::object(obj);
    method_id_ = my_id;
    // loop_id_ = 0;


    for (std::size_t i = 0; i < method->params.size(); ++i) {
        new_env->declare(method->params[i], args[i]);
    }

    try {
        return exec_stmt_list(method->body);

    } catch (ReturnSig& sig) {

        if (sig.target_id == my_id) {
            return sig.value;
        }

        throw;
    }
}

Value Interpreter::create_from_new(const std::string& cls, std::vector<Value>& args){
    if (cls == "Object") {
        if (!args.empty()) {
            raise_argument("Object: init expects 0 args but got " + std::to_string(args.size()));
        }

        Object* obj = heap_.alloc<Object>();
        obj->cls = nullptr;

        return Value::object(obj);
    }

    if (cls == "Array") {
        if (args.empty()) {
            return Value::array(heap_.alloc<Array>());
        }

        if (args.size() > 2) {
            raise_argument("Array: new expects 0, 1 or 2 args, got " + std::to_string(args.size()));
        }

        if (!args[0].is_int()) {
            raise_argument("Array: new expects Int size, got " + type_name(args[0]));
        }

        long long n = args[0].i;

        if (n < 0) {
            raise_argument("Array: new size must be >= 0, got " + std::to_string(n));
        }

        Value fill = Value::nil();

        if (args.size() == 2) {
            fill = args[1];
        }

        Array* arr = heap_.alloc<Array>();

        arr->elements.assign(static_cast<std::size_t>(n), fill);

        return Value::array(arr);
    }


    if (cls == "Int") {
        if (args.size() != 1){
            raise_argument("Int: new expects 1 arg, got " + std::to_string(args.size()));
        }

        if (!args[0].is_int()){
            raise_argument("Int: new expects Int, got " + type_name(args[0]));
        }

        return args[0];
    }

    if (cls == "Float") {
        if (args.size() != 1){
            raise_argument("Float: new expects 1 arg, got " + std::to_string(args.size()));
        }

        if (!args[0].is_float()) {
            raise_argument("Float: new expects Float, got " + type_name(args[0]));
        }
        return args[0];
    }

    if (cls == "Bool") {
        if (args.size() != 1){
            raise_argument("Bool: new expects 1 arg, got " + std::to_string(args.size()));
        }
        if (!args[0].is_bool()){
            raise_argument("Bool: new expects Bool, got " + type_name(args[0]));
        }
        return args[0];
    }

    if (cls == "String") {
        if (args.size() != 1)  {
            raise_argument("String: new expects 1 arg, got " + std::to_string(args.size()));
        }
        if (!args[0].is_str()) {
            raise_argument("String: new expects String, got " + type_name(args[0]));
        }
        return args[0];
    }


    if (auto* info = class_table_.find_user_class(cls)) {
        
        return new_user_object(info, args);
    }

    raise_non_instantiable(cls);
}

Value Interpreter::new_user_object(sema::ClassInfo* base_cls, std::vector<Value>& args) {
    Object* obj = heap_.alloc<Object>();

    obj->cls = base_cls;
    sema::ClassInfo* cls = base_cls;

    while(cls){
        for (const auto& [fname, _] : cls->fields) {
            obj->fields[fname] = Value::nil();
        }

        cls = cls->parent_info;
    }

    run_init_chain(obj, base_cls, args);

    return Value::object(obj);
}

void Interpreter::run_init_chain(Object* obj, sema::ClassInfo* cls,std::vector<Value>& args) {
    sema::ClassInfo* def_class = cls;
    InitDecl* node = nullptr;

    while (def_class) {
        if (def_class->init.has_value()) { 
            node = def_class->init->node; 
            break; 
        }
        def_class = def_class->parent_info;
    }
    if (!node) {
        if (!args.empty()) {
            raise_argument(std::string("init of '") + (cls ? cls->name : std::string("Object")) + "' expects 0 args, got " + std::to_string(args.size()));
        }
        return;
    }
    if (node->params.size() != args.size()) {
        raise_argument(std::string("init of '") + (def_class ? def_class->name : std::string("Object")) + "' expects " + std::to_string(node->params.size()) +" args, got " + std::to_string(args.size()));
    }

    run_init(obj, def_class, node, args);
}

void Interpreter::run_init(Object* obj, sema::ClassInfo* def_class,InitDecl* node, std::vector<Value>& args) {
    SaveScope activ_scope(*this);
    std::uint64_t my_id = ++next_id_;

    Env* new_env = heap_.alloc<Env>(heap_, nullptr);
    env_ = new_env;
    self_ = Value::object(obj);
    method_id_ = my_id;
    // loop_id_ = 0;

    for (std::size_t i = 0; i < node->params.size(); ++i) {
        new_env->declare(node->params[i], args[i]);
    }

    try {
        std::vector<Value> super_args;
        PinValues pin_super(heap_, super_args);

        if (node->has_super) {
            super_args.reserve(node->super_args.size());
            for (auto& argument : node->super_args) {
                super_args.push_back(eval_expr(*argument));
            }
        }

        if (def_class->parent_info) {
            run_init_chain(obj, def_class->parent_info, super_args);
        }

        for (auto& statement : node->body) {
            exec_stmt(*statement);
        }

    } catch (ReturnSig& sig) {
        if (sig.target_id == my_id) {
            return; 
        }  
        throw;
    }
}

Value Interpreter::exec_stmt_list(std::vector<std::unique_ptr<Stmt>>& stmts) {
    Value last = Value::nil();

    for (auto& statement : stmts) {
        if (statement->node_type == Node::NodeType::ExprStmt) {
            last = eval_expr(*static_cast<ExprStmt&>(*statement).expr);

        } else {
            last = Value::nil();
            exec_stmt(*statement);
        }
    }
    return last;
}

Value Interpreter::exec_inline_body(std::vector<std::unique_ptr<Stmt>>& stmts) {
    Env* prev = env_;
    env_ = heap_.alloc<Env>(heap_, prev);

    Value last;

    try {
        last = exec_stmt_list(stmts);
    } catch (...) {
        env_ = prev;
        throw;
    }

    env_ = prev;
    return last;

}



Value Interpreter::call_block(Block* blk, std::vector<Value>& args) {
    if (!blk || !blk->literal) {
        raise_argument("internal: null Block");
    }
    BlockLit* lit = blk->literal;

    const std::size_t param_count = lit->params.size();
    const std::size_t have = blk->bound_args.size() + args.size();

    if (have < param_count) {
        Block* partial = heap_.alloc<Block>();
        partial->literal = lit;
        partial->environment = blk->environment;

        partial->lexical_self = blk->lexical_self;

        partial->enclosing_method_id = blk->enclosing_method_id;

        partial->bound_args = blk->bound_args;

        for (Value& argument : args) {
            partial->bound_args.push_back(argument);
        }

        return Value::block(partial);
    }

    if (have > param_count) {
        raise_argument("block expects " + std::to_string(param_count) +" args but got " + std::to_string(have));
    }

    SaveScope activ_scope(*this);

    Env* new_env = heap_.alloc<Env>(heap_, blk->environment);
    env_ = new_env;
    self_ = blk->lexical_self;
    method_id_ = blk->enclosing_method_id;

    std::size_t i = 0;
    for (Value& alrd_arguments : blk->bound_args){
        new_env->declare(lit->params[i++], alrd_arguments);
    }
    for (Value& arguments : args){
        new_env->declare(lit->params[i++], arguments);
    }

    return exec_stmt_list(lit->body);
}

Value Interpreter::call_block_checked(Block* blk, std::vector<Value>& args,const char* who) {
    if (!blk || !blk->literal) {
        raise_argument("internal: null Block");
    }

    const std::size_t need = blk->literal->params.size();

    const std::size_t have = blk->bound_args.size() + args.size();

    if (have != need) {
        raise_argument(std::string(who) + ": block expects " + std::to_string(need - blk->bound_args.size()) + " args, but " + std::to_string(args.size()) + " provided");
    }

    return call_block(blk, args);
}

Value Interpreter::builtin_while_true(Block* cond, Block* body) {
    std::uint64_t id_for_loop = ++next_id_;

    SaveLoop active_loop(loop_id_, id_for_loop);

    while (true) {
        try {
            std::vector<Value> empty;
            Value condition_block = call_block_checked(cond, empty, "Block.while_true cond");

            if (!condition_block.is_bool()) {
                raise_argument("Block.while_true: cond block must return Bool, got " + type_name(condition_block));
            }
            if (!condition_block.b){
                break;
            }

            std::vector<Value> empty2;

            call_block_checked(body, empty2, "Block.while_true body");

        } catch (StopSig& sig) {
            if (sig.target_id == id_for_loop) {
                break;
            }
            throw;
        } catch (AgainSig& sig) {
            //возможно потом перейду на Руби семантику но пока хз,посмотрим
            if (sig.target_id == id_for_loop) {
                continue;
            }
            throw;
        }
    }
    return Value::nil();
}

void Interpreter::exec_stmt(Stmt& statement) {
    heap_.try_collect();

    switch (statement.node_type) {
        case Node::NodeType::VarDecl:
            return exec_var_decl(static_cast<VarDecl&>(statement));

        case Node::NodeType::WhileStmt:  
            return exec_while(static_cast<WhileStmt&>(statement));

        case Node::NodeType::ReturnStmt: 
            return exec_return(static_cast<ReturnStmt&>(statement));

        case Node::NodeType::StopStmt:   
            return exec_stop(static_cast<StopStmt&>(statement));

        case Node::NodeType::AgainStmt:  
            return exec_again(static_cast<AgainStmt&>(statement));

        case Node::NodeType::ExprStmt:
            return exec_expr_stmt(static_cast<ExprStmt&>(statement));

        case Node::NodeType::AssignStmt: 
            return exec_assign(static_cast<AssignStmt&>(statement));

        case Node::NodeType::UnlinkStmt:
            return exec_unlink(static_cast<UnlinkStmt&>(statement));

        default: 
            break;
    }
}

void Interpreter::exec_var_decl(VarDecl& var) {
    Cell* cell = env_->declare(var.name, Value::nil());
    cell->value = eval_expr(*var.init);
}

void Interpreter::run_loop(Expr& cond, std::vector<std::unique_ptr<Stmt>>& body) {
    std::uint64_t id_for_loop = ++next_id_;
    SaveLoop guard(loop_id_, id_for_loop);
    while (true) {
        try {
            Value condition = eval_expr(cond);
            if (!condition.is_bool()) {
                raise_argument("while condition must return Bool, got " + type_name(condition));
            }
            if (!condition.b) {
                break;
            }
            exec_inline_body(body);
        } catch (StopSig& sig) {
            if (sig.target_id == id_for_loop) {
                break;
            }
            throw;
        } catch (AgainSig& sig) {
            if (sig.target_id == id_for_loop) {
                continue;
            }
            throw;
        }
    }
}

void Interpreter::exec_while(WhileStmt& while_stmt) { 
    run_loop(*while_stmt.cond, while_stmt.body); 
}

void Interpreter::exec_return(ReturnStmt& return_statement) {
    Value value = Value::nil();

    if(return_statement.value){
        value = eval_expr(*return_statement.value);
    }

    throw ReturnSig{method_id_, value};
}

void Interpreter::exec_stop (StopStmt&)  { 
    throw StopSig{loop_id_}; 
}

void Interpreter::exec_again(AgainStmt&) { 
    throw AgainSig{loop_id_}; 
}

void Interpreter::exec_expr_stmt(ExprStmt& statement) { 
    (void)eval_expr(*statement.expr); 
}

void Interpreter::exec_assign(AssignStmt& assign) {
    switch (assign.target->node_type) {
        case Node::NodeType::Identifier: {
            auto& id = static_cast<Identifier&>(*assign.target);

            Value value = eval_expr(*assign.value);

            Cell* cell = env_->find(id.name);

            cell->value = value;

            return;
        }
        case Node::NodeType::FieldRead: {
            auto& field_read = static_cast<FieldRead&>(*assign.target);

            Value value = eval_expr(*assign.value);

            self_.obj->fields[field_read.name] = value;

            return;
        }
        case Node::NodeType::IndexGet: {
            auto& get_idx = static_cast<IndexGet&>(*assign.target);

            Value reciev = eval_expr(*get_idx.receiver);
            PinValue pin_recv(heap_, reciev);

            Value idx = eval_expr(*get_idx.index);
            PinValue pin_idx(heap_, idx);

            Value value = eval_expr(*assign.value);

            std::vector<Value> args = {idx, value};
            PinValues pin_args(heap_, args);

            dispatch_method(reciev, "__set_index__", args);

            return;
        }
        default: 
            break;
    }
}

void Interpreter::exec_unlink(UnlinkStmt& unlink) {
    switch (unlink.target->node_type) {
        case Node::NodeType::Identifier: {
            auto& id = static_cast<Identifier&>(*unlink.target);
            Cell* cell = env_->find(id.name);
            cell->value = Value::nil();
            return;
        }

        case Node::NodeType::FieldRead: {
            auto& field = static_cast<FieldRead&>(*unlink.target);
            self_.obj->fields[field.name] = Value::nil();
            return;
        }

        case Node::NodeType::IndexGet: {
            auto& get_idx = static_cast<IndexGet&>(*unlink.target);

            Value recv = eval_expr(*get_idx.receiver);
            PinValue pin_recv(heap_, recv);

            Value idx = eval_expr(*get_idx.index);
            PinValue pin_idx(heap_, idx);

            std::vector<Value> args = {idx, Value::nil()};
            PinValues pin_args(heap_, args);

            dispatch_method(recv, "__set_index__", args);
            return;
        }

        default:
            return;
    }
}

Value Interpreter::eval_expr(Expr& expression) {
    switch (expression.node_type) {
        case Node::NodeType::IntLit:    
            return Value::integer(static_cast<IntLit&>(expression).value);

        case Node::NodeType::FloatLit:  
            return Value::floating(static_cast<FloatLit&>(expression).value);

        case Node::NodeType::BoolLit:
            return Value::boolean(static_cast<BoolLit&>(expression).value);

        case Node::NodeType::NilLit:    
            return Value::nil();

        case Node::NodeType::StringLit: 
            return Value::string(heap_.alloc<Str>(static_cast<StringLit&>(expression).value));

        case Node::NodeType::ArrayLit:  
            return eval_array_lit(static_cast<ArrayLit&>(expression));

        case Node::NodeType::BlockLit:  
            return eval_block_lit(static_cast<BlockLit&>(expression));

        case Node::NodeType::SelfExpr:  
            return eval_self(static_cast<SelfExpr&>(expression));

        case Node::NodeType::Identifier:
            return eval_identifier(static_cast<Identifier&>(expression));

        case Node::NodeType::FieldRead: 
            return eval_field_read(static_cast<FieldRead&>(expression));

        case Node::NodeType::SelfCall:  
            return eval_self_call(static_cast<SelfCall&>(expression));

        case Node::NodeType::MethodCall:
            return eval_method_call(static_cast<MethodCall&>(expression));

        case Node::NodeType::IndexGet:      
            return eval_index_get(static_cast<IndexGet&>(expression));

        case Node::NodeType::UnaryExpr: 
            return eval_unary(static_cast<UnaryExpr&>(expression));

        case Node::NodeType::BinaryExpr:
            return eval_binary(static_cast<BinaryExpr&>(expression));

        case Node::NodeType::IsExpr:    
            return eval_is(static_cast<IsExpr&>(expression));

        case Node::NodeType::NewExpr:   
            return eval_new(static_cast<NewExpr&>(expression));

        case Node::NodeType::IfExpr:    
            return eval_if(static_cast<IfExpr&>(expression));

        default: 
            return Value::nil();
    }
}

Value Interpreter::eval_self(SelfExpr&) { 
    return self_; 
}

Value Interpreter::eval_identifier(Identifier& identifier) {
    if (env_) {
        Cell* cell = env_->find(identifier.name);
        if (cell) {
            return cell->value;
        }
    }
    if (identifier.name == "Console") {
        return Value::console();
    }

    if (identifier.name == "System"){
        return Value::system_();
    }
    
    raise_no_method(std::string("undefined name :") + identifier.name);
}

Value Interpreter::eval_field_read(FieldRead& field_read) {
    auto field = self_.obj->fields.find(field_read.name);
    
    if (field == self_.obj->fields.end()) {
        raise_no_method(std::string("internal: field '") + field_read.name + "' not present on " + type_name(self_));
    }
    return field->second;
}

Value Interpreter::eval_self_call(SelfCall& call) {
    std::vector<Value> args;
    PinValues pin_args(heap_, args);

    args.reserve(call.args.size());

    for (auto& argument : call.args) {
        args.push_back(eval_expr(*argument));
    }

    return dispatch_method(self_, call.name, args);
}

Value Interpreter::eval_method_call(MethodCall& call) {
    Value recv = eval_expr(*call.receiver);
    PinValue pin_recv(heap_, recv);

    std::vector<Value> args;
    PinValues pin_args(heap_, args);

    args.reserve(call.args.size());

    for (auto& argument : call.args){
        args.push_back(eval_expr(*argument));
    }

    return dispatch_method(recv, call.method, args);
}

Value Interpreter::eval_index_get(IndexGet& get_idx) {
    Value recv = eval_expr(*get_idx.receiver);
    PinValue pin_recv(heap_, recv);

    Value idx = eval_expr(*get_idx.index);
    std::vector<Value> args = {idx};
    PinValues pin_args(heap_, args);

    return dispatch_method(recv, "__get_index__", args);
}

Value Interpreter::eval_unary(UnaryExpr& unary) {
    Value value = eval_expr(*unary.operand);
    PinValue pin_v(heap_, value);

    std::vector<Value> empty;

    if (unary.op == "!"){
        return dispatch_method(value, "not", empty);
    }

    if (unary.op == "-") {
        return dispatch_method(value, "negate", empty);
    }

    raise_no_method(std::string("unary operator '") + unary.op + "' has no method mapping");
}

Value Interpreter::eval_binary(BinaryExpr& binary) {
    const std::string& oper = binary.op;

    if (oper == "&&") {
        Value left = eval_expr(*binary.left);
        if (!left.is_bool()) {
            raise_no_method(std::string("method 'and' is not defined on ") + type_name(left));
        }

        if (!left.b) {
            return Value::boolean(false);
        }
        Value right = eval_expr(*binary.right);

        if (!right.is_bool()){ 
            raise_argument("Bool.and: block must return Bool, got " + type_name(right));
        }

        return right;
    }

    if (oper == "||") {
        Value left = eval_expr(*binary.left);
        if (!left.is_bool()) {
            raise_no_method("method 'or' is not defined on " + type_name(left));
        }

        if (left.b) {
            return Value::boolean(true);
        }

        Value right = eval_expr(*binary.right);

        if (!right.is_bool()) {
            raise_argument("Bool.or: block must return Bool, got " + type_name(right));
        }

        return right;
    }

    if (oper == "!=") {
        Value left = eval_expr(*binary.left);
        PinValue pin_l(heap_, left);

        Value right = eval_expr(*binary.right);
        PinValue pin_r(heap_, right);

        std::vector<Value> args = {right};
        PinValues pin_args(heap_, args);
        Value equals = dispatch_method(left, "__eq__", args);
     
        if (!equals.is_bool()) {
            raise_argument("'__eq__' must return Bool for '!=', got " + type_name(equals));
        }

        return Value::boolean(!equals.b);
    }

    static const std::unordered_map<std::string, std::string> table = {
        {"+", "__add__"}, {"-", "__sub__"}, 

        {"*", "__mul__"},{"/", "__div__"}, 
        
        {"%", "__mod__"},


        {"<", "__lt__"}, {">", "__gt__"}, 

        {"<=", "__le__"}, {">=", "__ge__"},

        {"==", "__eq__"},
    };

    auto find_oper = table.find(oper);

    if (find_oper == table.end()) {
        raise_no_method(std::string("binary operator '") + oper + "' don't have suitable method");
    }

    Value left = eval_expr(*binary.left);
    PinValue pin_l(heap_, left);

    Value right = eval_expr(*binary.right);
    PinValue pin_r(heap_, right);

    std::vector<Value> args = {right};
    PinValues pin_args(heap_, args);

    return dispatch_method(left, find_oper->second, args);
}

Value Interpreter::eval_is(IsExpr& is) {
    Value value = eval_expr(*is.value);
    return Value::boolean(value_is_class(value, is.class_name));
}

Value Interpreter::eval_new(NewExpr& new_expr) {
    std::vector<Value> args;
    PinValues pin_args(heap_, args);

    if (new_expr.has_args) {
        args.reserve(new_expr.args.size());

        for (auto& argument : new_expr.args) {
            args.push_back(eval_expr(*argument));
        }
        
    }
    return create_from_new(new_expr.class_name, args);
}

Value Interpreter::eval_if(IfExpr& if_expression) {
    Value condition = eval_expr(*if_expression.cond);

    if (!condition.is_bool()) {
        raise_no_method(std::string("method '") + std::string(if_expression.has_else ? "if_else" : "if_true") +"' is not defined on " + type_name(condition));
    }
    if (condition.b){
        return exec_inline_body(if_expression.then_body);
    }
    if (if_expression.has_else){
        return exec_inline_body(if_expression.else_body);
    }

    return Value::nil();
}

Value Interpreter::eval_array_lit(ArrayLit& array) {
    Array* new_array = heap_.alloc<Array>();
    Value result = Value::array(new_array);
    PinValue pin(heap_, result);

    new_array->elements.reserve(array.elements.size());

    for (auto& element : array.elements) {
        new_array->elements.push_back(eval_expr(*element));
    }
    return result;
}

Value Interpreter::eval_block_lit(BlockLit& lit) {
    Block* block = heap_.alloc<Block>();
    
    block->literal = &lit;

    block->environment = env_;
    block->lexical_self = self_;

    block->enclosing_method_id = method_id_;

    return Value::block(block);
}

}
