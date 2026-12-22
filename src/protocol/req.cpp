#include "handling.hpp"

const std::string& handling::getMethod()
{
    return method;
}

const std::string& handling::getPath()
{
    return path;
}

const std::string& handling::getArg()
{
    return arg;
}

const std::string& handling::getVersion()
{
    return version;
}

std::string handling::getHeader(const std::string& name)
{
    std::map<std::string, std::string>::const_iterator it =
        header.find(toLowerAsciiEngine(name));

    if (it == header.end())
        return "";

    return it->second;
}

const std::map<std::string, std::string>& handling::getHeaders()
{
    return header;
}

const std::string& handling::getBody()
{
    return body;
}

handling::handling()
{
    method = "";
    path = "";
    arg = "";
    version = "";
    body = "";
    contentLength = 0;
    hasContentLength = 0;
}

int handling::mustCloseByhandlingRules()
{
    std::map<std::string, std::string>::const_iterator it =
      header.find("connection");

    if (it != header.end())
    {
        const std::string connectionValue = toLowerAsciiEngine(it->second);

        if (connectionValue == "close")
            return 1;

        if (connectionValue == "keep-alive")
            return 0;
    }

    return 0;
}
