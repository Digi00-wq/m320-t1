#include "cli.hpp"

using namespace afo;

int main(int argc, char** argv) {
    std::optional<Cli> cli = Cli::create(argc, argv);

    if (!cli)
        return 1;

    std::unique_ptr<CliOperation> operation = cli->getOperation();

    if (!operation)
        return 1;

    if (!operation->execute())
        return 1;

    return 0;
}
