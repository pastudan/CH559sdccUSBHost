#include "CH559.h"
#include "util.h"
#include "USBHost.h"
#include "uart.h"
#include "print_protocol.h"

// External function declarations
extern void CH559UART1SendByte(unsigned char byte);
extern void processPrintProtocol(unsigned char byte);

// Global print buffer
__xdata PrintBuffer printBuf = {0};

void initPrintProtocol(void) {
    printBuf.writePos = 0;
    printBuf.readPos = 0;
    printBuf.totalSize = 0;
    printBuf.active = 0;
    printBuf.checksum = 0;
}

unsigned char calculateChecksum(unsigned char *data, unsigned short len) {
    unsigned char checksum = 0;
    unsigned short i;
    for (i = 0; i < len; i++) {
        checksum ^= data[i];
    }
    return checksum;
}

void sendPrintResponse(unsigned char response, unsigned short param) {
    // Send response: <STX><RSP><PARAM_H><PARAM_L><ETX>
    CH559UART1SendByte(PRINT_STX);
    CH559UART1SendByte(response);
    CH559UART1SendByte((unsigned char)(param >> 8));
    CH559UART1SendByte((unsigned char)(param & 0xFF));
    CH559UART1SendByte(PRINT_ETX);
}

void processPrintCommand(unsigned char cmd, unsigned char *data, unsigned short len) {
    unsigned short i;
    unsigned char result;
    
    switch (cmd) {
        case PRINT_CMD_START:
            // Initialize buffer for new print job
            if (len >= 2) {
                printBuf.totalSize = (data[0] << 8) | data[1];
                if (printBuf.totalSize > PRINT_BUFFER_SIZE) {
                    sendPrintResponse(PRINT_RSP_ERROR, 0x0001); // Buffer too small
                    return;
                }
                printBuf.writePos = 0;
                printBuf.readPos = 0;
                printBuf.active = 1;
                printBuf.checksum = 0;
                sendPrintResponse(PRINT_RSP_ACK, printBuf.totalSize);
            } else {
                sendPrintResponse(PRINT_RSP_NAK, 0x0000);
            }
            break;
            
        case PRINT_CMD_DATA:
            // Add data to buffer
            if (!printBuf.active) {
                sendPrintResponse(PRINT_RSP_ERROR, 0x0002); // No active job
                return;
            }
            
            if (printBuf.writePos + len > PRINT_BUFFER_SIZE) {
                sendPrintResponse(PRINT_RSP_ERROR, 0x0003); // Buffer overflow
                return;
            }
            
            // Copy data to buffer
            for (i = 0; i < len; i++) {
                printBuf.buffer[printBuf.writePos++] = data[i];
                printBuf.checksum ^= data[i];
            }
            
            sendPrintResponse(PRINT_RSP_ACK, printBuf.writePos);
            break;
            
        case PRINT_CMD_END:
            // Verify checksum and start printing
            if (!printBuf.active) {
                sendPrintResponse(PRINT_RSP_ERROR, 0x0002); // No active job
                return;
            }
            
            if (len >= 1 && data[0] != printBuf.checksum) {
                sendPrintResponse(PRINT_RSP_ERROR, 0x0004); // Checksum error
                printBuf.active = 0;
                return;
            }
            
            // Start printing
            sendPrintResponse(PRINT_RSP_ACK, 0x0000);
            
            result = printLargeData(printBuf.buffer, printBuf.writePos);
            
            if (result == ERR_SUCCESS) {
                sendPrintResponse(PRINT_RSP_COMPLETE, printBuf.writePos);
            } else {
                sendPrintResponse(PRINT_RSP_ERROR, 0x0005 | (result << 8));
            }
            
            printBuf.active = 0;
            break;
            
        case PRINT_CMD_CANCEL:
            // Cancel current job
            printBuf.active = 0;
            sendPrintResponse(PRINT_RSP_ACK, 0x0000);
            break;
            
        case PRINT_CMD_STATUS:
            // Send current status
            if (printBuf.active) {
                sendPrintResponse(PRINT_RSP_BUSY, printBuf.writePos);
            } else {
                sendPrintResponse(PRINT_RSP_ACK, 0x0000);
            }
            break;
            
        case PRINT_CMD_TEST:
            // Print test pattern
            {
                __code unsigned char testPattern[] = 
                    "=== USB PRINTER TEST ===\n"
                    "CH559 USB Host Controller\n"
                    "Firmware Version 1.0\n"
                    "------------------------\n"
                    "ABCDEFGHIJKLMNOPQRSTUVWXYZ\n"
                    "abcdefghijklmnopqrstuvwxyz\n"
                    "0123456789\n"
                    "!@#$%^&*()_+-=[]{}|;:,.<>?\n"
                    "========================\n\n";
                
                result = printLabel(); // This will use the test pattern
                
                if (result == ERR_SUCCESS) {
                    sendPrintResponse(PRINT_RSP_COMPLETE, sizeof(testPattern) - 1);
                } else {
                    sendPrintResponse(PRINT_RSP_ERROR, 0x0006 | (result << 8));
                }
            }
            break;
            
        default:
            sendPrintResponse(PRINT_RSP_NAK, cmd);
            break;
    }
}

// Enhanced UART handler for print protocol
void processPrintProtocol(unsigned char byte) {
    static enum {
        WAIT_STX,
        WAIT_CMD,
        WAIT_LEN_H,
        WAIT_LEN_L,
        WAIT_DATA,
        WAIT_CHECKSUM,
        WAIT_ETX
    } state = WAIT_STX;
    
    static unsigned char cmd;
    static unsigned short dataLen;
    static unsigned short dataPos;
    static unsigned char cmdBuffer[PRINT_MAX_CHUNK];
    static unsigned char checksum;
    
    switch (state) {
        case WAIT_STX:
            if (byte == PRINT_STX) {
                state = WAIT_CMD;
                checksum = 0;
            }
            break;
            
        case WAIT_CMD:
            cmd = byte;
            checksum ^= byte;
            state = WAIT_LEN_H;
            break;
            
        case WAIT_LEN_H:
            dataLen = byte << 8;
            checksum ^= byte;
            state = WAIT_LEN_L;
            break;
            
        case WAIT_LEN_L:
            dataLen |= byte;
            checksum ^= byte;
            if (dataLen > PRINT_MAX_CHUNK) {
                // Data too large for command buffer
                sendPrintResponse(PRINT_RSP_ERROR, 0x0007);
                state = WAIT_STX;
            } else if (dataLen == 0) {
                state = WAIT_CHECKSUM;
            } else {
                dataPos = 0;
                state = WAIT_DATA;
            }
            break;
            
        case WAIT_DATA:
            cmdBuffer[dataPos++] = byte;
            checksum ^= byte;
            if (dataPos >= dataLen) {
                state = WAIT_CHECKSUM;
            }
            break;
            
        case WAIT_CHECKSUM:
            if (byte == checksum) {
                state = WAIT_ETX;
            } else {
                // Checksum error
                sendPrintResponse(PRINT_RSP_ERROR, 0x0008);
                state = WAIT_STX;
            }
            break;
            
        case WAIT_ETX:
            if (byte == PRINT_ETX) {
                // Process complete command
                processPrintCommand(cmd, cmdBuffer, dataLen);
            } else {
                // Protocol error
                sendPrintResponse(PRINT_RSP_ERROR, 0x0009);
            }
            state = WAIT_STX;
            break;
    }
}