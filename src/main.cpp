#include <iostream>
#include <string>

#include "sis/cli.hpp"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        sis::print_usage(std::cerr);
        return 1;
    }

    const std::string command = argv[1];

    if (command == "--help" || command == "-h") {
        sis::print_usage(std::cout);
        return 0;
    }
    if (command == "--version" || command == "-v") {
        std::cout << "sis " << SIS_VERSION << "\n";
        return 0;
    }

    if (command == "add" || command == "list" || command == "update" || command == "delete") {
        // TODO: connect to PostgreSQL and run the command (week 3)
        std::cerr << "sis: '" << command << "' is not implemented yet\n";
        return 2;
    }

    std::cerr << "sis: unknown command '" << command << "'\n\n";
    sis::print_usage(std::cerr);
    return 1;
}
