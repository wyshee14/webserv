# include "CgiHandler.hpp"
# include <iostream>
# include <string>

int main (int argc, char **argv)
{
    bool post = argc > 1 && std::string(argv[1]) == "post";
    CgiRequest req;
    req.method = post ? "POST" : "GET";
    req.scriptPath = post ? "data/cgi-bin/post_echo.py" : "data/cgi-bin/get_query.py";
    req.interpreter = "/usr/bin/python3";
    req.scriptName = post ? "/cgi-bin/post_echo.py" : "/cgi-bin/get_query.py";
    req.queryString = post ? "" : "name=Bob";
    req.contentType = post ? "application/x-www-form-urlencoded" : "";
    req.body = post ? "name=Bob&message=hello+world" : "";
    req.serverAddress = "127.0.0.1";
    req.serverPort = 8080;
    req.headers["user-Agent"] = "test";

    CgiHandler rq(req);
    std::string out = rq.runBlocking();
    std::cout << "---CGI OUTPUT---\n" << out;
    std::cout << "----exit status: " << rq.getExitStatus() << std::endl;

    return 0;
}
