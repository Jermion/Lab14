/************************************************
 * Filename: Client.c
 * Description: TCP banking application client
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

// Maximum size of a message sent or received
#define MAX 256

// IP address of the computer running the server
#define SERVER_IP "127.0.0.1"

// Port number used to communicate with the server
#define SERVER_PORT 1234

// Stores the server's network address information
struct sockaddr_in server_addr;

// Variables used to establish and manage the connection
int sock, r;

// Function prototypes
int client_init(void);
int exchange(char line[], char ans[]);

int main(void)
{
    // Store user input and responses from the server
    char line[MAX] = {0};
    char ans[MAX] = {0};

    // Establish a connection with the server
    // Terminate the program if the connection fails
    if (client_init() < 0)
    {
        return 1;
    }

    // Ask the user to enter their bank account number
    printf("Enter account number: ");

    // Read the account number entered by the user
    if (fgets(line, MAX, stdin) == NULL)
    {
        close(sock);
        return 1;
    }

    // Remove the newline character added when Enter is pressed
    line[strcspn(line, "\n")] = '\0';

    // Send the account number to the server and wait for a response
    if (exchange(line, ans) < 0)
    {
        close(sock);
        return 1;
    }

    // Display the response received from the server
    printf("Server response: %s\n", ans);

    // Continuously accept banking commands until the user exits
    while (1)
    {
        // Clear previous messages before receiving new information
        memset(line, 0, MAX);
        memset(ans, 0, MAX);

        // Display the available banking commands
        printf("Enter command (withdraw <amount>, "
               "deposit <amount>, balance, exit): ");

        // Read the banking command entered by the user
        if (fgets(line, MAX, stdin) == NULL)
        {
            break;
        }

        // Remove the newline character from the command
        line[strcspn(line, "\n")] = '\0';

        // Send the banking command to the server
        // The server processes the command and returns a response
        if (exchange(line, ans) < 0)
        {
            break;
        }

        // Display the result of the requested banking action
        printf("Server response: %s\n", ans);

        // End the loop if the user enters the exit command
        if (strcmp(line, "exit") == 0)
        {
            break;
        }
    }

    // Close the connection between the client and server
    close(sock);

    return 0;
}

// Establishes a TCP connection between the client and server
int client_init(void)
{
    printf("create stream socket\n");

    // Create a TCP socket that allows the computers to communicate
    sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    // Check whether the socket was created successfully
    if (sock < 0)
    {
        printf("socket call failed\n");
        return -1;
    }

    // Specify that the connection uses IPv4 addresses
    server_addr.sin_family = AF_INET;

    // Set the IP address of the server
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);

    // Set the port number used by the server
    server_addr.sin_port = htons(SERVER_PORT);

    printf("connect to server\n");

    // Attempt to establish a connection with the server
    r = connect(sock, (struct sockaddr *)&server_addr,
                sizeof(server_addr));

    // Close the socket if the connection fails
    if (r < 0)
    {
        printf("connect failed\n");
        close(sock);
        return -1;
    }

    // Notify the user that the connection was successful
    printf("connected ok ...\n");
    printf("client init done\n");

    return 0;
}

// Sends a message to the server and receives its response
int exchange(char line[], char ans[])
{
    // Keep track of how many bytes have been sent
    int sent = 0;

    // Store the number of bytes sent or received
    int n;

    // Continue sending until the entire message reaches the socket
    while (sent < MAX)
    {
        // Send the remaining bytes of the message to the server
        n = send(sock, line + sent, MAX - sent, MSG_NOSIGNAL);

        // Check whether the message failed to send
        if (n <= 0)
        {
            printf("Error sending message\n");
            return -1;
        }

        // Update the total number of bytes successfully sent
        sent += n;
    }

    // Wait until the complete 256-byte response is received
    n = recv(sock, ans, MAX, MSG_WAITALL);

    // Check whether the complete response was received
    if (n != MAX)
    {
        printf("Error receiving response\n");
        return -1;
    }

    // Ensure that the response ends with a null character
    // This allows the response to be displayed safely as text
    ans[MAX - 1] = '\0';

    return 0;
}