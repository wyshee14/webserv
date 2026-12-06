#include "engine.hpp"

std::string Engine::handleIncoming(const std::string& s, int count, ServerConfig& serv)
{
	size_t maximumBodyLength = serv.getClientMaxBodySize();

	size_t pos = s.find("\r\n\r\n");

    http http;

	if (s.size() - pos + 4 > maximumBodyLength)
        return buildErrorResponse(413, 1, serv);

    if (http.process(s, maximumBodyLength, count))
        return buildErrorResponse(400, 1, serv);

    RequestConfig req(http.getPath(), serv);

    int c = http.mustCloseByHttpRules();

    if (!isMethodAllowed(http.getMethod(), req))
    {
        return buildErrorResponse(405, c, req, methodNotAllowedHeaders(req));
    }

	if (count == KEEPALIVE_REQUEST)
		return routeRequest(http, 1, req);

    return routeRequest(http, c, req);
}
