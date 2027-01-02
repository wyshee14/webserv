#ifndef MULTIPLEXER_HPP
# define MULTIPLEXER_HPP

# include <iostream>
# include <vector>
# include <map>
#include <algorithm>
# include <sys/epoll.h>
# include <sys/socket.h>
# include <stdlib.h>
# include <unistd.h>
# include <netinet/in.h>
# include <fcntl.h>
# include "ListenSocket.hpp"
# include "EventException.hpp"
# include "Client.hpp"
# include "../CGI/CgiHandler.hpp"

# define MAX_VALUE 10
# define BUFFERSIZE 4096

class Multiplexer {
	private:
		std::map<int, std::vector<int> >	listSocks;
		std::map<int, int>					clientToListen;
		std::map<int, Client>				clientFdToObject;
		int									epollfd;
		epoll_event							ev;
		epoll_event							events[MAX_VALUE];
		std::map<int, CgiHandler*> 			clientfdToCgiHandler;
		std::map<int, int> 					cgifdToClientfd;
	public:
		Multiplexer(const std::vector<ListenSocket>& ltsocks);
		void epollCreation();
		void addlsToEpoll();
		void timeoutHandler();
		void eventLoop();
		~Multiplexer();
		bool startCgi(int clientfd, Client &client);
		void registerCgiToEpoll(int fd, uint32_t event, int clientFd);
		void unregisterCgifromEpoll(int fd);
		void handleCgiEvent(int pipefd);
		void finishCgi(int clientfd, int status);
		void releaseCgi(int clientfd);
		void checkCgiTimeout();
		void removeClientfd(int session, std::map<int, std::vector<int> >& list, std::map<int, int >& reverselist, std::map<int, Client>& Clientlist);
		void afterParse(Client &ClientObj, int session);
};

#endif