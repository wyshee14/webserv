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
    size_t slash = scriptPath.find_last_of('/');
    std::string scriptName = "/cgi-bin/" +
        scriptPath.substr(slash == std::string::npos ? 0 : slash + 1);

    CgiRequest req;
    req.method = "POST";
    req.scriptPath = scriptPath;
    req.interpreter = "/usr/bin/python3";
    req.scriptName = scriptName;
    req.queryString = "name=Bob";
    req.contentType = "application/x-www-form-urlencoded";
    req.body = "name=Bob&message=hello+world";
    req.serverAddress = "127.0.0.1";
    req.serverPort = 8080;
    req.headers["user-Agent"] = "test";

    CgiHandler rq(req);
    std::string out = rq.runBlocking();
    std::cout << "---CGI OUTPUT---\n" << out;
    std::cout << "----exit status: " << rq.getExitStatus() << std::endl;

    return 0;
}
