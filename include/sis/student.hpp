#ifndef SIS_STUDENT_HPP
#define SIS_STUDENT_HPP

#include <string>

namespace sis {

struct Student {
    std::string id;
    std::string name;
    std::string surname;
    std::string dept;
    std::string email;
};

}  // namespace sis

#endif  // SIS_STUDENT_HPP
