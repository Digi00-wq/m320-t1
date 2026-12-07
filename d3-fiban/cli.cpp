#include "cli.hpp"
#include "manager.hpp"

#include <charconv>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <map>
#include <optional>
#include <print>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

void printHelp() {
    std::print(
        "Commands:\n"
        " * list-fridges                       -> list all fridges and their drink counts / ids\n"
        " * list-drink-counts                  -> list all drink types and their counts\n"
        " * list-drinks <fridge id>            -> list all drinks in a fridge\n"
        " * find-coldest <drink type>          -> find the coldest drink of that type\n"
        " * add-drink <drink type> <fridge id> -> add a drink by type\n"
        " * remove-drink <drink id>            -> remove a drink by id\n"
        " * add-fridge                         -> add a new empty fridge\n"
        " * remove-fridge <fridge id>          -> remove a fridge by its id\n"
        " * step-time [steps]                  -> advance time in all fridges (default: 1)\n"
        " * help                               -> show this help message\n"
        " * exit                               -> exit cdmgr\n");
}

std::optional<uint64_t> parseUint64(std::string_view str) {
    if (str.empty()) {
        return std::nullopt;
    }

    uint64_t value = 0;
    const auto [ptr, ec] = std::from_chars(str.data(), str.data() + str.size(), value);
    if (ec != std::errc{} || ptr != str.data() + str.size()) {
        return std::nullopt;
    }

    return value;
}

std::optional<std::vector<std::string>> tokenize(std::string_view line) {
    std::vector<std::string> tokens;
    std::string current;
    bool in_token = false;
    char quote = '\0';

    for (char c : line) {
        if (quote != '\0') {
            if (c == quote) {
                quote = '\0';
            } else {
                current.push_back(c);
            }
            continue;
        }

        if (c == '"' || c == '\'') {
            quote = c;
            in_token = true;
            continue;
        }

        if (c == ' ' || c == '\t' || c == '\r') {
            if (in_token) {
                tokens.push_back(std::move(current));
                current.clear();
                in_token = false;
            }
            continue;
        }

        current.push_back(c);
        in_token = true;
    }

    if (quote != '\0') {
        return std::nullopt;
    }

    if (in_token) {
        tokens.push_back(std::move(current));
    }

    return tokens;
}

std::optional<uint64_t> findFridgeIdByDrinkId(const Manager& manager, uint64_t drink_id) {
    for (const auto& [fridge_id, fridge] : manager.getFridges()) {
        if (fridge.getDrinks().contains(drink_id)) {
            return fridge_id;
        }
    }
    return std::nullopt;
}

void handleListFridges(const Manager& manager, const std::vector<std::string>& args) {
    if (args.size() != 1) {
        std::println("Usage: list-fridges");
        return;
    }

    const auto& fridges = manager.getFridges();
    if (fridges.empty()) {
        std::println("No fridges found.");
        return;
    }

    for (const auto& [fridge_id, fridge] : fridges) {
        std::println(" * Fridge {}: {} drink(s)", fridge_id, fridge.getDrinks().size());
    }
}

void handleListDrinkCounts(const Manager& manager, const std::vector<std::string>& args) {
    if (args.size() != 1) {
        std::println("Usage: list-drink-counts");
        return;
    }

    const auto& type_names = manager.getTypeNames();
    if (type_names.empty()) {
        std::println("No drink types found.");
        return;
    }

    std::map<uint64_t, uint64_t> counts;
    for (const auto& [type_id, name] : type_names) {
        counts[type_id] = 0;
    }

    uint64_t total = 0;
    for (const auto& [fridge_id, fridge] : manager.getFridges()) {
        for (const auto& [drink_id, drink] : fridge.getDrinks()) {
            counts[drink.getTypeId()]++;
            total++;
        }
    }

    for (const auto& [type_id, count] : counts) {
        const std::string* name = manager.getDrinkTypeName(type_id);
        std::string_view display_name = name ? std::string_view(*name) : "<unknown>";
        std::println(" * {} (type id {}): {}", display_name, type_id, count);
    }
    std::println("Total drinks: {}", total);
}

void handleListDrinks(const Manager& manager, const std::vector<std::string>& args) {
    if (args.size() != 2) {
        std::println("Usage: list-drinks <fridge id>");
        return;
    }

    auto fridge_id = parseUint64(args[1]);
    if (!fridge_id) {
        std::println("Invalid fridge id '{}'.", args[1]);
        return;
    }

    const auto& fridges = manager.getFridges();
    if (!fridges.contains(*fridge_id)) {
        std::println("Fridge {} not found.", *fridge_id);
        return;
    }

    const auto& drinks = fridges.at(*fridge_id).getDrinks();
    if (drinks.empty()) {
        std::println("Fridge {} is empty.", *fridge_id);
        return;
    }

    for (const auto& [drink_id, drink] : drinks) {
        const std::string* name = manager.getDrinkTypeName(drink.getTypeId());
        std::string_view display_name = name ? std::string_view(*name) : "<unknown>";
        std::println(" * Drink {}: {} (time in fridge: {})", drink_id, display_name,
                     drink.getTimeInFridge());
    }
}

void handleFindColdest(const Manager& manager, const std::vector<std::string>& args) {
    if (args.size() != 2) {
        std::println("Usage: find-coldest <drink type>");
        return;
    }

    auto type_id = manager.getDrinkTypeId(args[1]);
    if (!type_id) {
        std::println("Drink type '{}' not found.", args[1]);
        return;
    }

    const Drink* coldest = manager.getColdestDrinkOfType(*type_id);
    if (!coldest) {
        std::println("No drinks of type '{}' found in any fridge.", args[1]);
        return;
    }

    auto fridge_id = findFridgeIdByDrinkId(manager, coldest->getId());
    if (fridge_id) {
        std::println("Coldest '{}': Drink {} in Fridge {} (time in fridge: {})", args[1],
                     coldest->getId(), *fridge_id, coldest->getTimeInFridge());
    } else {
        std::println("Coldest '{}': Drink {} (time in fridge: {})", args[1], coldest->getId(),
                     coldest->getTimeInFridge());
    }
}

void handleAddDrink(Manager& manager, const std::vector<std::string>& args) {
    if (args.size() != 3) {
        std::println("Usage: add-drink <drink type> <fridge id>");
        return;
    }

    if (args[1].empty()) {
        std::println("Drink type cannot be empty.");
        return;
    }

    auto fridge_id = parseUint64(args[2]);
    if (!fridge_id) {
        std::println("Invalid fridge id '{}'.", args[2]);
        return;
    }

    if (!manager.getFridges().contains(*fridge_id)) {
        std::println("Fridge {} not found.", *fridge_id);
        return;
    }

    uint64_t type_id = manager.addDrinkType(args[1]);
    Drink drink(type_id);
    uint64_t drink_id = drink.getId();

    if (manager.addDrinkToFridge(*fridge_id, std::move(drink))) {
        std::println("Added '{}' (drink id {}) to Fridge {}.", args[1], drink_id, *fridge_id);
    } else {
        std::println("Failed to add drink to Fridge {}.", *fridge_id);
    }
}

void handleRemoveDrink(Manager& manager, const std::vector<std::string>& args) {
    if (args.size() != 2) {
        std::println("Usage: remove-drink <drink id>");
        return;
    }

    auto drink_id = parseUint64(args[1]);
    if (!drink_id) {
        std::println("Invalid drink id '{}'.", args[1]);
        return;
    }

    auto fridge_id = findFridgeIdByDrinkId(manager, *drink_id);
    if (!fridge_id) {
        std::println("Drink {} not found.", *drink_id);
        return;
    }

    if (manager.removeDrinkByIdInFridge(*fridge_id, *drink_id)) {
        std::println("Removed Drink {} from Fridge {}.", *drink_id, *fridge_id);
    } else {
        std::println("Failed to remove Drink {}.", *drink_id);
    }
}

void handleAddFridge(Manager& manager, const std::vector<std::string>& args) {
    if (args.size() != 1) {
        std::println("Usage: add-fridge");
        return;
    }

    Fridge fridge;
    uint64_t fridge_id = fridge.getId();
    manager.addFridge(std::move(fridge));
    std::println("Added Fridge {}.", fridge_id);
}

void handleRemoveFridge(Manager& manager, const std::vector<std::string>& args) {
    if (args.size() != 2) {
        std::println("Usage: remove-fridge <fridge id>");
        return;
    }

    auto fridge_id = parseUint64(args[1]);
    if (!fridge_id) {
        std::println("Invalid fridge id '{}'.", args[1]);
        return;
    }

    if (manager.removeFridgeById(*fridge_id)) {
        std::println("Removed Fridge {}.", *fridge_id);
    } else {
        std::println("Fridge {} not found.", *fridge_id);
    }
}

void handleStepTime(Manager& manager, const std::vector<std::string>& args) {
    if (args.size() > 2) {
        std::println("Usage: step-time [steps]");
        return;
    }

    uint64_t steps = 1;
    if (args.size() == 2) {
        auto parsed = parseUint64(args[1]);
        if (!parsed) {
            std::println("Invalid step count '{}'.", args[1]);
            return;
        }
        steps = *parsed;
    }

    for (uint64_t i = 0; i < steps; i++) {
        manager.stepTime();
    }
    std::println("Stepped time by {}.", steps);
}

} // namespace

int enterCli(Manager&& manager) {
    std::println("Welcome to cdmgr! 😃");
    printHelp();

    std::string line;
    while (true) {
        std::print("> ");
        std::fflush(stdout);

        if (!std::getline(std::cin, line)) {
            std::println("");
            break;
        }

        auto tokens = tokenize(line);
        if (!tokens) {
            std::println("Error: unclosed quote.");
            continue;
        }

        if (tokens->empty()) {
            continue;
        }

        const std::string& cmd = (*tokens)[0];

        if (cmd == "list-fridges") {
            handleListFridges(manager, *tokens);
        } else if (cmd == "list-drink-counts") {
            handleListDrinkCounts(manager, *tokens);
        } else if (cmd == "list-drinks") {
            handleListDrinks(manager, *tokens);
        } else if (cmd == "find-coldest") {
            handleFindColdest(manager, *tokens);
        } else if (cmd == "add-drink") {
            handleAddDrink(manager, *tokens);
        } else if (cmd == "remove-drink") {
            handleRemoveDrink(manager, *tokens);
        } else if (cmd == "add-fridge") {
            handleAddFridge(manager, *tokens);
        } else if (cmd == "remove-fridge") {
            handleRemoveFridge(manager, *tokens);
        } else if (cmd == "step-time") {
            handleStepTime(manager, *tokens);
        } else if (cmd == "help") {
            printHelp();
        } else if (cmd == "exit" || cmd == "quit") {
            break;
        } else {
            std::println("Unknown command '{}'. Type 'help' to see available commands.", cmd);
        }
    }

    return 0;
}
