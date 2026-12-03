TARGET = simp_network
CPP=g++
CPPFLAGS = -g -std=c++17 $(shell pkg-config --cflags gtk+-3.0)
LIBS   = $(shell pkg-config --libs gtk+-3.0)
LIBS  += -lm -larmadillo -lmatplot -lpng -lz -ljpeg -ltiff -L/usr/local/lib/Matplot++ -lnodesoup -pthread

OBJS   = $(patsubst %.cpp,%.o,$(wildcard *.cpp))

.PHONY: clean

$(TARGET): $(OBJS)
	$(CPP) -g $(LDFLAGS) -o $@ $^ $(LIBS)

%.o: %.cpp
	$(CPP) $(CPPFLAGS) -o $@ -c $^

clean:
	$(RM) $(TARGET) $(OBJS)

