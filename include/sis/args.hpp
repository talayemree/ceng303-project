#ifndef SIS_ARGS_HPP
#define SIS_ARGS_HPP

#include <map>
#include <set>
#include <string>
#include <vector>

namespace sis {

using Options = std::map<std::string, std::string>;

// Parses "--key value" pairs, e.g. {"--id", "1", "--name", "Ali"}.
// Throws std::invalid_argument for unknown/duplicate keys or missing values.
Options parse_options(const std::vector<std::string>& args, const std::set<std::string>& allowed);

}  // namespace sis

#endif  // SIS_ARGS_HPP
