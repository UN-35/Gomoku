NAME := Gomoku

CXX := c++
SFML_CFLAGS := $(shell pkg-config --cflags sfml-graphics sfml-window sfml-system 2>/dev/null)
SFML_LIBS := $(shell pkg-config --libs sfml-graphics sfml-window sfml-system 2>/dev/null)
SFML_LIBS := $(if $(SFML_LIBS),$(SFML_LIBS),-lsfml-graphics -lsfml-window -lsfml-system)

CXXFLAGS := -Wall -Wextra -Werror -std=c++17 -Iincludes $(SFML_CFLAGS)
LDFLAGS := $(SFML_LIBS)

SRC_DIR := src
OBJ_DIR := obj

SRCS := $(SRC_DIR)/Board.cpp \
	$(SRC_DIR)/AI.cpp \
	$(SRC_DIR)/Game.cpp \
	$(SRC_DIR)/Rules.cpp \
	$(SRC_DIR)/UI.cpp \
	$(SRC_DIR)/main.cpp

OBJS := $(SRCS:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)
TEST_NAME := rules_tests
TEST_OBJS := $(OBJ_DIR)/tests/rules_tests.o $(OBJ_DIR)/Board.o $(OBJ_DIR)/Rules.o

.PHONY: all clean fclean re test

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME) $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	mkdir -p $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR)/tests/%.o: tests/%.cpp
	mkdir -p $(OBJ_DIR)/tests
	$(CXX) $(CXXFLAGS) -c $< -o $@

test: $(TEST_OBJS)
	$(CXX) $(CXXFLAGS) $(TEST_OBJS) -o $(TEST_NAME)
	./$(TEST_NAME)

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME) $(TEST_NAME)

re: fclean all
