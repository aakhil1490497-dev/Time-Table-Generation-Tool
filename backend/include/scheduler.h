#pragma once

#include "models.h"
#include "resolver.h"

#include <optional>
#include <unordered_map>
#include <vector>

class Scheduler {
public:
    ScheduleResult generate(const ProblemData &problem) const;

private:
    struct Placement {
        int day = 0;
        int startSlot = 0;
        std::string classroom;
    };

    struct Occupancy {
        std::unordered_map<std::string, std::vector<std::vector<std::string>>> sectionBusy;
        std::unordered_map<std::string, std::vector<std::vector<std::string>>> teacherBusy;
        std::unordered_map<std::string, std::vector<std::vector<std::string>>> roomBusy;
    };

    std::vector<SessionRequest> buildSessionRequests(const ProblemData &problem) const;
    std::vector<Placement> candidatePlacements(const SessionRequest &request,
                                               const ProblemData &problem,
                                               const Occupancy &occupancy) const;
    bool canPlace(const SessionRequest &request,
                  const Placement &placement,
                  const ProblemData &problem,
                  const Occupancy &occupancy) const;
    void occupy(const Assignment &assignment, Occupancy &occupancy, const ProblemData &problem) const;
    void release(const Assignment &assignment, Occupancy &occupancy) const;
    int estimateConstraintScore(const SessionRequest &request, const ProblemData &problem) const;
    void backtrack(const ProblemData &problem,
                   const std::vector<SessionRequest> &requests,
                   std::size_t index,
                   Occupancy &occupancy,
                   std::vector<Assignment> &current,
                   std::vector<std::vector<Assignment>> &solutions,
                   long long &exploredStates) const;
    std::string roomTypeForRequest(const SessionRequest &request) const;
};
