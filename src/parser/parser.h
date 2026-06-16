#pragma once
#include "../lexer/token.h"
#include "ast.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace envoi {

class Reporter;

class Parser {
public:
    Parser(const std::vector<Token>& tokens, std::string filename, Reporter& reporter);

    std::unique_ptr<Programm> parse_module();

private:
    const Token& peek(std::size_t offset = 0) const;
    bool check(TokenType kind) const;
    bool match(TokenType kind);
    const Token& advance();
    const Token& expect(TokenType kind, const char* what);
    const Token& expect_same_line(TokenType kind, const char* what);

    bool at_end() const;
    bool at_separator() const;
    void skip_separators();

    std::unique_ptr<ClassDecl> parse_class();

    std::unique_ptr<ClassMember> parse_class_member();
    std::unique_ptr<FieldDecl> parse_field();
    std::unique_ptr<MethodDecl> parse_method();
    std::unique_ptr<InitDecl> parse_init();

    std::vector<StmtPtr> parse_stmt_block();
    StmtPtr parse_stmt();
    std::unique_ptr<VarDecl> parse_var_decl();
    StmtPtr parse_while();

    //Priorities
    ExprPtr parse_expr();
    ExprPtr parse_sub_expr();
    ExprPtr parse_assign_rhs();
    ExprPtr parse_or();
    ExprPtr parse_and();
    ExprPtr parse_cmp();
    ExprPtr parse_add();
    ExprPtr parse_mul();
    ExprPtr parse_unary();
    ExprPtr parse_postfix();
    ExprPtr parse_primary();

    ExprPtr parse_self_primary();
    ExprPtr parse_at_primary();
    ExprPtr parse_new_expr();
    ExprPtr parse_if_expr();
    ExprPtr parse_block_literal();
    ExprPtr parse_array_literal();
    ExprPtr parse_identifier_primary();

    std::vector<std::string> parse_id_list_until(TokenType close);
    std::vector<ExprPtr> parse_expr_list_until(TokenType close);

    [[noreturn]] void error_at(const Token& tok, const std::string& msg);

    void expect_close_brace(int open_line, int open_col);

    void sync_to_stmt_boundary();
    void sync_to_member_boundary();
    void sync_to_class_boundary();



    const std::vector<Token>& tokens_;

    std::string filename_;
    std::size_t pos_ = 0;
    Reporter& reporter_;
};

}
