#include <unistd.h>
#include <iostream>
#include <string>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <sstream>
#include <vector>
#include <iomanip>
#include <cmath>
#include <pthread.h>
#include <algorithm>
#include <strings.h>

// Client code derived from Dr.Rincon's implementation

struct ThreadData
{
    std::string InputData;
    std::string *scheduling_diagram;
    char *ip; // server ip
    char *portno;
    int num;

    ThreadData(const std::string &input, std::string *output, char *serverIP, char *port)
    {
        InputData = input;
        scheduling_diagram = output;
        ip = serverIP;
        portno = port;
    }
};

void *thread_instructions(void *void_ptr)
{
    ThreadData *ptr = static_cast<ThreadData *>(void_ptr); // holds data

    int sockfd, portno, n;
    std::string buffer = ptr->InputData;
    struct sockaddr_in serv_addr;
    struct hostent *server;
    portno = atoi(ptr->portno);
    buffer = ptr->InputData;

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)
    {
        std::cerr << "ERROR opening socket" << std::endl;
        exit(0);
    }
    server = gethostbyname(ptr->ip);
    if (server == NULL)
    {
        std::cerr << "ERROR, no such host" << std::endl;
        exit(0);
    }
    bzero((char *)&serv_addr, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    bcopy((char *)server->h_addr, (char *)&serv_addr.sin_addr.s_addr, server->h_length);
    serv_addr.sin_port = htons(portno);
    if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0)
    {
        std::cerr << "ERROR connecting" << std::endl;
        exit(0);
    }
    // cout << "Please enter the message: ";
    // getline(cin, buffer);
    int msgSize = sizeof(buffer);
    n = write(sockfd, &msgSize, sizeof(int));
    if (n < 0)
    {
        std::cerr << "ERROR writing to socket" << std::endl;
        exit(0);
    }
    n = write(sockfd, buffer.c_str(), msgSize);
    if (n < 0)
    {
        std::cerr << "ERROR writing to socket" << std::endl;
        exit(0);
    }
    n = read(sockfd, &msgSize, sizeof(int));
    if (n < 0)
    {
        std::cerr << "ERROR reading from socket" << std::endl;
        exit(0);
    }
    char *tempBuffer = new char[msgSize + 1];
    bzero(tempBuffer, msgSize + 1);
    n = read(sockfd, tempBuffer, msgSize);
    if (n < 0)
    {
        std::cerr << "ERROR reading from socket" << std::endl;
        exit(0);
    }
    buffer = tempBuffer;
    delete[] tempBuffer;
    *ptr->scheduling_diagram = buffer;
    close(sockfd);

    return nullptr;
}

int main(int argc, char *argv[])
{
    std::vector<std::string> inputs; // Container to hold each line
    std::string line;
    std::stringstream AddCpuid;
    int cpuid = 1;

    if (argc != 3)
    {
        std::cerr << "usage " << argv[0] << " hostname port" << std::endl;
        exit(0);
    }

    while (getline(std::cin, line))
    {
        if (!line.empty())
        {
            AddCpuid.str("");
            AddCpuid << cpuid << " " << line;
            cpuid++;
            inputs.push_back(AddCpuid.str());
        }
    }

    std::vector<std::string> outputs(inputs.size());
    std::vector<pthread_t> threads(inputs.size());
    std::vector<ThreadData> thread_data;

    for (const auto &input : inputs)
    {
        thread_data.push_back(ThreadData(input, &outputs[&input - &inputs[0]], argv[1], argv[2]));
    }

    for (int i = 0; i < inputs.size(); ++i)
    {
        // create threads
        pthread_create(&threads[i], nullptr, thread_instructions, static_cast<void *>(&thread_data[i]));
    }

    for (int i = 0; i < inputs.size(); ++i)
    {
        // join threads
        pthread_join(threads[i], nullptr);
    }

    for (int i = 0; i < outputs.size(); ++i)
    {
        // cout << "printing: " << endl;
        std::cout << *thread_data[i].scheduling_diagram;
        if (i < outputs.size() - 1)
        {
            std::cout << std::endl;
        }
    }

    return 0;
}
