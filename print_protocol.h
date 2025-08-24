#ifndef __PRINT_PROTOCOL_H__
#define __PRINT_PROTOCOL_H__

// Protocol for receiving print data over UART
// Format: <STX><CMD><LEN_H><LEN_L><DATA...><CHECKSUM><ETX>

#define PRINT_STX 0x02  // Start of transmission
#define PRINT_ETX 0x03  // End of transmission

// Commands
#define PRINT_CMD_START      0x50  // Start receiving print data
#define PRINT_CMD_DATA       0x51  // Data chunk
#define PRINT_CMD_END        0x52  // End of data, start printing
#define PRINT_CMD_CANCEL     0x53  // Cancel current job
#define PRINT_CMD_STATUS     0x54  // Request status
#define PRINT_CMD_TEST       0x55  // Print test pattern

// Response codes
#define PRINT_RSP_ACK        0x06  // Acknowledge
#define PRINT_RSP_NAK        0x15  // Negative acknowledge
#define PRINT_RSP_BUSY       0x17  // Printer busy
#define PRINT_RSP_ERROR      0x18  // Error occurred
#define PRINT_RSP_COMPLETE   0x19  // Print complete

// Print buffer management
#define PRINT_BUFFER_SIZE    4096  // 4KB buffer for receiving data
#define PRINT_MAX_CHUNK      256   // Maximum chunk size for UART

typedef struct {
    unsigned char __xdata buffer[PRINT_BUFFER_SIZE];
    unsigned short writePos;
    unsigned short readPos;
    unsigned short totalSize;
    unsigned char active;
    unsigned char checksum;
} PrintBuffer;

// Function prototypes
void initPrintProtocol(void);
void processPrintCommand(unsigned char cmd, unsigned char *data, unsigned short len);
unsigned char calculateChecksum(unsigned char *data, unsigned short len);
void sendPrintResponse(unsigned char response, unsigned short param);

#endif