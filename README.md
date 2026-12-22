# Online Auction Management System

A beginner-friendly, intermediate-level Online Auction Management System built with a C++ Crow backend and a simple HTML/CSS frontend.

The project demonstrates user registration, login, item listing, bidding, automatic & manual auction closing, winner declaration, contact exchange, and file-based persistence without adding a database or complex dependencies.

## Technologies Used

- C++17
- Crow C++ web framework
- CMake
- HTML & lightweight client-side JavaScript (for live countdowns)
- CSS
- Text files for simple storage

## Features

- User registration with full name, email, mobile number, username, and password
- Duplicate username, email, and mobile number prevention on registration
- Login and logout using cookie-based authentication
- Authenticated navigation rules (logged-in users are redirected from `/`, `/login`, and `/register` to `/dashboard`; unauthenticated users are redirected to `/login`)
- Dashboard for logged-in users with live stats and item creation form
- Closing date and time deadlines on auction items
- Auto-generated item IDs
- Auction page with **Filter Tabs** (`All`, `Open`, `Closed`, `My Items`, `My Bids`, `Won`), **Search Bar** (by item name, ID, or seller username), and separate **Open Auctions** and **Closed Auctions** sections
- Live countdown / deadline status badges on open auction cards
- Place bids on open auction items with minimum bid hints and validation
- Sellers cannot see the bid form or bid on their own items
- Sellers can **Edit** or **Delete** their open items when no bids have been placed yet
- Reject bids lower than or equal to the current highest bid
- Auto-close expired auctions once the closing date & time passes, or allow sellers to close early
- Declare winner from the highest bidder (or `No winner` if no bids were placed)
- Automatic contact details exchange (name, email, mobile) between seller and winner on closed auctions
- **My Profile** page showing user details and optional password change
- Store users, items, and bids in text files

## Project Structure

```text
online-auction-system/
  main.cpp
  CMakeLists.txt
  users.txt
  items.txt
  bids.txt

  templates/
    index.html
    login.html
    register.html
    dashboard.html
    auction.html
    edit_item.html
    profile.html

  static/
    style.css

  README.md
```

## Project Architecture

The application uses a small MVC-style structure:

- `main.cpp`: Crow routes, form handling, validation, auto-close logic, file handling, and simple model structs.
- `templates/`: HTML pages served by the backend.
- `static/style.css`: shared UI styling.
- `users.txt`: registered user data (`username,password,full_name,email,mobile`).
- `items.txt`: auction item data, current bid, status, winner, and closing deadline.
- `bids.txt`: bid history.

Data format examples:

```text
users.txt:
username,password,full_name,email,mobile

items.txt:
item_id|item_name|description|starting_price|seller_username|highest_bid|highest_bidder|status|winner|closing_date|closing_time

bids.txt:
bid_id|item_id|bidder_username|bid_amount
```

## Routes

- `GET /` home page (redirects to `/dashboard` if logged in)
- `GET /login` login page
- `POST /login` validate login
- `GET /logout` clear login cookie
- `GET /register` registration page
- `POST /register` create user
- `GET /dashboard` dashboard for logged-in users
- `POST /add-item` add auction item with closing deadline
- `GET /auction` view auction items (supports `?filter=` and `?q=` search)
- `POST /place-bid` place a bid
- `POST /close-auction` close an auction as seller
- `GET /edit-item` edit an open item with no bids
- `POST /edit-item` save edited item details
- `POST /delete-item` delete an open item with no bids
- `GET /profile` view logged-in user's profile
- `POST /profile/password` update password
- `GET /static/style.css` serve CSS

## Dependencies

On macOS, install Apple command line tools if needed:

```bash
xcode-select --install
```

Install CMake and Crow:

```bash
brew install cmake
brew install crow
```

If compilation complains about `asio.hpp`, install Asio:

```bash
brew install asio
```

On Ubuntu/Debian Linux:

```bash
sudo apt-get install cmake g++ libasio-dev
```

## Build

From the `online-auction-system` folder:

```bash
cmake -S . -B build
cmake --build build
```

## Run

From the `online-auction-system` folder:

```bash
./build/online_auction
```

Open:

```text
http://localhost:18080
```

The server binds to `127.0.0.1:18080` (or `0.0.0.0:18080` depending on Crow defaults).

## Interview Explanation

This project is a C++ web application using the Crow framework. I used Crow routes to handle page requests and form submissions. The frontend is built with HTML templates and one shared CSS file.

For storage, I used text files to keep the project beginner-friendly. Users are stored in `users.txt`, auction items in `items.txt`, and bid history in `bids.txt`. The backend reads these files into simple C++ structs such as `User`, `AuctionItem`, and `Bid`, which demonstrates basic OOP-style data modeling.

The application validates user actions before updating files. For example, duplicate usernames, emails, and mobile numbers are blocked; a bid must be greater than the current highest bid; sellers cannot bid on their own items; items can only be edited or deleted before any bids are placed; and expired or closed auctions reject new bids. When an auction closes (manually or automatically at its deadline), the highest bidder becomes the winner and contact details are exchanged between seller and winner; if there are no bids, the winner is marked as `No winner`.

Searching and filtering are used to find items by keyword, status, or user involvement. Sorting is used to display open auctions before closed auctions. File handling is used for reading, appending, and rewriting records.

## Current Limitations

- Passwords are stored as plain text for learning purposes.
- Cookie-based login is simplified.
- Text files are used instead of a database.
- No admin role is implemented.
