# Experiment 3 - Socket Client/Server Logistics System

This program implements topic 3 as a traditional CS network program.

## Process Structure

- `server.exe`: independent server process. It owns all users, administrators, couriers, parcels, data files and business rules.
- `client.exe`: independent client process. It only reads user input, sends protocol requests and displays protocol responses.
- TCP sockets are used directly. No RPC framework is used.

Default administrator:

- username: `admin`
- password: `admin123`

## Build

Run these commands in this directory:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic server\*.cpp common\*.cpp -Icommon -Iserver -lws2_32 -o server.exe
g++ -std=c++17 -Wall -Wextra -pedantic client\*.cpp common\*.cpp -Icommon -Iclient -lws2_32 -o client.exe
```

On Linux or macOS, remove `-lws2_32`.

## Run

Start the server first:

```powershell
.\server.exe 5050
```

Then start one or more clients:

```powershell
.\client.exe 127.0.0.1 5050
```

The server also accepts optional arguments for automated tests:

```powershell
.\server.exe 5051 20 tests\data_basic
```

This listens on port `5051`, exits after 10 requests and stores data under `tests\data_basic`.

## Protocol

The application payload is still a compact text message, but TCP transport uses a 4-byte network-order length prefix before each payload. This avoids TCP sticky-packet and split-packet issues.

Payload request format:

```text
ACTION|key=value|key=value
```

Response formats:

```text
OK|message=...|key=value
ERR|code=...|message=...
```

Field values percent-escape `%`, `|`, `=`, CR and LF.

`LOGIN` returns a `sessionId`. Protected actions should carry `sessionId`; the server also keeps backward-compatible `authUser/authPassword` checks for test clients, but normal clients use sessions.

Important actions:

- `REGISTER_USER`
- `LOGIN`
- `ADD_COURIER`
- `DELETE_COURIER`
- `RECHARGE_USER`
- `QUERY_BALANCE`
- `CHANGE_PASSWORD`
- `SEND_PARCEL`
- `ASSIGN_COURIER`
- `LIST_PENDING_PICKUP`
- `COURIER_PICKUP`
- `LIST_UNSIGNED`
- `SIGN_PARCEL`
- `LIST_USER_PARCELS`
- `LIST_COURIER_TASKS`
- `ADMIN_LIST_USERS`
- `ADMIN_LIST_COURIERS`
- `ADMIN_LIST_PARCELS`
- `LOGOUT`

## Action Fields

| Action | Required fields | Success fields |
| --- | --- | --- |
| `REGISTER_USER` | `username,name,phone,password,address` | `message` |
| `LOGIN` | `role,username,password` | `message,role,username,sessionId` |
| `ADD_COURIER` | `sessionId,username,name,phone,password` | `message` |
| `DELETE_COURIER` | `sessionId,username` | `message` |
| `RECHARGE_USER` | `sessionId,amount` | `message,balance` |
| `QUERY_BALANCE` | `sessionId,role` | `message,balance` |
| `CHANGE_PASSWORD` | `sessionId,oldPassword,newPassword` | `message` |
| `SEND_PARCEL` | `sessionId,receiver,description,type,quantity` | `message,parcelId,fee` |
| `ASSIGN_COURIER` | `sessionId,parcelId,courier` | `message` |
| `LIST_PENDING_PICKUP` | `sessionId` | `message,count,data` |
| `COURIER_PICKUP` | `sessionId,parcelId` | `message,commission` |
| `LIST_UNSIGNED` | `sessionId` | `message,count,data` |
| `SIGN_PARCEL` | `sessionId,parcelId` | `message` |
| `LIST_USER_PARCELS` | `sessionId,direction` plus optional `sender,receiver,time,parcelId,status` | `message,count,data` |
| `LIST_COURIER_TASKS` | `sessionId` plus optional `sender,receiver,time,parcelId,status` | `message,count,data` |
| `ADMIN_LIST_USERS` | `sessionId` | `message,count,data` |
| `ADMIN_LIST_COURIERS` | `sessionId` | `message,count,data` |
| `ADMIN_LIST_PARCELS` | `sessionId` plus optional `sender,receiver,time,parcelId,status` | `message,count,data` |
| `LOGOUT` | `sessionId` | `message` |

Role permissions:

- `USER`: `RECHARGE_USER`, `QUERY_BALANCE`, `CHANGE_PASSWORD`, `SEND_PARCEL`, `LIST_UNSIGNED`, `SIGN_PARCEL`, `LIST_USER_PARCELS`, `LOGOUT`.
- `COURIER`: `QUERY_BALANCE`, `LIST_PENDING_PICKUP`, `COURIER_PICKUP`, `LIST_COURIER_TASKS`, `LOGOUT`.
- `ADMIN`: `ADD_COURIER`, `DELETE_COURIER`, `QUERY_BALANCE`, `ASSIGN_COURIER`, `ADMIN_LIST_USERS`, `ADMIN_LIST_COURIERS`, `ADMIN_LIST_PARCELS`, `LOGOUT`.

Important error codes:

- `BAD_REQUEST`
- `AUTH_FAILED`
- `PERMISSION_DENIED`
- `NOT_FOUND`
- `INSUFFICIENT_BALANCE`
- `INVALID_STATE`
- `NETWORK_ERROR`
- `SERVER_ERROR`

## Data Files

- `data/users.txt`: `username|name|phone|password|balance|address`
- `data/admins.txt`: `username|name|password|balance`
- `data/couriers.txt`: `username|name|phone|password|balance`
- `data/parcels.txt`: `id|sendTime|pickupTime|receiveTime|sender|receiver|status|description|itemType|quantity|fee|courier`

Each data file contains `#` comment/header lines explaining the table and fields. The server ignores those lines when loading data, so old files without headers are still valid.

History query filters support fuzzy matching. Clients may provide part of a username, part of a parcel id, a time fragment or partial status text.

## Test Suggestion

1. Start `server.exe`.
2. Register sender and receiver users from `client.exe`.
3. Login as sender and send a parcel.
4. Login as admin and add/assign a courier.
5. Login as courier and pick up the parcel.
6. Login as receiver and list/sign unsigned parcels.

## Robustness Notes

- The server handles one request per TCP connection. In normal run mode, each accepted client is processed in a detached thread.
- Shared business state, session data and file writes are protected by a service-level mutex.
- Passwords are stored as plain text for this teaching assignment.
- The provided build command targets Windows MinGW by default.
