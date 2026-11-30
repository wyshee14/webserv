#include "Client.hpp"

Client::Client() : _accumBytes(0), _announce(IDLE), _requestCount(0) {
	std::cout << "Client object created" << std::endl;
}

void Client::processBytes() {
	if (_parser.getParserState() == RESPONSE)
		_parser.setParserState(READING_HEADER);
	parserstate statement = _parser.parsing(_recvBuffer, _requestCount);
	std::cout << statement << std::endl;
	if (statement == RESPONSE)
	{
		std::cout << "----------i am inside process bytes and it is in response state-----------" << std::endl;
		_announce = WRITING;
		_parser.engine(_sendBuffer, _requestCount);
	}

}

void Client::resetBytes() {
	this->_accumBytes = 0;
	this->_sendBuffer.clear();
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
