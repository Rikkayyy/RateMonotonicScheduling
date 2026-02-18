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
    double *utilization;
    int hyperperiod;
    bool scheduleable;
    std::string scheduling_diagram;
    char *ip; // server ip
    char *portno;
    std::string InputData;
};

std::string createSchedulingDiagram(ThreadData arg, int hyperperiod)
{
    std::stringstream scheduling_diagram; // holds output
    std::vector<task> taskV = arg.tasks;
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
int calculate_hyperperiod(ThreadData arg)
{
    int result = arg.tasks[0].period;
    for (int i = 1; i < arg.tasks.size(); i++)
    {
        result = lcm(result, arg.tasks[i].period);
    }

    return result;
}

// Calculates threshold to check if a task is schedulable
double calculate_threshold(double n)
{
    return n * (pow(2, 1 / n) - 1);
}

void *thread_instructions(void *void_ptr) // Utilization = sum of all WCET/period
{
    // Write the code for the thread function here
    struct ThreadData *ptr = (struct ThreadData *)void_ptr;
    for (int i = 0; i < ptr->tasks.size(); i++)
    {
        *ptr->utilization += (double)ptr->tasks[i].WCET / ptr->tasks[i].period;
        ptr->hyperperiod = calculate_hyperperiod(*ptr);
        // Checks if task is schedulable
        if ((double)*ptr->utilization <= calculate_threshold(ptr->tasks.size()) && *ptr->utilization <= 1)
        {
            ptr->scheduleable = true;
        }
        else
        {
            ptr->scheduleable = false;
        }
    }

    std::stringstream SDinfo;
    if (ptr->scheduleable)
    {
        SDinfo << createSchedulingDiagram(*ptr, ptr->hyperperiod);
    }
    else if (*ptr->utilization > (double)1)
    {
        SDinfo << "The task set is not schedulable";
    }
    else
    {
        SDinfo << "Task set schedulability is unknown";
    }
    ptr->scheduling_diagram = SDinfo.str();

    return nullptr;
}

int main()
{
    std::vector<ThreadData> input;
    std::string line;
    while (std::getline(std::cin, line))
    {
        std::stringstream parseInput(line);
        task tempTask;
        std::vector<task> tasksFromInput;
        while (parseInput >> tempTask.taskName >> tempTask.WCET >> tempTask.period)
        {
            tempTask.initialWCET = tempTask.WCET;
            tasksFromInput.push_back(tempTask);
        }
        input.push_back({tasksFromInput, nullptr});
    }

    int nThreads = input.size(); // initialize number of threads
    pthread_t *tid = new pthread_t[nThreads];
    double *result = new double[nThreads];
    for (int i = 0; i < nThreads; i++)
    {
        input.at(i).utilization = &result[i];
        if (pthread_create(&tid[i], NULL, thread_instructions, &input[i]))
        {
            std::cerr << "Error creating thread" << std::endl;
            return 1;
        }
    }
    for (int i = 0; i < nThreads; i++)
        pthread_join(tid[i], nullptr);

    for (int i = 0; i < nThreads; i++)
    {
        std::cout << "CPU " << i + 1 << std::endl;
        std::cout << "Task scheduling information: ";
        for (int j = 0; j < input.at(i).tasks.size(); j++)
        {
            std::cout << input.at(i).tasks.at(j).taskName << " (WCET: " << input.at(i).tasks.at(j).WCET << ", Period: " << input.at(i).tasks.at(j).period << ")";
            if (j < input.at(i).tasks.size() - 1)
            {
                std::cout << ", ";
            }
        }
        std::cout << std::endl;
        std::cout << "Task set utilization: " << std::fixed << std::setprecision(2) << *input.at(i).utilization << std::endl;
        std::cout << "Hyperperiod: " << input.at(i).hyperperiod << std::endl;
        std::cout << "Rate Monotonic Algorithm execution for CPU" << i + 1 << ": " << std::endl;
        std::cout << "Scheduling Diagram for CPU " << i + 1 << ": ";
        std::cout << input.at(i).scheduling_diagram;
        std::cout << std::endl
                  << std::endl;
        if (i < input.size() - 1)
        {
            std::cout << std::endl;
        }
    }

    if (tid != nullptr)
        delete[] tid;
    if (result != nullptr)
        delete[] result;

    return 0;
}