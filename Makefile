NAME     =  webserv

CC       = c++

# CFLAGS   = -Wall -Wextra -Werror -std=c++98

SRC      = main.cpp  fileMgmnt.cpp configParser/config.cpp stringTools.cpp configParser/configParser.cpp setup/setup_servers.cpp  connection/multiplexing.cpp \
			request/parse_request.cpp response/http_response.cpp response/cgi.cpp\



OBJDIR   = obj

OBJS     = $(SRC:%.cpp=$(OBJDIR)/%.o)

all: $(NAME)

$(NAME):  $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@ 

$(OBJDIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJDIR) 

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re