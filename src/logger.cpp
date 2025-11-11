#include "logger.h"
#include <fstream>
#include <iomanip>
#include <ctime>

const std::string Logger::LOG_FILE = "../data/results.txt";

void Logger::logResults(const std::string& algorithm,
                       const std::vector<Process>& processes,
                       const std::vector<GanttSegment>& ganttChart,
                       double avgWaitingTime,
                       double avgTurnaroundTime) {
    std::ofstream file(LOG_FILE, std::ios::app);
    
    if (!file.is_open()) {
        return;
    }
    
    // Get current time
    time_t now = time(0);
    char* dt = ctime(&now);
    
    file << "========================================\n";
    file << "Simulation Time: " << dt;
    file << "Algorithm: " << algorithm << "\n";
    file << "========================================\n\n";
    
    // Process details
    file << "Process Details:\n";
    file << std::left << std::setw(10) << "PID"
         << std::setw(15) << "Name"
         << std::setw(12) << "Arrival"
         << std::setw(12) << "Burst"
         << std::setw(12) << "Priority"
         << std::setw(15) << "Completion"
         << std::setw(15) << "Turnaround"
         << std::setw(12) << "Waiting" << "\n";
    file << std::string(100, '-') << "\n";
    
    for (const auto& p : processes) {
        file << std::left << std::setw(10) << p.pid
             << std::setw(15) << p.name
             << std::setw(12) << p.arrivalTime
             << std::setw(12) << p.burstTime
             << std::setw(12) << p.priority
             << std::setw(15) << p.completionTime
             << std::setw(15) << p.turnaroundTime
             << std::setw(12) << p.waitingTime << "\n";
    }
    
    file << "\n";
    
    // Gantt Chart
    file << "Gantt Chart:\n";
    for (const auto& segment : ganttChart) {
        file << "[" << segment.processName << ": "
             << segment.startTime << "-" << segment.endTime << "] ";
    }
    file << "\n\n";
    
    // Metrics
    file << "Performance Metrics:\n";
    file << "Average Waiting Time: " << std::fixed << std::setprecision(2)
         << avgWaitingTime << " ms\n";
    file << "Average Turnaround Time: " << std::fixed << std::setprecision(2)
         << avgTurnaroundTime << " ms\n";
    file << "\n\n";
    
    file.close();
}

void Logger::clearLogFile() {
    std::ofstream file(LOG_FILE, std::ios::trunc);
    file.close();
}