#ifndef CGIHANDLER_HPP
# define CGIHANDLER_HPP

# include <vector>
# include <map>
# include <unistd.h>    // fork()
# include <ctime>       // time
# include <iostream>
# include <stdint.h> 

# ifndef CGI_TIMEOUT
# 	define CGI_TIMEOUT 60
#endif

// get from http 
struct CgiRequest {
	std::string method;
	std::string scriptPath;     // root + scriptName
	std::string interpreter;    //from config
	std::string scriptName;     // URI path
	std::string pathInfo;
	std::string serverName;
	std::string remoteAddress;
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
		CgiRequest	_request;
		pid_t		_pid;
		int			_inFd;      //parent writes body here
		int			_outFd;     // parent reads output here
		size_t		_bodySent;  //progress writing body, pipes accepts only 64KB at once
		std::string	_output;    //raw stdout until it reached EOF
		std::time_t	_startTime;     //for CGI timeout
		bool		_finished;      //stdout reach EOF
		int			_exitStatus;
		bool		_reaped;
		bool		_readError;
		bool		_timedOut;
		// the fds is unique, cannot copy
		CgiHandler(const CgiHandler &copy);
		CgiHandler &operator=(const CgiHandler &other);

	public:
		CgiHandler(const CgiRequest &req);
		~CgiHandler();
		std::vector<std::string> buildEnv();
		void forkProcess(bool nonBlocking = false);
		void childProcess(int *inPipe, int *outPipe);
		std::string runBlocking();
		std::string runNonBlocking();
		
		bool writeBody();	// true = done(sent/script stopped reading)
		bool readOutput();	// true = EOF
		bool tryReap();		// true = child collected
		void killChild();
		void closeIn();
		void closeOut();
		bool isTimedOut(std::time_t now) const;
		bool generateCgiResponse(CgiResponse &res);
		void timeout();
		
		// Getter
		int getExitStatus() const;
		int getInFd() const;
		int getOutFd() const;
		bool isFinished() const;
		bool hasTimedOut() const;
	};

	bool isCgiRequest(const std::string &ext, const std::string &uriPath, std::string &scriptName, std::string &pathInfo);
	int checkScript(const std::string &scriptPath);

#endif
