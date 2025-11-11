#ifndef PROCESS_H
#define PROCESS_H

#include <string>

struct Process {
    int pid;                    // Process ID
    std::string name;           // Process name
    int arrivalTime;           // Arrival time
    int burstTime;             // CPU burst time
    int priority;              // Priority (lower value = higher priority)
    int remainingTime;         // Remaining burst time (for RR)
    int completionTime;        // Completion time
    int turnaroundTime;        // Turnaround time
    int waitingTime;           // Waiting time
    int startTime;             // First execution time
    bool isCompleted;          // Completion status
    
    Process() : pid(0), name(""), arrivalTime(0), burstTime(0), priority(0),
                remainingTime(0), completionTime(0), turnaroundTime(0),
                waitingTime(0), startTime(-1), isCompleted(false) {}
    
    Process(int id, std::string n, int at, int bt, int pr)
        : pid(id), name(n), arrivalTime(at), burstTime(bt), priority(pr),
          remainingTime(bt), completionTime(0), turnaroundTime(0),
          waitingTime(0), startTime(-1), isCompleted(false) {}
};

struct GanttSegment {
    int processId;
    std::string processName;
    int startTime;
    int endTime;
    
    GanttSegment(int pid, std::string name, int start, int end)
        : processId(pid), processName(name), startTime(start), endTime(end) {}
};

#endif