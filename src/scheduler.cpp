#include "scheduler.h"
#include <algorithm>
#include <climits>
#include <fcntl.h>
#include <unistd.h>

Scheduler::Scheduler() : avgWaitingTime(0), avgTurnaroundTime(0) {
    // Initialize semaphore
    semaphore = sem_open("/scheduler_sem", O_CREAT, 0644, 1);
    if (semaphore == SEM_FAILED) {
        throw std::runtime_error("Failed to create semaphore");
    }
}

Scheduler::~Scheduler() {
    sem_close(semaphore);
    sem_unlink("/scheduler_sem");
}

void Scheduler::scheduleFCFS(std::vector<Process>& processes) {
    std::lock_guard<std::mutex> lock(schedulerMutex);
    sem_wait(semaphore);
    
    reset();
    
    // Sort by arrival time
    std::sort(processes.begin(), processes.end(),
              [](const Process& a, const Process& b) {
                  return a.arrivalTime < b.arrivalTime;
              });
    
    int currentTime = 0;
    
    for (auto& process : processes) {
        if (currentTime < process.arrivalTime) {
            currentTime = process.arrivalTime;
        }
        
        process.startTime = currentTime;
        process.completionTime = currentTime + process.burstTime;
        currentTime = process.completionTime;
        process.isCompleted = true;
        
        addToGanttChart(process.pid, process.name,
                       process.startTime, process.completionTime);
    }
    
    calculateMetrics(processes);
    sem_post(semaphore);
}

void Scheduler::scheduleSJF(std::vector<Process>& processes) {
    std::lock_guard<std::mutex> lock(schedulerMutex);
    sem_wait(semaphore);
    
    reset();
    
    // Reset completion status
    for (auto& p : processes) {
        p.isCompleted = false;
    }
    
    int currentTime = 0;
    int completed = 0;
    int n = processes.size();
    
    while (completed < n) {
        int idx = findShortestJob(processes, currentTime);
        
        if (idx == -1) {
            currentTime++;
            continue;
        }
        
        Process& process = processes[idx];
        
        if (currentTime < process.arrivalTime) {
            currentTime = process.arrivalTime;
        }
        
        process.startTime = currentTime;
        process.completionTime = currentTime + process.burstTime;
        process.isCompleted = true;
        currentTime = process.completionTime;
        completed++;
        
        addToGanttChart(process.pid, process.name,
                       process.startTime, process.completionTime);
    }
    
    calculateMetrics(processes);
    sem_post(semaphore);
}

void Scheduler::scheduleRoundRobin(std::vector<Process>& processes, int timeQuantum) {
    std::lock_guard<std::mutex> lock(schedulerMutex);
    sem_wait(semaphore);
    
    reset();
    
    // Reset remaining times
    for (auto& p : processes) {
        p.remainingTime = p.burstTime;
        p.isCompleted = false;
    }
    
    std::queue<int> readyQueue;
    int currentTime = 0;
    int completed = 0;
    int n = processes.size();
    std::vector<bool> inQueue(n, false);
    
    // Add processes that arrive at time 0
    for (int i = 0; i < n; i++) {
        if (processes[i].arrivalTime <= currentTime) {
            readyQueue.push(i);
            inQueue[i] = true;
        }
    }
    
    while (completed < n) {
        if (readyQueue.empty()) {
            currentTime++;
            for (int i = 0; i < n; i++) {
                if (!inQueue[i] && processes[i].arrivalTime <= currentTime && !processes[i].isCompleted) {
                    readyQueue.push(i);
                    inQueue[i] = true;
                }
            }
            continue;
        }
        
        int idx = readyQueue.front();
        readyQueue.pop();
        inQueue[idx] = false;
        Process& process = processes[idx];
        
        if (process.startTime == -1) {
            process.startTime = currentTime;
        }
        
        int execTime = std::min(timeQuantum, process.remainingTime);
        int startExec = currentTime;
        
        process.remainingTime -= execTime;
        currentTime += execTime;
        
        addToGanttChart(process.pid, process.name, startExec, currentTime);
        
        // Add newly arrived processes
        for (int i = 0; i < n; i++) {
            if (!inQueue[i] && processes[i].arrivalTime <= currentTime && 
                !processes[i].isCompleted && i != idx) {
                readyQueue.push(i);
                inQueue[i] = true;
            }
        }
        
        if (process.remainingTime == 0) {
            process.completionTime = currentTime;
            process.isCompleted = true;
            completed++;
        } else {
            readyQueue.push(idx);
            inQueue[idx] = true;
        }
    }
    
    calculateMetrics(processes);
    sem_post(semaphore);
}

void Scheduler::schedulePriority(std::vector<Process>& processes) {
    std::lock_guard<std::mutex> lock(schedulerMutex);
    sem_wait(semaphore);
    
    reset();
    
    // Reset completion status
    for (auto& p : processes) {
        p.isCompleted = false;
    }
    
    int currentTime = 0;
    int completed = 0;
    int n = processes.size();
    
    while (completed < n) {
        int idx = findHighestPriority(processes, currentTime);
        
        if (idx == -1) {
            currentTime++;
            continue;
        }
        
        Process& process = processes[idx];
        
        if (currentTime < process.arrivalTime) {
            currentTime = process.arrivalTime;
        }
        
        process.startTime = currentTime;
        process.completionTime = currentTime + process.burstTime;
        process.isCompleted = true;
        currentTime = process.completionTime;
        completed++;
        
        addToGanttChart(process.pid, process.name,
                       process.startTime, process.completionTime);
    }
    
    calculateMetrics(processes);
    sem_post(semaphore);
}

void Scheduler::calculateMetrics(std::vector<Process>& processes) {
    double totalWaitingTime = 0;
    double totalTurnaroundTime = 0;
    
    for (auto& process : processes) {
        process.turnaroundTime = process.completionTime - process.arrivalTime;
        process.waitingTime = process.turnaroundTime - process.burstTime;
        
        totalTurnaroundTime += process.turnaroundTime;
        totalWaitingTime += process.waitingTime;
    }
    
    int n = processes.size();
    avgTurnaroundTime = totalTurnaroundTime / n;
    avgWaitingTime = totalWaitingTime / n;
}

void Scheduler::reset() {
    ganttChart.clear();
    avgWaitingTime = 0;
    avgTurnaroundTime = 0;
}

void Scheduler::addToGanttChart(int pid, const std::string& name, int start, int end) {
    ganttChart.emplace_back(pid, name, start, end);
}

int Scheduler::findShortestJob(const std::vector<Process>& processes, int currentTime) {
    int minBurst = INT_MAX;
    int idx = -1;
    
    for (size_t i = 0; i < processes.size(); i++) {
        if (!processes[i].isCompleted &&
            processes[i].arrivalTime <= currentTime &&
            processes[i].burstTime < minBurst) {
            minBurst = processes[i].burstTime;
            idx = i;
        }
    }
    
    return idx;
}

int Scheduler::findHighestPriority(const std::vector<Process>& processes, int currentTime) {
    int highestPriority = INT_MAX;
    int idx = -1;
    
    for (size_t i = 0; i < processes.size(); i++) {
        if (!processes[i].isCompleted &&
            processes[i].arrivalTime <= currentTime &&
            processes[i].priority < highestPriority) {
            highestPriority = processes[i].priority;
            idx = i;
        }
    }
    
    return idx;
}