CPUC      = g++
CFLAGS    = -O3 -march=native --std=c++17 -Wall
DEFS      =
INCLUDES  =
LIBDIR   = -L/usr/lib
LIBS     = 
LINK     =  $(LIBDIR) $(LIBS)
COMPILER  = $(CPUC) $(DEFS) $(INCLUDES) $(CFLAGS)

all: trees teste

trees: trees.cpp
	$(COMPILER) $(LINK) -o trees trees.cpp

teste: teste.cpp
	$(COMPILER) $(LINK) -o teste teste.cpp

debug: CFLAGS = -O1 -g --std=c++17 -Wall -fsanitize=address
debug: clean all

clean:
	rm -f trees teste
