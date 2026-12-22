#ifndef UTIL_HPP
#define UTIL_HPP

#include <string>
#include <sys/stat.h>
#include <sstream>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>

class util
{
	public:
		std::string	resolvePath(const std::string& path, const std::string& root);
		int exists(const std::string& path);
		std::string readFile(const std::string& path);
		std::string	generateDirectoryListing(const std::string& req, const std::string& dir);
};


#endif