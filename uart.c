
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "CH559.h"
#include "util.h"
#include "uart.h"
#include "USBHost.h"
#include "print_protocol.h"

uint8_t __xdata uartRxBuff[64];
uint8_t __xdata rxPos = 0;
uint8_t __xdata printProtocolMode = 0;

void processUart() {
    while (RI) {
        RI = 0;
        unsigned char rxByte = SBUF;
        
        // Check for protocol mode switch command
        if (!printProtocolMode && rxPos == 0 && rxByte == PRINT_STX) {
            printProtocolMode = 1;
            initPrintProtocol();
            processPrintProtocol(rxByte);
            return;
        }
        
        // Handle print protocol mode
        if (printProtocolMode) {
            processPrintProtocol(rxByte);
            // Exit protocol mode on special sequence (ESC + 'X')
            if (rxByte == 'X' && rxPos == 1 && uartRxBuff[0] == 0x1B) {
                printProtocolMode = 0;
                rxPos = 0;
                printf("Exited print protocol mode\n");
            }
            return;
        }
        
        // Original simple command mode
        uartRxBuff[rxPos] = rxByte;
        if (uartRxBuff[rxPos] == '\n' || rxPos >= 64) {
            for (uint8_t i = 0; i < rxPos; i++) {
                printf("0x%02X ", uartRxBuff[i]);
            }
            printf("\n");
            if (uartRxBuff[0] == 'k') {
                // if(uartRxBuff[1]==0x61)LED=0;
                // if(uartRxBuff[1]==0x73)LED=1;
                if (uartRxBuff[1] == 'b') runBootloader();
            }
            if (uartRxBuff[1] == 'p') printLabel();
            // Example: send larger test data - command 't'
            if (uartRxBuff[1] == 't') {
                // Create a test pattern for a larger print job
                __xdata unsigned char testData[256];
                unsigned short i;
                for (i = 0; i < 256; i++) {
                    testData[i] = (unsigned char)(i & 0xFF);
                }
                printLargeData(testData, 256);
            }
            // Enter print protocol mode - command 'P'
            if (uartRxBuff[1] == 'P') {
                printProtocolMode = 1;
                initPrintProtocol();
                printf("Entered print protocol mode\n");
            }
            rxPos = 0;
        } else {
            rxPos++;
        }
    }
}

void sendProtocolMSG(unsigned char msgtype, unsigned short length, unsigned char type, unsigned char device, unsigned char endpoint, unsigned char __xdata *msgbuffer) {
    unsigned short i;
    putchar(0xFE);
    putchar(length);
    putchar((unsigned char)(length >> 8));
    putchar(msgtype);
    putchar(type);
    putchar(device);
    putchar(endpoint);
    putchar(0);
    putchar(0);
    putchar(0);
    putchar(0);
    for (i = 0; i < length; i++) {
        putchar(msgbuffer[i]);
    }
    putchar('\n');
}

void sendHidPollMSG(unsigned char msgtype, unsigned short length, unsigned char type, unsigned char device, unsigned char endpoint, unsigned char __xdata *msgbuffer, unsigned char idVendorL, unsigned char idVendorH, unsigned char idProductL, unsigned char idProductH) {
    unsigned short i;
    putchar(0xFE);
    putchar(length);
    putchar((unsigned char)(length >> 8));
    putchar(msgtype);
    putchar(type);
    putchar(device);
    putchar(endpoint);
    putchar(idVendorL);
    putchar(idVendorH);
    putchar(idProductL);
    putchar(idProductH);
    for (i = 0; i < length; i++) {
        putchar(msgbuffer[i]);
    }
    putchar('\n');
}