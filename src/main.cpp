#include "diag/diagnostic.h"
#include "diag/source.h"
#include "interp/interpreter.h"
#include "lexer/lexer.h"
#include "lexer/print.h"
#include "parser/ast_print.h"
#include "parser/parser.h"
#include "runtime/io.h"
#include "sema/class_table.h"
#include "sema/sema.h"

#include <iostream>
#include <string>
#include <vector>

static bool errors_after_stage(const envoi::Reporter& reporter) {

    if (!reporter.has_errors()) {
        return false;
    }

    reporter.print_all(std::cerr);
    std::cerr << "\n" << reporter.error_count() << " errors\n";

    return true;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Command to start: envoi [--tokens|--ast|--sema|--run] <file_name.voi> [user args...]\n";          
        return 1;
    }

    std::string mode = "--run";
    int path_index = 1;

    std::string first = argv[1];

    if ((first).size() >= 2 && first[0] == '-' && first[1] == '-') {
        mode = argv[1];
        path_index = 2;
    }

    if (path_index >= argc) {
        std::cerr << "Command to start: envoi [--tokens|--ast|--sema|--run] <file_name.voi> [user args...]\n";
        return 1;
    }

    std::string path = argv[path_index];

    std::vector<std::string> user_args;

    for (int i = path_index + 1; i < argc; ++i) {
        user_args.push_back(argv[i]);
    }

    try {

        auto src = envoi::Source::load_file(path);
        envoi::Reporter reporter;

        envoi::Lexer lexer(src, reporter);
        auto tokens = lexer.tokenize();

        if (errors_after_stage(reporter)){
            return 1;

        }

        if (mode == "--tokens") {
            envoi::print_tokens(tokens);
            return 0;
        }

        envoi::Parser parser(tokens, path, reporter);
        auto module = parser.parse_module();

        if (errors_after_stage(reporter)) {
            return 1;
        }

        if (mode == "--ast") {
            envoi::print_module(*module);
            return 0;
        }



        envoi::sema::ClassTable ct(path, reporter, *module);
        envoi::sema::analyze(path, reporter, ct);
        
        if (errors_after_stage(reporter)){
            return 1;
        }
        if (mode == "--sema") {
            std::cout << "done\n";
            return 0;
        }

        if (mode == "--run") {
            envoi::run_time::set_program_args(std::move(user_args));
            envoi::interp::Interpreter interpreter(path, ct);

            return interpreter.run();
        }

        std::cerr << "unknown mode flag: " << mode << "\n";
        std::cerr << "Command to start: envoi [--tokens|--ast|--sema|--run] <file_name.voi> [user args...]\n"; 
        return 1;

    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
