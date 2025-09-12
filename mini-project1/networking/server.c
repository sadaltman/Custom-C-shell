// ### LLM GENERATED CODE BEGINS
#include "sham.h"

#define MAX_BUFFERED_PACKETS 100

FILE* log_file = NULL;

struct buffered_packet {
    int is_used;
    struct sham_packet packet;
    int data_len;
};

void init_logger(const char* role) {
    if (getenv("RUDP_LOG")) {
        char filename[20];
        snprintf(filename, sizeof(filename), "%s_log.txt", role);
        log_file = fopen(filename, "w");
        if (!log_file) {
            perror("fopen log file");
        }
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

int should_drop(float loss_rate) {
    return ((float)rand() / RAND_MAX) < loss_rate;
}

void calculate_md5(const char* filename) {
    unsigned char c[MD5_DIGEST_LENGTH];
    FILE *inFile = fopen(filename, "rb");
    if (inFile == NULL) {
        printf("Error: Cannot open %s for reading.\n", filename);
        return;
    }

    EVP_MD_CTX *mdctx = EVP_MD_CTX_new();
    const EVP_MD *md = EVP_md5();
    unsigned char data[1024];
    int bytes;
    unsigned int md_len;

    EVP_DigestInit_ex(mdctx, md, NULL);
    while ((bytes = fread(data, 1, 1024, inFile)) != 0) {
        EVP_DigestUpdate(mdctx, data, bytes);
    }
    EVP_DigestFinal_ex(mdctx, c, &md_len);
    EVP_MD_CTX_free(mdctx);

    printf("MD5: ");
    for (unsigned int i = 0; i < md_len; i++) {
        printf("%02x", c[i]);
    }
    printf("\n");
    fclose(inFile);
}

void run_file_transfer_mode(int sockfd, struct sockaddr_in* client_addr, socklen_t* addr_len, float loss_rate) {
    struct sham_packet packet;
    
    char output_filename[256] = {0};
    ssize_t len = recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)client_addr, addr_len);
    if (len > (ssize_t)HEADER_SIZE) {
        strncpy(output_filename, packet.data, sizeof(output_filename) - 1);
        printf("Receiving file and saving as: %s\n", output_filename);
    } else {
        strcpy(output_filename, "received_file_default");
    }
    struct sham_packet ack_packet_fname = {.header = {.flags = ACK_FLAG, .ack_num = packet.header.seq_num + 1}};
    sendto(sockfd, &ack_packet_fname, HEADER_SIZE, 0, (struct sockaddr*)client_addr, *addr_len);

    FILE* outfile = fopen(output_filename, "wb");
    if (!outfile) die("fopen output file");

    uint32_t expected_seq_num = 101; 
    
    struct buffered_packet buffer[MAX_BUFFERED_PACKETS] = {0};
    uint16_t receiver_window = RECEIVER_BUFFER_BYTES;

    while (1) {
        ssize_t recv_len = recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)client_addr, addr_len);
        
        if (recv_len < (ssize_t)HEADER_SIZE) continue;

        if (packet.header.flags == 0 && should_drop(loss_rate)) {
             log_event("DROP DATA SEQ=%u", packet.header.seq_num);
             continue;
        }

        if (packet.header.flags & FIN_FLAG) {
            log_event("RCV FIN SEQ=%u", packet.header.seq_num);
            struct sham_packet ack_fin = {.header = {.flags = ACK_FLAG, .ack_num = packet.header.seq_num + 1}};
            sendto(sockfd, &ack_fin, HEADER_SIZE, 0, (struct sockaddr*)client_addr, *addr_len);
            log_event("SND ACK FOR FIN");
            struct sham_packet fin_packet = {.header = {.seq_num = 8500, .flags = FIN_FLAG}};
            sendto(sockfd, &fin_packet, HEADER_SIZE, 0, (struct sockaddr*)client_addr, *addr_len);
            log_event("SND FIN SEQ=%u", fin_packet.header.seq_num);
            recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)client_addr, addr_len);
            log_event("RCV ACK=%u", packet.header.ack_num);
            break; 
        }

        ssize_t data_len = recv_len - HEADER_SIZE;
        log_event("RCV DATA SEQ=%u LEN=%zd", packet.header.seq_num, data_len);

        if (packet.header.seq_num == expected_seq_num) {
            fwrite(packet.data, 1, data_len, outfile);
            expected_seq_num += data_len;
            int processed_from_buffer = 1;
            while(processed_from_buffer){
                processed_from_buffer = 0;
                for(int i = 0; i < MAX_BUFFERED_PACKETS; ++i){
                    if(buffer[i].is_used && buffer[i].packet.header.seq_num == expected_seq_num){
                        fwrite(buffer[i].packet.data, 1, buffer[i].data_len, outfile);
                        expected_seq_num += buffer[i].data_len;
                        buffer[i].is_used = 0;
                        processed_from_buffer = 1;
                    }
                }
            }
        } else if (packet.header.seq_num > expected_seq_num) {
            for(int i = 0; i < MAX_BUFFERED_PACKETS; ++i){
                if(!buffer[i].is_used){
                    buffer[i].is_used = 1;
                    memcpy(&buffer[i].packet, &packet, recv_len);
                    buffer[i].data_len = data_len;
                    break;
                }
            }
        }
        
        struct sham_packet ack_packet = {.header = {.flags = ACK_FLAG, .ack_num = expected_seq_num, .window_size = receiver_window}};
        sendto(sockfd, &ack_packet, HEADER_SIZE, 0, (struct sockaddr*)client_addr, *addr_len);
        log_event("SND ACK=%u WIN=%u", ack_packet.header.ack_num, ack_packet.header.window_size);
    }
    fclose(outfile);
    calculate_md5(output_filename);
}

int run_chat_mode(int sockfd, struct sockaddr_in* client_addr, socklen_t* addr_len) {
    fd_set read_fds;
    char buffer[DATA_CHUNK_SIZE + 1];
    int max_sd = sockfd > STDIN_FILENO ? sockfd : STDIN_FILENO;

    printf("\nChat mode started. You are the Server. Type '/quit' to exit.\n> ");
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
            ssize_t n = recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)client_addr, addr_len);
            if (n <= 0) break;

            if (packet.header.flags & FIN_FLAG) {
                printf("\nClient initiated termination.\n");
                log_event("RCV FIN SEQ=%u", packet.header.seq_num);
                
                struct sham_packet ack_fin = {.header = {.flags = ACK_FLAG, .ack_num = packet.header.seq_num + 1}};
                sendto(sockfd, &ack_fin, HEADER_SIZE, 0, (struct sockaddr*)client_addr, *addr_len);
                log_event("SND ACK FOR FIN");
                
                struct sham_packet fin_packet = {.header = {.seq_num = 9500, .flags = FIN_FLAG}};
                sendto(sockfd, &fin_packet, HEADER_SIZE, 0, (struct sockaddr*)client_addr, *addr_len);
                log_event("SND FIN SEQ=%u", fin_packet.header.seq_num);

                // Use select with timeout for the final ACK
                fd_set last_ack_fds;
                FD_ZERO(&last_ack_fds);
                FD_SET(sockfd, &last_ack_fds);
                struct timeval timeout;
                timeout.tv_sec = 0;
                timeout.tv_usec = 500000; // 500ms timeout

                int last_activity = select(sockfd + 1, &last_ack_fds, NULL, NULL, &timeout);
                if (last_activity > 0) {
                    recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)client_addr, addr_len);
                    log_event("RCV ACK=%u", packet.header.ack_num);
                } else {
                    log_event("Did not receive final ACK from client, continuing.");
                }

                return 0; // Client quit, server should continue
            } else {
                ssize_t data_len = n - HEADER_SIZE;
                packet.data[data_len] = '\0';
                printf("\rClient: %s\n> ", packet.data);
                fflush(stdout);
            }
        }

        if (FD_ISSET(STDIN_FILENO, &read_fds)) {
            ssize_t n = read(STDIN_FILENO, buffer, DATA_CHUNK_SIZE);
            if (n <= 0) break;
            
            buffer[strcspn(buffer, "\n")] = 0; // Remove trailing newline

            if (strcmp(buffer, "/quit") == 0) {
                printf("\nInitiating termination...\n");
                struct sham_packet fin_packet = {.header = {.seq_num = 9000, .flags = FIN_FLAG}};
                sendto(sockfd, &fin_packet, HEADER_SIZE, 0, (struct sockaddr*)client_addr, *addr_len);
                log_event("SND FIN SEQ=%u", fin_packet.header.seq_num);

                recvfrom(sockfd, &fin_packet, sizeof(fin_packet), 0, NULL, NULL);
                log_event("RCV ACK FOR FIN");
                recvfrom(sockfd, &fin_packet, sizeof(fin_packet), 0, NULL, NULL);
                log_event("RCV FIN SEQ=%u", fin_packet.header.seq_num);
                struct sham_packet final_ack = {.header = {.flags = ACK_FLAG, .ack_num = fin_packet.header.seq_num + 1}};
                sendto(sockfd, &final_ack, HEADER_SIZE, 0, (struct sockaddr*)client_addr, *addr_len);
                log_event("SND ACK=%u", final_ack.header.ack_num);
                return 1; // Server quit, server should terminate
            }
            
            struct sham_packet packet = {0};
            strncpy(packet.data, buffer, sizeof(packet.data));
            sendto(sockfd, &packet, HEADER_SIZE + strlen(buffer), 0, (struct sockaddr*)client_addr, *addr_len);
            printf("> ");
            fflush(stdout);
        }
    }
    return 0; // Default to continue
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <port> [--chat] [loss_rate]\n", argv[0]);
        exit(1);
    }
    int port = atoi(argv[1]);
    int is_chat_mode = 0;
    float loss_rate = 0.0;

    if (argc > 2) {
        if (strcmp(argv[2], "--chat") == 0) { is_chat_mode = 1; if (argc > 3) loss_rate = atof(argv[3]); } 
        else { loss_rate = atof(argv[2]); }
    }

    init_logger("server");
    srand(time(NULL));

    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_len = sizeof(client_addr);
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) die("socket creation failed");
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);
    if (bind(sockfd, (const struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) die("bind failed");
    
    while(1) {
        printf("Server listening on port %d\n", port);

        struct sham_packet packet;
        recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)&client_addr, &addr_len);

        if (packet.header.flags & SYN_FLAG) {
            log_event("RCV SYN SEQ=%u", packet.header.seq_num);
            struct sham_packet syn_ack = {.header = {.seq_num = 5000, .ack_num = packet.header.seq_num + 1, .flags = SYN_FLAG | ACK_FLAG}};
            sendto(sockfd, &syn_ack, HEADER_SIZE, 0, (const struct sockaddr*)&client_addr, addr_len);
            log_event("SND SYN-ACK SEQ=%u ACK=%u", syn_ack.header.seq_num, syn_ack.header.ack_num);
            recvfrom(sockfd, &packet, sizeof(packet), 0, (struct sockaddr*)&client_addr, &addr_len);
            if (packet.header.flags & ACK_FLAG) {
                log_event("RCV ACK FOR SYN");
                printf("Connection established.\n");
            }
        } else {
            fprintf(stderr, "Handshake failed: Did not receive SYN\n"); 
            continue;
        }

        if (is_chat_mode) {
            if (run_chat_mode(sockfd, &client_addr, &addr_len) == 1) {
                break; 
            }
        } else {
            run_file_transfer_mode(sockfd, &client_addr, &addr_len, loss_rate);
        }

        printf("Connection closed.\n");
    }

    close(sockfd);
    if(log_file) fclose(log_file);

    return 0;
}

//LLM GENERATED CODE ENDS