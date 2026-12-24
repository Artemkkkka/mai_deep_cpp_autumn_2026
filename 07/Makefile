CC=g++
FLAGS=-std=c++20 -Wall -Werror -Wextra

all: test_avl.exe

test_avl.exe: test_avl.o
	$(CC) $(FLAGS) -o test_avl.exe test_avl.o -lgtest -lgtest_main

test_avl.o: test_avl.cpp avl.hpp iterator.hpp allocator.hpp
	$(CC) $(FLAGS) -c test_avl.cpp

test: test_avl.exe
	./test_avl.exe

clean:
	rm -rf *.o test_avl.exe
