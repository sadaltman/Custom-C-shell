//LLM GENERATED CODE BEGINS
#ifndef SHAM_H
#define SHAM_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/time.h>
#include <time.h>
#include <fcntl.h>
#include <errno.h>
#include <openssl/md5.h>
#include <openssl/evp.h> 

// --- Constants ---
#define DATA_CHUNK_SIZE 1024
#define HEADER_SIZE sizeof(struct sham_header)
#define PACKET_SIZE (HEADER_SIZE + DATA_CHUNK_SIZE)
#define RTO_US 500000 // Retransmission Timeout in microseconds (500ms)
#define SENDER_WINDOW_PACKETS 10 // Sender's fixed sliding window size
#define RECEIVER_BUFFER_BYTES (SENDER_WINDOW_PACKETS * DATA_CHUNK_SIZE * 2)

// --- S.H.A.M. Flags ---
#define SYN_FLAG 0x1
#define ACK_FLAG 0x2
#define FIN_FLAG 0x4

// --- S.H.A.M. Header Structure ---
#pragma pack(push, 1)
struct sham_header {
    uint32_t seq_num;
    uint32_t ack_num;
    uint16_t flags;
    uint16_t window_size;
};
#pragma pack(pop)

// --- S.H.A.M. Packet Structure ---
struct sham_packet {
    struct sham_header header;
    char data[DATA_CHUNK_SIZE];
};

// --- Global Logger (defined in client.c and server.c) ---
extern FILE* log_file;

// --- Function Prototypes ---
void init_logger(const char* role);
void log_event(const char* format, ...);
void die(const char *s);
int should_drop(float loss_rate);
void calculate_md5(const char* filename); // <-- CORRECTED

#endif // SHAM_H
//LLM GENERATED CODE ENDS