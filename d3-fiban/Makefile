all: cdmgr.out

CFLAGS = -std=c++23

main.obj: main.cpp
	clang++ $(CFLAGS) -c main.cpp -o main.obj
cli.obj: cli.cpp
	clang++ $(CFLAGS) -c cli.cpp -o cli.obj
drink.obj: drink.cpp
	clang++ $(CFLAGS) -c drink.cpp -o drink.obj
fridge.obj: fridge.cpp
	clang++ $(CFLAGS) -c fridge.cpp -o fridge.obj
manager.obj: manager.cpp
	clang++ $(CFLAGS) -c manager.cpp -o manager.obj

cdmgr.out: main.obj cli.obj drink.obj fridge.obj manager.obj
	clang++ main.obj cli.obj drink.obj fridge.obj manager.obj -o cdmgr.out 


make clean:
	rm *.obj
	rm cdmgr.out
