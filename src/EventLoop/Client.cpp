#include "Client.hpp"

Client::Client() : _port(0), _closeConnection(false), _accumBytes(0), _announce(IDLE), 
	_requestCount(0), _lastActivity(std::time(NULL)), _isCgiPending(false) {
	std::cout << "Client object created" << std::endl;
}

void Client::processBytes() {
	if (_parser.getParserState() == RESPONSE)
		_parser.setParserState(READING_HEADER);
		
	parserstate statement = _parser.parsing(_recvBuffer, _port, _Ip);
	// std::cout << statement << std::endl;
	if (statement == READING_BODY)
	{
		std::time_t now = std::time(NULL);
		updateActivity(now);
	}
	else if (statement == CGI && !_isCgiPending)
	{
		_cgiReq = buildCgiRequest(_parser);	// TODO: To be added when get http parser
		_isCgiPending = true;
		_parser.setParserState(RESPONSE);
	}
	if (statement == RESPONSE)
	{
		// std::cout << "----------i am inside process bytes and it is in response state-----------" << std::endl;
		_requestCount += 1;
		_announce = WRITING;
		_parser.engine(_sendBuffer, _requestCount, _closeConnection);
	}

}

int Client::setIpPort(int session, std::map<int, int> &clientToListen)
{
	int listensock = clientToListen[session];
	sockaddr_in info;
	socklen_t length = sizeof(info);
	if (getsockname(listensock, reinterpret_cast<sockaddr *>(&info), &length) == -1)
		return (-1);
	unsigned char *bytes = (unsigned char *)&(info.sin_addr.s_addr);
	std::stringstream ss;

	ss << (int)bytes[0] << "." << (int)bytes[1] << "." 
   		<< (int)bytes[2] << "." << (int)bytes[3];

	this->_Ip = ss.str();
	this->_port = ntohs(info.sin_port);
	// std::cout << "*setIpPort*" << "\nIP: " << this->_Ip << "\n" << "Port: " << this->_port << std::endl;
	return (0);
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

void Client::setCloseConnection() {
	this->_closeConnection = true;
}

const bool& Client::shouldCloseConnection() const {
	return (_closeConnection);
}

void Client::resetBytes() {
	this->_accumBytes = 0;
	if (!this->_sendBuffer.empty())
		this->_sendBuffer.clear();
}

std::time_t Client::getLastActivity() {
	return (_lastActivity);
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

bool Client::getIsCgiPending() const
{
	return _isCgiPending;
}

void Client::resetCgiPending()
{
	_isCgiPending = false;
}

const CgiRequest Client::getCgiRequest() const
{
	return _cgiReq;
}

CgiRequest Client::buildCgiRequest(temp _parser)
{
	CgiRequest rq;
	(void)_parser;
	// wait for http part function
	//_cgiReq.method = _parser.getMethod();
	return rq;
}

Client::~Client() {
	std::cout << "Client object destroyed" << std::endl;
}
