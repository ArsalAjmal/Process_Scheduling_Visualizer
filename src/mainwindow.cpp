#include "mainwindow.h"
#include "logger.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QPainter>
#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QThread>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), scheduler(new Scheduler()),
      schedulerThread(nullptr), isRunning(false), isPaused(false),
      processIdCounter(1) {
    setupUI();
    Logger::clearLogFile();
}

MainWindow::~MainWindow() {
    if (schedulerThread && schedulerThread->joinable()) {
        schedulerThread->join();
    }
    delete schedulerThread;
    delete scheduler;
}

void MainWindow::setupUI() {
    setWindowTitle("CPU Scheduler Simulator");
    setMinimumSize(1200, 800);
    
    QWidget* centralWidget = new QWidget(this);
    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    
    // Control Panel
    QGroupBox* controlGroup = new QGroupBox("Control Panel");
    QHBoxLayout* controlLayout = new QHBoxLayout();
    
    algorithmCombo = new QComboBox();
    algorithmCombo->addItem("First Come First Serve (FCFS)");
    algorithmCombo->addItem("Shortest Job First (SJF)");
    algorithmCombo->addItem("Round Robin (RR)");
    algorithmCombo->addItem("Priority Scheduling");
    connect(algorithmCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onAlgorithmChanged);
    
    timeQuantumSpin = new QSpinBox();
    timeQuantumSpin->setRange(1, 100);
    timeQuantumSpin->setValue(2);
    timeQuantumSpin->setPrefix("Time Quantum: ");
    timeQuantumSpin->setEnabled(false);
    
    startButton = new QPushButton("Start");
    connect(startButton, &QPushButton::clicked, this, &MainWindow::onStartSimulation);
    
    pauseButton = new QPushButton("Pause");
    pauseButton->setEnabled(false);
    connect(pauseButton, &QPushButton::clicked, this, &MainWindow::onPauseSimulation);
    
    resetButton = new QPushButton("Reset");
    connect(resetButton, &QPushButton::clicked, this, &MainWindow::onResetSimulation);
    
    controlLayout->addWidget(algorithmCombo);
    controlLayout->addWidget(timeQuantumSpin);
    controlLayout->addWidget(startButton);
    controlLayout->addWidget(pauseButton);
    controlLayout->addWidget(resetButton);
    controlGroup->setLayout(controlLayout);
    
    // Process Table
    QGroupBox* processGroup = new QGroupBox("Process Management");
    QVBoxLayout* processLayout = new QVBoxLayout();
    
    setupProcessTable();
    
    QHBoxLayout* buttonLayout = new QHBoxLayout();
    addButton = new QPushButton("Add Process");
    removeButton = new QPushButton("Remove Process");
    connect(addButton, &QPushButton::clicked, this, &MainWindow::onAddProcess);
    connect(removeButton, &QPushButton::clicked, this, &MainWindow::onRemoveProcess);
    
    buttonLayout->addWidget(addButton);
    buttonLayout->addWidget(removeButton);
    
    processLayout->addWidget(processTable);
    processLayout->addLayout(buttonLayout);
    processGroup->setLayout(processLayout);
    
    // Gantt Chart
    QGroupBox* ganttGroup = new QGroupBox("Gantt Chart");
    QVBoxLayout* ganttLayout = new QVBoxLayout();
    
    ganttScene = new QGraphicsScene();
    ganttView = new QGraphicsView(ganttScene);
    ganttView->setMinimumHeight(200);
    
    ganttLayout->addWidget(ganttView);
    ganttGroup->setLayout(ganttLayout);
    
    // Metrics
    QGroupBox* metricsGroup = new QGroupBox("Performance Metrics");
    QVBoxLayout* metricsLayout = new QVBoxLayout();
    
    avgWaitingLabel = new QLabel("Average Waiting Time: 0.00 ms");
    avgTurnaroundLabel = new QLabel("Average Turnaround Time: 0.00 ms");
    
    metricsLayout->addWidget(avgWaitingLabel);
    metricsLayout->addWidget(avgTurnaroundLabel);
    metricsGroup->setLayout(metricsLayout);
    
    // Log
    QGroupBox* logGroup = new QGroupBox("Simulation Log");
    QVBoxLayout* logLayout = new QVBoxLayout();
    
    logText = new QTextEdit();
    logText->setReadOnly(true);
    logText->setMaximumHeight(150);
    
    logLayout->addWidget(logText);
    logGroup->setLayout(logLayout);
    
    // Add all to main layout
    mainLayout->addWidget(controlGroup);
    mainLayout->addWidget(processGroup);
    mainLayout->addWidget(ganttGroup);
    mainLayout->addWidget(metricsGroup);
    mainLayout->addWidget(logGroup);
    
    setCentralWidget(centralWidget);
}

void MainWindow::setupProcessTable() {
    processTable = new QTableWidget(0, 5);
    processTable->setHorizontalHeaderLabels({"PID", "Name", "Arrival Time", "Burst Time", "Priority"});
    processTable->horizontalHeader()->setStretchLastSection(true);
    processTable->setEditTriggers(QAbstractItemView::DoubleClicked);
}

void MainWindow::onAddProcess() {
    int row = processTable->rowCount();
    processTable->insertRow(row);
    
    processTable->setItem(row, 0, new QTableWidgetItem(QString::number(processIdCounter)));
    processTable->setItem(row, 1, new QTableWidgetItem("P" + QString::number(processIdCounter)));
    processTable->setItem(row, 2, new QTableWidgetItem("0"));
    processTable->setItem(row, 3, new QTableWidgetItem("5"));
    processTable->setItem(row, 4, new QTableWidgetItem("1"));
    
    processIdCounter++;
}

void MainWindow::onRemoveProcess() {
    int currentRow = processTable->currentRow();
    if (currentRow >= 0) {
        processTable->removeRow(currentRow);
    }
}

void MainWindow::onStartSimulation() {
    if (processTable->rowCount() == 0) {
        QMessageBox::warning(this, "Warning", "Please add processes first!");
        return;
    }
    
    // Read processes from table
    processes.clear();
    for (int i = 0; i < processTable->rowCount(); i++) {
        int pid = processTable->item(i, 0)->text().toInt();
        std::string name = processTable->item(i, 1)->text().toStdString();
        int arrival = processTable->item(i, 2)->text().toInt();
        int burst = processTable->item(i, 3)->text().toInt();
        int priority = processTable->item(i, 4)->text().toInt();
        
        processes.emplace_back(pid, name, arrival, burst, priority);
    }
    
    isRunning = true;
    startButton->setEnabled(false);
    pauseButton->setEnabled(true);
    
    logText->append("Simulation started with " + 
                   QString::number(processes.size()) + " processes...");
    
    // Run scheduler in separate thread
    if (schedulerThread && schedulerThread->joinable()) {
        schedulerThread->join();
    }
    delete schedulerThread;
    schedulerThread = new std::thread(&MainWindow::runScheduler, this);
}

void MainWindow::onPauseSimulation() {
    isPaused = !isPaused;
    pauseButton->setText(isPaused ? "Resume" : "Pause");
}

void MainWindow::onResetSimulation() {
    isRunning = false;
    isPaused = false;
    
    if (schedulerThread && schedulerThread->joinable()) {
        schedulerThread->join();
    }
    
    scheduler->reset();
    ganttScene->clear();
    
    avgWaitingLabel->setText("Average Waiting Time: 0.00 ms");
    avgTurnaroundLabel->setText("Average Turnaround Time: 0.00 ms");
    logText->clear();
    
    startButton->setEnabled(true);
    pauseButton->setEnabled(false);
    pauseButton->setText("Pause");
}

void MainWindow::onAlgorithmChanged(int index) {
    timeQuantumSpin->setEnabled(index == 2); // Enable for Round Robin
}

void MainWindow::runScheduler() {
    int algorithm = algorithmCombo->currentIndex();
    std::string algoName;
    
    switch (algorithm) {
        case 0:
            scheduler->scheduleFCFS(processes);
            algoName = "FCFS";
            break;
        case 1:
            scheduler->scheduleSJF(processes);
            algoName = "SJF";
            break;
        case 2:
            scheduler->scheduleRoundRobin(processes, timeQuantumSpin->value());
            algoName = "Round Robin";
            break;
        case 3:
            scheduler->schedulePriority(processes);
            algoName = "Priority";
            break;
    }
    
    // Update UI in main thread
    QMetaObject::invokeMethod(this, [this, algoName]() {
        updateGanttChart();
        updateMetrics();
        logText->append("Simulation completed using " + QString::fromStdString(algoName));
        startButton->setEnabled(true);
        pauseButton->setEnabled(false);
    });
    
    // Log results
    Logger::logResults(algoName, processes, scheduler->getGanttChart(),
                      scheduler->getAverageWaitingTime(),
                      scheduler->getAverageTurnaroundTime());
}

void MainWindow::updateGanttChart() {
    ganttScene->clear();
    
    const auto& ganttChart = scheduler->getGanttChart();
    if (ganttChart.empty()) return;
    
    const int blockHeight = 40;
    const int yPos = 50;
    const int scale = 30; // pixels per time unit
    
    QColor colors[] = {Qt::blue, Qt::green, Qt::red, Qt::cyan, Qt::magenta, Qt::yellow};
    
    for (size_t i = 0; i < ganttChart.size(); i++) {
        const auto& segment = ganttChart[i];
        int width = (segment.endTime - segment.startTime) * scale;
        int x = segment.startTime * scale;
        
        QColor color = colors[segment.processId % 6];
        
        QGraphicsRectItem* rect = ganttScene->addRect(x, yPos, width, blockHeight,
                                                      QPen(Qt::black), QBrush(color));
        
        QGraphicsTextItem* text = ganttScene->addText(QString::fromStdString(segment.processName));
        text->setPos(x + width/2 - 10, yPos + 10);
        
        // Time labels
        QGraphicsTextItem* startText = ganttScene->addText(QString::number(segment.startTime));
        startText->setPos(x - 5, yPos + blockHeight + 5);
    }
    
    // Add final time
    const auto& lastSegment = ganttChart.back();
    QGraphicsTextItem* endText = ganttScene->addText(QString::number(lastSegment.endTime));
    endText->setPos(lastSegment.endTime * scale - 5, yPos + blockHeight + 5);
    
    ganttView->fitInView(ganttScene->sceneRect(), Qt::KeepAspectRatio);
}

void MainWindow::updateMetrics() {
    avgWaitingLabel->setText(QString("Average Waiting Time: %1 ms")
                            .arg(scheduler->getAverageWaitingTime(), 0, 'f', 2));
    avgTurnaroundLabel->setText(QString("Average Turnaround Time: %1 ms")
                               .arg(scheduler->getAverageTurnaroundTime(), 0, 'f', 2));
}