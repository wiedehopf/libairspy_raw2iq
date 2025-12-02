CFLAGS = -std=c11 -W -Wall -Werror -fno-common -O2

all: raw2iq

%.o: %.c *.h
	$(CC) $(CFLAGS) -c $< -o $@

raw2iq: raw2iq.c iqconverter_int16.o iqconverter_float.o
	$(CC) -o $@ $^ $(LDFLAGS) $(LIBS) $(LIBS_SDR) $(OPTIMIZE)

clean:
	rm -f *.o raw2iq
