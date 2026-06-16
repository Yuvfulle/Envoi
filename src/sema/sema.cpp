#include "sema.h"

#include "../diag/diagnostic.h"
#include "class_table.h"
#include "resolver.h"

namespace envoi::sema {

namespace {

void check_main(const std::string& filename, Reporter& reporter, const ClassTable& class_table) {
    const ClassInfo* main = class_table.find_user_class("Main");
    if (!main) {
        reporter.error(Location{filename, 1, 1}, "missing class Main");
        return;
    }

    int init_param_count = class_table.effective_init_param_count(*main);

    if (init_param_count != 0) {
        reporter.error(Location{filename, main->node->line, main->node->column},"class Main must have 0 parameters in init but got" +std::to_string(init_param_count) + ")");
    } 

    const MethodEntry* run = class_table.find_method_in_chain(*main, "run");

    if (!run) {
        reporter.error(Location{filename, main->node->line, main->node->column}, "class 'Main' must declare method 'run'");

    } else if (run->param_count != 0) {

        reporter.error(Location{filename, run->line, run->column},"method run in Main must have 0 parameters but got" +std::to_string(run->param_count) + ")");
    }
}

}

void analyze(const std::string& filename, Reporter& reporter, ClassTable& class_table) {
    // ClassTable уже построена и провалидировала члены/наследование в своём
    // конструкторе (её создаёт main, чтобы тот же объект ушёл интерпретатору).
    // Здесь — резолвинг имён по классам и проверки Main.
    Resolver resolver(filename, reporter, class_table);
    for (auto& info : class_table.classes()) {
        resolver.resolve_class(*info);
    }

    check_main(filename, reporter, class_table);
}

}
