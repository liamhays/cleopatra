#include "gps.h"

#include <xc.h>

#include "p24FJ64GU205.h"

#include <stdio.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdbool.h>
#include <string.h>

#include "led.h"

// see https://en.wikipedia.org/wiki/NMEA_0183 for info on NMEA format

// the mainloop isn't fast enough to keep up with the GPS data rate
// (even without debug_printf() calls in place), so we double-buffer
// the GPS data
uint8_t global_gps_uart_buffer_a[MAX_GPS_CHARS];
uint8_t global_gps_uart_buffer_b[MAX_GPS_CHARS];
char global_gps_current_write_buffer = 'a';
char global_gps_current_read_buffer = 'a';
uint16_t global_gps_uart_counter = 0;
bool global_gps_nmea_message_complete = false;



// NEO-M6 series defaults to 9600 baud

// configure UART1 to 9600 baud, 8 bits, 1 start bit, on pins
void init_gps_uart() {
    // pins are already unlocked by default
    
    // set UART1 RX pin to RC5
    RPINR18bits.U1RXR = 21;
    
    // configure UART to the standard default: 1 stop bit, no parity,
    // 8-bit bytes, and set it to the GPS's 9600 baud
    U1MODEbits.STSEL = 0; // 1 stop bit
    U1MODEbits.PDSEL = 0; // no parity, 8 bits
    U1MODEbits.ABAUD = 0; // disable autobaud (requires a 0x55 byte which is unlikely)
    U1MODEbits.BRGH = 0; // normal speed is sufficient
    
    U1BRG = GPS_BRGVAL; // set UART1 to 9600 baud
    
    // this UART is only used for listening, so we enable receive
    U1STAbits.URXEN = 1;

    // interrupt every time the UART receive buffer has 1 or more 
    // characters
    U1STAbits.URXISEL = 0;
    
    // and enable UART1 receive interrupts
    IEC0bits.U1RXIE = 1;
    IPC2bits.U1RXIP = 5; // higher
    // and enable the UART
    U1MODEbits.UARTEN = 1;
}


// same as with debug, we put the interrupt handler here.
void __attribute__((__interrupt__,auto_psv)) _U1RXInterrupt() {
    // clear the interrupt
    IFS0bits.U1RXIF = 0;
    led_toggle();
    // on GPS UART interrupt, write the new byte to the GPS UART buffer
    //
    // we're relying on the mainloop to handle the flag clearing
    
    uint8_t b = U1RXREG;

    // if we just got a linefeed (end delimiter), the message is over
    if (b == 0x0a) {

        if (global_gps_current_write_buffer == 'a') {
            // basic ping-pong
            global_gps_current_read_buffer = 'a';
            global_gps_current_write_buffer = 'b';
        } else if (global_gps_current_write_buffer == 'b') {
            global_gps_current_read_buffer = 'b';
            global_gps_current_write_buffer = 'a';
        }
        // this goes afterward so that the buffer configuration is always
        // correct
        global_gps_nmea_message_complete = true;
    } else if (b == '$') {
        // beginning of line delimiter
        if (global_gps_current_write_buffer == 'a') {
            memset(global_gps_uart_buffer_a, 0, sizeof(global_gps_uart_buffer_a));
        } else if (global_gps_current_write_buffer == 'b') {
            memset(global_gps_uart_buffer_b, 0, sizeof(global_gps_uart_buffer_b));
        }
        // start of message marker
        
        global_gps_uart_counter = 0;
        global_gps_nmea_message_complete = false;
    }
    
    if (global_gps_current_write_buffer == 'a') {
        global_gps_uart_buffer_a[global_gps_uart_counter] = b;
    } else if (global_gps_current_write_buffer == 'b') {
        global_gps_uart_buffer_b[global_gps_uart_counter] = b;
    }
    global_gps_uart_counter++;
}
