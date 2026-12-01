#include <exception>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "parser.h"
#include "toml_writer.h"

namespace {

	constexpr int kExpectedArgumentCount = 3;
	const char* const kUsage = "Usage: config2toml --input <file>";

	// Takes the path of the input file from the command line.
	std::string get_input_path(int argc, char* argv[]) {
		if (argc != kExpectedArgumentCount) {
			throw std::invalid_argument("expected the key --input and a file path");
		}
		const std::string key = argv[1];
		if (key != "--input" && key != "-i") {
			throw std::invalid_argument("unknown key: " + key);
		}
		return argv[2];
	}

	// Reads the whole file to a string.
	std::string read_file(const std::string& path) {
		std::ifstream file(path);
		if (!file) {
			throw std::runtime_error("cannot open file: " + path);
		}
		std::ostringstream buffer;
		buffer << file.rdbuf();
		return buffer.str();
	}

}  // namespace

int main(int argc, char* argv[]) {
	try {
		const std::string path = get_input_path(argc, argv);
		const std::string text = read_file(path);
		const config::Value root = config::parse_config(text, path);
		std::cout << config::to_toml(root);
		return 0;
	} catch (const std::invalid_argument& error) {
		std::cerr << "Error: " << error.what() << '\n' << kUsage << '\n';
		return 1;
	} catch (const std::exception& error) {
		std::cerr << "Error: " << error.what() << '\n';
		return 1;
	}
}