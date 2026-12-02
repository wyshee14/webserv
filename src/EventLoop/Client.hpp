#ifndef CLIENT_HPP
# define CLIENT_HPP

# include <iostream>
# include "temp.hpp"
# include <ctime>

# define KEEPALIVE_TIMEOUT 75
# define CLIENT_HEADER_TIMEOUT 60
# define CLIENT_BODY_TIMEOUT 60
# define SEND_TIMEOUT 60

enum state {
	READING,
	IDLE,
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
		size_t _accumBytes;
		state _announce;
		int _requestCount;
        std::string _recvBuffer; //to store read TCP bytes
        std::string _sendBuffer; //to store program response
		temp _parser;
		std::time_t _lastActivity;

    public:
        Client();
		void processBytes();

		void updateActivity(std::time_t now);
		TimeoutAction checkTimeout(std::time_t now);

		void resetBytes();
		void setState(state annc);
		temp& getTemp();
		const int& getRequestCount();
		const size_t& getAccumBytes();
		void setAccumBytes(size_t bytes);
		const state& getState();
		std::string& getRecvBuffer();
		std::string& getSendBuffer();
        ~Client();
};

#endif  