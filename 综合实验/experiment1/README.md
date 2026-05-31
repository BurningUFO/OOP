# Experiment 1 - Logistics Business and User Management

This program implements topic 1 as an independent single-process C++ console program.

## Features

- User registration and login.
- Password change after login.
- Balance query and recharge.
- Send parcel to an existing user.
- Fixed parcel fee: 15 yuan per parcel.
- Fee is transferred from sender to the administrator account.
- Receiver can list unsigned parcels and sign one or more parcels.
- User can query sent and received parcels.
- Administrator can view all users and all parcel history with filters.
- Users, administrator and parcels are persisted in text files under `data/`.

Default administrator:

- username: `admin`
- password: `admin123`

## Build

Run these commands in this directory:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic src\*.cpp -Iinclude -o experiment1.exe
```

## Run

```powershell
.\experiment1.exe
```

## Data Files

- `data/users.txt`: `username|name|phone|password|balance|address`
- `data/admins.txt`: `username|name|password|balance`
- `data/parcels.txt`: `id|sendTime|receiveTime|sender|receiver|status|description`

Each data file contains `#` comment/header lines explaining the table and fields. The program ignores those lines when loading data, so old files without headers are still valid.

`status` is `PENDING_SIGN` or `SIGNED`.

Parcel query filters support fuzzy matching. You can enter part of a username, part of a parcel id, a time fragment, or a broad keyword.

## Test Suggestion

1. Register two users.
2. Login as sender and recharge at least 15 yuan.
3. Send a parcel to the receiver.
4. Login as receiver and sign the pending parcel.
5. Login as administrator and query all parcel history.

## Known Limits

- Passwords are stored as plain text because this is a file and OOP practice assignment, not a production system.
- Text fields cannot contain the `|` separator; the program replaces it with a space before saving.
