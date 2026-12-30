#include "util.hpp"

std::string util::resolvePath(const std::string& path, const std::string& root)
{
    return root + path;
}

int util::exists(const std::string& path)
{
    struct stat fileStatus;
    return (stat(path.c_str(), &fileStatus) == 0) ? 1 : 0;
}

std::string util::readFile(const std::string& path)
{
    int fd = open(path.c_str(), O_RDONLY);

    if (fd < 0)
        return "";

    char tmp[1024];
    std::string file;
    ssize_t result;

    while ((result = read(fd, tmp, sizeof(tmp))) > 0)
        file.append(tmp, result);

    close(fd);

    return file;
}

std::string util::generateDirectoryListing(const std::string& req, const std::string& dir)
{
    DIR* directory = opendir(dir.c_str());

    if (directory == NULL)
        return "";

    std::stringstream content;
    content << "<html><head><title>Index of " << req << "</title></head><body>"
	  << "<h1>Index of " << req << "</h1><hr><pre>";

    struct dirent* direc;

    while ((direc = readdir(directory)) != NULL)
    {
        std::string name = direc->d_name;

        if (name == "." || name == "..")
            continue;

        content << "<a href=\"" << req;

        if (!req.empty() && req[req.size() - 1] != '/')
            content << "/";

        content << name << "\">" << name << "</a>\n";
    }

    closedir(directory);

    content << "</pre><hr></body></html>";

    return content.str();
}
