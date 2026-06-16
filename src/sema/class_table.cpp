#include "class_table.h"

#include "../diag/diagnostic.h"
#include "builtins.h"

#include <string>
#include <unordered_set>

namespace envoi::sema {

void ClassTable::error(int line, int column, std::string message) {
    reporter_.error(Location{filename_, line, column}, std::move(message));
}

void check_unique_params(Reporter& reporter, const std::string& file,const std::vector<std::string>& params,int line, int col,const std::string& where) {
    std::unordered_set<std::string> seen;

    for (const auto& single_param : params) {
        if (seen.count(single_param) > 0) {
            reporter.error(Location{file, line, col}, std::string("found duplicated parameter '") + single_param + "' in " + where);
        } else {
            seen.insert(single_param);
        }
    }
}

void ClassTable::collect_classes(const Programm& prog) {
    for (const auto& cls : prog.classes) {
        if (is_predefined_class_name(cls->name)) {
            error(cls->line, cls->column, std::string("class name '") + cls->name + "' is reserved ");
            continue;
        }

        auto exist = by_name_.find(cls->name);

        if (exist != by_name_.end()) {

            const auto* prev = exist->second->node;
            error(cls->line, cls->column,std::string("found duplicated class '") + cls->name + "' , previous declarated at "+ std::to_string(prev->line) + ":" + std::to_string(prev->column));

            continue;
        }

        auto cls_info = std::make_unique<ClassInfo>();

        cls_info->node = cls.get();
        cls_info->name = cls->name;

        cls_info->has_parent = cls->has_parent;
        if (cls->has_parent) {
            cls_info->parent_name = cls->parent_name;
        }

        by_name_[cls->name] = cls_info.get();
        classes_.push_back(std::move(cls_info));
    }
}

void ClassTable::resolve_parents() {
    for (auto& cls_info : classes_) {

        if (!cls_info->has_parent) {
            cls_info->parent_info = nullptr;
            continue;
        }
        const std::string& parent_name = cls_info->parent_name;

        if (parent_name == "Object") {
            cls_info->parent_info = nullptr;
            continue;
        }

        if (is_forbidden_parent_name(parent_name)) {
            error(cls_info->node->line, cls_info->node->column,std::string("class '") + cls_info->name + "' cannot inherit from '" + parent_name);
            continue;
        }

        auto parent = by_name_.find(parent_name);

        if (parent == by_name_.end()) {
            error(cls_info->node->line, cls_info->node->column,std::string("class '") + cls_info->name + "' inherits from undefined class '" + parent_name + "'");
            continue;
        }

        cls_info->parent_info = parent->second;
        
    }
}

void ClassTable::check_cycles() {
    for (auto& info : classes_) {
        std::unordered_set<const ClassInfo*> seen;
        ClassInfo* cls_info = info.get();

        while(cls_info) {

            if (!seen.insert(cls_info).second) {
                error(info->node->line, info->node->column,std::string("cyclic inheritance in'") + info->name);
                info->parent_info = nullptr;

                break;
            }

            cls_info = cls_info->parent_info;
        }
    }
}

void ClassTable::validate_members() {
    for (auto& cls_info : classes_) {

        for (const auto& member : cls_info->node->members) {

            switch (member->node_type) {

                case Node::NodeType::FieldDecl: {

                    auto& field = static_cast<FieldDecl&>(*member);
                    if (cls_info->methods.count(field.name)) {

                        error(field.line, field.column,std::string("already defined method with the same name : ") + field.name);
                        continue;
                    }
                    if (!cls_info->fields.emplace(field.name, FieldEntry{field.name, field.line, field.column}).second) {

                        error(field.line, field.column, std::string("duplicated field '") + field.name + "' in class '" + cls_info->name + "'");
                    }
                    break;
                }

                case Node::NodeType::MethodDecl: {
                    auto& method_decl = static_cast<MethodDecl&>(*member);
                    if (is_reserved_method_name(method_decl.name)) {
                        error(method_decl.line, method_decl.column, std::string("method name '") + method_decl.name + "' is reserved ");
                        continue;
                    }
                    if (cls_info->fields.count(method_decl.name)) {
                        error(method_decl.line, method_decl.column,std::string("already defined field with the same name : ") + method_decl.name);
                        continue;
                    }

                    check_unique_params(reporter_, filename_, method_decl.params, method_decl.line, method_decl.column,std::string("method '") + method_decl.name + "'");

                    if (cls_info->methods.count(method_decl.name)) {
                        error(method_decl.line, method_decl.column,std::string("duplicate method '") + method_decl.name + "' in class '" + cls_info->name + "'");
                    } else {
                        MethodEntry method_entry{method_decl.name,(int)method_decl.params.size(),method_decl.line,method_decl.column,&method_decl};

                        cls_info->methods[method_decl.name] = method_entry;
                    }

                    break;
                }

                case Node::NodeType::InitDecl: {
                    auto& init_decl = static_cast<InitDecl&>(*member);
                    if (cls_info->init.has_value()) {
                        error(init_decl.line, init_decl.column,std::string("class '") + cls_info->name + "' already has an init declared at " + std::to_string(cls_info->init->line) + ":" +std::to_string(cls_info->init->column));
                        continue;
                    }
                    check_unique_params(reporter_, filename_, init_decl.params, init_decl.line, init_decl.column,"init of class '" + cls_info->name + "'");
                    InitEntry init_entry{
                        (int)init_decl.params.size(),init_decl.has_super,init_decl.has_super ? (int)init_decl.super_args.size() : 0,init_decl.line,init_decl.column,&init_decl
                    };

                    cls_info->init = init_entry;

                    break;
                }
                default: break;
            }
        }
    }
}

void ClassTable::validate_inheritance_conflicts() {
    for (auto& cls_info : classes_) {
        if (!cls_info->parent_info) {
            continue;
        } 

        for (const auto& [field_name, field_ntr] : cls_info->fields) {//pashalko
            if (find_field_in_parents(*cls_info, field_name)) {
                error(field_ntr.line, field_ntr.column,"field '" + field_name + "' in class '" + cls_info->name +"' shadows a field declared in parent");
            }

            if (find_method_in_parents(*cls_info, field_name)) {
                error(field_ntr.line, field_ntr.column,"field '" + field_name + "' in class '" + cls_info->name + "' has the same name as a method declared in parent");
            }

        }

        for (const auto& [method_name, method_ent] : cls_info->methods) {
            if (find_field_in_parents(*cls_info, method_name)) {
                error(method_ent.line, method_ent.column,"method '" + method_name + "' in class '" + cls_info->name +"' has the same name as a field declared in parent");
            }
            if (const auto* parent = find_method_in_parents(*cls_info, method_name)) {
                if (parent->param_count != method_ent.param_count) {
                    error(method_ent.line, method_ent.column,"method '" + method_name + "' overrides method in parent with different counts of params , found " + std::to_string(method_ent.param_count) +" but parent has " + std::to_string(parent->param_count));
                }
            }
        }
    }
}



ClassInfo* ClassTable::find_user_class(const std::string& name) {
    auto cls = by_name_.find(name);

    if (cls == by_name_.end()) {
        return nullptr;
    }

    return cls->second;
}

const ClassInfo* ClassTable::find_user_class(const std::string& name) const {
    auto cls = by_name_.find(name);

    if (cls == by_name_.end()) {
        return nullptr;
    }

    return cls->second;
}

bool ClassTable::has_user_class(const std::string& name) const {
    return by_name_.find(name) != by_name_.end();
}

bool ClassTable::is_valid_for_new_or_is(const std::string& name) const {
    return is_builtin_class_name(name) || has_user_class(name);
}

int ClassTable::effective_init_param_count(const ClassInfo& cls) const {
    const ClassInfo* cls_info = &cls;

    while (cls_info) {
        if (cls_info->init.has_value()){
            return cls_info->init->param_count;
        }
        cls_info = cls_info->parent_info;

    }
    return 0;   
}


const MethodEntry* find_method_from(const ClassInfo* start, const std::string& name) {
    const ClassInfo* cls = start;

    while(cls) {
        auto method = cls->methods.find(name);

        if (method != cls->methods.end()) {
            return &method->second;
        }

        cls = cls->parent_info;
    }

    return nullptr;
}

const FieldEntry* find_field_from(const ClassInfo* start, const std::string& name) {
    const ClassInfo* cls = start;

    while (cls) {
        auto field = cls->fields.find(name);

        if (field != cls->fields.end()) {
            return &field->second;
        }
        cls = cls->parent_info;
    }
    return nullptr;
}


const MethodEntry* ClassTable::find_method_in_chain(const ClassInfo& cls,const std::string& name) const {
    return find_method_from(&cls, name);
}
const MethodEntry* ClassTable::find_method_in_parents(const ClassInfo& cls, const std::string& name) const {
    return find_method_from(cls.parent_info, name);
}


const FieldEntry* ClassTable::find_field_in_chain(const ClassInfo& cls,const std::string& name) const {
    return find_field_from(&cls, name);
}

const FieldEntry* ClassTable::find_field_in_parents(const ClassInfo& cls,const std::string& name) const {
    return find_field_from(cls.parent_info, name);
}




ClassTable::ClassTable(const std::string& filename, Reporter& reporter, const Programm& mod): filename_(filename), reporter_(reporter){
    collect_classes(mod);
    resolve_parents();
    check_cycles();
    validate_members();
    validate_inheritance_conflicts();
}

}
