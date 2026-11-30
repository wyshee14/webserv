#ifndef CLIENT_HPP
# define CLIENT_HPP

# include <iostream>
# include "temp.hpp"
# include <ctime>

enum state {
	READING,
	IDLE,
	WRITING,
	CLOSED
};

class Client {
    private:
		size_t _accumBytes;
		state _announce;
		int _requestCount;
        std::string _recvBuffer; //to store read TCP bytes
        std::string _sendBuffer; //to store program response
		temp _parser;
        //client_body_timeout - a time set between two successive read operation (60s)
        //client_header_timeout - a time set for the entire header read duration (60s)
        //send_timeout - a time set between two successive write operation (60s)
        //keepalive_timeout - a time set for idle period in between requests (75s)
        //keepalive_request - a maximum amount requests in one client connection (100)
    public:
        Client();
		void processBytes();
		void resetBytes();
		void setState(state annc);
		const int& getRequestCount();
		const size_t& getAccumBytes();
		void setAccumBytes(size_t bytes);
		const state& getState();
		std::string& getRecvBuffer();
		std::string& getSendBuffer();
        ~Client();
};

#endif  