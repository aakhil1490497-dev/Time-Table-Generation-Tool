#pragma once

#include "models.h"

#include <unordered_map>
#include <vector>

class Resolver {
public:
    bool hasAssignmentConflict(const Assignment &lhs, const Assignment &rhs) const;
    std::vector<Assignment> conflictingAssignments(const Assignment &candidate,
                                                   const std::vector<Assignment> &assignments) const;
    std::unordered_map<std::string, std::vector<std::string>>
    buildDependencyGraph(const std::vector<Assignment> &assignments) const;
};
