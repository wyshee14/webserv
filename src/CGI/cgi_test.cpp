# include "CgiHandler.hpp"
# include <iostream>
# include <string>

int main (int argc, char **argv)
{
	if (argc != 2)
	{
		std::cerr << "Usage: " << argv[0] << " <script.py|script-path>" << std::endl;
		return 2;
	}

	std::string scriptPath(argv[1]);
	if (scriptPath.find('/') == std::string::npos)
		scriptPath = "data/cgi-bin/" + scriptPath;
	// size_t slash = scriptPath.find_last_of('/');
	// std::string scriptName = "/cgi-bin/" +
	//     scriptPath.substr(slash == std::string::npos ? 0 : slash + 1);

	const std::string ext = ".py";
	std::string uriPath = "/cgi-bin/echo.py/user/42";
	std::string scriptName;
	std::string pathInfo;
	// 1. check is cgi request
	// TODO: Parameter to be change to when get the real request from http part
	if (!isCgiRequest(ext, uriPath, scriptName, pathInfo))
	{
		std::cout << "Not cgi request, proceed to http" << std::endl;
		return 1;
	}
	// 2. check the script is regular , if error, http returns it
	int code = checkScript(scriptPath);
	if (code != 0)
	{
		std::cout << "Script cannot be read" << std::endl;
		CgiResponse res;
		res.status = code;
		std::cout << "status:" << res.status << std::endl;
		return 1;
	}
	
	CgiRequest req;
	req.method = "GET";
	req.scriptPath = scriptPath;
	req.interpreter = "/usr/bin/python3";
	req.scriptName = scriptName;
	req.pathInfo = pathInfo;
	req.serverName = "localhost";
	req.remoteAddress = "127.0.0.1";
	req.queryString = "name=Bob";
	req.contentType = "application/x-www-form-urlencoded";
	// req.body = "name=Bob&message=hello+world";
	req.body = std::string(100000, '0');
	req.serverAddress = "127.0.0.1";
	req.serverPort = 8080;
	req.headers["user-Agent"] = "test";

	
	CgiHandler cgi(req);
	try
	{
		std::string out = cgi.runNonBlocking();
		std::cout << "---CGI OUTPUT---\n" << out;
		std::cout << "----exit status: " << cgi.getExitStatus() << std::endl;
	}
	catch(const std::exception& e)
	{
		std::cerr << e.what() << '\n';
	}
	

	// after get the output, check the response, and build response
	CgiResponse res;
	if (! cgi.validateCgiResponse(res))
	{
		std::cout << "error" << std::endl;
	}
	std::cout << "---CGI RESPONSE---" << std::endl;
	std::cout << "status:" << res.status << std::endl;
	std::cout << "headers:" << std::endl;
	for (std::map<std::string, std::string>::const_iterator it = res.headers.begin(); it != res.headers.end(); ++it)
		std::cout << it->first << " = " << it->second << std::endl;

	return 0;
}
