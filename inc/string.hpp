#ifndef STRING_HPP
#define STRING_HPP

#include <string>
#include <cctype>
#include <sstream>
#include <cerrno>
#include <cstdlib>

std::string toLowerAsciiEngine(const std::string& s);
std::string trimAsciiEngine(const std::string& s);

#endif