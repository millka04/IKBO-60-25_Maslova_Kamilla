#ifndef CONFIG_MAN_GRAMMAR_H
#define CONFIG_MAN_GRAMMAR_H

#include <tao/pegtl.hpp>

namespace config {

namespace pegtl = tao::pegtl;

// Multi-line comment: <!-- ... -->
struct comment_open : pegtl::string<'<', '!', '-', '-'> {};
struct comment_close : pegtl::string<'-', '-', '>'> {};
struct comment_end : pegtl::until<comment_close> {};
struct comment : pegtl::seq<comment_open, pegtl::must<comment_end>> {};

// Spaces and comments that can stand between any two tokens.
struct sep : pegtl::star<pegtl::sor<pegtl::space, comment>> {};

// Names: [_a-zA-Z]+
struct name_char : pegtl::sor<pegtl::alpha, pegtl::one<'_'>> {};
struct name_text : pegtl::plus<name_char> {};

// Numbers: [1-9][0-9]*
struct number_text
    : pegtl::seq<pegtl::range<'1', '9'>, pegtl::star<pegtl::digit>,
                 pegtl::not_at<name_char>> {};

// The same text rules with different names, because
// they need different actions.
struct entry_name : name_text {};
struct operand_name : name_text {};
struct value_number : number_text {};
struct operand_number : number_text {};

struct equals : pegtl::one<'='> {};
struct comma : pegtl::one<','> {};
struct comma_sep : pegtl::seq<sep, comma, sep> {};

struct value;

// name = value
struct assignment
    : pegtl::seq<entry_name, sep, pegtl::must<equals>, sep,
                 pegtl::must<value>> {};

// Table: table([ name = value, name = value, ... ])
struct dict_open : pegtl::string<'t', 'a', 'b', 'l', 'e', '(', '['> {};
struct dict_close : pegtl::string<']', ')'> {};
struct assignment_list : pegtl::list<assignment, comma_sep> {};
struct dict
    : pegtl::seq<dict_open, sep, pegtl::must<assignment_list>, sep,
                 pegtl::must<dict_close>> {};

// Constant expression in postfix form: ?{a 1 +}
struct expr_open : pegtl::string<'?', '{'> {};
struct expr_close : pegtl::one<'}'> {};
struct op_add : pegtl::one<'+'> {};
struct op_sub : pegtl::one<'-'> {};
struct op_mul : pegtl::one<'*'> {};
struct op_min
    : pegtl::seq<pegtl::string<'m', 'i', 'n'>, pegtl::not_at<name_char>> {};
struct operand
    : pegtl::sor<operand_number, op_add, op_sub, op_mul, op_min,
                 operand_name> {};
struct expr_body : pegtl::plus<pegtl::seq<operand, sep>> {};
struct expr
    : pegtl::seq<expr_open, sep, pegtl::must<expr_body>,
                 pegtl::must<expr_close>> {};

// A value is a table, a number or a constant expression.
struct value : pegtl::sor<dict, value_number, expr> {};

// The whole file: a list of declarations "name = value".
struct end_of_input : pegtl::eof {};
struct grammar
    : pegtl::seq<sep, pegtl::star<pegtl::seq<assignment, sep>>,
                 pegtl::must<end_of_input>> {};

}  // namespace config

#endif //CONFIG_MAN_GRAMMAR_H
