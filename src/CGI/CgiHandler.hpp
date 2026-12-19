#ifndef CGIHANDLER_HPP
# define CGIHANDLER_HPP

# include <vector>
# include <map>
# include <unistd.h>    // fork()
# include <ctime>       // time
# include <iostream>
# include <stdint.h> 

// get from http 
struct CgiRequest {
    std::string method;
    std::string scriptPath;     // root + scriptName
    std::string interpreter;    //from config
    std::string scriptName;     // URI path
    std::string queryString;
    std::string body;
    std::string contentType;
    std::string serverAddress;
    uint16_t   serverPort;
    std::map<std::string, std::string> headers;
};

// response builder
struct CgiResponse {
    int status;
    std::map<std::string, std::string> headers;
    std::string body;
};

class CgiHandler {
    private:
        CgiRequest  _request;
        pid_t       _pid;
        int         _inFd;      //parent writes body here
        int         _outFd;     // parent reads output here
        size_t      _bodySent;  //progress writing body, pipes accepts only 64KB at once
        std::string _output;    //raw stdout until it reached EOF
        std::time_t _startTime;     //for CGI timeout
        bool        _finished;      //stdout reach EOF
        int         _exitStatus;

    public:
        CgiHandler(const CgiRequest &req);
        CgiHandler(const CgiHandler &copy);
        CgiHandler &operator=(const CgiHandler &other);
        ~CgiHandler();
        std::vector<std::string> buildEnv();
        void forkProcess();
        void childProcess(int *inPipe, int *outPipe);
        std::string runBlocking();

        // Getter
        int getExitStatus() const;
        int getInFd() const;
        int getOutFd() const;
};

#endif
