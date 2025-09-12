// LLM GENERATED CODE BEGINS
#include "sham.h"

#define WINDOW_SIZE SENDER_WINDOW_PACKETS

FILE* log_file = NULL;

struct window_packet {
    struct sham_packet packet;
    struct timeval sent_time;
    int len;
};

void init_logger(const char* role) {
    if (getenv("RUDP_LOG")) {
        char filename[20];
        snprintf(filename, sizeof(filename), "%s_log.txt", role);
        log_file = fopen(filename, "w");
        if (!log_file) { perror("fopen log file"); }
    }
}

void log_event(const char* format, ...) {
    if (!log_file) return;
    char time_buffer[30];
    struct timeval tv;
    gettimeofday(&tv, NULL);
    time_t curtime = tv.tv_sec;
    strftime(time_buffer, 30, "%Y-%m-%d %H:%M:%S", localtime(&curtime));
    fprintf(log_file, "[%s.%06ld] [LOG] ", time_buffer, tv.tv_usec);
    va_list args;
    va_start(args, format);
    vfprintf(log_file, format, args);
    va_end(args);
    fprintf(log_file, "\n");
    fflush(log_file);
}

void die(const char *s) {
    perror(s);
    exit(1);
}

void run_file_transfer_mode(int sockfd, const struct sockaddr *server_addr, socklen_t addr_len, const char* input_file, const char* output_filename) {
    struct sham_packet fname_packet = {0};
    fname_packet.header.seq_num = 0;
    strncpy(fname_packet.data, output_filename, sizeof(fname_packet.data) - 1);
    sendto(sockfd, &fname_packet, HEADER_SIZE + strlen(output_filename) + 1, 0, server_addr, addr_len);
    recvfrom(sockfd, &fname_packet, sizeof(fname_packet), 0, NULL, NULL);

    FILE* infile = fopen(input_file, "rb");
    if (!infile) die("fopen input file");

    struct window_packet window[WINDOW_SIZE];
    memset(window, 0, sizeof(window));

    uint32_t base = 101;
    uint32_t next_seq_num = 101;
    uint16_t receiver_window = 65535;
    int file_read_complete = 0;

    fd_set read_fds;
    struct timeval timeout;

    while (!file_read_complete || base < next_seq_num) {
        while (next_seq_num < base + (WINDOW_SIZE * DATA_CHUNK_SIZE) && 
               (next_seq_num - base) < receiver_window && !file_read_complete) {
            
            char buffer[DATA_CHUNK_SIZE];
            int bytes_read = fread(buffer, 1, DATA_CHUNK_SIZE, infile);
            if (bytes_read <= 0) {
                file_read_complete = 1;
                break;
            }

            int current_window_idx = (next_seq_num / DATA_CHUNK_SIZE) % WINDOW_SIZE;
            struct window_packet* wp = &window[current_window_idx];
            wp->packet.header.seq_num = next_seq_num;
            wp->packet.header.flags = 0;
            memcpy(wp->packet.data, buffer, bytes_read);
            wp->len = bytes_read;
            
            sendto(sockfd, &wp->packet, HEADER_SIZE + wp->len, 0, server_addr, addr_len);
            gettimeofday(&wp->sent_time, NULL);
            log_event("SND DATA SEQ=%u LEN=%d", wp->packet.header.seq_num, wp->len);
            
            next_seq_num += bytes_read;
        }

        FD_ZERO(&read_fds);
        FD_SET(sockfd, &read_fds);
        timeout.tv_sec = 0;
        timeout.tv_usec = 10000;

        int activity = select(sockfd + 1, &read_fds, NULL, NULL, &timeout);
        if (activity > 0) {
            struct sham_packet ack_packet;
            recvfrom(sockfd, &ack_packet, sizeof(ack_packet), 0, NULL, NULL);

            if (ack_packet.header.flags & ACK_FLAG) {
                log_event("RCV ACK=%u", ack_packet.header.ack_num);
                if (ack_packet.header.window_size != receiver_window) {
                     log_event("FLOW WIN UPDATE=%u", ack_packet.header.window_size);
                     receiver_window = ack_packet.header.window_size;
                }
                base = (ack_packet.header.ack_num > base) ? ack_packet.header.ack_num : base;
            }
        }
        
        struct timeval now;
        gettimeofday(&now, NULL);
        for (uint32_t seq_marker = base; seq_marker < next_seq_num; ) {
             int idx = (seq_marker / DATA_CHUNK_SIZE) % WINDOW_SIZE;
             if (window[idx].packet.header.seq_num >= base && window[idx].len > 0) {
                 long elapsed_us = (now.tv_sec - window[idx].sent_time.tv_sec) * 1000000 + (now.tv_usec - window[idx].sent_time.tv_usec);
                 if (elapsed_us > RTO_US) {
                     log_event("TIMEOUT SEQ=%u", window[idx].packet.header.seq_num);
                     sendto(sockfd, &window[idx].packet, HEADER_SIZE + window[idx].len, 0, server_addr, addr_len);
                     gettimeofday(&window[idx].sent_time, NULL);
                     log_event("RETX DATA SEQ=%u LEN=%d", window[idx].packet.header.seq_num, window[idx].len);
                 }
                 seq_marker = window[idx].packet.header.seq_num + window[idx].len;
             } else {
                 seq_marker += DATA_CHUNK_SIZE;
             }
        }
    }

    struct sham_packet fin_packet;
    fin_packet.header.seq_num = next_seq_num;
    fin_packet.header.flags = FIN_FLAG;
    sendto(sockfd, &fin_packet, HEADER_SIZE, 0, server_addr, addr_len);
    log_event("SND FIN SEQ=%u", fin_packet.header.seq_num);
    
    recvfrom(sockfd, &fin_packet, sizeof(fin_packet), 0, NULL, NULL);
    log_event("RCV ACK FOR FIN");
    recvfrom(sockfd, &fin_packet, sizeof(fin_packet), 0, NULL, NULL);
    log_event("RCV FIN SEQ=%u", fin_packet.header.seq_num);
    struct sham_packet final_ack = {.header = {.flags = ACK_FLAG, .ack_num = fin_packet.header.seq_num + 1}};
    sendto(sockfd, &final_ack, HEADER_SIZE, 0, server_addr, addr_len);
    log_event("SND ACK=%u", final_ack.header.ack_num);

    fclose(infile);
}

void run_chat_mode(int sockfd, const struct sockaddr *server_addr, socklen_t addr_len) {
    fd_set read_fds;
    char buffer[DATA_CHUNK_SIZE + 1];
    int max_sd = sockfd > STDIN_FILENO ? sockfd : STDIN_FILENO;

    printf("\nChat mode started. You are the Client. Type '/quit' to exit.\n> ");
    fflush(stdout);

    while (1) {
        FD_ZERO(&read_fds);
        FD_SET(sockfd, &read_fds);
        FD_SET(STDIN_FILENO, &read_fds);

        int activity = select(max_sd + 1, &read_fds, NULL, NULL, NULL);
        if (activity < 0 && errno != EINTR) {
            die("select error");
        }

        if (FD_ISSET(sockfd, &read_fds)) {
            struct sham_packet packet;
            ssize_t n = recvfrom(sockfd, &packet, sizeof(packet), 0, NULL, NULL);
            if (n <= 0) break;

            if (packet.header.flags & FIN_FLAG) {
                printf("\nServer initiated termination.\n");
                log_event("RCV FIN SEQ=%u", packet.header.seq_num);
                
                struct sham_packet ack_fin = {.header = {.flags = ACK_FLAG, .ack_num = packet.header.seq_num + 1}};
                sendto(sockfd, &ack_fin, HEADER_SIZE, 0, server_addr, addr_len);
                log_event("SND ACK FOR FIN");
                
                struct sham_packet fin_packet = {.header = {.seq_num = 8000, .flags = FIN_FLAG}};
                sendto(sockfd, &fin_packet, HEADER_SIZE, 0, server_addr, addr_len);
                log_event("SND FIN SEQ=%u", fin_packet.header.seq_num);

                recvfrom(sockfd, &packet, sizeof(packet), 0, NULL, NULL);
                log_event("RCV ACK=%u", packet.header.ack_num);
                break;
            } else {
                ssize_t data_len = n - HEADER_SIZE;
                packet.data[data_len] = '\0';
                printf("\rServer: %s\n> ", packet.data);
                fflush(stdout);
            }
        }

        if (FD_ISSET(STDIN_FILENO, &read_fds)) {
            ssize_t n = read(STDIN_FILENO, buffer, DATA_CHUNK_SIZE);
            if (n <= 0) break;
            
            buffer[strcspn(buffer, "\n")] = 0; // Remove trailing newline

            if (strcmp(buffer, "/quit") == 0) {
                printf("\nInitiating termination...\n");
                struct sham_packet fin_packet = {.header = {.seq_num = 7000, .flags = FIN_FLAG}};
                sendto(sockfd, &fin_packet, HEADER_SIZE, 0, server_addr, addr_len);
                log_event("SND FIN SEQ=%u", fin_packet.header.seq_num);
                break; 
            }
            
            struct sham_packet packet = {0};
            strncpy(packet.data, buffer, sizeof(packet.data));
            sendto(sockfd, &packet, HEADER_SIZE + strlen(buffer), 0, server_addr, addr_len);
            printf("> ");
            fflush(stdout);
        }
    }
}

int main(int argc, char *argv[]) {
    const char *input_file = NULL;
    const char *output_filename = NULL;
    int is_chat_mode = 0;

    if (argc > 3 && strcmp(argv[3], "--chat") == 0) {
        is_chat_mode = 1;
    } else if (argc > 4) {
        input_file = argv[3];
        output_filename = argv[4];
    } else {
        fprintf(stderr, "Usage:\n  File Transfer: %s <server_ip> <server_port> <input_file> <output_file>\n", argv[0]);
        fprintf(stderr, "  Chat:          %s <server_ip> <server_port> --chat\n", argv[0]);
        exit(1);
    }

    const char* server_ip = argv[1];
    int port = atoi(argv[2]);
    
    init_logger("client");

    int sockfd;
    struct sockaddr_in server_addr;
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) die("socket creation failed");
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    if(inet_pton(AF_INET, server_ip, &server_addr.sin_addr)<=0) die("Invalid address");
    
    struct sham_packet syn_packet = {.header = {.seq_num = 100, .flags = SYN_FLAG}};
    sendto(sockfd, &syn_packet, HEADER_SIZE, 0, (const struct sockaddr*)&server_addr, sizeof(server_addr));
    log_event("SND SYN SEQ=%u", syn_packet.header.seq_num);

    struct sham_packet response_packet;
    socklen_t len = sizeof(server_addr);
    recvfrom(sockfd, &response_packet, sizeof(response_packet), 0, (struct sockaddr*)&server_addr, &len);
    if ((response_packet.header.flags & (SYN_FLAG | ACK_FLAG)) && response_packet.header.ack_num == syn_packet.header.seq_num + 1) {
        log_event("RCV SYN-ACK SEQ=%u ACK=%u", response_packet.header.seq_num, response_packet.header.ack_num);
        struct sham_packet ack_packet = {.header = {.ack_num = response_packet.header.seq_num + 1, .flags = ACK_FLAG}};
        sendto(sockfd, &ack_packet, HEADER_SIZE, 0, (const struct sockaddr*)&server_addr, sizeof(server_addr));
        log_event("SND ACK=%u", ack_packet.header.ack_num);
        printf("Connection established.\n");
    } else {
        die("Handshake failed");
    }
    
    if (is_chat_mode) {
        run_chat_mode(sockfd, (const struct sockaddr*)&server_addr, sizeof(server_addr));
    } else {
        run_file_transfer_mode(sockfd, (const struct sockaddr*)&server_addr, sizeof(server_addr), input_file, output_filename);
    }
    
    printf("Connection closed.\n");
    close(sockfd);
    if(log_file) fclose(log_file);

    return 0;
}

//### LLM GENERATED CODE ENDS