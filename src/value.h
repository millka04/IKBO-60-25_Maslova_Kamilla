#ifndef CONFIG_MAN_VALUE_H
#define CONFIG_MAN_VALUE_H

#include <string>
#include <vector>

namespace config {

	struct Entry;

	// A value of the language: a number or a table (dictionary).
	struct Value {
		bool is_table = false;
		long long number = 0;
		std::vector<Entry> entries;  // used only when is_table is true
	};

	// One record of a table: "name = value".
	struct Entry {
		std::string name;
		Value value;
	};

	inline Value make_number(long long number) {
		Value value;
		value.number = number;
		return value;
	}

	inline Value make_table() {
		Value value;
		value.is_table = true;
		return value;
	}

}

#endif
