#include "toml_writer.h"

#include <string>

namespace config {
	namespace {

		// Writes numbers first, then nested tables with their headers.
		void write_table(const Value& table, const std::string& path,
						 std::string& out) {
			for (const Entry& entry : table.entries) {
				if (!entry.value.is_table) {
					out += entry.name + " = " + std::to_string(entry.value.number) + "\n";
				}
			}
			for (const Entry& entry : table.entries) {
				if (!entry.value.is_table) {
					continue;
				}
				const std::string sub_path =
					path.empty() ? entry.name : path + "." + entry.name;
				if (!out.empty()) {
					out += "\n";
				}
				out += "[" + sub_path + "]\n";
				write_table(entry.value, sub_path, out);
			}
		}

	}  // namespace

	std::string to_toml(const Value& root) {
		std::string out;
		write_table(root, "", out);
		return out;
	}

}  // namespace config