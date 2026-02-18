#include <vector>
#include <string>
#include <sstream>
#include <iostream>
#include <cmath>
#include <pthread.h>
#include <queue>
#include <iomanip>
#include <algorithm>

struct task
{
    std::string taskName;
    int WCET;
    int period;
    int initialWCET;
    int remainingWCET;

    void resetWCET()
    {
        WCET = initialWCET;
    }

    bool operator<(const task &other) const
    {
        // Compare based on the period value first
        if (period != other.period)
        {
            return period < other.period; // smaller period has higher priority
        }
        else
        {
            // If periods are equal, compare based on the char value
            return taskName < other.taskName;
        }
    }
};

struct TaskInterval
{
    std::string task_name;
    int start_time;
    int end_time;
    bool interrupted;

    TaskInterval() = default;
    TaskInterval(const std::string tName, int sTime, int eTime, bool interrupted = false)
    {
        task_name = tName;
        start_time = sTime;
        end_time = eTime;
    }
};

struct ThreadData
{
    std::vector<task> tasks;
    std::string input;
    int cpuid, totalthreads;
    int *turn;
    double utilization;
    int hyperperiod;
    bool scheduleable;

    pthread_mutex_t *mutex;
    pthread_mutex_t *hyperspace_mutex;
    pthread_cond_t *condition;

    ThreadData() = default;
    ThreadData(std::string &line, int cpu, int *t, pthread_mutex_t *bsem, pthread_mutex_t *bsem2, pthread_cond_t *cond)
    {
        input = line;
        cpuid = cpu;
        turn = t;
        mutex = bsem;
        hyperspace_mutex = bsem2;
        condition = cond;
    }
};

std::string createSchedulingDiagram(std::vector<task> taskV, int hyperperiod)
{
    std::stringstream scheduling_diagram;  // holds output
    std::sort(taskV.begin(), taskV.end()); // sorts priority based on period using operator<

    std::vector<TaskInterval> taskIntervals;
    std::string currentTaskName = ""; // tracks task name
    int currentTaskCount = 0;         //

    // main loop iterating over ticks
    for (int tick = 0; tick < hyperperiod; tick++)
    {
        bool scheduled = false;
        // first loop through tasks
        for (auto &task : taskV)
        {
            if (tick % task.period == 0 && tick != 0)
            {                     // check if task's period divides current tick cleanly to see if task's next cycle begins
                task.resetWCET(); // reset task's WCET value to intialWCET value
                for (auto &interval : taskIntervals)
                {
                    interval.interrupted = true; // mark all task intervals as interrupted
                }
            }
        }
        // second loop through tasks
        for (auto &task : taskV)
        {
            if (tick % task.period == 0)
            { // checks priority to find next task for each tick
                task.resetWCET();
            }

            if (task.WCET > 0)
            {
                if (currentTaskName != task.taskName)
                {
                    if (currentTaskCount > 0)
                    {
                        scheduling_diagram << currentTaskName << "(" << currentTaskCount << "), ";
                    }
                    currentTaskName = task.taskName;
                    currentTaskCount = 1;
                }
                else
                {
                    currentTaskCount++;
                }

                taskIntervals.push_back(TaskInterval(task.taskName, tick, tick + 1));
                task.WCET--; // widen the interval by incrementing the end value
                scheduled = true;
                break; // break to return to main loop
            }
        }

        if (!scheduled)
        {
            if (currentTaskName != "Idle")
            {
                if (currentTaskCount > 0)
                {
                    scheduling_diagram << currentTaskName << "(" << currentTaskCount << "), ";
                }
                currentTaskName = "Idle";
                currentTaskCount = 1;
            }
            else
            {
                currentTaskCount++;
            }
        }
    }

    if (currentTaskCount > 0)
    {
        scheduling_diagram << currentTaskName << "(" << currentTaskCount << "), ";
    }

    std::string result = scheduling_diagram.str();
    if (!result.empty())
    {
        // Remove leftover comma and space
        result.pop_back();
        result.pop_back();
    }

    return result;
}

// Finds the greatest common divisor using Euclid's algorithm
int gcd(int a, int b)
{
    if (b == 0)
    {
        return a;
    }

    return gcd(b, a % b);
}

// Finds the least common multiple of 2 numbers
int lcm(int a, int b)
{
    return (a * b) / gcd(a, b);
}

// Finds LCM (the hyperperiod) from set of n numbers
int calculate_hyperperiod(std::vector<task> tasks)
{
    int result = tasks[0].period;
    for (int i = 1; i < tasks.size(); i++)
    {
        result = lcm(result, tasks[i].period);
    }

    return result;
}

// Calculates threshold to check if a task is schedulable
double calculate_threshold(double n)
{
    return n * (pow(2, 1 / n) - 1);
}

// Calculate utilization
double calculate_utilization(std::vector<task> tasks)
{
    double utilization = 0;

    for (int i = 0; i < tasks.size(); i++)
    {
        utilization += (double)tasks[i].WCET / tasks[i].period;
    }

    return utilization;
}

// Return true or false if set is schedulable
bool is_schedulable(std::vector<task> tasks, double utilization)
{
    if ((double)utilization <= calculate_threshold(tasks.size()) && utilization <= 1)
    {
        return true;
    }
    else
    {
        return false;
    }
}

void *thread_instructions(void *void_ptr) // Utilization = sum of all WCET/period
{
    // Write the code for the thread function here
    struct ThreadData data = *(struct ThreadData *)void_ptr;
    std::string line = data.input;
    int cpuID = data.cpuid;

    // std::cout << "working" << std::endl;
    pthread_mutex_unlock(data.hyperspace_mutex);
    // parse input
    std::stringstream parseInput(line);
    task tempTask;
    while (parseInput >> tempTask.taskName >> tempTask.WCET >> tempTask.period)
    {
        tempTask.initialWCET = tempTask.WCET;
        data.tasks.push_back(tempTask);
    }

    // calculate info
    data.utilization = calculate_utilization(data.tasks);
    data.hyperperiod = calculate_hyperperiod(data.tasks);
    // std::cout << "utilization = " << data.utilization << std::endl;
    // std::cout << "hyperperiod = " << data.hyperperiod << std::endl;

    // Save task info
    std::stringstream output;
    output << "CPU " << cpuID << std::endl;
    output << "Task scheduling information: ";
    for (int i = 0; i < data.tasks.size(); i++)
    {
        output << data.tasks[i].taskName << " (WCET: " << data.tasks[i].WCET << ", Period: " << data.tasks[i].period << ")";
        if (i < data.tasks.size() - 1)
        {
            output << ", ";
        }
    }
    // output << std::endl;
    // std::cout << output.str() << std::endl;

    std::stringstream Scheduling_Diagram;
    if (is_schedulable(data.tasks, data.utilization))
    {
        Scheduling_Diagram << "Scheduling Diagram for CPU " << cpuID << ": " << createSchedulingDiagram(data.tasks, data.hyperperiod);
    }
    else if (data.utilization > (double)1)
    {
        Scheduling_Diagram << "The task set is not schedulable";
    }
    else
    {
        Scheduling_Diagram << "Task set schedulability is unknown";
    }

    pthread_mutex_lock(data.mutex);
    while (*data.turn != cpuID)
    {
        pthread_cond_wait(data.condition, data.mutex);
    }
    pthread_mutex_unlock(data.mutex);

    // Print Output
    std::cout << output.str() << std::endl;
    std::cout << "Task set utilization: " << std::fixed << std::setprecision(2) << data.utilization << std::endl;
    std::cout << "Hyperperiod: " << data.hyperperiod << std::endl;
    std::cout << "Rate Monotonic Algorithm execution for CPU" << cpuID << ":" << std::endl;
    std::cout << Scheduling_Diagram.str() << std::endl;

    if (*data.turn < data.totalthreads)
    {
        std::cout << std::endl
                  << std::endl;
    }

    pthread_mutex_lock(data.mutex);
    (*data.turn)++;

    pthread_cond_broadcast(data.condition);
    pthread_mutex_unlock(data.mutex);

    pthread_exit(nullptr);
}

int main()
{
    pthread_mutex_t mutex, hyperspace_mutex;
    pthread_mutex_init(&mutex, nullptr);
    pthread_mutex_init(&hyperspace_mutex, nullptr);
    pthread_cond_t condition = PTHREAD_COND_INITIALIZER;
    int turn = 1;

    std::vector<std::string> inputV; // holds each line
    std::string line;
    while (std::getline(std::cin, line))
    {
        inputV.push_back(line);
    }
    int nThreads = inputV.size();

    std::vector<pthread_t> threads(nThreads);
    ThreadData Data;
    for (int i = 0; i < nThreads; i++)
    {
        pthread_mutex_lock(&hyperspace_mutex);
        Data = ThreadData(inputV[i], i + 1, &turn, &mutex, &hyperspace_mutex, &condition);
        Data.totalthreads = inputV.size();
        if (pthread_create(&threads[i], NULL, thread_instructions, &Data))
        {
            std::cerr << "Error creating thread" << std::endl;
            return 1;
        }
    }

    for (int i = 0; i < nThreads; i++)
    {
        pthread_join(threads[i], nullptr);
    }

    return 0;
}