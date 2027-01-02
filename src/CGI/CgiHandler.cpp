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
# include <sys/epoll.h>     // to be removed
# include <sys/stat.h>      // for stat

static void setNonBlocking(int fd);
static void setCloexec(int fd);

CgiHandler::CgiHandler(const CgiRequest &req) : _request(req), _pid(-1), 
	_inFd(-1), _outFd(-1), _bodySent(0), _startTime(0), _finished(false),
	_exitStatus(-1), _reaped(false), _readError(false), _timedOut(false) {}

// CgiHandler::CgiHandler(const CgiHandler &copy)
// {
//     *this = copy;
// }

// CgiHandler &CgiHandler::operator=(const CgiHandler &other)
// {
//     if(this != &other)
//     {
//         this->_request = other._request;
//         this->_pid = other._pid;
//         this->_inFd = other._inFd;
//         this->_outFd = other._outFd;
//         this->_bodySent = other._bodySent;
//         this->_output = other._output;
//         this->_startTime = other._startTime;
//         this->_finished = other._finished;
//         this->_exitStatus = other._exitStatus;
//     }
//     return *this;
// }

CgiHandler::~CgiHandler()
{
	killChild();
	closeIn();
	closeOut();
}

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
	env.push_back("PATH_INFO=" + _request.pathInfo);		//TODO: add into http request class
	env.push_back("SERVER_NAME=" + _request.serverName);
	env.push_back("REMOTE_ADDR=" + _request.remoteAddress);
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
void CgiHandler::forkProcess(bool nonBlocking)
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

	setCloexec(inPipe[0]);
	setCloexec(inPipe[1]);
	setCloexec(outPipe[0]);
	setCloexec(outPipe[1]);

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

	if (nonBlocking)
	{
		try		//add throw
		{
			setNonBlocking(_inFd);
			setNonBlocking(_outFd);
		}
		catch(const std::exception& e)
		{
			killChild();
			closeIn();
			closeOut();
			throw ;
		}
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

// TO BE REMOVED (FOR TESTING PURPOSE ONLY)
std::string CgiHandler::runBlocking()
{
	// to ignore SIGPIPE error when writes to a closed pipe, which would kills the server
	// with this, write returns -1 with EPIPE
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
				// interrupted by a signal, retry the operation again, or it is not ready yet
				if (errno == EINTR)
					continue;
				break;  // EPIPE or other error: script stop reading, the real error
			}
			sent += n;
		}
		// after all bytes is written, close fd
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

bool CgiHandler::isFinished() const
{
	return _finished;
}

bool CgiHandler::hasTimedOut() const
{
	return _timedOut;
}

int checkScript(const std::string &scriptPath)
{
	struct stat st;
	if (stat(scriptPath.c_str(), &st) == -1)
	{
		// cannot search parent folder
		if (errno == EACCES)
			return 403;
		return 404;
	}
	if (S_ISDIR(st.st_mode))     // if is a directory
		return 404;
	if (!S_ISREG(st.st_mode))   // if not a regular file
		return 403;
	if (access(scriptPath.c_str(), R_OK) == -1) // cannot read the file
		return 403;
	return 0; 
}

static void setNonBlocking(int fd)
{
	// read fd current status,  a bitmask
	int flags = fcntl(fd, F_GETFL, 0);
	// flags | O_NONBLOCK turns on the non-blocking mode
	// F_SETFL set the flag
	// read/write returns immediately without blocking
	// changes: read() or write() returns 0 when EOF; -1 with errno==EAGAIN if the buffer is empty/full or no data is available
	if (flags == -1 || fcntl(fd, F_SETFL, flags | O_NONBLOCK) ==-1)
		throw std::runtime_error("fcntl failed");
}

static void setCloexec(int fd)
{
	// sets the close-on-exec flag on file descriptor
	// file descriptor will automatically be closed during a successful execve
	fcntl(fd, F_SETFD, FD_CLOEXEC);
}


void CgiHandler::killChild()
{
	if(_pid > 0 && !_reaped)
	{
		kill(_pid, SIGKILL);
		waitpid(_pid, NULL, 0);
		_exitStatus = 128 + SIGKILL;
	}
	_pid = -1;
	_reaped = true;
}

void CgiHandler::closeIn()
{
	if (_inFd != -1)
	{
		close(_inFd);
		_inFd = -1;
	}
}

void CgiHandler::closeOut()
{
	if (_outFd != -1)
	{
		close(_outFd);
		_outFd = -1;
	}
}

bool CgiHandler::isTimedOut(std::time_t now) const
{
	return now - _startTime > CGI_TIMEOUT;
}

bool CgiHandler::writeBody()
{
	if (_inFd == -1)
		return true;
	size_t left = _request.body.size() - _bodySent;
	if (left == 0)
		return true;
	ssize_t n = write(_inFd, _request.body.c_str() + _bodySent, left);
	if (n < 0)
		return true;    // EPIPE: give up sending
	_bodySent += n;
	return _bodySent >= _request.body.size();
}

bool CgiHandler::readOutput()
{
	char buf[16384];
	ssize_t n = read(_outFd, buf ,sizeof(buf));
	if (n > 0)
	{
		_output.append(buf, n);
		return false;
	}
	if (n < 0)
		_readError = true;
	_finished = true;
	return true;
}

bool CgiHandler::tryReap()
{
	if (_reaped)
		return true;
	if (_pid <= 0)	// no child to wait for
		return false;
	int st;
	// WNOHANG returns waitpid as 0 immediately without blocking (when the child has no status yet), the loop continues
	pid_t r = waitpid(_pid, &st, WNOHANG);
	if (r == 0)		// child is still running, wait again
		return false;
	if (r == _pid && WIFEXITED(st))		//child exited successfully
		_exitStatus = WEXITSTATUS(st);
	else if (r == _pid && WIFSIGNALED(st))
		_exitStatus = 128 + WTERMSIG(st);
	else
		_exitStatus = -1;		// waitpid fails
	_reaped = true;
	_pid = -1;
	return true;
}

// TO BE REMOVED (FOR TESTING PURPOSE ONLY) - integrate into multiplexer
std::string CgiHandler::runNonBlocking()
{
	signal(SIGPIPE, SIG_IGN);
	forkProcess(true);      //_inFd is -1 if body is empty

	int ep = epoll_create(2);
	if (ep == -1)
	{
		killChild();
		closeIn();
		closeOut();
		throw std::runtime_error("epoll_create failed");
	}
	epoll_event ev;
	ev.events = EPOLLIN;
	ev.data.fd = _outFd;
	epoll_ctl(ep, EPOLL_CTL_ADD, _outFd, &ev);
	if (_inFd != -1)
	{
		ev.events = EPOLLOUT;
		ev.data.fd = _inFd;
		epoll_ctl(ep, EPOLL_CTL_ADD, _inFd, &ev);
	}
	epoll_event events[2];
	while (!(_finished && _reaped))
	{
		int n = epoll_wait(ep, events, 2, 100);
		if (n == -1)
		{
			if (errno == EINTR)
				continue;
			killChild();
			break ;
		}
		for (int i = 0; i < n; i++)
		{
			int fd = events[i].data.fd;
			if (fd == _inFd)    // script take in body
			{
				if (writeBody())
				{
					epoll_ctl(ep, EPOLL_CTL_DEL, _inFd, NULL);
					closeIn();  // close stdin when reach EOF
				}
			}
			else if (fd == _outFd)  // script print something
			{
				if (readOutput())   //EOF
				{
					epoll_ctl(ep, EPOLL_CTL_DEL, _outFd, NULL);
					closeOut();
					if(_inFd != -1)   // script never read its input: stop writing
					{
						epoll_ctl(ep, EPOLL_CTL_DEL, _inFd, NULL);
						closeIn();
					}
				}
			}
		}
		if (_finished && !_reaped)
			tryReap();
		// a script never closes stdout/never exits is kill
		if (!_reaped && isTimedOut(std::time(NULL)))    //hung script, output never ends
		{
			_timedOut = true;
			killChild();
			break ;
		}
	}
	close(ep);
	closeIn();
	closeOut();
	return _output;
}

static bool SetCgiError(CgiResponse &out, int status)
{
	out.status = status;
	out.headers.clear();
	out.body.clear();
	return false;
}

static std::string trim(const std::string &str)
{
	size_t b = str.find_first_not_of(" \t");
	if (b == std::string::npos)
		return "";
	size_t e = str.find_last_not_of(" \t\r");
	return str.substr(b, e - b + 1);
}

static bool isHeaderName(const std::string &str)
{
	if(str.empty())
		return false;
	std::string symbol = "!#$%&'*+-.^_`|~";
	for(size_t i = 0; i < str.size(); i++)
	{
		if (!std::isalnum(static_cast<unsigned char>(str[i])) && symbol.find(str[i]) == std::string::npos)
			return false;
	}
	return true;
}

static std::string toLower(std::string str)
{
	for(size_t i = 0; i < str.size(); i++)
	{
		str[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(str[i])));
	}
	return str;
}

static int parseStatus(const std::string &s)
{
	if (s.size() < 3)
		return -1;
	for ( size_t i = 0; i < s.size(); i++)
	{
		if (!std::isdigit(static_cast<unsigned char>(s[i])))
			return -1;
	}
	int code = atoi(s.c_str());
	if (code < 100 || code > 599)
		return -1;
	return code;
}

// true > result is a valid response(any status that return from the script)
// false > status is 500(script failed), 502 (bad output), 504(timeout)
bool CgiHandler::generateCgiResponse(CgiResponse &out)
{
	out.status = 200;
	out.headers.clear();
	out.body.clear();

	// 1. if the script failed itself (non-zero exit, killed by signal, exec failed)
	if (_timedOut)
		return SetCgiError(out, 504);
	if (_exitStatus != 0 || _readError)
		return SetCgiError(out, 500);
	
	// 2. find the blank line ends the headers 
	size_t crlf = _output.find("\r\n\r\n");
	size_t lf =  _output.find("\n\n"); 
	if (crlf == std::string::npos && lf == std::string::npos)
		return SetCgiError(out, 502);
	size_t sep, sepLen;
	// find if the first one exist, and make sure that it exist first
	if (lf == std::string::npos || (crlf != std::string::npos && crlf < lf))
	{
		sep = crlf;
		sepLen = 4;
	}
	else
	{
		sep = lf;
		sepLen = 2;
	}
	std::string head = _output.substr(0, sep);
	out.body = _output.substr(sep + sepLen);
	
	// 3. parse header lines
	bool hasStatus = false;
	bool hasLocation = false;
	bool hasContentType = false;
	std::istringstream iss(head);
	std::string line;
	while(std::getline(iss, line))	// delimiter is \n
	{
		if (!line.empty() && line[line.size() - 1] == '\r')
			line.erase(line.size() - 1);
		if (line.empty())
			continue ;
		size_t colon = line.find(':');
		if (colon == std::string::npos)
			return SetCgiError(out, 502);
		std::string name = trim(line.substr(0,colon));
		std::string value = trim(line.substr(colon + 1));
		if (!isHeaderName(name))
			return SetCgiError(out, 502);
		std::string lname = toLower(name);
		if (lname == "status")
		{
			int code = parseStatus(value);
			if (code == -1)
				return SetCgiError(out, 502);
			out.status = code;
			hasStatus = true;
		}
		// these header should not be taken from the script, depends on the real output produced
		else if (lname == "connection" || lname == "keep-alive" || lname == "transfer-encoding" || lname == "content-length")
			continue ;
		else 
		{
			if (lname == "location")
				hasLocation = true;
			else if (lname == "content-type")
				hasContentType = true;
			if (out.headers.count(name))	// if got duplicate headers, combine them
				out.headers[name] += ", " + value;
			else
				out.headers[name] = value;
		}
	}

	// 4. rules from CGI Spec
	if (!hasStatus && hasLocation)
		out.status = 302;	// Location without status = redirect
	if (!hasStatus && out.headers.empty())
		return SetCgiError(out, 502);
	if (!hasLocation && !hasContentType && !out.body.empty())
		return SetCgiError(out, 502);

	return true;
}

bool isCgiRequest(const std::string &ext, const std::string &uriPath, std::string &scriptName, std::string &pathInfo)
{
	// const std::string &ext = loc.getCgiExt;
	if (ext.empty())
		return false;
	// find the extension path in the uri until the end
	for (size_t pos = uriPath.find(ext); pos != std::string::npos; pos = uriPath.find(ext, pos + 1))
	{
		size_t end = pos + ext.size();
		// two condition, first the uriPath ends with ext, second there are still path Info (which sets as an environment variable)
		// example uri: cgi-bin/echo.py/user/42, still a valid path, user/42 is store as PATH_INFO in env variable
		if (end == uriPath.size() || uriPath[end] == '/')
		{
			scriptName = uriPath.substr(0, end);
			pathInfo = uriPath.substr(end);
			return true;
		}
	}
	return false;
}

void CgiHandler::timeout()
{
	_timedOut = true;
	killChild();
}
