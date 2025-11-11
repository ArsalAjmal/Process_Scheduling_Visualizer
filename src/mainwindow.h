#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidget>
#include <QComboBox>
#include <QSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QTextEdit>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <vector>
#include <thread>
#include "process.h"
#include "scheduler.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onAddProcess();
    void onRemoveProcess();
    void onStartSimulation();
    void onPauseSimulation();
    void onResetSimulation();
    void onAlgorithmChanged(int index);

private:
    void setupUI();
    void setupProcessTable();
    void updateGanttChart();
    void updateMetrics();
    void runScheduler();
    
    // UI Components
    QTableWidget* processTable;
    QComboBox* algorithmCombo;
    QSpinBox* timeQuantumSpin;
    QPushButton* addButton;
    QPushButton* removeButton;
    QPushButton* startButton;
    QPushButton* pauseButton;
    QPushButton* resetButton;
    QLabel* avgWaitingLabel;
    QLabel* avgTurnaroundLabel;
    QGraphicsView* ganttView;
    QGraphicsScene* ganttScene;
    QTextEdit* logText;
    
    // Data
    std::vector<Process> processes;
    Scheduler* scheduler;
    std::thread* schedulerThread;
    bool isRunning;
    bool isPaused;
    int processIdCounter;
};

#endif // MAINWINDOW_H