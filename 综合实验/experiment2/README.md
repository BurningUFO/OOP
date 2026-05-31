# Experiment 2 - Courier Task Management

This program implements topic 2 as an independent single-process C++ console program.

## Features

- All core user and logistics abilities from experiment 1.
- Multi-role login: user, courier, administrator.
- Administrator can add and delete couriers.
- Parcel item classes use inheritance and polymorphism:
  - `Item` base class with virtual `getPrice() const`.
  - `FragileItem`: 8 yuan/kg.
  - `BookItem`: 2 yuan/book.
  - `NormalItem`: 5 yuan/kg.
- Sending a parcel creates `PENDING_PICKUP` status.
- Administrator assigns a courier to a pending pickup parcel.
- Courier picks up assigned parcels and moves them to `PENDING_SIGN`.
- Courier receives 50% of the parcel fee from the administrator account after pickup.
- Receiver signs parcels and moves them to `SIGNED`.
- User, courier and administrator query functions with sender, receiver, time, parcel id and status filters.
- Text file persistence for users, administrators, couriers and parcels.

Default administrator:

- username: `admin`
- password: `admin123`

## Build

Run these commands in this directory:

```powershell
g++ -std=c++17 -Wall -Wextra -pedantic src\*.cpp -Iinclude -o experiment2.exe
```

## Run

```powershell
.\experiment2.exe
```

## Data Files

- `data/users.txt`: `username|name|phone|password|balance|address`
- `data/admins.txt`: `username|name|password|balance`
- `data/couriers.txt`: `username|name|phone|password|balance`
- `data/parcels.txt`: `id|sendTime|pickupTime|receiveTime|sender|receiver|status|description|itemType|quantity|fee|courier`

Each data file contains `#` comment/header lines explaining the table and fields. The program ignores those lines when loading data, so old files without headers are still valid.

`status` is `PENDING_PICKUP`, `PENDING_SIGN` or `SIGNED`.

Parcel query filters support fuzzy matching. You can enter part of a username, part of a courier name, part of a parcel id, a time fragment, status text, or a broad keyword.

## Test Suggestion

1. Register sender and receiver users.
2. Recharge sender.
3. Login as administrator and add a courier.
4. Login as sender and send a fragile, book or normal parcel.
5. Login as administrator and assign the courier.
6. Login as courier and pick up the parcel.
7. Login as receiver and sign the parcel.
8. Login as administrator and query all parcel history.

## Known Limits

- Passwords are stored as plain text for this teaching assignment.
- Text fields cannot contain the `|` separator; the program replaces it with a space before saving.
