#include "Client.hpp"

Client::Client() : _accumBytes(0), _announce(IDLE), _requestCount(0), _lastActivity(std::time(NULL)) {
	std::cout << "Client object created" << std::endl;
}

void Client::processBytes() {
	if (_parser.getParserState() == RESPONSE)
		_parser.setParserState(READING_HEADER);
	if (_parser.getParserState() == READING_BODY)
	{
		std::time_t now = std::time(NULL);
	}
		
	parserstate statement = _parser.parsing(_recvBuffer);
	std::cout << statement << std::endl;
	if (statement == RESPONSE)
	{
		std::cout << "----------i am inside process bytes and it is in response state-----------" << std::endl;
		_requestCount += 1;
		_announce = WRITING;
		_parser.engine(_sendBuffer, _requestCount);
	}

}

void Client::updateActivity(std::time_t now) {
	this->_lastActivity = now;
}

TimeoutAction Client::checkTimeout(std::time_t now) {
	time_t elapsed = now - _lastActivity;

	if (_announce == IDLE)
	{
		if (elapsed > KEEPALIVE_TIMEOUT)
			return (TIMEOUT_SILENT_CLOSE);
	}
	else if (_announce == READING)
	{
		parserstate pstate = _parser.getParserState();
		std::time_t limit = (pstate == READING_HEADER) ? CLIENT_HEADER_TIMEOUT : CLIENT_BODY_TIMEOUT;
		if (elapsed > limit)
			return (TIMEOUT_408_REPONSE);
	}
	else if (_announce == WRITING)
	{
		if (elapsed > SEND_TIMEOUT)
			return (TIMEOUT_SILENT_CLOSE);
	}
	return (NO_TIMEOUT);
}

void Client::resetBytes() {
	this->_accumBytes = 0;
	if (!this->_sendBuffer.empty())
		this->_sendBuffer.clear();
}

temp& Client::getTemp() {
	return (this->_parser);
}

const int& Client::getRequestCount() {
	return (this->_requestCount);
}

void Client::setAccumBytes(size_t bytes) {
	this->_accumBytes += bytes;
}

const size_t& Client::getAccumBytes() {
	return (this->_accumBytes);
}


void Client::setState(state annc) {
	this->_announce = annc;
}

const state& Client::getState() {
	return (_announce);
}

std::string& Client::getRecvBuffer() {
	return (_recvBuffer);
}

std::string& Client::getSendBuffer() {
	return (_sendBuffer);
}

Client::~Client() {
	std::cout << "Client object destroyed" << std::endl;
}
