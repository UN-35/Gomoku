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
	$(SRC_DIR)/Evaluator.cpp \
	$(SRC_DIR)/Game.cpp \
	$(SRC_DIR)/Rules.cpp \
	$(SRC_DIR)/UI.cpp \
	$(SRC_DIR)/Zobrist.cpp \
	$(SRC_DIR)/main.cpp

OBJS := $(SRCS:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)
TEST_NAME := rules_tests
TEST_OBJS := $(OBJ_DIR)/tests/rules_tests.o $(OBJ_DIR)/Board.o $(OBJ_DIR)/AI.o $(OBJ_DIR)/Evaluator.o $(OBJ_DIR)/Rules.o $(OBJ_DIR)/Zobrist.o
BENCH_NAME := ai_bench
BENCH_OBJS := $(OBJ_DIR)/tests/ai_bench.o $(OBJ_DIR)/Board.o $(OBJ_DIR)/AI.o $(OBJ_DIR)/Evaluator.o $(OBJ_DIR)/Rules.o $(OBJ_DIR)/Zobrist.o

.PHONY: all clean fclean re test bench ai-report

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

bench: $(BENCH_OBJS)
	$(CXX) $(CXXFLAGS) $(BENCH_OBJS) -o $(BENCH_NAME)
	./$(BENCH_NAME)

ai-report: $(BENCH_OBJS)
	@$(CXX) $(CXXFLAGS) $(BENCH_OBJS) -o $(BENCH_NAME)
	@printf "Gomoku AI Defense Report\n"
	@printf "========================\n\n"
	@printf "Architecture:\n"
	@printf "  - Human vs Human and Human vs AI use the same Board, Rules, Game, UI, and AI modules.\n"
	@printf "  - Board stores cells only; Rules owns legality/captures/wins; Game owns flow; AI owns search.\n\n"
	@printf "Search algorithm:\n"
	@printf "  - Iterative deepening Negamax with alpha-beta pruning.\n"
	@printf "  - Transposition table, move-analysis cache, tactical maps, incremental Zobrist hash, and apply/undo simulation.\n"
	@printf "  - Default maxDepth is 8 with a 450 ms total move budget.\n\n"
	@printf "Default runtime settings:\n"
	@printf "  - AI time limit: 450 ms.\n"
	@printf "  - Max search depth: 8.\n"
	@printf "  - Root candidate limit: 20; inner candidate limit: 10, narrowed adaptively during search.\n"
	@printf "  - AI validation: off by default.\n"
	@printf "  - AI console debug: off by default.\n"
	@printf "  - UI debug overlay: off by default, toggle with D.\n\n"
	@printf "Candidate generation:\n"
	@printf "  - Tactical map cells first: wins, blocks, captures, capture wins, open fours, and pending-line answers.\n"
	@printf "  - Then legal proximity candidates around occupied cells, with adaptive limits by game phase and depth.\n\n"
	@printf "Heuristic summary:\n"
	@printf "  - Line-based incremental evaluation scores five, open/closed fours, open/broken threes, twos, captures, and tactical pressure.\n\n"
	@printf "Time control:\n"
	@printf "  - One shared steady_clock deadline covers candidate generation, ordering, iterative deepening, negamax, and quiescence.\n"
	@printf "  - If timeout occurs, the AI returns the best move from the last fully completed depth or a legal fallback.\n\n"
	@printf "Depth explanation:\n"
	@printf "  - Full-width depth 10 is expensive because even limited Gomoku positions branch over many legal tactical/proximity moves.\n"
	@printf "  - The AI reports completed iterative depth separately from max effective depth.\n"
	@printf "  - Tactical extensions and quiescence can follow forcing lines beyond the completed full-width depth, capped for safety.\n\n"
	@printf "Current benchmark:\n"
	@./$(BENCH_NAME)

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME) $(TEST_NAME) $(BENCH_NAME)

re: fclean all
