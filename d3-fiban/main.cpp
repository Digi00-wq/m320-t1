#include "cli.hpp"

#include "manager.hpp"

int main() {

    Manager manager;

    return enterCli(std::move(manager));
}
