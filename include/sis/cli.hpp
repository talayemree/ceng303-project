#ifndef SIS_CLI_HPP
#define SIS_CLI_HPP

#include <ostream>

#ifndef SIS_VERSION
#define SIS_VERSION "0.0.0"
#endif

namespace sis {

inline void print_usage(std::ostream& out) {
    out << "Student Information System v" << SIS_VERSION << "\n\n"
        << "Usage:\n"
        << "  sis add    --id <id> --name <name> --surname <surname> --dept <dept> --email <email>\n"
        << "  sis list\n"
        << "  sis update --id <id> [--name ..] [--surname ..] [--dept ..] [--email ..]\n"
        << "  sis delete --id <id>\n"
        << "  sis --help | --version\n";
}

}  // namespace sis

#endif  // SIS_CLI_HPP
