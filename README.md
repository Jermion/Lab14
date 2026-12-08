# Lab 14 - Networking Banking Application

**Name:** Joshua Simon  
**Course:** CPE2600 - Systems Programming  
**Section:** 111

## Program Overview

This program implements a banking application using TCP sockets to communicate between a client and server.

The client prompts the user for an account number and a banking command. The server processes the requested transaction, updates the account balance, and sends a response back to the client.

## Features

- TCP client-server communication
- Individual bank accounts
- Deposits and withdrawals
- Balance inquiries
- Insufficient funds detection
- Transaction logging with date and time
- Termination of both programs using the exit command

## Compilation

Compile both programs using the following command:

`make`

## Running the Program

Open two Ubuntu terminals in the Lab14 directory.

Terminal 1:

`./Server`

Terminal 2:

`./Client`

## Banking Commands

Each new account begins with a balance of $1,000.

| Command | Description |
|---|---|
| `deposit 200` | Deposits $200 |
| `withdraw 100` | Withdraws $100 |
| `balance` | Displays the current balance |
| `exit` | Terminates both programs |

## Transaction Log

The server automatically generates a file called `transactions.log` containing:

- Date and time
- Account number
- Banking action
- Transaction amount
- Ending balance
- Transaction status

Account balances are stored in memory and reset when the server restarts. The transaction log is preserved.
