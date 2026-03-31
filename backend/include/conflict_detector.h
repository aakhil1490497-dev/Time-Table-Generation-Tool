#pragma once

#include "models.h"

#include <unordered_map>
#include <vector>

class ConflictDetector {
public:
    std::unordered_map<std::string, std::vector<std::string>>
    buildAssignmentGraph(const std::vector<Assignment> &assignments) const;
};
