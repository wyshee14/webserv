NAME = webserv

CC = c++

CFLAGS = -Wall -Wextra -Werror -g -std=c++98 -DCGI_TIMEOUT=3 #-fsanitize=address

#SRC = src/CGI/cgi_test.cpp src/CGI/CgiHandler.cpp

SRC = src/main.cpp \
	  src/Webserv.cpp \
	  src/ConfigParsing/ConfigFile.cpp \
	  src/ConfigParsing/ConfigException.cpp \
	  src/ConfigParsing/ConfigParser.cpp \
	  src/ConfigParsing/Directive.cpp \
	  src/ConfigParsing/ServerConfig.cpp \
	  src/ConfigParsing/LocationConfig.cpp \
	  src/EventLoop/MasterProcess.cpp src/EventLoop/ListenSocket.cpp \
	  src/EventLoop/Multiplexer.cpp src/EventLoop/EventException.cpp \
	  src/EventLoop/Client.cpp src/EventLoop/temp.cpp \
	  src/CGI/CgiHandler.cpp

OBJ = $(SRC:.cpp=.o)

all: $(NAME)

$(NAME) : $(OBJ)
	$(CC) $(CFLAGS) $^ -o $@

%.o: %.cpp #$(HEADER)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re