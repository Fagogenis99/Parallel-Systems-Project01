#Makefile for Parallel Systems Project 1
#builds 1.1, 1.2 , 1.3, 1.4, 1.5 as ex1, ex2 ,ex3, ex4, ex5

CC =gcc
CFLAGS = -O2 -Wall -Wextra -pthread
LDFLAGS = -pthread

#executables
EXE1 = ex1
EXE2 = ex2
#EXE3 = ex3
#EXE4 = ex4
#EXE5 = ex5

#target
all: $(EXE1) $(EXE2) #$(EXE3) $(EXE4) $(EXE5)

#1.1
$(EXE1): ex1.c
	$(CC) $(CFLAGS) -o $(EXE1) ex1.c $(LDFLAGS)

#1.2
$(EXE2): ex2.c
	$(CC) $(CFLAGS) -o $(EXE2) ex2.c $(LDFLAGS)

#1.3
#$(EXE3): ex3.c
#	$(CC) $(CFLAGS) -o $(EXE3) ex3.c $(LDFLAGS)

#1.4
#$(EXE4): ex4.c
#	$(CC) $(CFLAGS) -o $(EXE4) ex4.c $(LDFLAGS)

#1.5
#$(EXE5): ex1.c
#	$(CC) $(CFLAGS) -o $(EXE5) ex5.c $(LDFLAGS)

#cleanup
clean:
	rm -f $(EXE1) $(EXE2) 
# add commnetd out fago $(EXE3) $(EXE4) $(EXE5)

.PHONY: all cleaned
