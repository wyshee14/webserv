
#ifndef ENGINE_HPP
# define ENGINE_HPP

# include <string>
# include <vector>
# include <sstream>
# include <sys/types.h>
# include <cstddef>
# include "util.hpp"
# include "handler.hpp"

class Engine
{
	public:
		int checkPath(const std::string& path);
		int isMethodAllowed(const std::string& method, const RequestConfig& route);
		std::vector<std::string> methodNotAllowedHeaders(const RequestConfig& route);
		std::string handleIncoming(const std::string& s, int count, ServerConfig& serv);
		std::string resolveRequest(handling& input, int c, const RequestConfig& route);
		std::string processGet(handling& input, int c, const RequestConfig& route);
		std::string processPost(handling& input, int c, const RequestConfig& route);
		std::string processDelete(handling& input, int c, const RequestConfig& route);
		std::string buildStandardResponse(int status, const std::string& res, int c);
		std::string buildErrorResponse(int status, int c, const RequestConfig& req);
		std::string buildRedirectResponse(int status, const std::string& redirectTarget, int c);
		std::string buildErrorResponse(int status,int c,const ServerConfig& serv);
		std::string buildResponse(const std::string& status, const std::string& res, int c, const std::vector<std::string>& s);
		std::string buildErrorResponse(int status, int c, const RequestConfig& req, const std::vector<std::string>& s);
};

#endif
