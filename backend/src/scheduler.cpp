#include "scheduler.h"

#include <algorithm>
#include <iostream>
#include <unordered_set>

std::vector<SessionRequest> Scheduler::buildSessionRequests(const ProblemData &problem) const {
    std::vector<SessionRequest> requests;
    for (const auto &section : problem.sections) {
        for (const auto &subject : section.subjects) {
            for (int occurrence = 0; occurrence < subject.weeklyFrequency; ++occurrence) {
                SessionRequest request;
                request.section = section.name;
                request.subject = subject.name;
                request.type = subject.type;
                request.duration = subject.duration;
                request.priority = subject.priority;
                request.teacher = subject.teacher;
                request.occurrenceIndex = occurrence;
                request.id = section.name + "::" + subject.name + "::" + std::to_string(occurrence);
                requests.push_back(request);
            }
        }
    }

    std::sort(requests.begin(), requests.end(), [&](const SessionRequest &lhs, const SessionRequest &rhs) {
        if (lhs.priority != rhs.priority) {
            return lhs.priority > rhs.priority;
        }
        int lhsScore = estimateConstraintScore(lhs, problem);
        int rhsScore = estimateConstraintScore(rhs, problem);
        if (lhsScore != rhsScore) {
            return lhsScore < rhsScore;
        }
        return lhs.id < rhs.id;
    });
    return requests;
}

std::string Scheduler::roomTypeForRequest(const SessionRequest &request) const {
    return request.duration == 2 || request.type == "Lab" ? "lab" : "normal";
}

int Scheduler::estimateConstraintScore(const SessionRequest &request, const ProblemData &problem) const {
    Occupancy empty;
    return static_cast<int>(candidatePlacements(request, problem, empty).size());
}

std::vector<Scheduler::Placement>
Scheduler::candidatePlacements(const SessionRequest &request,
                               const ProblemData &problem,
                               const Occupancy &occupancy) const {
    std::vector<Placement> placements;
    const int totalDays = static_cast<int>(problem.workingDays.size());
    const int slotsPerDay = static_cast<int>(problem.timeSlots.size());
    const std::string requiredRoomType = roomTypeForRequest(request);

    for (int day = 0; day < totalDays; ++day) {
        for (int slot = 0; slot < slotsPerDay; ++slot) {
            if (request.duration == 2 && slot == slotsPerDay - 1) {
                continue;
            }
            for (const auto &room : problem.classrooms) {
                if (room.type != requiredRoomType) {
                    continue;
                }
                Placement placement{day, slot, room.id};
                if (canPlace(request, placement, problem, occupancy)) {
                    placements.push_back(placement);
                }
            }
        }
    }

    std::sort(placements.begin(), placements.end(), [](const Placement &lhs, const Placement &rhs) {
        if (lhs.day != rhs.day) {
            return lhs.day < rhs.day;
        }
        if (lhs.startSlot != rhs.startSlot) {
            return lhs.startSlot < rhs.startSlot;
        }
        return lhs.classroom < rhs.classroom;
    });
    return placements;
}

bool Scheduler::canPlace(const SessionRequest &request,
                         const Placement &placement,
                         const ProblemData &problem,
                         const Occupancy &occupancy) const {
    const int slotsPerDay = static_cast<int>(problem.timeSlots.size());
    const int endSlot = placement.startSlot + request.duration;
    if (endSlot > slotsPerDay) {
        return false;
    }

    auto teacherIt = std::find_if(problem.teachers.begin(), problem.teachers.end(),
                                  [&](const Teacher &teacher) { return teacher.name == request.teacher; });
    if (teacherIt == problem.teachers.end()) {
        return false;
    }

    for (int offset = 0; offset < request.duration; ++offset) {
        const int slot = placement.startSlot + offset;
        const int encoded = encodeSlot(placement.day, slot, slotsPerDay);
        if (teacherIt->availability.find(encoded) == teacherIt->availability.end()) {
            return false;
        }

        auto sectionBusyIt = occupancy.sectionBusy.find(request.section);
        if (sectionBusyIt != occupancy.sectionBusy.end() &&
            !sectionBusyIt->second[placement.day][slot].empty()) {
            return false;
        }

        auto teacherBusyIt = occupancy.teacherBusy.find(request.teacher);
        if (teacherBusyIt != occupancy.teacherBusy.end() &&
            !teacherBusyIt->second[placement.day][slot].empty()) {
            return false;
        }

        auto roomBusyIt = occupancy.roomBusy.find(placement.classroom);
        if (roomBusyIt != occupancy.roomBusy.end() &&
            !roomBusyIt->second[placement.day][slot].empty()) {
            return false;
        }
    }
    return true;
}

void Scheduler::occupy(const Assignment &assignment, Occupancy &occupancy, const ProblemData &problem) const {
    const int totalDays = static_cast<int>(problem.workingDays.size());
    const int slotsPerDay = static_cast<int>(problem.timeSlots.size());

    auto ensureGrid = [&](std::unordered_map<std::string, std::vector<std::vector<std::string>>> &grid,
                          const std::string &key) {
        if (grid.find(key) == grid.end()) {
            grid[key] = std::vector<std::vector<std::string>>(totalDays,
                                                              std::vector<std::string>(slotsPerDay));
        }
    };

    ensureGrid(occupancy.sectionBusy, assignment.section);
    ensureGrid(occupancy.teacherBusy, assignment.teacher);
    ensureGrid(occupancy.roomBusy, assignment.classroom);

    for (int offset = 0; offset < assignment.duration; ++offset) {
        const int slot = assignment.startSlot + offset;
        occupancy.sectionBusy[assignment.section][assignment.day][slot] = assignment.requestId;
        occupancy.teacherBusy[assignment.teacher][assignment.day][slot] = assignment.requestId;
        occupancy.roomBusy[assignment.classroom][assignment.day][slot] = assignment.requestId;
    }
}

void Scheduler::release(const Assignment &assignment, Occupancy &occupancy) const {
    for (int offset = 0; offset < assignment.duration; ++offset) {
        const int slot = assignment.startSlot + offset;
        occupancy.sectionBusy[assignment.section][assignment.day][slot].clear();
        occupancy.teacherBusy[assignment.teacher][assignment.day][slot].clear();
        occupancy.roomBusy[assignment.classroom][assignment.day][slot].clear();
    }
}

void Scheduler::backtrack(const ProblemData &problem,
                          const std::vector<SessionRequest> &requests,
                          std::size_t index,
                          Occupancy &occupancy,
                          std::vector<Assignment> &current,
                          std::vector<std::vector<Assignment>> &solutions,
                          long long &exploredStates) const {
    if (solutions.size() >= static_cast<std::size_t>(problem.alternativesRequested)) {
        return;
    }
    if (index == requests.size()) {
        solutions.push_back(current);
        return;
    }

    const SessionRequest &request = requests[index];
    std::vector<Placement> placements = candidatePlacements(request, problem, occupancy);
    ++exploredStates;

    for (const auto &placement : placements) {
        Assignment assignment;
        assignment.requestId = request.id;
        assignment.section = request.section;
        assignment.subject = request.subject;
        assignment.type = request.type;
        assignment.teacher = request.teacher;
        assignment.classroom = placement.classroom;
        assignment.duration = request.duration;
        assignment.day = placement.day;
        assignment.startSlot = placement.startSlot;

        occupy(assignment, occupancy, problem);
        current.push_back(assignment);
        backtrack(problem, requests, index + 1, occupancy, current, solutions, exploredStates);
        current.pop_back();
        release(assignment, occupancy);

        if (solutions.size() >= static_cast<std::size_t>(problem.alternativesRequested)) {
            return;
        }
    }
}

ScheduleResult Scheduler::generate(const ProblemData &problem) const {
    const long long started = nowMs();
    ScheduleResult result;

    std::vector<SessionRequest> requests = buildSessionRequests(problem);
    Occupancy occupancy;
    std::vector<Assignment> current;
    backtrack(problem, requests, 0, occupancy, current, result.alternatives, result.exploredStates);

    result.success = !result.alternatives.empty();
    if (result.success) {
        Resolver resolver;
        result.conflictGraph = resolver.buildDependencyGraph(result.alternatives.front());
        result.message = "Generated valid timetable alternatives using CSP backtracking.";
    } else {
        result.message = "No valid timetable satisfies the current constraints.";
    }
    result.runtimeMs = nowMs() - started;

    std::cout << "Time Complexity (worst case): O(P^N), where N is number of sessions and P is placements per session.\n";
    std::cout << "Space Complexity (worst case): O(N + D*S*(T+R+C)) for recursion stack and occupancy grids.\n";

    return result;
}
