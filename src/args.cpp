#include "sis/args.hpp"

#include <stdexcept>

namespace sis {

Options parse_options(const std::vector<std::string>& args, const std::set<std::string>& allowed) {
    Options opts;

    for (std::size_t i = 0; i < args.size(); i += 2) {
        const std::string& arg = args[i];
        if (arg.rfind("--", 0) != 0 || arg.size() == 2) {
            throw std::invalid_argument("expected an option like --id, got '" + arg + "'");
        }

        const std::string key = arg.substr(2);
        if (allowed.count(key) == 0) {
            throw std::invalid_argument("unknown option '" + arg + "'");
        }
        if (opts.count(key) != 0) {
            throw std::invalid_argument("option '" + arg + "' given twice");
        }
        if (i + 1 >= args.size() || args[i + 1].rfind("--", 0) == 0) {
            throw std::invalid_argument("option '" + arg + "' needs a value");
        }
        opts[key] = args[i + 1];
    }
    return opts;
}

}  // namespace sis
