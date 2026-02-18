#include <unistd.h>
#include <iostream>
#include <stdlib.h>
#include <string>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <strings.h>
#include <vector>
#include <sstream>
#include <cmath>
#include <pthread.h>
#include <queue>
#include <iomanip>
#include <algorithm>

void fireman(int)
{
    while (waitpid(-1, NULL, WNOHANG) > 0)
        ;
}

// Holds task information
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

struct TaskData
{
    // std::vector<task> tasks;
    double utilization;
    int hyperperiod;
    bool scheduleable;
    std::string scheduling_diagram;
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

std::string Process_Data(std::string line)
{
    std::stringstream parseInput(line);
    std::stringstream output;
    std::vector<task> tasks;

    task tempTask;
    int cpuid = 0;
    parseInput >> cpuid;
    while (parseInput >> tempTask.taskName >> tempTask.WCET >> tempTask.period)
    {
        tempTask.initialWCET = tempTask.WCET;
        tasks.push_back(tempTask);
    }

    output << "CPU " << cpuid << std::endl; // need to get cpuid
    output << "Task scheduling information: ";
    for (int i = 0; i < tasks.size(); i++)
    {
        output << tasks[i].taskName << " (WCET: " << tasks[i].WCET << ", Period: " << tasks[i].period << ")";
        if (i < tasks.size() - 1)
        {
            output << ", ";
        }
    }
    output << std::endl;

    double utilization = calculate_utilization(tasks);
    output << "Task set utilization: " << std::fixed << std::setprecision(2) << utilization << std::endl;
    int hyperperiod = calculate_hyperperiod(tasks);
    output << "Hyperperiod: " << hyperperiod << std::endl;
    output << "Rate Monotonic Algorithm execution for CPU" << cpuid << ":" << std::endl;

    std::stringstream Scheduling_Diagram;
    if (is_schedulable(tasks, utilization))
    {
        Scheduling_Diagram << "Scheduling Diagram for CPU " << cpuid << ": " << createSchedulingDiagram(tasks, hyperperiod);
    }
    else if (utilization > (double)1)
    {
        Scheduling_Diagram << "The task set is not schedulable";
    }
    else
    {
        Scheduling_Diagram << "Task set schedulability is unknown";
    }
    output << Scheduling_Diagram.str() << std::endl;

    return output.str();
}

// Code provided from Rincon's implementation

int main(int argc, char *argv[])
{
    int sockfd, newsockfd, portno, clilen;
    struct sockaddr_in serv_addr, cli_addr;

    // Check the commandline arguments
    if (argc != 2)
    {
        std::cerr << "Port not provided" << std::endl;
        exit(0);
    }

    // Create the socket
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)
    {
        std::cerr << "Error opening socket" << std::endl;
        exit(0);
    }

    // Populate the sockaddr_in structure
    bzero((char *)&serv_addr, sizeof(serv_addr));
    portno = atoi(argv[1]);
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(portno);

    // Bind the socket with the sockaddr_in structure
    if (bind(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0)
    {
        std::cerr << "Error binding" << std::endl;
        exit(0);
    }

    // Set the max number of concurrent connections
    listen(sockfd, 5);
    clilen = sizeof(cli_addr);

    signal(SIGCHLD, fireman);
    // Accept a new connection
    while (true)
    {
        newsockfd = accept(sockfd, (struct sockaddr *)&cli_addr, (socklen_t *)&clilen);
        if (fork() == 0)
        {
            if (newsockfd < 0)
            {
                std::cerr << "Error accepting new connections" << std::endl;
                exit(0);
            }
            int n, msgSize = 0;
            n = read(newsockfd, &msgSize, sizeof(int));
            if (n < 0)
            {
                std::cerr << "Error reading from socket" << std::endl;
                exit(0);
            }
            char *tempBuffer = new char[msgSize + 1];
            bzero(tempBuffer, msgSize + 1);
            n = read(newsockfd, tempBuffer, msgSize + 1);
            if (n < 0)
            {
                std::cerr << "Error reading from socket" << std::endl;
                exit(0);
            }
            std::string buffer = tempBuffer;
            delete[] tempBuffer;
            // std::cout << "Message from client: " << buffer << ", Message size: " << msgSize << std::endl;
            // edit message here
            buffer = Process_Data(buffer);
            msgSize = buffer.size();
            n = write(newsockfd, &msgSize, sizeof(int));
            if (n < 0)
            {
                std::cerr << "Error writing to socket" << std::endl;
                exit(0);
            }
            n = write(newsockfd, buffer.c_str(), msgSize);
            if (n < 0)
            {
                std::cerr << "Error writing to socket" << std::endl;
                exit(0);
            }
        }
    }
    close(newsockfd);
    close(sockfd);
    return 0;
}
