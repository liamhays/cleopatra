#pragma once

#include "minmea/minmea.h"

// MINMEA_MAX_SENTENCE_LENGTH is 80 by default, which is fine
#define MAX_GPS_CHARS (MINMEA_MAX_SENTENCE_LENGTH)

#define FP 4000000
#define GPS_BAUDRATE 9600
#define GPS_BRGVAL ((FP/GPS_BAUDRATE)/16)-1

extern uint8_t global_gps_uart_buffer_a[MAX_GPS_CHARS];
extern uint8_t global_gps_uart_buffer_b[MAX_GPS_CHARS];
//char global_gps_current_write_buffer = 'a';
extern char global_gps_current_read_buffer;
void init_gps_uart();
