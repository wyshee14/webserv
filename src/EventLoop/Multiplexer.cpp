#include "Multiplexer.hpp"
#include <errno.h>
#include <vector>
# include "../CGI/CgiHandler.hpp"

Multiplexer::Multiplexer(const std::vector<ListenSocket>& ltsocks)  : epollfd(-1) {
	// std::vector<ListenSocket>::const_iterator it;
	// for (it = ltsocks.begin(); it != ltsocks.end(); it++)
	// {
	// 	std::cout << it->Getlsfd() << std::endl;
	// }
	
	for (size_t i = 0; i < ltsocks.size(); i++)
	{
		listSocks[ltsocks[i].Getlsfd()];
	}
	// std::map<int, std::vector<int> >::const_iterator iter;
	// for (iter = listSocks.begin(); iter != listSocks.end(); iter++)
	// {
	// 	std::cout << iter->first << std::endl;
	// }
	std::cout << "Multiplexer object created" << std::endl; 
}

void Multiplexer::epollCreation() {
	this->epollfd = epoll_create(MAX_VALUE);
	if (epollfd == -1)
		throw EventException(epollfd, EventException::EPOLLCREATIONEXCEPTION);

	std::cout << "Epoll creation successful\n";
}

void Multiplexer::addlsToEpoll() {
	std::map<int, std::vector<int> >::iterator it;
	for (it = listSocks.begin(); it != listSocks.end(); it++)
	{
		const int &listensocket = it->first;
		ev.data.fd = listensocket;
		ev.events = EPOLLIN;
		if (epoll_ctl(epollfd, EPOLL_CTL_ADD, listensocket, &ev) == -1)
				throw EventException(errno, EventException::LISTENSOCKETEPOLLCTLADDEXCEPTION);
		std::cout << "Listen socket added to epoll succeed\n";
	}
}

int set_nonblocking(int& sock_fd) {
	int flag;

	flag = fcntl(sock_fd, F_GETFL, 0);
	if (flag == -1)
	{
		std::cerr << "fcntl get failed" << std::endl;
		return (-1);
	}
	flag |= O_NONBLOCK;

	if (fcntl(sock_fd, F_SETFL, flag) == -1)
	{
		std::cerr << "fcntl set failed" << std::endl;
		return (-1);
	}
	return (0);
}

void printMapClientfdsObjects(std::map<int, std::vector<int> >& list, std::map<int, int >& reverselist, std::map<int, Client>& Clientlist)
{
	std::cout << "----------{ListenSocket FD and Client FD Map}----------" << std::endl;
	std::map<int, std::vector<int> >::const_iterator it;
	for (it = list.begin(); it != list.end();  it++)
	{
		std::cout << "key: " << it->first << " value: ";
		for (size_t i = 0; i < it->second.size(); i++)
		{
			std::cout << it->second.at(i) <<  " ";
		}
		std::cout << "\n";
		std::cout << "size: " << it->second.size() << std::endl;
	}
	std::cout << "--------------------{End of Print}---------------------\n" << std::endl;

	std::cout << "----------{Client FD and ListenSocket FD Map}----------" << std::endl;
	std::map<int, int >::const_iterator iter;
	if (reverselist.empty())
		std::cout << "Client Object map container is empty" << std::endl;
	for (iter = reverselist.begin(); iter != reverselist.end(); iter++)
	{
		std::cout << "key(client): " << iter->first << " --> value(listen): " << iter->second << std::endl;
	}
	std::cout << "--------------------{End of Print}---------------------\n" << std::endl;

	std::cout << "----------{Client FD and Client Object Map}----------" << std::endl;
	std::map<int, Client>::iterator itr;
	if (Clientlist.empty())
		std::cout << "Client Object map container is empty" << std::endl;
	for (itr = Clientlist.begin(); itr != Clientlist.end(); itr++)
	{
		std::cout << "key(clientfd): " << itr->first << " --> value(clientobj requestCount): " << itr->second.getRequestCount() << std::endl;
	}
	std::cout << "-------------------{End of Print}--------------------\n" << std::endl;
}

void removeClientfd(int session, std::map<int, std::vector<int> >& list, std::map<int, int >& reverselist, std::map<int, Client>& Clientlist)
{
	int listen = reverselist[session];
	std::vector<int>& clients =  list[listen];
	clients.erase(remove(clients.begin(), clients.end(), session), clients.end());
	reverselist.erase(session);
	Clientlist.erase(session);
}


void Multiplexer::timeoutHandler() {
	std::map<int, Client>::iterator iter;
	std::time_t now = std::time(NULL);
	iter = clientFdToObject.begin();
	while (iter != clientFdToObject.end())
	{
		// std::cout << "(" << iter->first << ")Timer: " << now - iter->second.getLastActivity() << "--> " << "Client state: " << iter->second.getState();
		// if (iter->second.getState() == READING)
		// 	std::cout << " Parserstate: " << iter->second.getTemp().getParserState() << std::endl;
		// else
		// 	std::cout << std::endl;
		TimeoutAction action = iter->second.checkTimeout(now);
		if (action == TIMEOUT_408_REPONSE)
		{
			if (!iter->second.getRecvBuffer().empty())
				iter->second.getRecvBuffer().clear();
			if (!iter->second.getSendBuffer().empty())
				iter->second.getSendBuffer().clear();
			iter->second.getSendBuffer().append(
            	"HTTP/1.1 408 Request Timeout\r\n"
            	"Content-Length: 0\r\n"
            	"Connection: close\r\n\r\n"
        	);
			iter->second.setCloseConnection();
			iter->second.setState(WRITING);
			iter->second.updateActivity(now);
			epoll_event ev;
			ev.events = EPOLLOUT;
			ev.data.fd = iter->first;
			epoll_ctl(epollfd, EPOLL_CTL_MOD, iter->first, &ev);
			iter++;
		}
		else if (action == TIMEOUT_SILENT_CLOSE)
		{
			if (!iter->second.getRecvBuffer().empty())
				iter->second.getRecvBuffer().clear();
			iter->second.resetBytes();
			int fd = iter->first;
			iter++;
			epoll_ctl(epollfd, EPOLL_CTL_DEL, fd, NULL);
			removeClientfd(fd, listSocks, clientToListen, clientFdToObject);
			close(fd);
		}
		else
			iter++;
	}
}

void Multiplexer::eventLoop() {
	epollCreation();
	addlsToEpoll();
	while (1)
	{
		// printMapClientfdsObjects(listSocks, clientToListen, clientFdToObject);
		int nfds = epoll_wait(epollfd, events, 10, 1000);
		if (nfds == -1)
		{
			throw EventException(nfds, EventException::EPOLLWAITEXCEPTION);
		}
		for (int n = 0; n < nfds; n++)
		{
			int ready_fd = events[n].data.fd;
			std::map<int, std::vector<int> >::iterator it = listSocks.find(ready_fd);
			if (it != listSocks.end())
			{
				sockaddr_in clientsock;
				socklen_t length =  sizeof(clientsock);
				int connec = accept(ready_fd, reinterpret_cast<sockaddr *>(&clientsock), &length);
				if (connec == -1)
				{
					std::cerr << "accept function error: " << errno << std::endl;
					continue;
				}
				ev.data.fd = connec;
				ev.events = EPOLLIN;
				if (set_nonblocking(connec) == -1)
				{
					close(connec);
					continue;
				}
				this->clientToListen[connec] = ready_fd;
				this->clientFdToObject[connec] = Client();
				Client &ClientObj = this->clientFdToObject[connec];
				if (ClientObj.setIpPort(connec, this->clientToListen) == -1)
				{
					this->clientToListen.erase(connec);
					this->clientFdToObject.erase(connec);
					close(connec);
					continue;
				}
				if (epoll_ctl(epollfd, EPOLL_CTL_ADD, connec, &ev) == -1)
				{
					this->clientToListen.erase(connec);
					this->clientFdToObject.erase(connec);
					close(connec);
					continue;
				}
				else
				{
					it->second.push_back(connec);
					this->clientToListen[connec] = ready_fd;
					std::cout << "client socket successfully added to epoll\n";
					printMapClientfdsObjects(this->listSocks, this->clientToListen, this->clientFdToObject);
				}
			}
			else
			{
				if ((events[n].events & EPOLLIN) != 0)
				{
					std::cout << "---{processing read operation}---" << std::endl;
					int session = events[n].data.fd;
					char buffer[BUFFERSIZE];
					Client& ClientObj = this->clientFdToObject[session];
					ssize_t bytes_read = read(session, &buffer, BUFFERSIZE);
					if (bytes_read > 0)
					{
						ClientObj.getRecvBuffer().append(buffer, bytes_read);
						
						if (ClientObj.getState() == IDLE)
						{
							std::time_t now = std::time(NULL);
							ClientObj.updateActivity(now);
							ClientObj.setState(READING);
						}
						ClientObj.processBytes();
						if (ClientObj.getIsCgiPending())
						{
							ClientObj.resetCgiPending();
							startCgi(session, ClientObj);
						}
						else if (ClientObj.getState() == WRITING)
						{
							epoll_event ev;
							ev.data.fd = session;
							ev.events = EPOLLIN | EPOLLOUT;
							epoll_ctl(epollfd, EPOLL_CTL_MOD, session, &ev);
						}
					}
					else if (bytes_read == 0)
					{
						if (!ClientObj.getRecvBuffer().empty())
							ClientObj.getRecvBuffer().clear();
						ClientObj.resetBytes();
						epoll_ctl(epollfd, EPOLL_CTL_DEL, session, NULL);
						removeClientfd(session, this->listSocks, this->clientToListen, this->clientFdToObject);
						close(session);
						printMapClientfdsObjects(this->listSocks, this->clientToListen, this->clientFdToObject);
						continue;
					}
					else
					{
						std::cerr << "File descriptor " << session << " failed to read: " << strerror(errno) << std::endl;
						if (!ClientObj.getRecvBuffer().empty())
								ClientObj.getRecvBuffer().clear();
						ClientObj.resetBytes();
						epoll_ctl(epollfd, EPOLL_CTL_DEL, session, NULL);
						removeClientfd(session, this->listSocks, this->clientToListen, this->clientFdToObject);
						close(session);
						continue;
					}
				}
				if ((events[n].events & EPOLLOUT) != 0) 
				{
					std::cout << "---[processing write operation]---" << std::endl;
					int session = events[n].data.fd;
					Client &ClientObj = clientFdToObject[session];
					std::string& send_buffer = ClientObj.getSendBuffer();
					ssize_t bytes_sent = send(session, send_buffer.c_str() + ClientObj.getAccumBytes(), send_buffer.size() - ClientObj.getAccumBytes(), 0);
					ClientObj.setAccumBytes(bytes_sent);
					if (bytes_sent < 0)
					{
						if (!ClientObj.getRecvBuffer().empty())
							ClientObj.getRecvBuffer().clear();
						ClientObj.resetBytes();
					    epoll_ctl(epollfd, EPOLL_CTL_DEL, session, NULL);
					    removeClientfd(session, this->listSocks, this->clientToListen, clientFdToObject);
					    close(session);
					    continue;
					}
					std::time_t now = std::time(NULL);
					ClientObj.updateActivity(now);
					if (ClientObj.getAccumBytes() < send_buffer.size())
						continue;
					else if (ClientObj.getAccumBytes() == send_buffer.size())
					{
						ClientObj.setState(IDLE);
						if (ClientObj.shouldCloseConnection() == true)
						{
							if (!ClientObj.getRecvBuffer().empty())
								ClientObj.getRecvBuffer().clear();
							ClientObj.resetBytes();
							epoll_ctl(epollfd, EPOLL_CTL_DEL, session, NULL);
							removeClientfd(session, listSocks, clientToListen, clientFdToObject);
							close(session);
							continue;
						}
						ClientObj.resetBytes();
						if (!ClientObj.getRecvBuffer().empty())
						{
							ClientObj.setState(READING);
							std::time_t now = std::time(NULL);
							ClientObj.updateActivity(now);
							ClientObj.processBytes();
						}
						if (ClientObj.getState() != WRITING)
						{
							epoll_event ev;
							ev.events = EPOLLIN;
							ev.data.fd = session;
							epoll_ctl(epollfd, EPOLL_CTL_MOD, session, &ev);
						}
					}
				}
			}
		}
		timeoutHandler();
	}
}

Multiplexer::~Multiplexer() {
	std::cout << "Multiplexer object destroyed" << std::endl;
}

void Multiplexer::startCgi(int clientfd, Client &client)
{
	const CgiRequest &req = client.getCgiRequest();
	// TODO: add fork process here
	client.setState(CGI_RUNNING);
	client.updateActivity(std::time(NULL));
}