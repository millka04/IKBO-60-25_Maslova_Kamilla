#include "parser.h"

#include <algorithm>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "grammar.h"
#include "value.h"

namespace config {
namespace {

enum class Operation { kAdd, kSubtract, kMultiply, kMin };

// Data that the actions collect while the parser reads the text.
struct ParserState {
  ParserState() { tables.push_back(make_table()); }

  // Tables that are being built now. tables[0] is the root table.
  std::vector<Value> tables;
  // Names that wait for their values.
  std::vector<std::string> names;
  // Constants declared at the top level.
  std::map<std::string, Value> constants;
  // Stack for the postfix expression that is being calculated.
  std::vector<Value> stack;
  // The value that was read last.
  Value last_value;
};

template <typename Input>
void raise_error(const Input& in, const std::string& message) {
  throw pegtl::parse_error(message, in);
}

template <typename Input>
long long read_number(const Input& in) {
  try {
    return std::stoll(in.string());
  } catch (const std::out_of_range&) {
    raise_error(in, "number is too large");
  }
  return 0;
}

long long calculate(Operation operation, long long left, long long right) {
  switch (operation) {
    case Operation::kAdd:
      return left + right;
    case Operation::kSubtract:
      return left - right;
    case Operation::kMultiply:
      return left * right;
    case Operation::kMin:
      return std::min(left, right);
  }
  return 0;
}

template <typename Input>
void apply_operation(const Input& in, ParserState& state,
                     Operation operation) {
  if (state.stack.size() < 2) {
    raise_error(in, "not enough operands for the operation");
  }
  const Value right = state.stack.back();
  state.stack.pop_back();
  const Value left = state.stack.back();
  state.stack.pop_back();
  if (left.is_table || right.is_table) {
    raise_error(in, "operations work only with numbers");
  }
  const long long result = calculate(operation, left.number, right.number);
  state.stack.push_back(make_number(result));
}

template <typename Input>
void add_entry(const Input& in, ParserState& state, const std::string& name) {
  Value& table = state.tables.back();
  for (const Entry& entry : table.entries) {
    if (entry.name == name) {
      raise_error(in, "duplicate name '" + name + "'");
    }
  }
  const bool is_top_level = state.tables.size() == 1;
  if (is_top_level) {
    if (name == "min") {
      raise_error(in, "'min' is a reserved name");
    }
    state.constants[name] = state.last_value;
  }
  table.entries.push_back(Entry{name, state.last_value});
}

// Messages for syntax errors. The key is the rule that did not match.
template <typename Rule>
inline constexpr const char* kMessage = "syntax error";

template <>
inline constexpr const char* kMessage<comment_end> =
    "comment is not closed, expected '-->'";

template <>
inline constexpr const char* kMessage<equals> =
    "expected '=' after the name";

template <>
inline constexpr const char* kMessage<value> =
    "expected a value: number, table([...]) or ?{...}";

template <>
inline constexpr const char* kMessage<assignment_list> =
    "expected 'name = value' inside the table";

template <>
inline constexpr const char* kMessage<dict_close> =
    "expected ',' with 'name = value' or '])' to close the table";

template <>
inline constexpr const char* kMessage<expr_body> =
    "expected at least one item inside ?{...}";

template <>
inline constexpr const char* kMessage<expr_close> =
    "invalid symbol in the expression or missing '}'";

template <>
inline constexpr const char* kMessage<end_of_input> =
    "expected 'name = value' or end of file";

// Control class: it only changes the text of the error message.
template <typename Rule>
struct control : pegtl::normal<Rule> {
  template <typename Input, typename... States>
  static void raise(const Input& in, States&&... /*unused*/) {
    throw pegtl::parse_error(std::string(kMessage<Rule>), in);
  }
};

// Actions. By default a rule has no action.
template <typename Rule>
struct action : pegtl::nothing<Rule> {};

template <>
struct action<entry_name> {
  template <typename Input>
  static void apply(const Input& in, ParserState& state) {
    state.names.push_back(in.string());
  }
};

template <>
struct action<value_number> {
  template <typename Input>
  static void apply(const Input& in, ParserState& state) {
    state.last_value = make_number(read_number(in));
  }
};

template <>
struct action<dict_open> {
  template <typename Input>
  static void apply(const Input& /*in*/, ParserState& state) {
    state.tables.push_back(make_table());
  }
};

template <>
struct action<dict_close> {
  template <typename Input>
  static void apply(const Input& /*in*/, ParserState& state) {
    state.last_value = state.tables.back();
    state.tables.pop_back();
  }
};

template <>
struct action<assignment> {
  template <typename Input>
  static void apply(const Input& in, ParserState& state) {
    const std::string name = state.names.back();
    state.names.pop_back();
    add_entry(in, state, name);
  }
};

template <>
struct action<expr_open> {
  template <typename Input>
  static void apply(const Input& /*in*/, ParserState& state) {
    state.stack.clear();
  }
};

template <>
struct action<operand_number> {
  template <typename Input>
  static void apply(const Input& in, ParserState& state) {
    state.stack.push_back(make_number(read_number(in)));
  }
};

template <>
struct action<operand_name> {
  template <typename Input>
  static void apply(const Input& in, ParserState& state) {
    const std::string name = in.string();
    const auto found = state.constants.find(name);
    if (found == state.constants.end()) {
      raise_error(in, "undefined constant '" + name + "'");
    }
    state.stack.push_back(found->second);
  }
};

template <Operation kOperation>
struct operation_action {
  template <typename Input>
  static void apply(const Input& in, ParserState& state) {
    apply_operation(in, state, kOperation);
  }
};

template <>
struct action<op_add> : operation_action<Operation::kAdd> {};

template <>
struct action<op_sub> : operation_action<Operation::kSubtract> {};

template <>
struct action<op_mul> : operation_action<Operation::kMultiply> {};

template <>
struct action<op_min> : operation_action<Operation::kMin> {};

template <>
struct action<expr> {
  template <typename Input>
  static void apply(const Input& in, ParserState& state) {
    if (state.stack.size() != 1) {
      raise_error(in, "expression must leave exactly one value, found " +
                          std::to_string(state.stack.size()));
    }
    state.last_value = state.stack.back();
  }
};

}  // namespace

Value parse_config(const std::string& text, const std::string& source) {
  ParserState state;
  pegtl::memory_input<> input(text.data(), text.size(), source.c_str());
  const bool parsed = pegtl::parse<grammar, action, control>(input, state);
  if (!parsed) {
    throw std::runtime_error("syntax error");
  }
  return state.tables.front();
}

}  // namespace config