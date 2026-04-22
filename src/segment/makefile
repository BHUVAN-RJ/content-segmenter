CPPFLAGS = -I ../../install/include

all: segment

segment: main.o Scdet.o
	g++ $$(pkg-config --with-path=../../install/lib/pkgconfig --libs libavformat libavcodec libavfilter libavutil) -o segment main.o Scdet.o

main.o: main.cpp Analyzer.hpp Scdet.hpp
	g++ $(CPPFLAGS) -std=c++17 -c main.cpp

Scdet.o: Scdet.cpp Analyzer.hpp Scdet.hpp
	g++ $(CPPFLAGS) -D __STDC_CONSTANT_MACROS -c Scdet.cpp

clean:
	rm segment main.o Scdet.o
