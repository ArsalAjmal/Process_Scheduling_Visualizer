#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <vector>
#include <queue>
#include <memory>
#include <mutex>
#include <semaphore.h>
#include "process.h"

class Scheduler {
public:
    Scheduler();
    ~Scheduler();
    
    // Scheduling algorithms
    void scheduleFCFS(std::vector<Process>& processes);
    void scheduleSJF(std::vector<Process>& processes);
    void scheduleRoundRobin(std::vector<Process>& processes, int timeQuantum);
    void schedulePriority(std::vector<Process>& processes);
    
    // Getters
    std::vector<GanttSegment> getGanttChart() const { return ganttChart; }
    double getAverageWaitingTime() const { return avgWaitingTime; }
    double getAverageTurnaroundTime() const { return avgTurnaroundTime; }
    
    // Utility
    void calculateMetrics(std::vector<Process>& processes);
    void reset();
    
private:
    std::vector<GanttSegment> ganttChart;
    double avgWaitingTime;
    double avgTurnaroundTime;
    
    // Synchronization
    std::mutex schedulerMutex;
    sem_t* semaphore;
    
    // Helper functions
    void addToGanttChart(int pid, const std::string& name, int start, int end);
    int findShortestJob(const std::vector<Process>& processes, int currentTime);
    int findHighestPriority(const std::vector<Process>& processes, int currentTime);
};

#endif