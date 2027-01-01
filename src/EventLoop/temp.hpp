#ifndef TEMP_HPP
# define TEMP_HPP

# include <iostream>
# include <cstdlib>
# include <ctime>

# define KEEPALIVE_REQUEST 100 //DEFINE REQUEST COUNT LIMIT

enum parserstate {
	READING_HEADER,
	READING_BODY,
	CGI,
	RESPONSE,
	ERROR
};

class temp {
	private:
		parserstate _state;
		std::string _header;
		std::string _body;
		size_t _content_length;
	public:
		temp();
		void setParserState(parserstate state);
		parserstate getParserState();
		parserstate engine(std::string& write_buffer, const int& requestCount, bool& connectionClose);
		parserstate parsing(std::string& recv_buffer, u_int16_t& port, std::string &Ip);
		~temp();

};


#endif