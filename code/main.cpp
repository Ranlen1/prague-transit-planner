#include "graph_traversal.h"

#include <exception>
#include <iostream>
#include <chrono>
#include <stdexcept>

std::string read_line(const std::string& messege)
{
    std::string line;
    while(true)
    {
        std::cout << messege << '\n';
        if(!std::getline(std::cin, line))
            throw std::runtime_error("Program closed");
        if(!line.empty())
            return line;
    }
}

int main()
{
    try
    {
    auto start = std::chrono::steady_clock::now();

    GraphTraversal &graph_traversal = GraphTraversal::getInstance();

    std::string start_station = read_line("Enter the name of the start station\n");
    std::string end_station = read_line("Enter the name of the end station\n");

    std::string start_time, day;
    int start_time_in_seconds, day_int;

    while(true)
    {
        start_time = read_line("Enter the time you will arrive to the start station in following format (15:29):");

        bool valid = start_time.size() == 5 && start_time[2] == ':' && start_time[0] >= '0' && start_time[0] <= '2' && start_time[1] >= '0' && start_time[1] <= '9' && !(start_time[0] == '2' && start_time[1] > '3') && start_time[3] >= '0' && start_time[3] <= '5' && start_time[4] >= '0' && start_time[4] <= '9';
        if(valid)
            break;
        std::cout << "You have entered invalid time format, enter time in format such as (01:45), (16:59)\n";
    }

    while(true)
    {
        day = read_line("Enter the day in the week your travel takes place on\nMonday: 1\nTuesday: 2\n Wednesday: 3\n Thursday: 4\n Friday: 5\n Saturday: 6\n Sunday: 7\n");
        if(day.size() == 1 && day[0] >= '1' && day[0] <= '7')
            break;
        std::cout << "You have entered invalid input, intput number between 1 and 7\n";
    }

    start_time_in_seconds = graph_traversal.get_transit_network().clock_to_seconds(start_time+":00");
    day_int = day[0] - '0';

    auto end = std::chrono::steady_clock::now();
    auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::cout << "Cas behu: " << duration_ms.count() << " ms\n";
    }
    catch(const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;

    }
    return 0;
}
