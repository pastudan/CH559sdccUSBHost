# USB Printer Support Improvements

## Overview
This document describes the improvements made to the CH559 USB Host firmware to efficiently handle large data transfers to USB printers, such as shipping labels.

## Key Improvements

### 1. Chunked Data Transfer
- Data is now sent in manageable chunks (64 bytes by default)
- Prevents buffer overflows and memory issues
- Allows streaming of data much larger than available RAM

### 2. Proper USB Protocol Handling
- Implements data toggle bit management for USB protocol compliance
- Proper endpoint detection for printer devices
- Support for printer-specific USB class (0x07)

### 3. Error Handling and Retry Logic
- Automatic retry on NAK responses (up to 3 times)
- Timeout handling for unresponsive devices
- Detailed error reporting via protocol messages

### 4. Flow Control
- Progress reporting every 256 bytes
- Ability to cancel print jobs in progress
- Status queries to check printer readiness

### 5. Print Protocol
A robust binary protocol for receiving print data over UART:

```
Format: <STX><CMD><LEN_H><LEN_L><DATA...><CHECKSUM><ETX>

Commands:
- 0x50: Start print job (specify total size)
- 0x51: Send data chunk
- 0x52: End job and start printing
- 0x53: Cancel current job
- 0x54: Query status
- 0x55: Print test pattern
```

## Usage Examples

### Simple Mode (for testing)
Send two-byte commands over UART:
- `kp` - Print small test label
- `kt` - Print 256-byte test pattern
- `kP` - Enter print protocol mode

### Print Protocol Mode
1. Send `0x02` (STX) to enter protocol mode
2. Use protocol commands to send data:
   ```
   // Start 1KB print job
   0x02 0x50 0x00 0x02 0x04 0x00 <checksum> 0x03
   
   // Send data chunks
   0x02 0x51 0x00 0x40 <64 bytes of data> <checksum> 0x03
   
   // Complete and print
   0x02 0x52 0x00 0x01 <final_checksum> <checksum> 0x03
   ```

### API Functions

```c
// Print small data from code memory
unsigned char printLabel();

// Print large data from RAM
unsigned char printLargeData(unsigned char __xdata *data, unsigned short len);

// Stream data from code memory
unsigned char streamDataToPrinter(unsigned char __code *data, unsigned short totalLen);
```

## Protocol Messages

The firmware sends status messages in format: `0xFE <len> <type> <device> <endpoint> <data>`

New message types:
- `0xF0`: Print job started (includes total size)
- `0xF1`: Progress update (bytes sent)
- `0xFA`: Print completed successfully
- `0xFB`: Print failed (includes error code and position)
- `0xFC`: No printer connected
- `0xFD`: Printer device detected

## Memory Efficiency

- Uses only 64-byte chunks for USB transfers
- 4KB buffer for print protocol (configurable)
- Minimal RAM usage during streaming
- Direct streaming from code memory supported

## Error Codes

- `0x0001`: Buffer too small
- `0x0002`: No active print job
- `0x0003`: Buffer overflow
- `0x0004`: Checksum error
- `0x0005`: USB transfer failed
- `0x0006`: Test print failed
- `0x0007`: Command data too large
- `0x0008`: Protocol checksum error
- `0x0009`: Protocol format error

## Building

The project includes the new files:
- `print_protocol.c` - Print protocol implementation
- `print_protocol.h` - Protocol definitions

Run `compile.bat` to build with all improvements included.

## Future Enhancements

1. Bidirectional communication (read printer status)
2. Multiple printer support
3. Compression support for even larger documents
4. Direct file transfer from SD card
5. Print queue management