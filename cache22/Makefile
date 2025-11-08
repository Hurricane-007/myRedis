
flags = -O2 -Wall -std=c2x


all:clean tree cache22

tree.o: tree.c
	cc ${falgs} -c $^

tree: tree.o
	cc ${flags} $^ -o $@ ${ldflags}

cache22: cache22.o
	cc ${flags} $^ -o $@ ${ldflags} 

cache22.o: cache22.c
	cc ${flags} -c $^

clean:
	rm -f cache22 cache22.o tree.o