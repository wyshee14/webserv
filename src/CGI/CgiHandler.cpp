# include "CgiHandler.hpp"
# include <sstream>
# include <iostream>
# include <cctype>      //toupper()
# include <string>
# include <cstdlib>     // exit_failure
# include <stdio.h>     // perror
# include <sys/wait.h>
# include <signal.h>
# include <errno.h>
# include <fcntl.h>     // dup2
# include <stdexcept>
# include <cstring>

CgiHandler::CgiHandler(const CgiRequest &req) : _request(req) {}

CgiHandler::CgiHandler(const CgiHandler &copy)
{
    *this = copy;
}

CgiHandler &CgiHandler::operator=(const CgiHandler &other)
{
    if(this != &other)
    {
        this->_request = other._request;
        this->_pid = other._pid;
        this->_inFd = other._inFd;
        this->_outFd = other._outFd;
        this->_bodySent = other._bodySent;
        this->_output = other._output;
        this->_startTime = other._startTime;
        this->_finished = other._finished;
        this->_exitStatus = other._exitStatus;
    }
    return *this;
}

CgiHandler::~CgiHandler(){}

static std::string toEnvKey(const std::string &header)
{
    std::string key = "HTTP_";
    for(size_t i = 0; i < header.size(); i++)
    {
        char c = header[i];
        if (c == '-')
            key += '_';
        else
            key += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return key;
}

std::vector<std::string> CgiHandler::buildEnv()
{
    size_t bodySize = _request.body.size();
    std::stringstream ssLength;
    ssLength << bodySize;
    std::stringstream ssPort;
    ssPort << _request.serverPort;
    std::vector<std::string> env;

    env.push_back("GATEWAY_INTERFACE=CGI/1.1");
    env.push_back("SERVER_PROTOCOL=HTTP/1.1");
    env.push_back("REQUEST_METHOD=" + _request.method);
    env.push_back("SCRIPT_FILENAME=" + _request.scriptPath);
    env.push_back("SCRIPT_NAME=" + _request.scriptName);
    env.push_back("QUERY_STRING=" + _request.queryString);
    env.push_back("SERVER_PORT=" + ssPort.str());
    env.push_back("SERVER_ADDRESS=" + _request.serverAddress);
    env.push_back("CONTENT_TYPE=" + _request.contentType);
    env.push_back("CONTENT_LENGTH=" + ssLength.str());
    for (std::map<std::string, std::string>::const_iterator it= _request.headers.begin(); it != _request.headers.end(); it++)
    {
        std::string envKey = toEnvKey(it->first);
        if (envKey == "HTTP_CONTENT_TYPE" || envKey == "HTTP_CONTENT_LENGTH"
            || envKey == "HTTP_PROXY")
            continue;
        env.push_back(envKey + "=" + it->second);
    }
    //  for (std::vector<std::string>::const_iterator it = env.begin();
    //      it != env.end(); ++it)
    //     std::cout << *it << std::endl;
    return env;
}

//                      Parent -------------- child   
// writes the request: inPipe[1] --------- inPipe[0] : read the request
// read the response: outPipe[0] ---------outPipe[1] : writes the response
void CgiHandler::forkProcess()
{
    // 1. create pipe
    int inPipe[2];
    int outPipe[2];

    if (pipe(inPipe) == -1)
        throw std::runtime_error(std::string("pipe:") + strerror(errno));
    if (pipe(outPipe) == -1)
    {
        close(inPipe[0]);
        close(inPipe[1]);
        throw std::runtime_error(std::string("pipe:") + strerror(errno));
    }

    // 2. fork child process
    pid_t c_pid = fork();
    if (c_pid == -1)
    {
        perror("fork");
        close(inPipe[0]);
        close(inPipe[1]);
        close(outPipe[0]);
        close(outPipe[1]);
        throw std::runtime_error(std::string("fork:") + strerror(errno));
    }
    else if (c_pid == 0)
    {
        // Child process
        childProcess(inPipe, outPipe);
    }
    else
    {
        //Parent process
        close(inPipe[0]);   // close the child end
        close(outPipe[1]);
        _inFd = inPipe[1];
        _outFd = outPipe[0];
        _pid = c_pid;
        _startTime = time(NULL);
    }

    // 3. when body is empty, close the infd, so the script dont wait forever 
    if (_request.body.empty())
    {
        close(_inFd);
        _inFd = -1;
    }
}

void CgiHandler::childProcess(int *inPipe, int *outPipe)
{
    // 1. wire the pipes into stdin/stdout
    if (dup2(inPipe[0], STDIN_FILENO) == -1)
        _exit(1);
    if (dup2(outPipe[1], STDOUT_FILENO) == -1)
        _exit(1);

    // 2. close all child and parent pipes, otherwise the pipe never reach EOF
    close(inPipe[0]);
    close(outPipe[1]);
    // close parent end
    close(inPipe[1]);
    close(outPipe[0]);

    // 3. go to the script directory
    std::string dir = _request.scriptPath.substr(0, _request.scriptPath.find_last_of('/')); // strip the directory of the script
    std::string file = _request.scriptPath.substr(_request.scriptPath.find_last_of('/') + 1); // strip the name of the script file
    if (chdir(dir.c_str()) == -1)    // go to the directory
    {
        perror("chdir");
        _exit(1);
    }    

    // 4. build envp
    std::vector<std::string> env = buildEnv();
    std::vector<char*> envp;
    for(size_t i = 0; i < env.size(); i++)
    {
        // cast to a non const string as c_str return const char*, and vector accepts a char*
        envp.push_back(const_cast<char*>(env[i].c_str()));
    }
    envp.push_back(NULL);

    // 5. build argv
    std::vector<char*> argv;
    argv.push_back(const_cast<char*>(_request.interpreter.c_str()));
    argv.push_back(const_cast<char*>(file.c_str()));
    argv.push_back(NULL);


    // 6. execute the process
    if (execve(_request.interpreter.c_str(), &argv[0], &envp[0]) == -1)
    {
        perror("execve");
        _exit(1);
    }
}

std::string CgiHandler::runBlocking()
{
    signal(SIGPIPE, SIG_IGN);   // writing to a dead child
    forkProcess();

    // 1. send the body, close stdin so the script see EOF
    if (_inFd != -1)
    {
        size_t sent = 0;
        while(sent < _request.body.size())
        {
            ssize_t n = write(_inFd, _request.body.c_str() + sent, _request.body.size() - sent);
            if (n < 0)
            {
                if (errno == EINTR)
                    continue;   // interrupted by a signal
                break;  // EPIPE or other error: script stop reading
            }
            sent += n;
        }
        close(_inFd);
        _inFd = -1;
    }

    // 2. read the output until EOF
    std::string output;
    char buf[4096];
    while (true)
    {
        ssize_t n = read(_outFd, buf, sizeof(buf));
        if (n > 0)
            output.append(buf, n);
        else if (n == 0)
            break;  //EOF: the script closed stdout (or exited)
        else if (errno != EINTR)    // real error
            break;
    }
    close(_outFd);
    _outFd = -1;

    // 3. collect the exit status
    int status;
    if (waitpid(_pid, &status, 0) == _pid)  //WNOHANG dont block the event loop
    {
        if (WIFEXITED(status))
            _exitStatus = WEXITSTATUS(status);
        else if (WIFSIGNALED(status))
            _exitStatus = 128 + WTERMSIG(status);
    }
    _pid = -1;
    _output = output;
    return output;
}

int CgiHandler::getExitStatus() const
{
    return _exitStatus;
}

int CgiHandler::getInFd() const
{
    return _inFd;
}

int CgiHandler::getOutFd() const
{
    return _outFd;
}