#include "resolver.h"

#include "../diag/diagnostic.h"
#include "builtins.h"

#include <unordered_set>
#include <utility>

namespace envoi::sema {

Resolver::Resolver(std::string filename, Reporter& reporter, ClassTable& class_table): filename_(std::move(filename)), reporter_(reporter), class_table_(class_table) {}

void Resolver::error(int line, int column, std::string msg) {
    reporter_.error(Location{filename_, line, column}, std::move(msg));
}


void Resolver::push_scope(ScopeType type) {
    scopes_.push_back(ScopeCntxt{type, {}});
}

void Resolver::pop_scope() {
    scopes_.pop_back();
}

const Resolver::Binding* Resolver::find_in_scope(const ScopeCntxt& scope, const std::string& name){
    for (const auto& binding : scope.bindings) {
        if (binding.name == name){
            return &binding;
        }
    }
    return nullptr;
}

const Resolver::Binding* Resolver::lookup(const std::string& name) const {
    for (auto scope = scopes_.rbegin(); scope != scopes_.rend(); ++scope) {
        if (auto* binding = find_in_scope(*scope, name)){
            return binding;
        }
    }
    return nullptr;
}

const Resolver::Binding* Resolver::lookup_in_top_scope(const std::string& name) const {
    if (scopes_.empty()){
        return nullptr;
    }

    return find_in_scope(scopes_.back(), name);
}

void Resolver::check_user_name(const std::string& name, int line, int column) {
    if (is_predefined_class_name(name)) {
        error(line, column,std::string("name '") + name + "' cannot be used as a local or parameter");
        return;
    }

    if (class_table_.has_user_class(name)) {
        error(line, column,std::string("name '") + name + "' is belong to user class declared");
        return;
    }

}

void Resolver::declare_var_local(const std::string& name, int line, int col) {
    auto* prev = lookup_in_top_scope(name);

    if (prev != nullptr) {
        error(line, col,std::string("duplicated name '") + name + "' in the same scope (previous at " +std::to_string(prev->line) + ":" + std::to_string(prev->column) + ")");
    } else {
        auto* outer = lookup(name);

        if (outer != nullptr) {
            error(line, col,std::string("var '") + name + "' shadows existing binding (declared at " +std::to_string(outer->line) + ":" + std::to_string(outer->column) + ")");
        }
    }
    scopes_.back().bindings.push_back(Binding{name, BindingType::VarLocal, line, col});
}

void Resolver::add_method_param(const std::string& name, int line, int col) {
    scopes_.back().bindings.push_back(Binding{name, BindingType::MethodParam, line, col});
}

void Resolver::add_init_param(const std::string& name, int line, int col) {
    scopes_.back().bindings.push_back(Binding{name, BindingType::InitParam, line, col});
}

void Resolver::add_block_param(const std::string& name, int line, int col) {
    scopes_.back().bindings.push_back(Binding{name, BindingType::BlockParam, line, col});
}

void Resolver::resolve_class(ClassInfo& cls) {
    if (cls.init.has_value()) {
        const ClassInfo* parent = cls.parent_info;
        int parent_init_param_count = 0;

        if (parent != nullptr) {
            parent_init_param_count = class_table_.effective_init_param_count(*parent);
        }

        if (cls.init->has_super) {
            if (cls.init->super_param_count != parent_init_param_count) {
                error(cls.init->line, cls.init->column,std::string("super(...) parameter count ") + std::to_string(cls.init->super_param_count) + " does not match parent's effective init parameter count " +std::to_string(parent_init_param_count));
            }
        } else {
            if (parent_init_param_count != 0) {
                error(cls.init->line, cls.init->column,std::string("init has no ': super(...)' part, but parent's init requires ") + std::to_string(parent_init_param_count) + " arguments");
            }
        }
    }

    for (auto& member : cls.node->members) {
        switch (member->node_type) {
            case Node::NodeType::MethodDecl: 
                resolve_method(static_cast<MethodDecl&>(*member), cls); 
                break;

            case Node::NodeType::InitDecl:   
                resolve_init  (static_cast<InitDecl&>(*member),   cls); 
                break;

            default: 
                break;
        }
    }
}

void Resolver::resolve_method(MethodDecl& method_decl, ClassInfo& cls) {
    CurrentFunction cur_func(*this,false, &cls);
    CurrentScope cur_scope(*this, ScopeType::MethodBody);
    reported_undef_.clear();
    reported_fields_.clear();

    for (const auto& param : method_decl.params) {
        check_user_name(param, method_decl.line, method_decl.column);
        add_method_param(param, method_decl.line, method_decl.column);
    }
    for (auto& statement : method_decl.body) {
        visit_stmt(*statement);
    }
}

void Resolver::resolve_init(InitDecl& init_decl, ClassInfo& cls){
    CurrentFunction cur_func(*this,true, &cls);
    CurrentScope cur_scope(*this, ScopeType::InitBody);

    reported_undef_.clear();
    reported_fields_.clear();

    for (const auto& param : init_decl.params){
        check_user_name(param, init_decl.line, init_decl.column);
        add_init_param(param, init_decl.line, init_decl.column);
    }

    if (init_decl.has_super){
        for (auto& argument : init_decl.super_args) {
            visit_expr(*argument);
        }
    }

    for (auto& statement : init_decl.body){
        visit_stmt(*statement);
    }
}

void Resolver::visit_stmt(Stmt& statement){
    switch (statement.node_type){
        case Node::NodeType::VarDecl: 
            return visit_var_decl(static_cast<VarDecl&>(statement));

        case Node::NodeType::WhileStmt: 
            return visit_while(static_cast<WhileStmt&>(statement));

        case Node::NodeType::ReturnStmt: 
            return visit_return(static_cast<ReturnStmt&>(statement));

        case Node::NodeType::StopStmt: 
            return visit_stop(static_cast<StopStmt&>(statement));

        case Node::NodeType::AgainStmt: 
            return visit_again(static_cast<AgainStmt&>(statement));

        case Node::NodeType::ExprStmt: 
            return visit_expr_stmt(static_cast<ExprStmt&>(statement));

        case Node::NodeType::AssignStmt: 
            return visit_assign(static_cast<AssignStmt&>(statement));

        case Node::NodeType::UnlinkStmt:
            return visit_unlink(static_cast<UnlinkStmt&>(statement));

        default:
            //error(statement.line, statement.column, "xz potom pridymay");
            return;
    }
}

void Resolver::visit_var_decl(VarDecl& var){
    check_user_name(var.name, var.line, var.column);

    declare_var_local(var.name, var.line, var.column);

    visit_expr(*var.init);
}

void Resolver::visit_while(WhileStmt& while_stmt){
    visit_expr(*while_stmt.cond);
    visit_inline_block(while_stmt.body);
}

void Resolver::visit_return(ReturnStmt& ret){
    if (func_cntxts_.back().is_init && ret.value) {
        error(ret.line, ret.column,std::string("'return expr' isn't allowed in init"));
    }
    if (ret.value){
        visit_expr(*ret.value);
    }
}

void Resolver::visit_stop(StopStmt&){

}

void Resolver::visit_again(AgainStmt&){

}

void Resolver::visit_expr_stmt(ExprStmt& expr) {
    visit_expr(*expr.expr);
}

void Resolver::visit_assign(AssignStmt& assign) {
    visit_expr(*assign.value);

    switch (assign.target->node_type) {
        case Node::NodeType::Identifier:
            check_assign_target_identifier(static_cast<Identifier&>(*assign.target));
            return;
        case Node::NodeType::FieldRead:
            check_assign_target_field(static_cast<FieldRead&>(*assign.target));
            return;
        case Node::NodeType::IndexGet:
            check_assign_target_index(static_cast<IndexGet&>(*assign.target));
            return;
        default:
            error(assign.line, assign.column,std::string("invalid assignment target"));
            return;
    }
}

void Resolver::check_assign_target_identifier(const Identifier& id) {
    const Binding* binding = lookup(id.name);

    if (!binding) {
        if (is_global_object_name(id.name)) {
            error(id.line, id.column,std::string("can't assign to '") + id.name );
            return;
        }
        if (is_predefined_class_name(id.name) || class_table_.has_user_class(id.name)) {
            error(id.line, id.column,std::string("can't assign to '") + id.name );
            return;
        }
        error(id.line, id.column,std::string("assignment to undeclared name '") + id.name );
        return;
    }

    switch (binding->kind) {
        case BindingType::VarLocal:
            return;

        case BindingType::MethodParam:
        case BindingType::InitParam:
            error(id.line, id.column,std::string("can't assign to parameter '") + id.name);
            return;

        case BindingType::BlockParam:
            error(id.line, id.column,std::string("can't assign to block parameter '") + id.name);
            return;
    }
}

void Resolver::check_assign_target_field(const FieldRead& field) {
    auto* cls = func_cntxts_.back().cls;

    if (!class_table_.find_field_in_chain(*cls, field.name)) {
        if (reported_fields_.insert(field.name).second) {
            error(field.line, field.column,std::string("field '") + field.name + "' is not declared in class '" + cls->name + "' or in his parents");
        }
    }
}

void Resolver::check_assign_target_index(const IndexGet& ig) {
    visit_expr(*ig.receiver);
    visit_expr(*ig.index);
}

void Resolver::visit_unlink(UnlinkStmt& unlink) {
    switch (unlink.target->node_type) {
        case Node::NodeType::Identifier:
            check_assign_target_identifier(static_cast<Identifier&>(*unlink.target));
            return;

        case Node::NodeType::FieldRead:
            check_assign_target_field(static_cast<FieldRead&>(*unlink.target));
            return;

        case Node::NodeType::IndexGet:
            check_assign_target_index(static_cast<IndexGet&>(*unlink.target));
            return;

        default:
            error(unlink.line, unlink.column, "invalid unlink target");
            return;
    }
}

void Resolver::visit_expr(Expr& expr) {
    switch (expr.node_type) {
        case Node::NodeType::IntLit:
        case Node::NodeType::FloatLit:
        case Node::NodeType::StringLit:
        case Node::NodeType::BoolLit:
        case Node::NodeType::NilLit:
            return;

        case Node::NodeType::SelfExpr:
            return;

        case Node::NodeType::ArrayLit: 
            return visit_array_lit(static_cast<ArrayLit&>(expr));

        case Node::NodeType::BlockLit: 
            return visit_block_lit(static_cast<BlockLit&>(expr));

        case Node::NodeType::Identifier: 
            return visit_identifier(static_cast<Identifier&>(expr));

        case Node::NodeType::FieldRead: 
            return visit_field_read(static_cast<FieldRead&>(expr));

        case Node::NodeType::SelfCall: 
            return visit_self_call(static_cast<SelfCall&>(expr));

        case Node::NodeType::MethodCall: 
            return visit_method_call(static_cast<MethodCall&>(expr));

        case Node::NodeType::IndexGet: 
            return visit_index_get(static_cast<IndexGet&>(expr));

        case Node::NodeType::UnaryExpr: 
            return visit_unary(static_cast<UnaryExpr&>(expr));

        case Node::NodeType::BinaryExpr: 
            return visit_binary(static_cast<BinaryExpr&>(expr));

        case Node::NodeType::IsExpr: 
            return visit_is_expr(static_cast<IsExpr&>(expr));

        case Node::NodeType::NewExpr: 
            return visit_new(static_cast<NewExpr&>(expr));

        case Node::NodeType::IfExpr: 
            return visit_if(static_cast<IfExpr&>(expr));

        default:
            //error(expr.line, expr.column, "ne pridymal");
            return;
    }
}

void Resolver::visit_identifier(Identifier& identifier) {
    if (lookup(identifier.name)) return;
    if (is_global_object_name(identifier.name)) return;

    if (is_predefined_class_name(identifier.name) || class_table_.has_user_class(identifier.name)) {
        error(identifier.line, identifier.column,std::string("class name '") + identifier.name + "' cannot be used as a clear identifier ");
        return;
    }

    if (reported_undef_.insert(identifier.name).second) {
        error(identifier.line, identifier.column, std::string("undefined name '") + identifier.name + "'");
    }
}

void Resolver::visit_field_read(FieldRead& field) {
    auto* cls = func_cntxts_.back().cls;

    if (!class_table_.find_field_in_chain(*cls, field.name)) {
        if (reported_fields_.insert(field.name).second) {
            error(field.line, field.column,std::string("field '") + field.name + "' is not declared in class '" + cls->name + "' or in his parents");
        }
    }
}

void Resolver::visit_self_call(SelfCall& call) {
    for (auto& argument : call.args){
        visit_expr(*argument);
    }
}

void Resolver::visit_method_call(MethodCall& call) {
    visit_expr(*call.receiver);
    for (auto& argument : call.args){
        visit_expr(*argument);
    }
}

void Resolver::visit_index_get(IndexGet& index) {
    visit_expr(*index.receiver);
    visit_expr(*index.index);
}

void Resolver::visit_unary(UnaryExpr& unary) {
    visit_expr(*unary.operand);
}

void Resolver::visit_binary(BinaryExpr& binary) {
    visit_expr(*binary.left);
    visit_expr(*binary.right);
}

void Resolver::check_class_for_is_or_new(const char* form, const std::string& class_name,int line, int col) {
    if (is_global_object_name(class_name)) {
        error(line, col,std::string("'") + form + " " + class_name + "' is not allowed: '" +class_name + "' is a global object, not a class");
        return;
    }
    if (!class_table_.is_valid_for_new_or_is(class_name)) {
        error(line, col,std::string("'") + form + " " + class_name + "' references unknown class '" +class_name + "'");
    }
}

void Resolver::visit_is_expr(IsExpr& is_expr) {
    visit_expr(*is_expr.value);
    check_class_for_is_or_new("is", is_expr.class_name, is_expr.line, is_expr.column);
}

void Resolver::visit_new(NewExpr& new_expr) {
    check_class_for_is_or_new("new", new_expr.class_name, new_expr.line, new_expr.column);
    for (auto& argument : new_expr.args) {
        visit_expr(*argument);
    }
}

void Resolver::visit_if(IfExpr& if_expr) {
    visit_expr(*if_expr.cond);
    visit_inline_block(if_expr.then_body);
    if (if_expr.has_else) {
        visit_inline_block(if_expr.else_body);
    }
}

void Resolver::visit_inline_block(std::vector<std::unique_ptr<Stmt>>& stmts) {
    CurrentScope cur_scope(*this, ScopeType::Block);
    for (auto& statement : stmts) {
        visit_stmt(*statement);
    }
}

void Resolver::visit_block_lit(BlockLit& block) {
    CurrentScope cur_scope(*this, ScopeType::Block);

    std::unordered_set<std::string> seen;
    
    for (const auto& param : block.params) {
        if (seen.count(param)) {
            error(block.line, block.column, std::string("duplicate block parameter '") + param + "'");
            continue;
        }

        seen.insert(param);
        
        check_user_name(param, block.line, block.column);
        add_block_param(param, block.line, block.column);
    }

    for (auto& statement : block.body) {
        visit_stmt(*statement);
    }
}

void Resolver::visit_array_lit(ArrayLit& array) {
    for (auto& element : array.elements){
        visit_expr(*element);
    }
}

}
