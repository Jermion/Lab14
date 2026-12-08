/************************************************
 * Filename: Server.c
 * Description: TCP banking application server
 * Original Author: Bob Turney
 * Modified by: Joshua Simon
 * Course: CPE2600
 * Section: 111
 * Lab: Lab 14 - Networking
 ************************************************/

/** AI DISCLAIMER
 * AI was used in assistance to creating this file. It assisted in:
 * Generating example code to be referenced
 * Debugging
 * Brainstorming
 * Code implementation
**/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/ip.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <time.h>

// Maximum size of a message sent or received
#define MAX 256

// Port number used to communicate with the client
#define SERVER_PORT 1234

// Maximum number of bank accounts
#define MAX_ACCOUNTS 100

// Starting balance for each new account in cents ($1000)
#define STARTING_BALANCE 100000

// Stores the account number and current balance of each account
typedef struct
{
    char number[16];
    long long balance;
} Account;

// Stores all bank accounts
Account accounts[MAX_ACCOUNTS];

// Keeps track of how many accounts have been created
int account_count = 0;

// Stores network address information
struct sockaddr_in server_addr, client_addr;

// Socket variables used for communication
int mysock, csock, r;
socklen_t len;

// File used to record banking transactions
FILE *log_file;

// Function prototypes
int server_init(void);
int send_response(char response[]);
int find_account(char number[]);
void log_transaction(char number[], char action[],
                     long long amount, long long balance,
                     char status[]);

int main(void)
{
    char line[MAX];
    char response[MAX];
    char action[16];
    char extra;

    double amount;
    long long cents;

    int n, account, running = 1;

    // Open the transaction log without deleting previous transactions
    log_file = fopen("transactions.log", "a");

    if (log_file == NULL)
    {
        printf("Unable to open transaction log\n");
        return 1;
    }

    // Initialize the server and prepare it for connections
    if (server_init() < 0)
    {
        fclose(log_file);
        return 1;
    }

    // Continue accepting client connections until exit is requested
    while (running)
    {
        printf("server: accepting new connection ...\n");

        len = sizeof(client_addr);

        // Wait for a client to connect to the server
        csock = accept(mysock,
                       (struct sockaddr *)&client_addr, &len);

        if (csock < 0)
        {
            printf("server accept error\n");
            continue;
        }

        printf("server accepted a client connection\n");

        // Display the connected client's IP address and port
        printf("Client: IP=%s port=%d\n",
               inet_ntoa(client_addr.sin_addr),
               ntohs(client_addr.sin_port));

        memset(line, 0, MAX);
        memset(response, 0, MAX);

        // Receive the account number entered by the client
        n = recv(csock, line, MAX, MSG_WAITALL);

        if (n != MAX)
        {
            close(csock);
            continue;
        }

        line[MAX - 1] = '\0';

        // Find an existing account or create a new account
        account = find_account(line);

        // Reject invalid account numbers or unavailable accounts
        if (account < 0)
        {
            snprintf(response, MAX,
                     "Invalid account number or account limit reached.");

            send_response(response);
            close(csock);
            continue;
        }

        // Notify the client that their account is ready
        snprintf(response, MAX,
                 "Account %s connected. Balance: $%.2f",
                 accounts[account].number,
                 accounts[account].balance / 100.0);

        if (send_response(response) < 0)
        {
            close(csock);
            continue;
        }

        // Process banking commands from the connected client
        while (running)
        {
            // Clear information from the previous transaction
            memset(line, 0, MAX);
            memset(response, 0, MAX);
            memset(action, 0, sizeof(action));

            amount = 0;
            cents = 0;

            // Wait for a complete banking command
            n = recv(csock, line, MAX, MSG_WAITALL);

            // Stop processing if the client disconnects
            if (n != MAX)
            {
                printf("Client disconnected\n");
                break;
            }

            line[MAX - 1] = '\0';

            printf("server read: %s\n", line);

            // Separate the banking action from the dollar amount
            n = sscanf(line, "%15s %lf %c",
                       action, &amount, &extra);

            // End both programs when the client enters exit
            if (strcmp(line, "exit") == 0)
            {
                snprintf(response, MAX,
                         "Connection closed. Goodbye.");

                log_transaction(accounts[account].number,
                                "exit", 0,
                                accounts[account].balance,
                                "Accepted");

                running = 0;
            }

            // Return the current account balance
            else if (strcmp(line, "balance") == 0)
            {
                snprintf(response, MAX,
                         "Current balance: $%.2f",
                         accounts[account].balance / 100.0);

                log_transaction(accounts[account].number,
                                "balance", 0,
                                accounts[account].balance,
                                "Accepted");
            }

            // Process deposit and withdrawal requests
            else if (strcmp(action, "deposit") == 0 ||
                     strcmp(action, "withdraw") == 0)
            {
                // Reject missing, negative, or excessively large amounts
                if (n != 2 ||
                    !(amount >= 0.01 && amount <= 1000000000.0))
                {
                    snprintf(response, MAX,
                             "Denied: Invalid transaction amount.");

                    log_transaction(accounts[account].number,
                                    action, 0,
                                    accounts[account].balance,
                                    "Denied");
                }
                else
                {
                    // Convert dollars to cents for accurate calculations
                    cents = (long long)(amount * 100.0 + 0.5);

                    // Reject amounts with fractions of a cent
                    if (amount * 100.0 - cents > 0.0001 ||
                        cents - amount * 100.0 > 0.0001)
                    {
                        snprintf(response, MAX,
                                 "Denied: Use no more than two decimal places.");

                        log_transaction(accounts[account].number,
                                        action, 0,
                                        accounts[account].balance,
                                        "Denied");
                    }

                    // Add money to the account balance
                    else if (strcmp(action, "deposit") == 0)
                    {
                        accounts[account].balance += cents;

                        snprintf(response, MAX,
                                 "Accepted: Deposited $%.2f. Balance: $%.2f",
                                 cents / 100.0,
                                 accounts[account].balance / 100.0);

                        log_transaction(accounts[account].number,
                                        action, cents,
                                        accounts[account].balance,
                                        "Accepted");
                    }

                    // Check whether enough money is available
                    else if (cents > accounts[account].balance)
                    {
                        snprintf(response, MAX,
                                 "Denied: Insufficient funds. Balance: $%.2f",
                                 accounts[account].balance / 100.0);

                        log_transaction(accounts[account].number,
                                        action, cents,
                                        accounts[account].balance,
                                        "Denied");
                    }

                    // Subtract money from the account balance
                    else
                    {
                        accounts[account].balance -= cents;

                        snprintf(response, MAX,
                                 "Accepted: Withdrew $%.2f. Balance: $%.2f",
                                 cents / 100.0,
                                 accounts[account].balance / 100.0);

                        log_transaction(accounts[account].number,
                                        action, cents,
                                        accounts[account].balance,
                                        "Accepted");
                    }
                }
            }

            // Notify the client if an unknown command was entered
            else
            {
                snprintf(response, MAX,
                         "Invalid command.");
            }

            // Send the transaction result back to the client
            if (send_response(response) < 0)
            {
                break;
            }

            printf("server wrote: %s\n", response);
        }

        // Close the connection to the client
        close(csock);
    }

    // Close the server socket and transaction log
    close(mysock);
    fclose(log_file);

    printf("Server terminated\n");

    return 0;
}

// Initializes the server's TCP socket
int server_init(void)
{
    int option = 1;

    printf("create stream socket\n");

    // Create a TCP socket for network communication
    mysock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (mysock < 0)
    {
        printf("socket call failed\n");
        return -1;
    }

    // Allow the server to restart without waiting for the port
    setsockopt(mysock, SOL_SOCKET, SO_REUSEADDR,
               &option, sizeof(option));

    // Configure the server's network address and port
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(SERVER_PORT);

    printf("bind the socket\n");

    // Associate the socket with the server's network address
    r = bind(mysock, (struct sockaddr *)&server_addr,
             sizeof(server_addr));

    if (r < 0)
    {
        printf("bind failed\n");
        close(mysock);
        return -1;
    }

    // Allow the server to wait for incoming client connections
    if (listen(mysock, 5) < 0)
    {
        printf("listen failed\n");
        close(mysock);
        return -1;
    }

    printf("server is listening ...\n");
    printf("server init done\n");

    return 0;
}

// Sends a complete response back to the client
int send_response(char response[])
{
    int sent = 0;
    int n;

    // Continue sending until all 256 bytes have been sent
    while (sent < MAX)
    {
        n = send(csock, response + sent,
                 MAX - sent, MSG_NOSIGNAL);

        if (n <= 0)
        {
            printf("Error sending response\n");
            return -1;
        }

        sent += n;
    }

    return 0;
}

// Finds an existing account or creates a new one
int find_account(char number[])
{
    // Ensure the account number contains only digits
    if (strlen(number) == 0 ||
        strlen(number) >= sizeof(accounts[0].number) ||
        strspn(number, "0123456789") != strlen(number))
    {
        return -1;
    }

    // Search through all previously created accounts
    for (int i = 0; i < account_count; i++)
    {
        if (strcmp(accounts[i].number, number) == 0)
        {
            return i;
        }
    }

    // Prevent creating more accounts than the array can store
    if (account_count >= MAX_ACCOUNTS)
    {
        return -1;
    }

    // Create a new account with the default starting balance
    strcpy(accounts[account_count].number, number);
    accounts[account_count].balance = STARTING_BALANCE;

    account_count++;

    // Return the location of the newly created account
    return account_count - 1;
}

// Records banking transactions in the transaction log
void log_transaction(char number[], char action[],
                     long long amount, long long balance,
                     char status[])
{
    // Obtain the current date and time
    time_t now = time(NULL);
    struct tm *time_info = localtime(&now);

    char timestamp[64];

    // Format the date and time into readable text
    strftime(timestamp, sizeof(timestamp),
             "%Y-%m-%d %H:%M:%S", time_info);

    // Write the transaction information into the log file
    fprintf(log_file,
            "%s | Account: %s | Action: %s | Amount: $%.2f | Balance: $%.2f | %s\n",
            timestamp, number, action,
            amount / 100.0, balance / 100.0, status);

    // Immediately save the transaction to the file
    fflush(log_file);
}