/*
Copyright (C) 2025, Matthias Wirth <matthias.wirth@gmail.com>

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to use,
copy, modify, merge, and distribute the Software exclusively as part of the 
Airspy ecosystem, which includes Airspy-branded hardware, official tools, and
associated software directly approved or maintained by the original authors.

Any redistribution, publication, sublicensing, or commercial use outside the
Airspy ecosystem is strictly prohibited without prior written consent from the 
copyright holders.

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software used within the Airspy ecosystem.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE, PROVIDED SUCH USE REMAINS WITHIN THE AIRSPY ECOSYSTEM.
*/

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "iqconverter_float.h"
#include "iqconverter_int16.h"
#include "filters.h"


#define SAMPLE_RESOLUTION 12
#define SAMPLE_ENCAPSULATION 16

#define SAMPLE_SHIFT (SAMPLE_ENCAPSULATION - SAMPLE_RESOLUTION)

#define UNUSED(V) ((void) V)

static void convert_samples_int16(uint16_t *src, int16_t *dest, int count)
{
	int i;
	for (i = 0; i < count; i += 4)
	{
		dest[i + 0] = (src[i + 0] - 2048) << SAMPLE_SHIFT;
		dest[i + 1] = (src[i + 1] - 2048) << SAMPLE_SHIFT;
		dest[i + 2] = (src[i + 2] - 2048) << SAMPLE_SHIFT;
		dest[i + 3] = (src[i + 3] - 2048) << SAMPLE_SHIFT;
	}
}

int main(int argc, char **argv) {

    UNUSED(argc);
    UNUSED(argv);

    int in_fd = STDIN_FILENO;
    int out_fd = STDOUT_FILENO;
    iqconverter_int16_t *int_converter = iqconverter_int16_create(HB_KERNEL_INT16, HB_KERNEL_INT16_LEN);

    int buffer_size = 256 * 1024;
    uint16_t *input_buffer = malloc(buffer_size);
    int16_t *output_buffer = malloc(buffer_size);


    int eof = 0;

    while (!eof) {
        int to_read = buffer_size;
        int bytes_read = 0;
        while (to_read > 0) {
            int nread = read(in_fd, ((uint8_t *) input_buffer) + bytes_read, to_read);
            if (nread < 0) {
                fprintf(stderr, "error reading input: %s\n", strerror(errno));
                exit(1);
            }
            if (nread == 0) {
                eof = 1;
                break;
            }
            bytes_read += nread;
            to_read -= nread;
        }
        int sample_count = bytes_read / 2;

        convert_samples_int16(input_buffer, output_buffer, sample_count);
        iqconverter_int16_process(int_converter, output_buffer, sample_count);
        sample_count /= 2;


        int to_write = sample_count * 4;
        int bytes_written = 0;
        while (to_write > 0) {
            int nwritten = write(out_fd, ((uint8_t *) output_buffer) + bytes_written, to_write);
            if (nwritten < 0) {
                fprintf(stderr, "error writing output: %s\n", strerror(errno));
                exit(1);
            }
            to_write -= nwritten;
            bytes_written += nwritten;
        }
    }


    iqconverter_int16_free(int_converter);
}
