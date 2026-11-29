#include "order_io.hpp"
#include <charconv>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

std::ostream& operator<<(std::ostream& os, Side side) {
    switch (side) {
        case Side::Buy: return os << "Buy";
        case Side::Sell: return os << "Sell";
    }
    return os << "Unknown";
}

std::istream& operator>>(std::istream& is, Side& side) {
    std::string word;
    is >> word;

    if (word == "Buy") {
        side = Side::Buy;
    } else if (word == "Sell") {
        side = Side::Sell;
    } else {
        is.setstate(std::ios::failbit);
    }

    return is;
}

std::ostream& operator<<(std::ostream& os, const Order& ord) {
    return os << ord.side << " Price " << ord.price << " Quantity " << ord.quantity;
}

std::ostream& operator<<(std::ostream& os, const Trade& trade) {
    return os << "TRADE buy=" << trade.buyID << " sell=" << trade.sellID
              << " price=" << trade.priceTradedAt << " qty=" << trade.quantityTradedAt;
}

std::ostream& operator<<(std::ostream& os, const CancelState state) {
    switch (state) {
        case CancelState::Canceled: return os << "Canceled";
        case CancelState::NotFound: return os << "NotFound";
    }
    return os << "Unknown";
}

std::ostream& operator<<(std::ostream& os, ModifyState state) {
    switch (state) {
        case ModifyState::Modified: return os << "Modified";
        case ModifyState::NotFound: return os << "NotFound";
        case ModifyState::Rejected: return os << "Rejected";
        case ModifyState::Cancelled: return os << "Cancelled";
        case ModifyState::NoChange: return os << "NoChange";
    }
    return os << "Unknown";
}

// Reads a whole token as a non-negative integer that fits in uint32_t.
// Plain >> into an unsigned type would turn "-3" into 4294967293, so it isn't used.
static bool parse_u32(const std::string& token, uint32_t& value) {
    const char* const end = token.data() + token.size();
    const auto [ptr, ec] = std::from_chars(token.data(), end, value);
    return ec == std::errc{} && ptr == end;
}

static bool is_side(const std::string& token) {
    return token == "Buy" || token == "Sell";
}

// Parses the fields after the first word of a line into command.
// Returns false if they are missing, malformed, or followed by anything else.
//
// Files written for v2 put a side after the id of a cancel or modify. The book
// finds orders by id alone now, so that side is accepted and ignored.
static bool parse_fields(const std::string& word, std::istream& fields, Command& command) {
    Order& order = command.order;

    std::vector<std::string> tokens;
    for (std::string token; fields >> token; ) {
        tokens.push_back(token);
    }

    if (word == "Buy" || word == "Sell") {
        command.type = CommandType::Add;
        order.side = (word == "Buy") ? Side::Buy : Side::Sell;
        return tokens.size() == 2
            && parse_u32(tokens[0], order.quantity)
            && parse_u32(tokens[1], order.price);
    }

    if (word == "Cancel") {
        command.type = CommandType::Cancel;
        if (tokens.size() == 2 && is_side(tokens[1])) {
            tokens.pop_back();
        }
        return tokens.size() == 1 && parse_u32(tokens[0], order.id);
    }

    if (word == "Modify") {
        command.type = CommandType::Modify;
        if (tokens.size() == 4 && is_side(tokens[1])) {
            tokens.erase(tokens.begin() + 1);
        }
        return tokens.size() == 3
            && parse_u32(tokens[0], order.id)
            && parse_u32(tokens[1], order.quantity)
            && parse_u32(tokens[2], order.price);
    }

    return false;
}

bool read_commands(const std::string& path, std::vector<Command>& commands) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Error opening file " << path << std::endl;
        return false;
    }

    std::string line;
    std::istringstream fields;   // reused for every line to avoid constructing a stream each time
    int lineNumber = 0;
    uint32_t nextId = 0;

    while (std::getline(file, line)) {
        ++lineNumber;
        fields.clear();
        fields.str(line);

        std::string word;
        if (!(fields >> word)) {
            continue;   // blank line
        }

        Command command{};
        if (!parse_fields(word, fields, command)) {
            std::cerr << "Bad input on line " << lineNumber << ": " << line << std::endl;
            return false;
        }

        if (command.type == CommandType::Add) {
            command.order.id = ++nextId;
        }
        commands.push_back(command);
    }

    // getline stops at end of file or on a read error; only end of file is ok
    if (file.bad()) {
        std::cerr << "Error reading file " << path << std::endl;
        return false;
    }

    return true;
}
