CPPFLAGS = -I ../../install/include -D __STDC_CONSTANT_MACROS

all: segment

segment: main.o Scdet.o LocalHistCmp.o
	g++ $$(pkg-config --with-path=../../install/lib/pkgconfig --libs libavformat libavcodec libavfilter libavutil libswscale) -o segment main.o Scdet.o LocalHistCmp.o

main.o: main.cpp Analyzer.hpp Scdet.hpp LocalHistCmp.hpp
	g++ $(CPPFLAGS) -std=c++17 -c main.cpp

Scdet.o: Scdet.cpp Analyzer.hpp Scdet.hpp
	g++ $(CPPFLAGS) -c Scdet.cpp

LocalHistCmp.o: LocalHistCmp.cpp Analyzer.hpp LocalHistCmp.hpp
	g++ $(CPPFLAGS) -c LocalHistCmp.cpp

clean:
	rm segment main.o Scdet.o LocalHistCmp.o
