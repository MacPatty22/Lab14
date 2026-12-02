# Lab 14 - Networking Banking Application
Mac Patterson, CPE-2600

Client/server banking app using TCP sockets. The client asks for an account number and a command, sends it to the server, and prints what the server sends back. The server keeps track of each account's balance, approves or denies withdrawals based on funds, and logs every deposit and withdrawal to transactions.log.

To build: make

To run, open two terminals:
./Server
./Client
(or ./Client <server ip> to connect to another machine)

Server runs on port 8080.

Commands: withdraw <amount>, deposit <amount>, balance, exit
New accounts start with $1000. Typing exit closes both the client and server.

Balances are saved in accounts.txt so they carry over between runs. The log has the date/time, account number, action, amount, and ending balance for each transaction.