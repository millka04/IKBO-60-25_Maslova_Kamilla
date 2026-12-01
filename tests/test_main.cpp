#include <exception>
#include <iostream>
#include <string>
#include <vector>

#include "parser.h"
#include "toml_writer.h"

namespace {

struct SuccessCase {
  std::string name;
  std::string input;
  std::string expected;
};

struct ErrorCase {
  std::string name;
  std::string input;
  std::string message_part;
};

template <typename T>
void append(std::vector<T>& target, const std::vector<T>& part) {
  target.insert(target.end(), part.begin(), part.end());
}

std::string translate(const std::string& input) {
  return config::to_toml(config::parse_config(input, "test"));
}

bool check_success(const SuccessCase& test_case) {
  try {
    return translate(test_case.input) == test_case.expected;
  } catch (const std::exception&) {
    return false;
  }
}

bool check_error(const ErrorCase& test_case) {
  try {
    translate(test_case.input);
  } catch (const std::exception& error) {
    const std::string message = error.what();
    return message.find(test_case.message_part) != std::string::npos;
  }
  return false;
}

std::vector<SuccessCase> make_basic_cases() {
  return {
      {"one number", "a = 5", "a = 5\n"},
      {"several numbers",
       "a = 1\nb = 22\nc = 333",
       "a = 1\nb = 22\nc = 333\n"},
      {"name with underscores", "_My_Name = 7", "_My_Name = 7\n"},
      {"big number", "a = 9000000000", "a = 9000000000\n"},
      {"table as a name", "table = 5", "table = 5\n"},
      {"empty input", "", ""},
      {"only a comment", "<!-- nothing here -->", ""},
      {"multiline comment",
       "<!--\nfirst line\nsecond line\n-->\na = 1\n<!-- c -->b = 2\n",
       "a = 1\nb = 2\n"},
      {"dashes inside a comment",
       "<!-- a - b -- c -->\na = 1",
       "a = 1\n"},
      {"windows line endings", "a = 1\r\nb = 2\r\n", "a = 1\nb = 2\n"},
  };
}

std::vector<SuccessCase> make_table_cases() {
  return {
      {"table in one line",
       "t = table([ a = 1, b = 2 ])",
       "[t]\na = 1\nb = 2\n"},
      {"table in many lines",
       "t = table([\n  a = 1,\n  b = 2\n])",
       "[t]\na = 1\nb = 2\n"},
      {"nested table",
       "outer = table([ x = 1, inner = table([ y = 2 ]) ])",
       "[outer]\nx = 1\n\n[outer.inner]\ny = 2\n"},
      {"three levels",
       "a = table([ b = table([ c = table([ d = 1 ]) ]) ])",
       "[a]\n\n[a.b]\n\n[a.b.c]\nd = 1\n"},
      {"numbers go before sub tables",
       "t = table([ x = table([ p = 1 ]), y = 2 ])",
       "[t]\ny = 2\n\n[t.x]\np = 1\n"},
      {"numbers and table at the top",
       "a = 1\nt = table([ b = 2 ])\nc = 3",
       "a = 1\nc = 3\n\n[t]\nb = 2\n"},
      {"two tables",
       "t = table([ a = 1 ])\nu = table([ b = 2 ])",
       "[t]\na = 1\n\n[u]\nb = 2\n"},
      {"comments inside a table",
       "t = table([\n <!-- c1 -->\n a = 1, <!-- c2 -->\n b = 2\n <!-- c3 -->\n])",
       "[t]\na = 1\nb = 2\n"},
      {"min as a key", "t = table([ min = 1 ])", "[t]\nmin = 1\n"},
      {"no spaces",
       "a=?{1 2+}\nt=table([x=1,y=2])",
       "a = 3\n\n[t]\nx = 1\ny = 2\n"},
  };
}

std::vector<SuccessCase> make_expression_cases() {
  return {
      {"addition", "x = 10\ny = ?{x 5 +}", "x = 10\ny = 15\n"},
      {"subtraction", "a = ?{10 3 -}", "a = 7\n"},
      {"multiplication", "a = ?{6 7 *}", "a = 42\n"},
      {"min", "a = ?{8 3 min}\nb = ?{2 9 min}", "a = 3\nb = 2\n"},
      {"postfix with several operations", "a = ?{2 3 + 4 *}", "a = 20\n"},
      {"postfix mixed", "a = ?{10 2 3 * -}", "a = 4\n"},
      {"single operand", "n = 4\na = ?{n}", "n = 4\na = 4\n"},
      {"negative result and zero",
       "a = ?{1 5 -}\nz = ?{3 3 -}",
       "a = -4\nz = 0\n"},
      {"constants in expression",
       "a = 2\nb = 3\nc = ?{a b * a +}",
       "a = 2\nb = 3\nc = 8\n"},
      {"constant from constant",
       "a = 5\nb = ?{a 1 +}\nc = ?{b 1 +}",
       "a = 5\nb = 6\nc = 7\n"},
      {"expression inside a table",
       "base = 100\nt = table([ v = ?{base 1 +} ])",
       "base = 100\n\n[t]\nv = 101\n"},
      {"expression inside a nested table",
       "k = 3\nt = table([ u = table([ v = ?{k k * 1 +} ]) ])",
       "k = 3\n\n[t]\n\n[t.u]\nv = 10\n"},
      {"table as a constant",
       "d = table([ a = 1 ])\ne = ?{d}",
       "[d]\na = 1\n\n[e]\na = 1\n"},
      {"table constant inside another table",
       "d = table([ a = 1 ])\nt = table([ copy = ?{d} ])",
       "[d]\na = 1\n\n[t]\n\n[t.copy]\na = 1\n"},
      {"comment inside an expression",
       "a = ?{1 <!-- c --> 2 +}",
       "a = 3\n"},
      {"name that starts with min",
       "minimum = 5\nr = ?{minimum 1 min}",
       "minimum = 5\nr = 1\n"},
  };
}

std::vector<ErrorCase> make_syntax_error_cases() {
  return {
      {"zero is not allowed", "a = 0", "expected a value"},
      {"leading zero", "a = 012", "expected a value"},
      {"negative literal", "a = -5", "expected a value"},
      {"number glued to a letter", "a = 12x", "expected a value"},
      {"string is not supported", "a = \"text\"", "expected a value"},
      {"missing equals", "a 5", "expected '='"},
      {"missing value", "a = ", "expected a value"},
      {"declaration without equals", "a = 1\nb", "expected '='"},
      {"garbage after declaration", "a = 1 @", "or end of file"},
      {"digit in a name", "a1 = 5", "expected '='"},
      {"expression at the top", "?{1 2 +}", "or end of file"},
      {"comment is not closed", "<!-- abc\na = 1", "is not closed"},
      {"comment is not closed in a table",
       "t = table([ <!-- x\n a = 1 ])",
       "is not closed"},
      {"table is not closed", "t = table([ a = 1", "to close the table"},
      {"trailing comma", "t = table([ a = 1, ])", "to close the table"},
      {"missing comma",
       "t = table([ a = 1 b = 2 ])",
       "to close the table"},
      {"wrong closing brackets",
       "t = table([ a = 1 ]",
       "to close the table"},
      {"empty table", "t = table([ ])", "inside the table"},
      {"table entry without a name",
       "t = table([ 5 ])",
       "inside the table"},
      {"table without the keyword", "t = [ a = 1 ]", "expected a value"},
      {"empty expression", "a = ?{}", "at least one"},
      {"expression is not closed", "a = ?{1 2 +", "missing '}'"},
      {"division is not supported", "a = ?{1 2 /}", "missing '}'"},
  };
}

std::vector<ErrorCase> make_semantic_error_cases() {
  return {
      {"undefined constant", "a = ?{x}", "undefined constant"},
      {"use before declaration",
       "a = ?{b}\nb = 1",
       "undefined constant"},
      {"self reference", "a = ?{a}", "undefined constant"},
      {"duplicate constant", "a = 1\na = 2", "duplicate name"},
      {"duplicate key in a table",
       "t = table([ a = 1, a = 2 ])",
       "duplicate name"},
      {"constant and table with one name",
       "t = 1\nt = table([ a = 1 ])",
       "duplicate name"},
      {"reserved name", "min = 1", "reserved"},
      {"operator without operands", "a = ?{+}", "not enough operands"},
      {"one operand is missing", "a = ?{1 +}", "not enough operands"},
      {"min with one operand", "a = ?{5 min}", "not enough operands"},
      {"prefix notation", "a = ?{+ 1 2}", "not enough operands"},
      {"too many values", "a = ?{1 2}", "exactly one value"},
      {"table in arithmetic",
       "d = table([ a = 1 ])\ne = ?{d 1 +}",
       "only with numbers"},
      {"number is too large", "a = 99999999999999999999", "too large"},
  };
}

std::vector<SuccessCase> make_success_cases() {
  std::vector<SuccessCase> cases;
  append(cases, make_basic_cases());
  append(cases, make_table_cases());
  append(cases, make_expression_cases());
  return cases;
}

std::vector<ErrorCase> make_error_cases() {
  std::vector<ErrorCase> cases;
  append(cases, make_syntax_error_cases());
  append(cases, make_semantic_error_cases());
  return cases;
}

std::vector<std::string> find_failed_success(
    const std::vector<SuccessCase>& cases) {
  std::vector<std::string> failed;
  for (const SuccessCase& test_case : cases) {
    if (!check_success(test_case)) {
      failed.push_back(test_case.name);
    }
  }
  return failed;
}

std::vector<std::string> find_failed_errors(
    const std::vector<ErrorCase>& cases) {
  std::vector<std::string> failed;
  for (const ErrorCase& test_case : cases) {
    if (!check_error(test_case)) {
      failed.push_back(test_case.name);
    }
  }
  return failed;
}

}  // namespace

int main() {
  const std::vector<SuccessCase> success_cases = make_success_cases();
  const std::vector<ErrorCase> error_cases = make_error_cases();

  std::vector<std::string> failed = find_failed_success(success_cases);
  append(failed, find_failed_errors(error_cases));

  std::cout << "Tests run: " << success_cases.size() + error_cases.size()
            << '\n';
  for (const std::string& name : failed) {
    std::cout << "FAILED: " << name << '\n';
  }
  std::cout << "Failed: " << failed.size() << '\n';
  return failed.empty() ? 0 : 1;
}
