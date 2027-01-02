#ifndef CLIENT_HPP
# define CLIENT_HPP

# include <iostream>
# include <sys/socket.h>
# include <netinet/in.h>
# include "temp.hpp"
# include <sstream>
# include <ctime>
# include <vector>
# include <map>
#include <algorithm>
# include "../CGI/CgiHandler.hpp"

# define KEEPALIVE_TIMEOUT 75
# define CLIENT_HEADER_TIMEOUT 60
# define CLIENT_BODY_TIMEOUT 60
# define SEND_TIMEOUT 60

enum state {
	READING,
	IDLE,
	CGI_RUNNING,
	WRITING,
	CLOSED
};

enum TimeoutAction {
	NO_TIMEOUT,
	TIMEOUT_SILENT_CLOSE,
	TIMEOUT_408_REPONSE
};

class Client {
    private:
		std::string	_Ip;
		u_int16_t	_port;
		bool		_closeConnection;
		size_t		_accumBytes;
		state		_announce;
		int			_requestCount;
        std::string	_recvBuffer; //to store read TCP bytes
        std::string	_sendBuffer; //to store program response
		temp		_parser;
		std::time_t	_lastActivity;
		bool		_isCgiPending;
		CgiRequest	_cgiReq;

    public:
        Client();
		int setIpPort(int session, std::map<int, int> &clientToListen);
		void processBytes();

		void updateActivity(std::time_t now);
		TimeoutAction checkTimeout(std::time_t now);

		void resetBytes();
		void setCloseConnection();
		std::time_t getLastActivity();
		const bool& shouldCloseConnection() const;
		void setState(state annc);
		temp& getTemp();
		const int& getRequestCount();
		const size_t& getAccumBytes();
		void setAccumBytes(size_t bytes);
		const state& getState();
		std::string& getRecvBuffer();
		std::string& getSendBuffer();
		bool getIsCgiPending() const;
		void resetCgiPending();
		const CgiRequest getCgiRequest() const;
		CgiRequest buildCgiRequest(temp _parser);
		~Client();
};

#endif  