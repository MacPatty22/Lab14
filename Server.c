/**********************************************
*  Filename: Server.c
*  Description: TCP banking server for Lab 14
*  Author: Mac Patterson
*  Date: 12/2/2026
***********************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#define MAX 256
#define SERVER_PORT 8080
#define MAX_ACCOUNTS 100
#define START_BALANCE 100000LL
#define ACCOUNTS_FILE "accounts.txt"
#define LOG_FILE "transactions.log"

typedef struct
{
    int number;
    long long cents;
} Account;

Account accounts[MAX_ACCOUNTS];
int numAccounts = 0;

int server_init(void);
void load_accounts(void);
void save_accounts(void);
Account *get_account(int number);
void log_transaction(int number, const char *msg);
int handle_request(char *req, char *resp);

int main(void)
{
    int mysock, csock, n, done = 0;
    struct sockaddr_in client_addr;
    socklen_t len;
    char req[MAX], resp[MAX];

    load_accounts();
    mysock = server_init();
    printf("Server listening on port %d\n", SERVER_PORT);

    while (!done)
    {
        len = sizeof(client_addr);
        csock = accept(mysock, (struct sockaddr *)&client_addr, &len);
        if (csock < 0)
        {
            perror("accept");
            continue;
        }
        printf("Accepted connection from %s:%d\n",
               inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

        while (1)
        {
            n = recv(csock, req, MAX - 1, 0);
            if (n <= 0)
            {
                printf("Client disconnected\n");
                break;
            }
            req[n] = '\0';
            printf("Received: %s\n", req);

            done = handle_request(req, resp);
            send(csock, resp, strlen(resp) + 1, 0);
            printf("Sent: %s\n", resp);

            if (done)
            {
                break;
            }
        }
        close(csock);
    }

    close(mysock);
    printf("Server shutting down\n");
    return 0;
}

int server_init(void)
{
    int sock, opt = 1;
    struct sockaddr_in server_addr;

    sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock < 0)
    {
        perror("socket");
        exit(1);
    }
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(SERVER_PORT);

    if (bind(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("bind");
        exit(1);
    }
    if (listen(sock, 5) < 0)
    {
        perror("listen");
        exit(1);
    }
    return sock;
}

void load_accounts(void)
{
    FILE *fp = fopen(ACCOUNTS_FILE, "r");
    if (fp == NULL)
    {
        return;
    }
    while (numAccounts < MAX_ACCOUNTS &&
           fscanf(fp, "%d %lld", &accounts[numAccounts].number,
                  &accounts[numAccounts].cents) == 2)
    {
        numAccounts++;
    }
    fclose(fp);
}

void save_accounts(void)
{
    FILE *fp = fopen(ACCOUNTS_FILE, "w");
    if (fp == NULL)
    {
        perror("save accounts");
        return;
    }
    for (int i = 0; i < numAccounts; i++)
    {
        fprintf(fp, "%d %lld\n", accounts[i].number, accounts[i].cents);
    }
    fclose(fp);
}

Account *get_account(int number)
{
    for (int i = 0; i < numAccounts; i++)
    {
        if (accounts[i].number == number)
        {
            return &accounts[i];
        }
    }
    if (numAccounts >= MAX_ACCOUNTS)
    {
        return NULL;
    }
    accounts[numAccounts].number = number;
    accounts[numAccounts].cents = START_BALANCE;
    numAccounts++;
    save_accounts();
    return &accounts[numAccounts - 1];
}

void log_transaction(int number, const char *msg)
{
    FILE *fp = fopen(LOG_FILE, "a");
    char stamp[64];
    time_t now = time(NULL);

    if (fp == NULL)
    {
        perror("log");
        return;
    }
    strftime(stamp, sizeof(stamp), "%a %b %d %H:%M:%S %Y", localtime(&now));
    fprintf(fp, "%s\n - Account: %d - %s\n", stamp, number, msg);
    fclose(fp);
}

/* request format: "<account> <command> [amount]"; returns 1 on exit */
int handle_request(char *req, char *resp)
{
    int number;
    char cmd[32] = "";
    double amt = 0.0;
    long long cents;
    Account *acct;

    int fields = sscanf(req, "%d %31s %lf", &number, cmd, &amt);
    if (fields < 2)
    {
        snprintf(resp, MAX, "Invalid request.");
        return 0;
    }

    if (strcmp(cmd, "exit") == 0)
    {
        snprintf(resp, MAX, "Goodbye.");
        return 1;
    }

    acct = get_account(number);
    if (acct == NULL)
    {
        snprintf(resp, MAX, "Server full, cannot open account.");
        return 0;
    }

    if (strcmp(cmd, "balance") == 0)
    {
        snprintf(resp, MAX, "Current balance: $%.2f", acct->cents / 100.0);
        return 0;
    }

    if ((strcmp(cmd, "withdraw") != 0 && strcmp(cmd, "deposit") != 0))
    {
        snprintf(resp, MAX, "Unknown command '%s'.", cmd);
        return 0;
    }
    if (fields < 3 || amt <= 0)
    {
        snprintf(resp, MAX, "Invalid amount.");
        return 0;
    }

    cents = (long long)(amt * 100.0 + 0.5);

    if (strcmp(cmd, "withdraw") == 0)
    {
        if (cents > acct->cents)
        {
            snprintf(resp, MAX,
                     "Withdrawal of $%.2f denied. Insufficient funds. Balance: $%.2f",
                     cents / 100.0, acct->cents / 100.0);
        }
        else
        {
            acct->cents -= cents;
            snprintf(resp, MAX,
                     "Withdrawal of $%.2f successful. New balance: $%.2f",
                     cents / 100.0, acct->cents / 100.0);
        }
    }
    else
    {
        acct->cents += cents;
        snprintf(resp, MAX,
                 "Deposit of $%.2f successful. New balance: $%.2f",
                 cents / 100.0, acct->cents / 100.0);
    }

    save_accounts();
    log_transaction(number, resp);
    return 0;
}