#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <tuple>
#include <chrono>

std::vector<std::string> line_processing(std::string &s)
{
    std::vector<std::string> return_output;

    std::string vector_element = "";
    bool double_quotes = false;
    for(char ch : s)
    {
        if(ch == '"')
        {
            double_quotes = !double_quotes;
            continue;
        }

        if(ch != ',' || double_quotes)
        {
            vector_element += ch;
        }
        else
        {
            return_output.push_back(vector_element);
            vector_element.clear();
        }
    }
    return_output.push_back(vector_element);
    return return_output;
}

std::pair<double, double> gps_to_km(double latitude, double longitude)
{
    latitude -= 49.90;
    longitude -= 14.20;

    std::pair<double, double> answer{latitude * 111229.06, longitude * 71695.75};

    return answer;
}

int clock_to_seconds(std::string &time)
{
    int time_in_int = 0;
    int seconds = 36000;
    for(char ch : time)
    {
        if(ch == ':')
            continue;

        time_in_int += seconds * (ch - '0');

        if(seconds == 36000 || seconds == 600 || seconds == 10)
            seconds /= 10;
        else
            seconds /= 6;

    }
    return time_in_int;
}

int main()
{
    auto start = std::chrono::steady_clock::now();

    struct edge
    {
        int leave_time;
        int arrive_time;
        int arrival_station;
        int route_type;
        int can_leave_vehicle;
        int can_enter_vehicle;
        
        const std::string *trip_id;
        const std::string *stop_headsign;
        const std::string *route_name;

        const std::vector<int> *operation_days;
    };

    struct station
    {
        std::string stop_id;
        std::string stop_name;
        double stop_latitude;
        double stop_longitude;
        std::string platform_code;

        std::vector<edge> edges;
    };

    std::vector<std::string> route_types = {"tram", "metro", "rail", "bus", "ferry", "", "", "funicular"};

    std::unordered_map<std::string, std::vector<int>> station_names_to_int;

    std::ifstream stops_file("../data/stops.txt");

    if(!stops_file.is_open())
    {
        std::cerr << "could not load stops.txt" << std::endl;
        return 1;
    }

    std::vector<station> station_list;
    std::unordered_map<std::string, int> station_id_to_int;
    int number_of_stations = 0;
    
    std::string line;

    std::unordered_set<char> outside_prague_stations = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
    std::vector<std::string> stops_vector;

    std::getline(stops_file, line);

    while(std::getline(stops_file, line))
    {
        if(!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        stops_vector = line_processing(line);

        double stop_latitude = std::stod(stops_vector[2]);
        double stop_longitude = std::stod(stops_vector[3]);
        std::string &zone_id = stops_vector[4];
        int location_type = std::stoi(stops_vector[6]);

        
        bool is_in_prague = true;
        for(char ch : zone_id)
        {
            if(outside_prague_stations.find(ch) != outside_prague_stations.end())
            {
                is_in_prague = false;
                break;
            }
        }

        if(stop_latitude < 49.90 || stop_latitude > 50.20 || stop_longitude < 14.20 || stop_longitude > 14.80)
            is_in_prague = false;

        if(is_in_prague && location_type == 0)
        {
            station_list.push_back({stops_vector[0], stops_vector[1], stop_latitude, stop_longitude, stops_vector[10]});
            station_id_to_int[stops_vector[0]] = number_of_stations;
            station_names_to_int[stops_vector[1]].push_back(number_of_stations);
            number_of_stations ++;
        }
    }
    std::ifstream routes_file("../data/routes.txt");
    if(!routes_file.is_open())
    {
        std::cerr << "could not load routes.txt";
        return 1;
    }

    std::getline(routes_file, line);

    std::unordered_map<std::string, std::pair<std::string, int>> route_id;
    //first string in pair is short name of the route and int is route type 

    std::vector<std::string> route_line;

    while(std::getline(routes_file, line))
    {
        if(!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        route_line = line_processing(line); 
        route_id[route_line[0]] = {route_line[2], std::stoi(route_line[4])};
    }

    std::ifstream calendar_file("../data/calendar.txt");

    if(!calendar_file.is_open())
    {
        std::cerr << "could not load calendar.txt";
        return 1;
    }

    std::getline(calendar_file, line);

    std::vector<std::string> calendar_line;
    std::unordered_map<std::string, std::vector<int>> calendar_id;
    std::vector<int> days(7);

    while(std::getline(calendar_file, line))
    {
        if(!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        calendar_line = line_processing(line);
        for(int i = 0; i < 7; i++)
        {
            days[i] = std::stoi(calendar_line[i+1]);
        }
        calendar_id[calendar_line[0]] = days;
    }

    std::ifstream trips_file("../data/trips.txt");

    if(!trips_file.is_open())
    {
        std::cerr << "could not load trips.txt";
        return 1;
    }

    std::getline(trips_file, line);

    std::vector<std::string> trips_line;
    std::unordered_map<std::string, std::tuple<std::string, std::string, std::string>> trip_connector;
    //key of this hashmap is trip id and the tuple inlcudes route id, service id and trip headsign respectively

    while(std::getline(trips_file, line))
    {
        if(!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        trips_line = line_processing(line);
        trip_connector[trips_line[2]] = {trips_line[0], trips_line[1], trips_line[3]};
    }

    std::ifstream stop_times_file("../data/stop_times.txt");

    if(!stop_times_file.is_open())
    {
        std::cerr << "could not load stop_times.txt" << std::endl;
        return 1;
    }

    std::vector<std::string> line_first;
    std::vector<std::string> line_second;
    std::unordered_set<std::string> stop_signs_list;
    std::getline(stop_times_file, line);
    std::getline(stop_times_file, line);
    if(!line.empty() && line.back() == '\r')
        line.pop_back();
    line_first = line_processing(line);

    while(std::getline(stop_times_file, line))
    {
        if(!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        line_second = std::move(line_first);
        line_first = line_processing(line);

        if(line_first[0] == line_second[0] && station_id_to_int.find(line_first[3]) != station_id_to_int.end() && station_id_to_int.find(line_second[3]) != station_id_to_int.end())
        {
            station &current_station = station_list[station_id_to_int[line_second[3]]];

            auto trip_it = trip_connector.find(line_second[0]);
            if(trip_it == trip_connector.end())
            {
                std::cerr << "Could not find trip_id: " << line_second[0];
                return 1;
            }

            auto route_it = route_id.find(std::get<0>(trip_it->second));
            if(route_it == route_id.end())
            {
                std::cerr << "Could not find route_id: " << std::get<0>(trip_it->second);
                return 1;
            }

            auto calendar_it = calendar_id.find(std::get<1>(trip_it->second));
            if(calendar_it == calendar_id.end())
            {
                std::cerr << "Could not find calendar_id: " << std::get<1>(trip_it->second);
                return 1;
            }

            current_station.edges.push_back({clock_to_seconds(line_second[2]), clock_to_seconds(line_first[1]), station_id_to_int[line_first[3]], route_it->second.second, (line_first[7] != "1") ? 1 : 0, (line_second[6] != "1") ? 1 : 0, &trip_it->first, (line_second[5].empty()) ? &std::get<2>(trip_it->second) : &*stop_signs_list.insert(line_second[5]).first, &route_it->second.first, &calendar_it->second});
        }
            
    }
    auto end = std::chrono::steady_clock::now();
    auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::cout << "Cas behu: " << duration_ms.count() << " ms\n";
    return 0;
}
