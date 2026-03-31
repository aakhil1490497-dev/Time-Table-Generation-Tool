#pragma once

#include <chrono>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct Timeslot {
    int day = 0;
    int slot = 0;
};

struct Teacher {
    std::string name;
    std::unordered_set<int> availability;
};

struct Subject {
    std::string name;
    std::string type;
    int weeklyFrequency = 0;
    int duration = 1;
    int priority = 1;
    std::string teacher;
};

struct Section {
    std::string name;
    std::vector<Subject> subjects;
};

struct Classroom {
    std::string id;
    std::string type;
};

struct SessionRequest {
    std::string id;
    std::string section;
    std::string subject;
    std::string type;
    int duration = 1;
    int priority = 1;
    std::string teacher;
    int occurrenceIndex = 0;
};

struct Assignment {
    std::string requestId;
    std::string section;
    std::string subject;
    std::string type;
    std::string teacher;
    std::string classroom;
    int duration = 1;
    int day = 0;
    int startSlot = 0;
};

struct MoveRequest {
    std::string section;
    int fromDay = 0;
    int fromSlot = 0;
    int toDay = 0;
    int toSlot = 0;
};

struct ProblemData {
    std::vector<std::string> workingDays;
    std::vector<std::string> timeSlots;
    std::vector<Classroom> classrooms;
    std::vector<Teacher> teachers;
    std::vector<Section> sections;
    int alternativesRequested = 2;
    std::vector<Assignment> currentTimetable;
    bool hasCurrentTimetable = false;
};

struct ScheduleResult {
    bool success = false;
    std::vector<std::vector<Assignment>> alternatives;
    std::unordered_map<std::string, std::vector<std::string>> conflictGraph;
    long long exploredStates = 0;
    long long runtimeMs = 0;
    std::string message;
};

struct RescheduleResult {
    bool success = false;
    std::vector<Assignment> updatedAssignments;
    std::vector<std::unordered_map<std::string, std::string>> changes;
    int totalChangedSlots = 0;
    std::unordered_map<std::string, std::vector<std::string>> affectedGraph;
    long long exploredStates = 0;
    long long runtimeMs = 0;
    std::string message;
};

inline int encodeSlot(int day, int slot, int slotsPerDay) {
    return day * slotsPerDay + slot;
}

inline long long nowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}
