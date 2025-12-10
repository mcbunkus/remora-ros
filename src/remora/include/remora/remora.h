/**
 * Place constants and common utility stuff in here
 */

#pragma once

#include <cstdlib>
#include <exception>
#include <string>

namespace remora {
const std::string REMORA_HOME = std::string(std::getenv("HOME")) + "/.remora";

class RemoraException : public std::exception {

	std::string message;

  public:
	RemoraException(std::string message) : message(message) {}

	const char *what() const throw() {
		return message.c_str();
	}
}

} // namespace remora
