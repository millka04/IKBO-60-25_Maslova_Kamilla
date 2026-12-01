#ifndef CONFIG_MAN_TOML_WRITER_H
#define CONFIG_MAN_TOML_WRITER_H

#include <string>

#include "value.h"

namespace config {

	// Converts the root table to text in TOML format.
	std::string to_toml(const Value& root);

}  // namespace config

#endif //CONFIG_MAN_TOML_WRITER_H
