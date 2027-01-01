
#include "engine.hpp"
#include "handler.hpp"
#include "string.hpp"
#include "util.hpp"
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <cstdio>
#include <cctype>
#include <vector>
#include <string>

int Engine::checkPath(const std::string& path)
{
    std::string tmp = path;

    for (size_t i = 0; i < tmp.size(); ++i)
        tmp[i] = std::tolower(static_cast<unsigned char>(tmp[i]));

    if (tmp.find("..") != std::string::npos)
        return 1;

    return 0;
}

int Engine::isMethodAllowed(const std::string& method, const RequestConfig& route)
{
    if (!route.hasLocation())
        return 1;

    const std::vector<std::string>& methods = route.getAllowedMethods();

    for (size_t i = 0; i < methods.size(); ++i)
    {
        if (methods[i] == method)
            return 1;
    }

    return 0;
}

std::vector<std::string> Engine::methodNotAllowedHeaders(const RequestConfig& route)
{
    std::string value = "GET, POST, DELETE";

	const std::vector<std::string>& methods = route.getAllowedMethods();

	if (route.hasLocation())
	{
		value.clear();

		for (size_t i = 0; i < methods.size(); ++i)
		{
			if (i > 0)
				value += ", ";

			value += methods[i];
		}
	}

    std::vector<std::string> headers;
    headers.push_back("Allow: " + value);

    return headers;
}

std::string Engine::handleIncoming(const std::string& s, int count, ServerConfig& serv)
{
	size_t maximumBodyLength = serv.getClientMaxBodySize();

	size_t pos = s.find("\r\n\r\n");

    handling h;

	if (s.size() - pos + 4 > maximumBodyLength)
        return buildErrorResponse(413, 1, serv);

    if (h.process(s, maximumBodyLength, count))
        return buildErrorResponse(400, 1, serv);

    RequestConfig req(h.getPath(), serv);

    int c = h.mustCloseByHttpRules();

    if (!isMethodAllowed(h.getMethod(), req))
    {
        return buildErrorResponse(405, c, req, methodNotAllowedHeaders(req));
    }

	if (count == KEEPALIVE_REQUEST)
		return resolveRequest(h, 1, req);

    return resolveRequest(h, c, req);
}

int ensureDirectoryExistsEngine(const std::string& dir)
{
    if (dir.empty())
        return 0;

    struct stat st;

    if (stat(dir.c_str(), &st) != 0)
        return 0;

    return S_ISDIR(st.st_mode) ? 1 : 0;
}

std::string Engine::resolveRequest(http& input,int c,const RequestConfig& route)
{
    if (!route.getRedirectTarget().empty())
    {
        return buildRedirectResponse(route.getRedirectCode(),route.getRedirectTarget(),c);
    }

    if (input.getMethod() == "GET")
	{
        return processGet(input, c, route);
	}

    if (input.getMethod() == "POST")
    {    
	    return processPost(input, c, route);
	}

    if (input.getMethod() == "DELETE")
    {    
		return processDelete(input, c, route);
	}

    return buildErrorResponse(405, c, route, methodNotAllowedHeaders(route));
}