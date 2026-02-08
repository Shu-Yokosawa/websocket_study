CXX=g++
CFLAGS=-Wall -std=c++17
BOOST_PREFIX=$(shell brew --prefix boost)
BOOST_FLAGS=-I$(BOOST_PREFIX)/include

TARGET1=server
SRCS1=server.cpp metrics_mac.cpp
TARGET2=client
SRCS2=client.cpp


$(TARGET1): $(SRCS1)
	$(CXX) $(SRCS1) $(CFLAGS) $(BOOST_FLAGS) -o bin/$@


$(TARGET2): $(SRCS2)
	$(CXX) $< $(CFLAGS) $(BOOST_FLAGS) -o bin/$@


%.o: %.cpp
	$(CXX) $(CFLAGS) -c -o $@ $<


clean:
	rm -rf bin/*   *.o
