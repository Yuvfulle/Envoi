#pragma once
#include "../parser/ast.h"

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace envoi { 
    class Reporter; 
}

namespace envoi::sema {

struct FieldEntry {
    std::string name;

    int line = 0;
    int column = 0;
};

struct MethodEntry {
    std::string name;

    int param_count = 0;

    int line = 0;
    int column = 0;

    MethodDecl* node = nullptr;   
};

struct InitEntry {
    int param_count = 0;

    bool has_super = false;
    int super_param_count = 0;

    int line = 0;
    int column = 0;

    InitDecl* node = nullptr;
};

struct ClassInfo {
    ClassDecl* node = nullptr;
    std::string name;

    bool has_parent = false;
    std::string parent_name;
    ClassInfo* parent_info = nullptr;

    std::map<std::string, FieldEntry> fields;

    std::map<std::string, MethodEntry> methods;

    std::optional<InitEntry> init;
};

class ClassTable {
public:
    ClassTable(const std::string& filename, Reporter& reporter, const Programm& mod);

    ClassInfo* find_user_class(const std::string& name);
    const ClassInfo* find_user_class(const std::string& name) const;
    
    bool has_user_class (const std::string& name) const;

    bool is_valid_for_new_or_is(const std::string& name) const;

    int effective_init_param_count(const ClassInfo& cls) const;

    const MethodEntry* find_method_in_chain(const ClassInfo& cls,const std::string& name) const;
    const FieldEntry* find_field_in_chain (const ClassInfo& cls,const std::string& name) const;

    const std::vector<std::unique_ptr<ClassInfo>>& classes() const { return classes_; }

private:
    std::string filename_;
    Reporter&   reporter_;

    std::vector< std::unique_ptr<ClassInfo> > classes_;
    std::unordered_map<std::string, ClassInfo*> by_name_;

    void collect_classes(const Programm& mod);
    void resolve_parents();
    void check_cycles();
    void validate_members();
    void validate_inheritance_conflicts();

    const MethodEntry* find_method_in_parents(const ClassInfo& cls,const std::string& name) const;
    const FieldEntry*  find_field_in_parents(const ClassInfo& cls,const std::string& name) const;

    void error(int line, int col, std::string msg);
};

}
