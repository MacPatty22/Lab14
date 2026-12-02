/**********************************************
*  Filename: Client.c
*  Description: TCP banking client for Lab 14
*  Author: Mac Patterson
*  Date: 12/2/2026
***********************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#define MAX 256
#define SERVER_IP "127.0.0.1"
#define SERVER_PORT 8080

int client_init(const char *ip);

int main(int argc, char *argv[])
{
    int sock, n, account;
    char line[MAX / 2], req[MAX], resp[MAX];
    const char *ip = (argc > 1) ? argv[1] : SERVER_IP;

    sock = client_init(ip);

    while (1)
    {
        printf("Enter account number: ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            close(sock);
            return 0;
        }
        if (sscanf(line, "%d", &account) == 1 && account > 0)
        {
            break;
        }
        printf("Account number must be a positive integer.\n");
    }

    while (1)
    {
        printf("Enter command (withdraw <amount>, deposit <amount>, balance, exit): ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            strcpy(line, "exit");
        }
        line[strcspn(line, "\n")] = '\0';
        if (line[0] == '\0')
        {
            continue;
        }

        snprintf(req, MAX, "%d %s", account, line);
        if (send(sock, req, strlen(req) + 1, 0) < 0)
        {
            perror("send");
            break;
        }

        n = recv(sock, resp, MAX - 1, 0);
        if (n <= 0)
        {
            printf("Server closed the connection.\n");
            break;
        }
        resp[n] = '\0';
        printf("Server response: %s\n", resp);

        if (strncmp(line, "exit", 4) == 0)
        {
            break;
        }
    }

    close(sock);
    return 0;
}

int client_init(const char *ip)
{
    int sock;
    struct sockaddr_in server_addr;

    sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock < 0)
    {
        perror("socket");
        exit(1);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    if (inet_pton(AF_INET, ip, &server_addr.sin_addr) != 1)
    {
        fprintf(stderr, "Bad IP address: %s\n", ip);
        exit(1);
    }

    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("connect");
        exit(1);
    }
    printf("Connected to %s:%d\n", ip, SERVER_PORT);
    return sock;
}