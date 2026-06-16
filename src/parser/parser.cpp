#include "parser.h"

#include "../diag/diagnostic.h"

#include <string>
#include <utility>

namespace envoi {
struct ParseRecoverySignal  {};

Parser::Parser(const std::vector<Token>& tokens, std::string filename, Reporter& reporter): tokens_(tokens), filename_(std::move(filename)), reporter_(reporter) {}


const Token& Parser::peek(std::size_t offset) const {
    std::size_t i = pos_ + offset;
    if (i >= tokens_.size()) {
        return tokens_.back();
    }
    return tokens_[i];
}

bool Parser::check(TokenType kind) const { 
    return peek().token_type == kind; 
}

bool Parser::match(TokenType kind) {
    if (!check(kind)) {
        return false;
    }
    advance();
    return true;
}

const Token& Parser::advance() {
    const Token& current_token = tokens_[pos_];
    if (pos_ < tokens_.size() -1 ) {
        ++pos_;
    }
    return current_token;
}

const Token& Parser::expect(TokenType kind, const char* what) {
    if (check(kind)) {
        return advance();
    }
    error_at(peek(), std::string("expected ") + what + " but got " + token_type_name(peek().token_type));
}

const Token& Parser::expect_same_line(TokenType kind, const char* what) {
    if (check(TokenType::Newline) || check(TokenType::Semicolon)) {
        error_at(peek(),std::string("expected ") + what + " to be on the same line");
    }
    return expect(kind, what);
}

bool Parser::at_end() const { 
    return check(TokenType::EndOfFile); 
}

bool Parser::at_separator() const {
    return check(TokenType::Newline) || check(TokenType::Semicolon);
}

void Parser::skip_separators() {
    while (at_separator()) advance();
}

void Parser::error_at(const Token& token, const std::string& message) {
    reporter_.error(Location{filename_, token.line, token.column}, message);
    throw ParseRecoverySignal{};
}

void Parser::expect_close_brace(int open_line, int open_col) {
    if (check(TokenType::RBrace)) { 
        advance(); 
        return; 
    }
    error_at(peek(),std::string("unclosed { on ")+ std::to_string(open_line) + ":" + std::to_string(open_col));
}

void Parser::sync_to_stmt_boundary() {
    int depth = 0;
    while (!at_end()) {
        TokenType k = peek().token_type;
        if (depth == 0 && (k == TokenType::Newline || k == TokenType::Semicolon|| k == TokenType::RBrace)) {
            return;
        }

        if (k == TokenType::LBrace){
            ++depth;
        }
        else if (k == TokenType::RBrace){
            --depth;  
        }
        advance();
    }
}

void Parser::sync_to_member_boundary() {
    int depth = 0;
    while (!at_end()) {
        TokenType k = peek().token_type;
        if (depth == 0 && (k == TokenType::KwVar || k == TokenType::KwMethod || k == TokenType::KwInit || k == TokenType::RBrace|| k == TokenType::Newline|| k == TokenType::Semicolon)) {
            return;
        }

        if (k == TokenType::LBrace){
            ++depth;

        }
        else if (k == TokenType::RBrace) {
            --depth;  
        }
        advance();
    }
}

void Parser::sync_to_class_boundary() {
    while (!at_end() && !check(TokenType::KwClass)) {
        advance();
    }
}



std::unique_ptr<Programm> Parser::parse_module() {
    auto prog = std::make_unique<Programm>();
    skip_separators();

    while (!at_end()) {
        try {

            prog->classes.push_back(parse_class());

            if (at_end()) {
                break;
            }

            if (!at_separator()) {
                error_at(peek(),std::string("expected newline or ';' between classes, got ")+ token_type_name(peek().token_type));
            }

            skip_separators();
        } catch (const ParseRecoverySignal&) {
            sync_to_class_boundary();

        }
    }
    return prog;
}

std::unique_ptr<ClassDecl> Parser::parse_class() {
    const Token& key_word = expect(TokenType::KwClass, "'class'");
    const Token& name = expect_same_line(TokenType::Identifier, "class name");

    auto cls = std::make_unique<ClassDecl>();
    cls->line = key_word.line;
    cls->column = key_word.column;
    cls->name = name.lexeme;

    if (match(TokenType::Colon)) {
        const Token& parent = expect_same_line(TokenType::Identifier,"parent class name");
        cls->has_parent = true;
        cls->parent_name = parent.lexeme;
    }

    const Token& class_brace = expect_same_line(TokenType::LBrace, "'{'");

    skip_separators();

    while (!check(TokenType::RBrace) && !at_end()) {
        try {
            cls->members.push_back(parse_class_member());

            if (check(TokenType::RBrace) || at_end()) {
                break;
            }
            if (!at_separator()) {
                error_at(peek(), std::string("expected separator(\\n or ;) between class members, got ")+ token_type_name(peek().token_type));
            }

            skip_separators();
        } catch (const ParseRecoverySignal&) {
            sync_to_member_boundary();
            skip_separators();  
        }
    }

    expect_close_brace(class_brace.line, class_brace.column);

    return cls;
}


std::unique_ptr<ClassMember> Parser::parse_class_member() {
    if (check(TokenType::KwVar)){
        return parse_field();

    }

    if (check(TokenType::KwMethod)){
        return parse_method();
    }

    if (check(TokenType::KwInit)){
        return parse_init();
    }

    error_at(peek(), std::string("expected 'var', 'method' or 'init', got ") + token_type_name(peek().token_type));
}

std::unique_ptr<FieldDecl> Parser::parse_field() {
    const Token& key_word = expect(TokenType::KwVar, "'var'");
    const Token& name = expect_same_line(TokenType::Identifier, "field name");

    if (check(TokenType::Assign)) {
        error_at(peek(),std::string("field initializer is not allowed in class body , try to assign value in init"));
    }

    auto field = std::make_unique<FieldDecl>();

    field->line = key_word.line;
    field->column = key_word.column;
    field->name = name.lexeme;

    return field;
}


std::unique_ptr<MethodDecl> Parser::parse_method() {
    const Token& key_word = expect(TokenType::KwMethod, "'method'");
    const Token& name = expect_same_line(TokenType::Identifier, "method name");

    expect_same_line(TokenType::LParen, "'('");

    auto params = parse_id_list_until(TokenType::RParen);
    expect(TokenType::RParen, "')'");

    const Token& brace = expect_same_line(TokenType::LBrace, "'{'");
    auto body = parse_stmt_block();

    expect_close_brace(brace.line, brace.column);

    auto method = std::make_unique<MethodDecl>();

    method->line = key_word.line;
    method->column = key_word.column;

    method->name = name.lexeme;

    method->params = std::move(params);
    method->body = std::move(body);

    return method;
}


std::unique_ptr<InitDecl> Parser::parse_init() {
    const Token& key_word = expect(TokenType::KwInit, "'init'");
    expect_same_line(TokenType::LParen, "'('");

    auto params = parse_id_list_until(TokenType::RParen);
    expect(TokenType::RParen, "')'");

    auto init_node = std::make_unique<InitDecl>();

    init_node->line = key_word.line;
    init_node->column = key_word.column;
    init_node->params = std::move(params);

    
    if (match(TokenType::Colon)) {
        expect_same_line(TokenType::KwSuper, "'super'");
        expect_same_line(TokenType::LParen, "'('");

        init_node->super_args = parse_expr_list_until(TokenType::RParen);

        expect(TokenType::RParen, "')'");
        init_node->has_super = true;
    }

    const Token& brace = expect_same_line(TokenType::LBrace, "'{'");

    init_node->body = parse_stmt_block();
    expect_close_brace(brace.line, brace.column);

    return init_node;
}



std::vector<StmtPtr> Parser::parse_stmt_block() {
    std::vector<StmtPtr> stmts;
    skip_separators();

    while (!check(TokenType::RBrace) && !at_end()) {
        try {
            stmts.push_back(parse_stmt());

            if (check(TokenType::RBrace) || at_end()) {
                break;
            }

            if (!at_separator()) {
                if (check(TokenType::Assign)) {
                    error_at(peek(),std::string("chained assignment is not allowed "));
                }
                error_at(peek(),std::string("expected separator(\\n or ;) between class members, got ")+ token_type_name(peek().token_type));
            }

            skip_separators();
        } catch (const ParseRecoverySignal&) {
            sync_to_stmt_boundary();
            skip_separators();
        }
    }
    return stmts;
}

StmtPtr Parser::parse_stmt() {
    if (check(TokenType::KwVar)){
        return parse_var_decl();
    }

    if (check(TokenType::KwWhile)){
        return parse_while();
    }

    if (check(TokenType::KwReturn)) {
        const Token& key_word = advance();

        auto return_node = std::make_unique<ReturnStmt>();

        return_node->line = key_word.line;
        return_node->column = key_word.column;

        if (!at_separator() && !check(TokenType::RBrace) && !at_end()) {
            return_node->value = parse_sub_expr();
        }

        return return_node;
    }

    if (check(TokenType::KwStop)) {
        const Token& key_word = advance();

        auto stop = std::make_unique<StopStmt>();

        stop->line = key_word.line;
        stop->column = key_word.column;

        return stop;
    }

    if (check(TokenType::KwAgain)) {
        const Token& key_word = advance();

        auto again = std::make_unique<AgainStmt>();

        again->line = key_word.line;
        again->column = key_word.column;

        return again;
    }

    if (check(TokenType::KwUnlink)) {
        const Token& key_word = advance();

        auto unlink_node = std::make_unique<UnlinkStmt>();

        unlink_node->line = key_word.line;
        unlink_node->column = key_word.column;

        if (at_separator() || check(TokenType::RBrace) || at_end()) {
            error_at(peek(), "expected target after 'unlink'");
        }

        unlink_node->target = parse_sub_expr();

        return unlink_node;
    }

    const Token& first = peek();
    auto target = parse_expr();

    if (match(TokenType::Assign)) {
        auto value = parse_assign_rhs();

        auto assign = std::make_unique<AssignStmt>();

        assign->line = first.line;
        assign->column = first.column;

        assign->target = std::move(target);
        assign->value = std::move(value);

        return assign;
    }

    auto expression = std::make_unique<ExprStmt>();

    expression->line = first.line;
    expression->column = first.column;

    expression->expr = std::move(target);

    return expression;
}

std::unique_ptr<VarDecl> Parser::parse_var_decl() {
    const Token& key_word = expect(TokenType::KwVar, "'var'");
    const Token& name = expect_same_line(TokenType::Identifier, "variable name");

    expect_same_line(TokenType::Assign, "':='");

    auto init = parse_assign_rhs();

    auto v = std::make_unique<VarDecl>();

    v->line = key_word.line;
    v->column = key_word.column;

    v->name = name.lexeme;

    v->init = std::move(init);

    return v;
}

StmtPtr Parser::parse_while() {
    const Token& key_word = advance();
    expect_same_line(TokenType::LParen, "'('");

    auto cond = parse_sub_expr();
    expect(TokenType::RParen, "')'");

    const Token& brace = expect_same_line(TokenType::LBrace, "'{'");

    auto body = parse_stmt_block();
    expect_close_brace(brace.line, brace.column);

    auto while_node = std::make_unique<WhileStmt>();

    while_node->line = key_word.line;
    while_node->column = key_word.column;

    while_node->cond = std::move(cond);
    while_node->body = std::move(body);

    return while_node;
}

// ops priority
// from lowest to highest
// ||
// &&
// == != < > <= >= is
// + -
// * / %
// ! -
// . () []
// literal / name / self / new / if / blocks / arrays ...

std::unique_ptr<BinaryExpr> make_binary(ExprPtr left,const Token& op,ExprPtr  right) {
    auto binary = std::make_unique<BinaryExpr>();

    binary->line = left->line;
    binary->column = left->column;

    binary->op = op.lexeme;

    binary->left = std::move(left) ;
    binary->right = std::move(right);

    return binary;
}

ExprPtr Parser::parse_expr() { 
    return parse_or(); 
}

ExprPtr Parser::parse_sub_expr() {
    auto expr = parse_expr();

    if (check(TokenType::Assign)) {
        error_at(peek(), std::string("':=' isn't expression , it's statement"));
    }

    return expr;
}

ExprPtr  Parser::parse_assign_rhs() {
    auto expr = parse_expr();
    if (check(TokenType::Assign)) {
        error_at(peek(),std::string("chained assignment is not allowed "));
    }
    return expr;
}

ExprPtr  Parser::parse_or() {
    auto left = parse_and();

    while (check(TokenType::OrOr)) {
        const Token& op = advance();

        left = make_binary(std::move(left), op, parse_and());
    }

    return left;
}

ExprPtr  Parser::parse_and() {
    auto left = parse_cmp();

    while (check(TokenType::AndAnd)) {

        const Token& op = advance();

        left = make_binary(std::move(left), op, parse_cmp());

    }

    return left;
}

bool is_cmp_op(TokenType token_type) {
    return token_type == TokenType::EqEq || token_type == TokenType::NotEq || token_type == TokenType::Lt || token_type == TokenType::Gt || token_type == TokenType::Le || token_type == TokenType::Ge || token_type == TokenType::KwIs;
}

ExprPtr Parser::parse_cmp() {
    auto left = parse_add();

    if (!is_cmp_op(peek().token_type)) {
        return left;
    }

    const Token& op = advance();
    ExprPtr  result;

    if (op.token_type == TokenType::KwIs) {
        const Token& name = expect_same_line(TokenType::Identifier, "class name");
        auto expr = std::make_unique<IsExpr>();

        expr->line = left->line; expr->column = left->column;
        expr->value = std::move(left);
        expr->class_name = name.lexeme;

        result = std::move(expr);
    } else {
        result = make_binary(std::move(left), op, parse_add());
    }

    if (is_cmp_op(peek().token_type)) {
        error_at(peek(),std::string("chained comparison isn't allowed , got '")+ token_type_name(peek().token_type) + "')");
    }
    return result;
}

ExprPtr  Parser::parse_add() {
    auto left = parse_mul();

    while (check(TokenType::Plus) || check(TokenType::Minus)) {
        const Token& op = advance();

        left = make_binary(std::move(left), op, parse_mul());

    }
    return left;
}

ExprPtr  Parser::parse_mul() {
    auto left = parse_unary();
    while (check(TokenType::Star) || check(TokenType::Slash)|| check(TokenType::Percent)) {
        const Token& op = advance();

        left = make_binary(std::move(left), op, parse_unary());
    }
    return left;
}

ExprPtr  Parser::parse_unary() {
    if (check(TokenType::Not) || check(TokenType::Minus)) {
        const Token& op = advance();
        auto unary = std::make_unique<UnaryExpr>();

        unary->line = op.line; 
        unary->column = op.column;

        unary->op = op.lexeme;
        unary->operand = parse_unary();

        return unary;
    }
    return parse_postfix();
}

ExprPtr  Parser::parse_postfix() {
    auto left = parse_primary();

    while (true) {
        if (check(TokenType::Dot)) {
            advance();
            const Token& name = expect(TokenType::Identifier,"method name after '.'");

            expect(TokenType::LParen, " '()' method call requires");
            auto args = parse_expr_list_until(TokenType::RParen);
            expect(TokenType::RParen, "')'");

            auto call = std::make_unique<MethodCall>();

            call->line = left->line; 
            call->column = left->column;

            call->receiver = std::move(left);
            call->method = name.lexeme;

            call->args = std::move(args);

            left = std::move(call);
            continue;
        }

        if (check(TokenType::LBracket)) {
            advance();

            auto idx = parse_sub_expr();
            
            expect(TokenType::RBracket, "']'");

            auto get = std::make_unique<IndexGet>();

            get->line = left->line; 
            get->column = left->column;

            get->receiver = std::move(left);
            get->index = std::move(idx);
            left = std::move(get);

            continue;
        }

        break;
    }
    return left;
}



ExprPtr  Parser::parse_primary() {
    const Token& token = peek();

    switch (token.token_type) {
        case TokenType::IntLiteral: {
            advance();

            auto int_lit = std::make_unique<IntLit>();
            int_lit->line = token.line; 
            int_lit->column = token.column;

            int_lit->value = std::stoll(token.lexeme);
            return int_lit;
        }
        case TokenType::FloatLiteral: {
            advance();
            auto float_lit = std::make_unique<FloatLit>();
            
            float_lit->line = token.line; 
            float_lit->column = token.column;

            float_lit->value = std::stod(token.lexeme);
        
            return float_lit;
        }
        case TokenType::StringLiteral: {
            advance();

            auto string_lit = std::make_unique<StringLit>();

            string_lit->line = token.line; 
            string_lit->column = token.column;

            string_lit->value = token.lexeme;

            return string_lit;
        }
        case TokenType::KwTrue:
        case TokenType::KwFalse: {
            advance();
            auto bool_lit = std::make_unique<BoolLit>();

            bool_lit->line = token.line; 
            bool_lit->column = token.column;

            bool_lit->value = (token.token_type == TokenType::KwTrue);
            return bool_lit;
        }
        case TokenType::KwNil: {
            advance();
            auto lit = std::make_unique<NilLit>();

            lit->line = token.line; 
            lit->column = token.column;

            return lit;
        }
        case TokenType::LBracket :{
            return parse_array_literal();
        }
        case TokenType::LBrace:{
            return parse_block_literal();
        }
        case TokenType::LParen: {
            advance();

            auto inner = parse_sub_expr();
            expect(TokenType::RParen, "')'");

            return inner;
        }
        case TokenType::KwSelf:{
            return parse_self_primary();
        }
        case TokenType::AtIdent:{
            return parse_at_primary();
        }
        case TokenType::KwNew:{
            return parse_new_expr();
        }
        case TokenType::KwIf:{
            return parse_if_expr();
        }
        case TokenType::Identifier:{
            return parse_identifier_primary();
        }

        case TokenType::KwWhile: error_at(token, std::string(token_type_name(token.token_type)) + " is statement");
        case TokenType::KwReturn:
        case TokenType::KwStop:
        case TokenType::KwAgain: error_at(token, std::string("'") + token_type_name(token.token_type) + "' is not allowed to use as expression");

        default: error_at(token, std::string("unexpexted : ") + token_type_name(token.token_type)+" , expected expression");
    }
}

ExprPtr  Parser::parse_self_primary() {
    const Token& key_word = advance(); 

    if (check(TokenType::Dot) && peek(1).token_type == TokenType::Identifier && peek(2).token_type != TokenType::LParen) {
        advance();

        const Token& name = advance();

        auto field_read = std::make_unique<FieldRead>();

        field_read->line = key_word.line; 
        field_read->column = key_word.column;

        field_read->name = name.lexeme;

        return field_read;
    }

    auto only_self = std::make_unique<SelfExpr>();

    only_self->line = key_word.line; 
    only_self->column = key_word.column;

    return only_self;
}


ExprPtr  Parser::parse_at_primary() {
    const Token& token = advance();

    std::string name = token.lexeme.substr(1);

    if (check(TokenType::LParen)) {
        advance();

        auto args = parse_expr_list_until(TokenType::RParen);
        expect(TokenType::RParen, "')'");

        auto call = std::make_unique<SelfCall>();

        call->line = token.line; 
        call->column = token.column;

        call->name = std::move(name);
        call->args = std::move(args);

        return call;
    }

    auto field_read = std::make_unique<FieldRead>();

    field_read->line = token.line; 
    field_read->column = token.column;


    field_read->name = std::move(name);

    return field_read;
}


ExprPtr  Parser::parse_new_expr() {
    const Token& key_word = advance();

    const Token& name = expect_same_line(TokenType::Identifier, "class name");

    auto node = std::make_unique<NewExpr>();

    node->line = key_word.line; 
    node->column = key_word.column;

    node->class_name = name.lexeme;

    if (match(TokenType::LParen)) {
        node->has_args = true;

        node->args = parse_expr_list_until(TokenType::RParen);
        expect(TokenType::RParen, "')'");

    }
    return node;
}

ExprPtr  Parser::parse_if_expr() {
    const Token& key_word = advance(); 

    expect_same_line(TokenType::LParen, "'('");
    auto cond = parse_sub_expr();
    expect(TokenType::RParen, "')'");

    const Token& then_lb = expect_same_line(TokenType::LBrace, "'{'");
    auto then_body = parse_stmt_block();
    expect_close_brace(then_lb.line, then_lb.column);

    auto if_node = std::make_unique<IfExpr>();

    if_node->line = key_word.line; 
    if_node->column = key_word.column;

    if_node->cond = std::move(cond);
    if_node->then_body = std::move(then_body);

    if (match(TokenType::KwElse)) {
        const Token& else_lb = expect_same_line(TokenType::LBrace, "'{'");

        if_node->else_body = parse_stmt_block();
        expect_close_brace(else_lb.line, else_lb.column);
        if_node->has_else = true;
    }

    return if_node;
}

ExprPtr  Parser::parse_block_literal() {
    const Token& brace = advance();

    auto block_node = std::make_unique<BlockLit>();

    block_node->line = brace.line; 
    block_node->column = brace.column;

    if (check(TokenType::Arrow)) {
        advance();
    } else if (check(TokenType::Identifier) && (peek(1).token_type == TokenType::Comma || peek(1).token_type == TokenType::Arrow)) {
        block_node->params.push_back(advance().lexeme);

        while (match(TokenType::Comma)) {
            block_node->params.push_back(expect_same_line(TokenType::Identifier, "block parameter name").lexeme);
        }

        expect_same_line(TokenType::Arrow, "'->'");
    }

    block_node->body = parse_stmt_block();
    expect_close_brace(brace.line, brace.column);

    return block_node;
}

ExprPtr  Parser::parse_array_literal() {
    const Token& brace = advance();
    auto node = std::make_unique<ArrayLit>();

    node->line = brace.line; 
    node->column = brace.column;

    node->elements = parse_expr_list_until(TokenType::RBracket);

    expect(TokenType::RBracket, "']'");

    return node;
}

ExprPtr  Parser::parse_identifier_primary() {
    const Token& id = advance();

    if (check(TokenType::LParen)) {
        advance();

        auto args = parse_expr_list_until(TokenType::RParen);
        expect(TokenType::RParen, "')'");

        auto call = std::make_unique<SelfCall>();

        call->line = id.line; 
        call->column = id.column;

        call->name = id.lexeme;
        call->args = std::move(args);

        return call;
    }

    auto identifier = std::make_unique<Identifier>();

    identifier->line = id.line; 
    identifier->column = id.column;

    identifier->name = id.lexeme;

    return identifier;
}

std::vector<std::string> Parser::parse_id_list_until(TokenType close) {
    std::vector<std::string> id;

    if (check(close)) {
        return id;
    }

    id.push_back(expect(TokenType::Identifier, "parameter name").lexeme);

    while (match(TokenType::Comma)) {
        id.push_back(expect(TokenType::Identifier, "parameter name").lexeme);
    }

    return id;
}

std::vector<ExprPtr> Parser::parse_expr_list_until(TokenType close) {
    std::vector<ExprPtr > expr;

    if (check(close)){
        return expr;
    }

    expr.push_back(parse_sub_expr());

    while (match(TokenType::Comma)) {
        expr.push_back(parse_sub_expr());
    }

    return expr;
}

}
