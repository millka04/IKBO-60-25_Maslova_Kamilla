#ifndef CONFIG_MAN_PARSER_H
#define CONFIG_MAN_PARSER_H

#ifndef CONFIG_PARSER_HPP
#define CONFIG_PARSER_HPP

#include <string>

#include "value.h"

namespace config {

	// Reads the text of the config language and returns the root table.
	// Throws an exception with a message if the text has an error.
	// The parameter source is a file name that is shown in messages.
	Value parse_config(const std::string& text, const std::string& source);

}  // namespace config

#endif  // CONFIG_PARSER_HPP

#endif //CONFIG_MAN_PARSER_H
