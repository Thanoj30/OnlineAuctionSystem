#include <crow.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#ifndef PROJECT_ROOT
#define PROJECT_ROOT "."
#endif

std::ifstream openProjectFile(const std::string& folder, const std::string& filename) {
    std::ifstream file(folder + "/" + filename);
    if (file) {
        return file;
    }

    return std::ifstream(std::string(PROJECT_ROOT) + "/" + folder + "/" + filename);
}

std::string loadFile(const std::string& folder, const std::string& filename) {
    std::ifstream file = openProjectFile(folder, filename);
    if (!file) {
        return "";
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

std::string loadPage(const std::string& filename) {
    std::string page = loadFile("templates", filename);
    if (page.empty()) {
        return "<h1>Page not found</h1><p>Missing template: " + filename + "</p>";
    }

    return page;
}

std::string loadStaticFile(const std::string& filename) {
    return loadFile("static", filename);
}

std::string replaceText(std::string text, const std::string& placeholder, const std::string& value) {
    size_t position = text.find(placeholder);
    while (position != std::string::npos) {
        text.replace(position, placeholder.length(), value);
        position = text.find(placeholder, position + value.length());
    }

    return text;
}

crow::response htmlResponse(const std::string& filename, const std::string& message = "") {
    std::string page = loadPage(filename);
    page = replaceText(page, "{{message}}", message);

    crow::response response(page);
    response.set_header("Content-Type", "text/html; charset=utf-8");
    response.set_header("Cache-Control", "no-store, no-cache, must-revalidate");
    return response;
}

crow::response templateResponse(
    const std::string& filename,
    const std::vector<std::pair<std::string, std::string>>& replacements
) {
    std::string page = loadPage(filename);

    for (const auto& replacement : replacements) {
        page = replaceText(page, replacement.first, replacement.second);
    }

    crow::response response(page);
    response.set_header("Content-Type", "text/html; charset=utf-8");
    response.set_header("Cache-Control", "no-store, no-cache, must-revalidate");
    return response;
}

std::string dataFilePath(const std::string& filename) {
    return std::string(PROJECT_ROOT) + "/" + filename;
}
struct User {
    std::string username;
    std::string password;
    std::string fullName;
    std::string email;
    std::string mobile;
};

// OOP concept: these structs group related data together.
// User, AuctionItem, and Bid act like simple model classes for this beginner project.
struct AuctionItem {
    int id;
    std::string name;
    std::string description;
    std::string startingPrice;
    std::string sellerUsername;
    std::string highestBid;
    std::string highestBidder;
    std::string status;
    std::string winner;
    std::string closingDate;
    std::string closingTime;
};

struct Bid {
    int id;
    int itemId;
    std::string bidderUsername;
    std::string amount;
};

std::string htmlEscape(const std::string& text) {
    std::string escaped;

    for (char character : text) {
        if (character == '&') {
            escaped += "&amp;";
        } else if (character == '<') {
            escaped += "&lt;";
        } else if (character == '>') {
            escaped += "&gt;";
        } else if (character == '"') {
            escaped += "&quot;";
        } else {
            escaped += character;
        }
    }

    return escaped;
}

std::vector<std::string> splitText(const std::string& text, char delimiter) {
    std::vector<std::string> parts;
    std::stringstream stream(text);
    std::string part;

    while (std::getline(stream, part, delimiter)) {
        parts.push_back(part);
    }
    if (!text.empty() && text.back() == delimiter) {
        parts.push_back("");
    }

    return parts;
}

std::string toLowerCopy(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });
    return text;
}

bool isValidUserInput(const std::string& text) {
    return text.find(',') == std::string::npos &&
           text.find('\n') == std::string::npos &&
           text.find('\r') == std::string::npos;
}

bool isValidEmail(const std::string& email) {
    if (email.find(' ') != std::string::npos) {
        return false;
    }

    size_t atPos = email.find('@');
    if (atPos == std::string::npos || atPos == 0 || atPos == email.length() - 1) {
        return false;
    }

    size_t secondAt = email.find('@', atPos + 1);
    if (secondAt != std::string::npos) {
        return false;
    }

    size_t dotPos = email.find('.', atPos + 1);
    return dotPos != std::string::npos && dotPos > atPos + 1 && dotPos < email.length() - 1;
}

bool isValidMobile(const std::string& mobile) {
    if (mobile.length() < 10 || mobile.length() > 15) {
        return false;
    }

    for (unsigned char character : mobile) {
        if (!std::isdigit(character)) {
            return false;
        }
    }

    return true;
}

std::vector<User> readUsers() {
    std::vector<User> users;

    // File handling: open users.txt from the project folder and read it line by line.
    // Each registered user is stored as: username,password,full_name,email,mobile
    // Older 3-column records (username,password,full_name) are still supported.
    std::ifstream file(dataFilePath("users.txt"));
    std::string line;

    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (line.empty() || line[0] == '#') {
            continue;
        }

        std::vector<std::string> parts = splitText(line, ',');
        if (parts.size() < 2) {
            continue;
        }

        std::string username = parts[0];
        std::string password = parts[1];
        std::string fullName = parts.size() >= 3 ? parts[2] : "";
        std::string email = parts.size() >= 4 ? parts[3] : "";
        std::string mobile = parts.size() >= 5 ? parts[4] : "";

        if (!username.empty() && !password.empty()) {
            users.push_back({username, password, fullName, email, mobile});
        }
    }

    return users;
}

bool usernameExists(const std::string& username) {
    // Searching: loop through every saved user to find a matching username.
    for (const User& user : readUsers()) {
        if (user.username == username) {
            return true;
        }
    }

    return false;
}

bool emailExists(const std::string& email) {
    std::string target = toLowerCopy(email);
    for (const User& user : readUsers()) {
        if (!user.email.empty() && toLowerCopy(user.email) == target) {
            return true;
        }
    }

    return false;
}

bool mobileExists(const std::string& mobile) {
    for (const User& user : readUsers()) {
        if (!user.mobile.empty() && user.mobile == mobile) {
            return true;
        }
    }

    return false;
}

bool saveUser(
    const std::string& fullName,
    const std::string& username,
    const std::string& password,
    const std::string& email,
    const std::string& mobile
) {
    // File handling: append a new user to users.txt without changing existing users.
    std::ofstream file(dataFilePath("users.txt"), std::ios::app);
    if (!file) {
        return false;
    }

    file << username << "," << password << "," << fullName << "," << email << "," << mobile << "\n";
    return true;
}

bool rewriteUsers(const std::vector<User>& users) {
    std::ofstream file(dataFilePath("users.txt"));
    if (!file) {
        return false;
    }

    file << "# username,password,full_name,email,mobile\n";
    for (const User& user : users) {
        file << user.username << "," << user.password << "," << user.fullName << "," << user.email << "," << user.mobile << "\n";
    }

    return true;
}

std::string currentUsername(const crow::request& request) {
    std::string cookies = request.get_header_value("Cookie");
    std::string key = "username=";
    std::stringstream stream(cookies);
    std::string pair;

    while (std::getline(stream, pair, ';')) {
        size_t first = pair.find_first_not_of(" \t");
        if (first == std::string::npos) {
            continue;
        }

        std::string trimmed = pair.substr(first);
        if (trimmed.compare(0, key.length(), key) == 0) {
            return trimmed.substr(key.length());
        }
    }

    return "";
}

std::string loggedInUsername(const crow::request& request) {
    std::string username = currentUsername(request);
    if (username.empty() || !usernameExists(username)) {
        return "";
    }

    return username;
}

const User* findUserByUsername(const std::vector<User>& users, const std::string& username) {
    for (const User& user : users) {
        if (user.username == username) {
            return &user;
        }
    }

    return nullptr;
}

bool isValidUsername(const std::string& username) {
    if (username.empty()) {
        return false;
    }

    for (unsigned char character : username) {
        if (std::isspace(character) || character == ';' || character == ',' || character == '|') {
            return false;
        }
    }

    return true;
}

bool isValidItemInput(const std::string& text) {
    return text.find('|') == std::string::npos &&
           text.find('\n') == std::string::npos &&
           text.find('\r') == std::string::npos;
}

bool parsePositiveAmount(const std::string& text, double& outValue) {
    if (text.empty()) {
        return false;
    }

    try {
        size_t parsedChars = 0;
        double value = std::stod(text, &parsedChars);
        if (parsedChars != text.length() || !std::isfinite(value) || value <= 0.0) {
            return false;
        }

        outValue = value;
        return true;
    } catch (...) {
        return false;
    }
}

bool parseClosingDateTime(const std::string& dateText, const std::string& timeText, std::time_t& outTime) {
    if (dateText.length() != 10 || dateText[4] != '-' || dateText[7] != '-') {
        return false;
    }

    if (timeText.length() != 5 || timeText[2] != ':') {
        return false;
    }

    auto allDigits = [](const std::string& text) {
        for (unsigned char character : text) {
            if (!std::isdigit(character)) {
                return false;
            }
        }
        return true;
    };

    std::string yearPart = dateText.substr(0, 4);
    std::string monthPart = dateText.substr(5, 2);
    std::string dayPart = dateText.substr(8, 2);
    std::string hourPart = timeText.substr(0, 2);
    std::string minutePart = timeText.substr(3, 2);

    if (!allDigits(yearPart) || !allDigits(monthPart) || !allDigits(dayPart) ||
        !allDigits(hourPart) || !allDigits(minutePart)) {
        return false;
    }

    int year = std::stoi(yearPart);
    int month = std::stoi(monthPart);
    int day = std::stoi(dayPart);
    int hour = std::stoi(hourPart);
    int minute = std::stoi(minutePart);

    if (month < 1 || month > 12 || day < 1 || day > 31 || hour < 0 || hour > 23 || minute < 0 || minute > 59) {
        return false;
    }

    std::tm tmValue = {};
    tmValue.tm_year = year - 1900;
    tmValue.tm_mon = month - 1;
    tmValue.tm_mday = day;
    tmValue.tm_hour = hour;
    tmValue.tm_min = minute;
    tmValue.tm_sec = 0;
    tmValue.tm_isdst = -1;

    std::time_t result = std::mktime(&tmValue);
    if (result == static_cast<std::time_t>(-1)) {
        return false;
    }

    if (tmValue.tm_year != year - 1900 || tmValue.tm_mon != month - 1 || tmValue.tm_mday != day) {
        return false;
    }

    outTime = result;
    return true;
}

bool isDeadlinePassed(const AuctionItem& item) {
    if (item.closingDate.empty() || item.closingTime.empty()) {
        return false;
    }

    std::time_t deadlineTime = 0;
    if (!parseClosingDateTime(item.closingDate, item.closingTime, deadlineTime)) {
        return false;
    }

    return std::time(nullptr) >= deadlineTime;
}

std::string formatDeadlineDisplay(const AuctionItem& item) {
    if (item.closingDate.empty() || item.closingTime.empty()) {
        return "Not specified";
    }

    return item.closingDate + " " + item.closingTime;
}

std::string formatCountdownText(const AuctionItem& item) {
    if (item.closingDate.empty() || item.closingTime.empty()) {
        return "";
    }

    std::time_t deadlineTime = 0;
    if (!parseClosingDateTime(item.closingDate, item.closingTime, deadlineTime)) {
        return "";
    }

    double secondsLeft = std::difftime(deadlineTime, std::time(nullptr));
    if (secondsLeft <= 0) {
        return "Deadline passed";
    }

    long long totalMinutes = static_cast<long long>(secondsLeft / 60.0);
    if (totalMinutes < 1) {
        return "< 1m left";
    }

    long long days = totalMinutes / (60 * 24);
    long long hours = (totalMinutes % (60 * 24)) / 60;
    long long minutes = totalMinutes % 60;

    if (days > 0) {
        return std::to_string(days) + "d " + std::to_string(hours) + "h left";
    }
    if (hours > 0) {
        return std::to_string(hours) + "h " + std::to_string(minutes) + "m left";
    }
    return std::to_string(minutes) + "m left";
}

std::vector<AuctionItem> readItems() {
    std::vector<AuctionItem> items;

    // File handling: open items.txt and read one auction item from each line.
    // Item storage format is:
    // item_id|item_name|description|starting_price|seller_username|highest_bid|highest_bidder|status|winner|closing_date|closing_time
    // Older 5, 7, and 9-column records are still supported.
    std::ifstream file(dataFilePath("items.txt"));
    std::string line;

    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (line.empty() || line[0] == '#') {
            continue;
        }

        std::vector<std::string> parts = splitText(line, '|');
        if (parts.size() != 5 && parts.size() != 7 && parts.size() != 9 && parts.size() != 11) {
            continue;
        }

        try {
            std::string highestBid = parts.size() >= 7 ? parts[5] : parts[3];
            std::string highestBidder = parts.size() >= 7 ? parts[6] : "None";
            std::string status = parts.size() >= 9 ? parts[7] : "OPEN";
            std::string winner = parts.size() >= 9 ? parts[8] : "Pending";
            std::string closingDate = parts.size() == 11 ? parts[9] : "";
            std::string closingTime = parts.size() == 11 ? parts[10] : "";
            items.push_back({
                std::stoi(parts[0]),
                parts[1],
                parts[2],
                parts[3],
                parts[4],
                highestBid,
                highestBidder,
                status,
                winner,
                closingDate,
                closingTime
            });
        } catch (...) {
            continue;
        }
    }

    return items;
}

std::vector<AuctionItem> sortedItemsForDisplay() {
    std::vector<AuctionItem> items = readItems();

    // Sorting: show OPEN auctions first, then order items by item ID.
    std::sort(items.begin(), items.end(), [](const AuctionItem& left, const AuctionItem& right) {
        if (left.status != right.status) {
            return left.status == "OPEN";
        }

        return left.id < right.id;
    });

    return items;
}

int nextItemId() {
    int highestId = 0;

    for (const AuctionItem& item : readItems()) {
        if (item.id > highestId) {
            highestId = item.id;
        }
    }

    return highestId + 1;
}

bool saveItem(const AuctionItem& item) {
    // File handling: append the new item to items.txt without changing existing items.
    std::ofstream file(dataFilePath("items.txt"), std::ios::app);
    if (!file) {
        return false;
    }

    // Item storage: each field is separated with | so item descriptions can contain commas.
    file << item.id << "|"
         << item.name << "|"
         << item.description << "|"
         << item.startingPrice << "|"
         << item.sellerUsername << "|"
         << item.highestBid << "|"
         << item.highestBidder << "|"
         << item.status << "|"
         << item.winner << "|"
         << item.closingDate << "|"
         << item.closingTime << "\n";

    return true;
}

bool rewriteItems(const std::vector<AuctionItem>& items) {
    // File handling: rewrite items.txt after a bid changes one item's highest bid.
    std::ofstream file(dataFilePath("items.txt"));
    if (!file) {
        return false;
    }

    file << "# item_id|item_name|description|starting_price|seller_username|highest_bid|highest_bidder|status|winner|closing_date|closing_time\n";
    for (const AuctionItem& item : items) {
        file << item.id << "|"
             << item.name << "|"
             << item.description << "|"
             << item.startingPrice << "|"
             << item.sellerUsername << "|"
             << item.highestBid << "|"
             << item.highestBidder << "|"
             << item.status << "|"
             << item.winner << "|"
             << item.closingDate << "|"
             << item.closingTime << "\n";
    }

    return true;
}

std::vector<Bid> readBids() {
    std::vector<Bid> bids;

    // File handling: open bids.txt and read every stored bid.
    // Bid storage format is: bid_id|item_id|bidder_username|bid_amount
    std::ifstream file(dataFilePath("bids.txt"));
    std::string line;

    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (line.empty() || line[0] == '#') {
            continue;
        }

        std::vector<std::string> parts = splitText(line, '|');
        if (parts.size() != 4) {
            continue;
        }

        try {
            bids.push_back({std::stoi(parts[0]), std::stoi(parts[1]), parts[2], parts[3]});
        } catch (...) {
            continue;
        }
    }

    return bids;
}

int nextBidId() {
    int highestId = 0;

    for (const Bid& bid : readBids()) {
        if (bid.id > highestId) {
            highestId = bid.id;
        }
    }

    return highestId + 1;
}

bool saveBid(const Bid& bid) {
    // File handling: append a new bid to bids.txt so the full bid history is kept.
    std::ofstream file(dataFilePath("bids.txt"), std::ios::app);
    if (!file) {
        return false;
    }

    file << bid.id << "|"
         << bid.itemId << "|"
         << bid.bidderUsername << "|"
         << bid.amount << "\n";

    return true;
}

bool amountIsGreaterThan(const std::string& bidAmount, const std::string& currentAmount) {
    double newBid = 0.0;
    double existingBid = 0.0;
    if (!parsePositiveAmount(bidAmount, newBid)) {
        return false;
    }

    try {
        existingBid = std::stod(currentAmount);
    } catch (...) {
        return false;
    }

    return newBid > existingBid;
}

std::string renderContactBox(const std::string& heading, const User* contactUser, const std::string& fallbackUsername) {
    std::string nameValue = "Not available";
    std::string emailValue = "Not available";
    std::string mobileValue = "Not available";

    if (contactUser != nullptr) {
        if (!contactUser->fullName.empty()) {
            nameValue = contactUser->fullName;
        }
        if (!contactUser->email.empty()) {
            emailValue = contactUser->email;
        }
        if (!contactUser->mobile.empty()) {
            mobileValue = contactUser->mobile;
        }
    }

    std::string html;
    html += "<div class=\"contact-box\">";
    html += "<h3>" + htmlEscape(heading) + "</h3>";
    html += "<div class=\"price-row\"><span>Username</span><strong>" + htmlEscape(fallbackUsername) + "</strong></div>";
    html += "<div class=\"price-row\"><span>Name</span><strong>" + htmlEscape(nameValue) + "</strong></div>";
    html += "<div class=\"price-row\"><span>Email</span><strong>" + htmlEscape(emailValue) + "</strong></div>";
    html += "<div class=\"price-row\"><span>Mobile</span><strong>" + htmlEscape(mobileValue) + "</strong></div>";
    html += "</div>";
    return html;
}

std::string renderRecentItemRows(const std::vector<AuctionItem>& items) {
    if (items.empty()) {
        return "<p class=\"small-text\">No auction items have been added yet.</p>";
    }

    std::string html;
    for (const AuctionItem& item : items) {
        html += "<div class=\"item-row\">";
        html += "<div class=\"item-main\">";
        html += "<span class=\"item-title\"><strong>#" + std::to_string(item.id) + "</strong> " + htmlEscape(item.name) + "</span>";
        if (!item.closingDate.empty() && !item.closingTime.empty()) {
            html += "<span class=\"item-meta\">Closes: " + htmlEscape(formatDeadlineDisplay(item)) + "</span>";
        }
        html += "</div>";
        html += "<span class=\"status-pill " + htmlEscape(item.status) + "\">" + htmlEscape(item.status) + "</span>";
        html += "<strong class=\"item-price\">Rs. " + htmlEscape(item.highestBid) + "</strong>";
        html += "</div>";
    }

    return html;
}

void autoCloseExpiredAuctions() {
    std::vector<AuctionItem> items = readItems();
    bool changed = false;

    for (AuctionItem& item : items) {
        if (item.status == "OPEN" && isDeadlinePassed(item)) {
            bool hasWinner = item.highestBidder != "None" && !item.highestBidder.empty();
            item.winner = hasWinner ? item.highestBidder : "No winner";
            item.status = "CLOSED";
            changed = true;
        }
    }

    if (changed) {
        rewriteItems(items);
    }
}

bool itemHasBids(const AuctionItem& item, const std::vector<Bid>& bids) {
    if (item.highestBidder != "None" && !item.highestBidder.empty()) {
        return true;
    }

    for (const Bid& bid : bids) {
        if (bid.itemId == item.id) {
            return true;
        }
    }

    return false;
}

bool userBidOnItem(int itemId, const std::string& username, const std::vector<Bid>& bids) {
    for (const Bid& bid : bids) {
        if (bid.itemId == itemId && bid.bidderUsername == username) {
            return true;
        }
    }

    return false;
}

std::string urlEncode(const std::string& text) {
    std::ostringstream escaped;
    escaped.fill('0');
    escaped << std::hex << std::uppercase;

    for (unsigned char ch : text) {
        if (std::isalnum(ch) || ch == '-' || ch == '_' || ch == '.' || ch == '~') {
            escaped << ch;
        } else if (ch == ' ') {
            escaped << '+';
        } else {
            escaped << '%' << std::setw(2) << static_cast<int>(ch);
        }
    }

    return escaped.str();
}

std::string nextMinimumBidText(const std::string& currentHighestBid) {
    try {
        double current = std::stod(currentHighestBid);
        if (std::isfinite(current) && current >= 0.0) {
            long long minNext = static_cast<long long>(std::floor(current)) + 1;
            return std::to_string(minNext);
        }
    } catch (...) {
    }

    return "1";
}

std::string renderAuctionCards(
    const std::vector<AuctionItem>& items,
    const std::string& viewerUsername,
    const std::vector<Bid>& bids
) {
    if (items.empty()) {
        return "<p class=\"small-text\">No auction items match this view.</p>";
    }

    std::vector<User> users = readUsers();
    std::string html;
    for (const AuctionItem& item : items) {
        bool hasWinner = !item.winner.empty() && item.winner != "No winner" && item.winner != "Pending";
        bool deadlinePassed = isDeadlinePassed(item);
        bool isSeller = !viewerUsername.empty() && viewerUsername == item.sellerUsername;
        bool hasBids = itemHasBids(item, bids);
        std::string countdownText = (item.status == "OPEN") ? formatCountdownText(item) : "";

        html += "<article class=\"auction-card\">";
        html += "<div class=\"item-image placeholder\"></div>";
        html += "<div class=\"card-topline\"><span class=\"item-id\">Item ID: " + std::to_string(item.id) + "</span>";
        html += "<div class=\"badge-group\">";
        if (!countdownText.empty()) {
            std::string badgeClass = deadlinePassed ? "countdown-badge expired" : "countdown-badge";
            html += "<span class=\"" + badgeClass + "\" data-deadline=\"" + htmlEscape(item.closingDate + "T" + item.closingTime + ":00") + "\">" + htmlEscape(countdownText) + "</span>";
        }
        html += "<span class=\"status-pill " + htmlEscape(item.status) + "\">" + htmlEscape(item.status) + "</span>";
        html += "</div></div>";
        html += "<h2>" + htmlEscape(item.name) + "</h2>";
        html += "<p class=\"item-description\">" + htmlEscape(item.description) + "</p>";
        html += "<div class=\"price-row\"><span>Seller</span><strong>" + htmlEscape(item.sellerUsername) + "</strong></div>";
        html += "<div class=\"price-row\"><span>Starting Price</span><strong>Rs. " + htmlEscape(item.startingPrice) + "</strong></div>";
        html += "<div class=\"price-row\"><span>Current Highest Bid</span><strong>Rs. " + htmlEscape(item.highestBid) + "</strong></div>";
        html += "<div class=\"price-row\"><span>Highest Bidder</span><strong>" + htmlEscape(item.highestBidder) + "</strong></div>";
        html += "<div class=\"price-row\"><span>Winner</span><strong>" + htmlEscape(item.winner) + "</strong></div>";
        html += "<div class=\"price-row\"><span>Closing Deadline</span><strong>" + htmlEscape(formatDeadlineDisplay(item)) + "</strong></div>";

        html += "<div class=\"card-actions\">";
        if (item.status == "CLOSED") {
            html += "<p class=\"small-text card-note\">This auction is closed.</p>";
            if (hasWinner && !viewerUsername.empty()) {
                if (viewerUsername == item.sellerUsername) {
                    const User* winnerUser = findUserByUsername(users, item.winner);
                    html += renderContactBox("Winner Contact Details", winnerUser, item.winner);
                } else if (viewerUsername == item.winner) {
                    const User* sellerUser = findUserByUsername(users, item.sellerUsername);
                    html += renderContactBox("Seller Contact Details", sellerUser, item.sellerUsername);
                }
            }
        } else if (deadlinePassed) {
            html += "<p class=\"small-text card-note\">The closing deadline for this auction has passed.</p>";
        } else if (isSeller) {
            html += "<p class=\"small-text card-note\">You listed this item. Sellers cannot bid on their own items.</p>";
        } else {
            std::string minBid = nextMinimumBidText(item.highestBid);
            html += "<form class=\"bid-form\" action=\"/place-bid\" method=\"POST\">";
            html += "<input type=\"hidden\" name=\"item_id\" value=\"" + std::to_string(item.id) + "\">";
            html += "<label for=\"bid_" + std::to_string(item.id) + "\">Bid Amount (min Rs. " + htmlEscape(minBid) + ")</label>";
            html += "<input id=\"bid_" + std::to_string(item.id) + "\" name=\"bid_amount\" type=\"number\" min=\"" + htmlEscape(minBid) + "\" step=\"1\" placeholder=\"Enter more than Rs. " + htmlEscape(item.highestBid) + "\" required>";
            html += "<button type=\"submit\">Place Bid</button>";
            html += "</form>";
        }

        if (isSeller && item.status != "CLOSED") {
            html += "<form class=\"close-form\" action=\"/close-auction\" method=\"POST\">";
            html += "<input type=\"hidden\" name=\"item_id\" value=\"" + std::to_string(item.id) + "\">";
            html += "<button class=\"danger-button\" type=\"submit\">Close Auction</button>";
            html += "</form>";

            if (!hasBids) {
                html += "<div class=\"seller-actions-row\">";
                html += "<a class=\"secondary-action-button\" href=\"/edit-item?id=" + std::to_string(item.id) + "\">Edit Item</a>";
                html += "<form class=\"delete-form\" action=\"/delete-item\" method=\"POST\" onsubmit=\"return confirm('Are you sure you want to delete this item?');\">";
                html += "<input type=\"hidden\" name=\"item_id\" value=\"" + std::to_string(item.id) + "\">";
                html += "<button class=\"outline-danger-button\" type=\"submit\">Delete Item</button>";
                html += "</form>";
                html += "</div>";
            }
        }
        html += "</div>";

        html += "</article>";
    }

    return html;
}

bool isValidLogin(const std::string& username, const std::string& password) {
    // Login validation: compare the submitted username and password with users.txt records.
    for (const User& user : readUsers()) {
        if (user.username == username && user.password == password) {
            return true;
        }
    }

    return false;
}

int countOpenItems(const std::vector<AuctionItem>& items) {
    int count = 0;

    for (const AuctionItem& item : items) {
        if (item.status == "OPEN") {
            count++;
        }
    }

    return count;
}

std::string formValue(const crow::request& request, const std::string& fieldName) {
    crow::query_string params = request.get_body_params();
    const char* value = params.get(fieldName);
    return value == nullptr ? "" : std::string(value);
}

crow::response redirectTo(const std::string& path) {
    crow::response response(302);
    response.set_header("Location", path);
    return response;
}

crow::response loginRedirect(const std::string& username) {
    crow::response response = redirectTo("/dashboard");
    response.set_header("Set-Cookie", "username=" + username + "; Path=/; HttpOnly; SameSite=Lax");
    return response;
}

crow::response dashboardResponse(const crow::request& request, const std::string& message = "") {
    std::string username = loggedInUsername(request);
    if (username.empty()) {
        return redirectTo("/login");
    }

    autoCloseExpiredAuctions();
    std::vector<AuctionItem> items = readItems();
    std::vector<Bid> bids = readBids();
    return templateResponse("dashboard.html", {
        {"{{username}}", htmlEscape(username)},
        {"{{active_count}}", std::to_string(countOpenItems(items))},
        {"{{item_count}}", std::to_string(items.size())},
        {"{{bid_count}}", std::to_string(bids.size())},
        {"{{user_count}}", std::to_string(readUsers().size())},
        {"{{message}}", message},
        {"{{recent_items}}", renderRecentItemRows(sortedItemsForDisplay())}
    });
}

crow::response auctionResponse(const crow::request& request, const std::string& message = "") {
    std::string viewerUsername = loggedInUsername(request);
    if (viewerUsername.empty()) {
        return redirectTo("/login");
    }

    autoCloseExpiredAuctions();
    std::vector<AuctionItem> allItems = sortedItemsForDisplay();
    std::vector<Bid> allBids = readBids();

    const char* filterParam = request.url_params.get("filter");
    std::string activeFilter = filterParam == nullptr ? "all" : toLowerCopy(std::string(filterParam));
    if (activeFilter != "all" && activeFilter != "open" && activeFilter != "closed" &&
        activeFilter != "my-items" && activeFilter != "my-bids" && activeFilter != "won") {
        activeFilter = "all";
    }

    const char* queryParam = request.url_params.get("q");
    std::string searchQuery = queryParam == nullptr ? "" : std::string(queryParam);
    std::string searchLower = toLowerCopy(searchQuery);

    auto matchesSearch = [&](const AuctionItem& item) {
        if (searchLower.empty()) {
            return true;
        }
        std::string idText = std::to_string(item.id);
        std::string hashIdText = "#" + idText;
        return toLowerCopy(item.name).find(searchLower) != std::string::npos ||
               toLowerCopy(item.sellerUsername).find(searchLower) != std::string::npos ||
               idText == searchLower ||
               hashIdText == searchLower;
    };

    int countAll = 0;
    int countOpen = 0;
    int countClosed = 0;
    int countMyItems = 0;
    int countMyBids = 0;
    int countWon = 0;

    std::vector<AuctionItem> filteredOpen;
    std::vector<AuctionItem> filteredClosed;

    for (const AuctionItem& item : allItems) {
        if (!matchesSearch(item)) {
            continue;
        }

        bool isOpen = (item.status == "OPEN");
        bool isSeller = (item.sellerUsername == viewerUsername);
        bool hasUserBid = userBidOnItem(item.id, viewerUsername, allBids);
        bool hasUserWon = (!isOpen && item.winner == viewerUsername);

        countAll++;
        if (isOpen) countOpen++;
        else countClosed++;
        if (isSeller) countMyItems++;
        if (hasUserBid) countMyBids++;
        if (hasUserWon) countWon++;

        bool include = false;
        if (activeFilter == "all") include = true;
        else if (activeFilter == "open") include = isOpen;
        else if (activeFilter == "closed") include = !isOpen;
        else if (activeFilter == "my-items") include = isSeller;
        else if (activeFilter == "my-bids") include = hasUserBid;
        else if (activeFilter == "won") include = hasUserWon;

        if (include) {
            if (isOpen) {
                filteredOpen.push_back(item);
            } else {
                filteredClosed.push_back(item);
            }
        }
    }

    auto makeTab = [&](const std::string& key, const std::string& label, int count) {
        std::string href = "/auction?filter=" + key;
        if (!searchQuery.empty()) {
            href += "&q=" + urlEncode(searchQuery);
        }
        std::string cls = (activeFilter == key) ? "filter-tab active" : "filter-tab";
        return "<a class=\"" + cls + "\" href=\"" + href + "\">" + label + " <span>" + std::to_string(count) + "</span></a>";
    };

    std::string filterTabsHtml;
    filterTabsHtml += makeTab("all", "All", countAll);
    filterTabsHtml += makeTab("open", "Open", countOpen);
    filterTabsHtml += makeTab("closed", "Closed", countClosed);
    filterTabsHtml += makeTab("my-items", "My Items", countMyItems);
    filterTabsHtml += makeTab("my-bids", "My Bids", countMyBids);
    filterTabsHtml += makeTab("won", "Won", countWon);

    std::string clearSearchHtml;
    if (!searchQuery.empty()) {
        clearSearchHtml = "<a class=\"clear-search-link\" href=\"/auction?filter=" + activeFilter + "\">Clear</a>";
    }

    std::string sectionsHtml;
    bool showOpenSection = (activeFilter != "closed" && activeFilter != "won");
    bool showClosedSection = (activeFilter != "open");

    if (showOpenSection) {
        sectionsHtml += "<section class=\"auction-section\">";
        sectionsHtml += "<div class=\"section-header\"><h2>Open Auctions</h2><span class=\"section-count\">" + std::to_string(filteredOpen.size()) + " items</span></div>";
        if (filteredOpen.empty()) {
            sectionsHtml += "<p class=\"small-text\">No open auctions match this filter.</p>";
        } else {
            sectionsHtml += "<div class=\"auction-grid\">" + renderAuctionCards(filteredOpen, viewerUsername, allBids) + "</div>";
        }
        sectionsHtml += "</section>";
    }

    if (showClosedSection) {
        sectionsHtml += "<section class=\"auction-section closed-section\">";
        sectionsHtml += "<div class=\"section-header\"><h2>Closed Auctions</h2><span class=\"section-count\">" + std::to_string(filteredClosed.size()) + " items</span></div>";
        if (filteredClosed.empty()) {
            sectionsHtml += "<p class=\"small-text\">No closed auctions match this filter.</p>";
        } else {
            sectionsHtml += "<div class=\"auction-grid\">" + renderAuctionCards(filteredClosed, viewerUsername, allBids) + "</div>";
        }
        sectionsHtml += "</section>";
    }

    return templateResponse("auction.html", {
        {"{{username}}", htmlEscape(viewerUsername)},
        {"{{message}}", message},
        {"{{filter_tabs}}", filterTabsHtml},
        {"{{current_filter}}", htmlEscape(activeFilter)},
        {"{{search_query}}", htmlEscape(searchQuery)},
        {"{{clear_search_link}}", clearSearchHtml},
        {"{{auction_sections}}", sectionsHtml}
    });
}

crow::response placeBidResponse(const crow::request& request) {
    std::string bidderUsername = loggedInUsername(request);
    if (bidderUsername.empty()) {
        return redirectTo("/login");
    }

    autoCloseExpiredAuctions();

    std::string itemIdText = formValue(request, "item_id");
    std::string bidAmount = formValue(request, "bid_amount");

    if (itemIdText.empty() || bidAmount.empty()) {
        return auctionResponse(request, "<p class=\"error-message\">Please enter a bid amount.</p>");
    }

    if (!isValidItemInput(bidAmount)) {
        return auctionResponse(request, "<p class=\"error-message\">Bid amount contains invalid characters.</p>");
    }

    double parsedBidAmount = 0.0;
    if (!parsePositiveAmount(bidAmount, parsedBidAmount)) {
        return auctionResponse(request, "<p class=\"error-message\">Please enter a valid positive bid amount.</p>");
    }

    int itemId = 0;
    try {
        itemId = std::stoi(itemIdText);
    } catch (...) {
        return auctionResponse(request, "<p class=\"error-message\">Invalid item selected.</p>");
    }

    std::vector<AuctionItem> items = readItems();
    for (AuctionItem& item : items) {
        if (item.id != itemId) {
            continue;
        }

        // Bid validation: closed auctions do not accept new bids.
        if (item.status == "CLOSED") {
            return auctionResponse(request, "<p class=\"error-message\">This auction is closed. No more bids are allowed.</p>");
        }

        // Bid validation: auctions past their closing deadline do not accept new bids.
        if (isDeadlinePassed(item)) {
            return auctionResponse(request, "<p class=\"error-message\">This auction deadline has passed. No more bids are allowed.</p>");
        }

        // Bid validation: sellers cannot bid on their own auction items.
        if (item.sellerUsername == bidderUsername) {
            return auctionResponse(request, "<p class=\"error-message\">You cannot bid on your own item.</p>");
        }

        // Bid validation: every new bid must be greater than the current highest bid.
        if (!amountIsGreaterThan(bidAmount, item.highestBid)) {
            return auctionResponse(request, "<p class=\"error-message\">Bid amount must be greater than the current highest bid.</p>");
        }

        Bid bid = {nextBidId(), item.id, bidderUsername, bidAmount};
        if (!saveBid(bid)) {
            return auctionResponse(request, "<p class=\"error-message\">Could not save bid. Please try again.</p>");
        }

        // Highest bid update: after storing the bid history, update the winning bid fields.
        item.highestBid = bidAmount;
        item.highestBidder = bidderUsername;

        if (!rewriteItems(items)) {
            return auctionResponse(request, "<p class=\"error-message\">Bid saved, but item highest bid could not be updated.</p>");
        }

        return auctionResponse(request, "<p class=\"success-message\">Bid placed successfully.</p>");
    }

    return auctionResponse(request, "<p class=\"error-message\">Auction item was not found.</p>");
}

crow::response closeAuctionResponse(const crow::request& request) {
    std::string sellerUsername = loggedInUsername(request);
    if (sellerUsername.empty()) {
        return redirectTo("/login");
    }

    autoCloseExpiredAuctions();

    std::string itemIdText = formValue(request, "item_id");
    int itemId = 0;

    try {
        itemId = std::stoi(itemIdText);
    } catch (...) {
        return auctionResponse(request, "<p class=\"error-message\">Invalid item selected.</p>");
    }

    std::vector<AuctionItem> items = readItems();
    for (AuctionItem& item : items) {
        if (item.id != itemId) {
            continue;
        }

        if (item.sellerUsername != sellerUsername) {
            return auctionResponse(request, "<p class=\"error-message\">Unauthorized close attempt. You can close only your own auction item.</p>");
        }

        if (item.status == "CLOSED") {
            return auctionResponse(request, "<p class=\"error-message\">Auction is already closed.</p>");
        }

        // Winner selection: the current highest bidder becomes the winner.
        // If nobody has bid yet, there is no winner for this auction.
        bool hasWinner = item.highestBidder != "None" && !item.highestBidder.empty();
        item.winner = hasWinner ? item.highestBidder : "No winner";

        // Item status update: mark the item CLOSED and rewrite items.txt.
        item.status = "CLOSED";

        if (!rewriteItems(items)) {
            return auctionResponse(request, "<p class=\"error-message\">Could not close auction. Please try again.</p>");
        }

        if (hasWinner) {
            return auctionResponse(request, "<p class=\"success-message\">Auction closed. Winner: " + htmlEscape(item.winner) + ". Contact details are now visible to both of you.</p>");
        }

        return auctionResponse(request, "<p class=\"success-message\">Auction closed. No winner.</p>");
    }

    return auctionResponse(request, "<p class=\"error-message\">Auction item was not found.</p>");
}

crow::response editItemPageResponse(const crow::request& request, const std::string& message = "") {
    std::string sellerUsername = loggedInUsername(request);
    if (sellerUsername.empty()) {
        return redirectTo("/login");
    }

    autoCloseExpiredAuctions();

    const char* idParam = request.url_params.get("id");
    if (idParam == nullptr) {
        return auctionResponse(request, "<p class=\"error-message\">Invalid item selected.</p>");
    }

    int itemId = 0;
    try {
        itemId = std::stoi(std::string(idParam));
    } catch (...) {
        return auctionResponse(request, "<p class=\"error-message\">Invalid item selected.</p>");
    }

    std::vector<Bid> bids = readBids();
    for (const AuctionItem& item : readItems()) {
        if (item.id != itemId) {
            continue;
        }

        if (item.sellerUsername != sellerUsername) {
            return auctionResponse(request, "<p class=\"error-message\">You can edit only your own auction items.</p>");
        }

        if (item.status == "CLOSED") {
            return auctionResponse(request, "<p class=\"error-message\">Closed auctions cannot be edited.</p>");
        }

        if (itemHasBids(item, bids)) {
            return auctionResponse(request, "<p class=\"error-message\">Items with existing bids cannot be edited.</p>");
        }

        return templateResponse("edit_item.html", {
            {"{{username}}", htmlEscape(sellerUsername)},
            {"{{item_id}}", std::to_string(item.id)},
            {"{{item_name}}", htmlEscape(item.name)},
            {"{{description}}", htmlEscape(item.description)},
            {"{{starting_price}}", htmlEscape(item.startingPrice)},
            {"{{closing_date}}", htmlEscape(item.closingDate)},
            {"{{closing_time}}", htmlEscape(item.closingTime)},
            {"{{message}}", message}
        });
    }

    return auctionResponse(request, "<p class=\"error-message\">Auction item was not found.</p>");
}

crow::response editItemSubmitResponse(const crow::request& request) {
    std::string sellerUsername = loggedInUsername(request);
    if (sellerUsername.empty()) {
        return redirectTo("/login");
    }

    autoCloseExpiredAuctions();

    std::string itemIdText = formValue(request, "item_id");
    std::string itemName = formValue(request, "item_name");
    std::string description = formValue(request, "description");
    std::string startingPrice = formValue(request, "starting_price");
    std::string closingDate = formValue(request, "closing_date");
    std::string closingTime = formValue(request, "closing_time");

    int itemId = 0;
    try {
        itemId = std::stoi(itemIdText);
    } catch (...) {
        return auctionResponse(request, "<p class=\"error-message\">Invalid item selected.</p>");
    }

    auto renderEditError = [&](const std::string& errMsg) {
        return templateResponse("edit_item.html", {
            {"{{username}}", htmlEscape(sellerUsername)},
            {"{{item_id}}", std::to_string(itemId)},
            {"{{item_name}}", htmlEscape(itemName)},
            {"{{description}}", htmlEscape(description)},
            {"{{starting_price}}", htmlEscape(startingPrice)},
            {"{{closing_date}}", htmlEscape(closingDate)},
            {"{{closing_time}}", htmlEscape(closingTime)},
            {"{{message}}", "<p class=\"error-message\">" + errMsg + "</p>"}
        });
    };

    if (itemName.empty() || description.empty() || startingPrice.empty() ||
        closingDate.empty() || closingTime.empty()) {
        return renderEditError("Please fill in all item fields including closing date and time.");
    }

    if (!isValidItemInput(itemName) || !isValidItemInput(description) || !isValidItemInput(startingPrice) ||
        !isValidItemInput(closingDate) || !isValidItemInput(closingTime)) {
        return renderEditError("Item details cannot contain the | symbol.");
    }

    double parsedPrice = 0.0;
    if (!parsePositiveAmount(startingPrice, parsedPrice)) {
        return renderEditError("Starting price must be a valid positive number.");
    }

    std::time_t closingEpoch = 0;
    if (!parseClosingDateTime(closingDate, closingTime, closingEpoch)) {
        return renderEditError("Please enter a valid closing date and time.");
    }

    if (closingEpoch <= std::time(nullptr)) {
        return renderEditError("Closing date and time must be in the future.");
    }

    std::vector<AuctionItem> items = readItems();
    std::vector<Bid> bids = readBids();
    for (AuctionItem& item : items) {
        if (item.id != itemId) {
            continue;
        }

        if (item.sellerUsername != sellerUsername) {
            return auctionResponse(request, "<p class=\"error-message\">You can edit only your own auction items.</p>");
        }

        if (item.status == "CLOSED") {
            return auctionResponse(request, "<p class=\"error-message\">Closed auctions cannot be edited.</p>");
        }

        if (itemHasBids(item, bids)) {
            return auctionResponse(request, "<p class=\"error-message\">Items with existing bids cannot be edited.</p>");
        }

        item.name = itemName;
        item.description = description;
        item.startingPrice = startingPrice;
        item.highestBid = startingPrice;
        item.closingDate = closingDate;
        item.closingTime = closingTime;

        if (!rewriteItems(items)) {
            return renderEditError("Could not update item. Please try again.");
        }

        return auctionResponse(request, "<p class=\"success-message\">Auction item updated successfully.</p>");
    }

    return auctionResponse(request, "<p class=\"error-message\">Auction item was not found.</p>");
}

crow::response deleteItemResponse(const crow::request& request) {
    std::string sellerUsername = loggedInUsername(request);
    if (sellerUsername.empty()) {
        return redirectTo("/login");
    }

    autoCloseExpiredAuctions();

    std::string itemIdText = formValue(request, "item_id");
    int itemId = 0;
    try {
        itemId = std::stoi(itemIdText);
    } catch (...) {
        return auctionResponse(request, "<p class=\"error-message\">Invalid item selected.</p>");
    }

    std::vector<AuctionItem> items = readItems();
    std::vector<Bid> bids = readBids();
    for (auto it = items.begin(); it != items.end(); ++it) {
        if (it->id != itemId) {
            continue;
        }

        if (it->sellerUsername != sellerUsername) {
            return auctionResponse(request, "<p class=\"error-message\">You can delete only your own auction items.</p>");
        }

        if (it->status == "CLOSED") {
            return auctionResponse(request, "<p class=\"error-message\">Closed auctions cannot be deleted.</p>");
        }

        if (itemHasBids(*it, bids)) {
            return auctionResponse(request, "<p class=\"error-message\">Items with existing bids cannot be deleted.</p>");
        }

        items.erase(it);
        if (!rewriteItems(items)) {
            return auctionResponse(request, "<p class=\"error-message\">Could not delete item. Please try again.</p>");
        }

        return auctionResponse(request, "<p class=\"success-message\">Auction item deleted successfully.</p>");
    }

    return auctionResponse(request, "<p class=\"error-message\">Auction item was not found.</p>");
}

crow::response profilePageResponse(const crow::request& request, const std::string& message = "") {
    std::string username = loggedInUsername(request);
    if (username.empty()) {
        return redirectTo("/login");
    }

    std::vector<User> users = readUsers();
    const User* user = findUserByUsername(users, username);
    if (user == nullptr) {
        return redirectTo("/login");
    }

    std::string fullName = user->fullName.empty() ? "Not set" : user->fullName;
    std::string email = user->email.empty() ? "Not set" : user->email;
    std::string mobile = user->mobile.empty() ? "Not set" : user->mobile;

    return templateResponse("profile.html", {
        {"{{username}}", htmlEscape(user->username)},
        {"{{full_name}}", htmlEscape(fullName)},
        {"{{email}}", htmlEscape(email)},
        {"{{mobile}}", htmlEscape(mobile)},
        {"{{message}}", message}
    });
}

crow::response changePasswordResponse(const crow::request& request) {
    std::string username = loggedInUsername(request);
    if (username.empty()) {
        return redirectTo("/login");
    }

    std::string currentPassword = formValue(request, "current_password");
    std::string newPassword = formValue(request, "new_password");
    std::string confirmPassword = formValue(request, "confirm_password");

    if (currentPassword.empty() || newPassword.empty() || confirmPassword.empty()) {
        return profilePageResponse(request, "<p class=\"error-message\">Please fill in all password fields.</p>");
    }

    if (!isValidUserInput(newPassword)) {
        return profilePageResponse(request, "<p class=\"error-message\">Password cannot contain commas or line breaks.</p>");
    }

    if (newPassword != confirmPassword) {
        return profilePageResponse(request, "<p class=\"error-message\">New password and confirmation do not match.</p>");
    }

    std::vector<User> users = readUsers();
    for (User& user : users) {
        if (user.username == username) {
            if (user.password != currentPassword) {
                return profilePageResponse(request, "<p class=\"error-message\">Current password is incorrect.</p>");
            }

            user.password = newPassword;
            if (!rewriteUsers(users)) {
                return profilePageResponse(request, "<p class=\"error-message\">Could not update password. Please try again.</p>");
            }

            return profilePageResponse(request, "<p class=\"success-message\">Password updated successfully.</p>");
        }
    }

    return redirectTo("/login");
}

int main() {
    crow::SimpleApp app;

    // Routing: each CROW_ROUTE connects a URL to a C++ function/lambda.
    // GET routes display pages, while POST routes process form submissions.
    CROW_ROUTE(app, "/")([](const crow::request& request) {
        if (!loggedInUsername(request).empty()) {
            return redirectTo("/dashboard");
        }

        return htmlResponse("index.html");
    });

    CROW_ROUTE(app, "/login")([](const crow::request& request) {
        if (!loggedInUsername(request).empty()) {
            return redirectTo("/dashboard");
        }

        const char* registered = request.url_params.get("registered");
        crow::response response;
        if (registered != nullptr) {
            response = htmlResponse("login.html", "<p class=\"success-message\">Registration successful. Please login.</p>");
        } else {
            response = htmlResponse("login.html");
        }

        response.set_header("Set-Cookie", "username=; Path=/; Max-Age=0; HttpOnly; SameSite=Lax");
        return response;
    });

    CROW_ROUTE(app, "/logout")([] {
        crow::response response = redirectTo("/login");
        response.set_header("Set-Cookie", "username=; Path=/; Max-Age=0; HttpOnly; SameSite=Lax");
        return response;
    });

    CROW_ROUTE(app, "/register")([](const crow::request& request) {
        if (!loggedInUsername(request).empty()) {
            return redirectTo("/dashboard");
        }

        return htmlResponse("register.html");
    });

    // Route handling: POST /register receives form data and stores a new user.
    CROW_ROUTE(app, "/register").methods(crow::HTTPMethod::Post)([](const crow::request& request) {
        if (!loggedInUsername(request).empty()) {
            return redirectTo("/dashboard");
        }

        std::string fullName = formValue(request, "name");
        std::string email = formValue(request, "email");
        std::string mobile = formValue(request, "mobile");
        std::string username = formValue(request, "username");
        std::string password = formValue(request, "password");

        if (fullName.empty() || email.empty() || mobile.empty() || username.empty() || password.empty()) {
            return htmlResponse("register.html", "<p class=\"error-message\">Please fill in all fields.</p>");
        }

        if (!isValidUserInput(fullName) || !isValidUserInput(email) || !isValidUserInput(mobile) ||
            !isValidUserInput(username) || !isValidUserInput(password)) {
            return htmlResponse("register.html", "<p class=\"error-message\">Fields cannot contain commas or line breaks.</p>");
        }

        if (!isValidUsername(username)) {
            return htmlResponse("register.html", "<p class=\"error-message\">Username cannot contain spaces, commas, semicolons, or | symbols.</p>");
        }

        if (!isValidEmail(email)) {
            return htmlResponse("register.html", "<p class=\"error-message\">Please enter a valid email address.</p>");
        }

        if (!isValidMobile(mobile)) {
            return htmlResponse("register.html", "<p class=\"error-message\">Please enter a valid mobile number (10 to 15 digits).</p>");
        }

        if (usernameExists(username)) {
            return htmlResponse("register.html", "<p class=\"error-message\">Username already exists. Please choose another username.</p>");
        }

        if (emailExists(email)) {
            return htmlResponse("register.html", "<p class=\"error-message\">Email already exists. Please use another email address.</p>");
        }

        if (mobileExists(mobile)) {
            return htmlResponse("register.html", "<p class=\"error-message\">Mobile number already exists. Please use another mobile number.</p>");
        }

        if (!saveUser(fullName, username, password, email, mobile)) {
            return htmlResponse("register.html", "<p class=\"error-message\">Could not save user. Please try again.</p>");
        }

        return redirectTo("/login?registered=1");
    });

    // Route handling: POST /login receives form data and checks it against users.txt.
    CROW_ROUTE(app, "/login").methods(crow::HTTPMethod::Post)([](const crow::request& request) {
        if (!loggedInUsername(request).empty()) {
            return redirectTo("/dashboard");
        }

        std::string username = formValue(request, "username");
        std::string password = formValue(request, "password");

        if (isValidLogin(username, password)) {
            return loginRedirect(username);
        }

        return htmlResponse("login.html", "<p class=\"error-message\">Invalid username or password.</p>");
    });

    CROW_ROUTE(app, "/dashboard")([](const crow::request& request) {
        return dashboardResponse(request);
    });

    // Route handling: POST /add-item receives item details from the dashboard form.
    CROW_ROUTE(app, "/add-item").methods(crow::HTTPMethod::Post)([](const crow::request& request) {
        std::string sellerUsername = loggedInUsername(request);
        if (sellerUsername.empty()) {
            return redirectTo("/login");
        }

        std::string itemName = formValue(request, "item_name");
        std::string description = formValue(request, "description");
        std::string startingPrice = formValue(request, "starting_price");
        std::string closingDate = formValue(request, "closing_date");
        std::string closingTime = formValue(request, "closing_time");

        if (itemName.empty() || description.empty() || startingPrice.empty() ||
            closingDate.empty() || closingTime.empty()) {
            return dashboardResponse(request, "<p class=\"error-message\">Please fill in all item fields including closing date and time.</p>");
        }

        if (!isValidItemInput(itemName) || !isValidItemInput(description) || !isValidItemInput(startingPrice) ||
            !isValidItemInput(closingDate) || !isValidItemInput(closingTime)) {
            return dashboardResponse(request, "<p class=\"error-message\">Item details cannot contain the | symbol.</p>");
        }

        double parsedPrice = 0.0;
        if (!parsePositiveAmount(startingPrice, parsedPrice)) {
            return dashboardResponse(request, "<p class=\"error-message\">Starting price must be a valid positive number.</p>");
        }

        std::time_t closingEpoch = 0;
        if (!parseClosingDateTime(closingDate, closingTime, closingEpoch)) {
            return dashboardResponse(request, "<p class=\"error-message\">Please enter a valid closing date and time.</p>");
        }

        if (closingEpoch <= std::time(nullptr)) {
            return dashboardResponse(request, "<p class=\"error-message\">Closing date and time must be in the future.</p>");
        }

        AuctionItem item = {
            nextItemId(),
            itemName,
            description,
            startingPrice,
            sellerUsername,
            startingPrice,
            "None",
            "OPEN",
            "Pending",
            closingDate,
            closingTime
        };

        if (!saveItem(item)) {
            return dashboardResponse(request, "<p class=\"error-message\">Could not save item. Please try again.</p>");
        }

        return dashboardResponse(request, "<p class=\"success-message\">Auction item added successfully.</p>");
    });

    CROW_ROUTE(app, "/auction")([](const crow::request& request) {
        return auctionResponse(request);
    });

    // Route handling: POST /place-bid receives a bid from an auction item card.
    CROW_ROUTE(app, "/place-bid").methods(crow::HTTPMethod::Post)([](const crow::request& request) {
        return placeBidResponse(request);
    });

    // Route handling: POST /close-auction lets a seller close only their own item.
    CROW_ROUTE(app, "/close-auction").methods(crow::HTTPMethod::Post)([](const crow::request& request) {
        return closeAuctionResponse(request);
    });

    CROW_ROUTE(app, "/edit-item")([](const crow::request& request) {
        return editItemPageResponse(request);
    });

    CROW_ROUTE(app, "/edit-item").methods(crow::HTTPMethod::Post)([](const crow::request& request) {
        return editItemSubmitResponse(request);
    });

    CROW_ROUTE(app, "/delete-item").methods(crow::HTTPMethod::Post)([](const crow::request& request) {
        return deleteItemResponse(request);
    });

    CROW_ROUTE(app, "/profile")([](const crow::request& request) {
        return profilePageResponse(request);
    });

    CROW_ROUTE(app, "/profile/password").methods(crow::HTTPMethod::Post)([](const crow::request& request) {
        return changePasswordResponse(request);
    });

    CROW_ROUTE(app, "/static/style.css")([] {
        std::string css = loadStaticFile("style.css");
        if (css.empty()) {
            return crow::response(404, "CSS file not found");
        }

        crow::response response(css);
        response.set_header("Content-Type", "text/css");
        return response;
    });
    app.port(18080).multithreaded().run();
}
