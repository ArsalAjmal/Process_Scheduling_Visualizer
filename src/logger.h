#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <vector>
#include "process.h"

class Logger {
public:
    static void logResults(const std::string& algorithm,
                          const std::vector<Process>& processes,
                          const std::vector<GanttSegment>& ganttChart,
                          double avgWaitingTime,
                          double avgTurnaroundTime);
    
    static void clearLogFile();
    
private:
    static const std::string LOG_FILE;
};

#endif