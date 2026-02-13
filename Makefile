cpp = c++
cppflags = -Wall -Wextra -Werror -std=c++98
NAME = webserv
SRC = main.cpp configParser.cpp fileMgmnt.cpp stringTools.cpp config.cpp
OBJ = $(SRC:.cpp=.o)
all: $(NAME)

$(NAME): $(OBJ)
	$(cpp) $(cppflags) $(OBJ) -o $@

%.o: %.cpp
	$(cpp) $(cppflags) -c $< -o $@ 
clean:
	rm -f $(OBJ)

fclean: clean
	rm -f $(NAME)

re: fclean all