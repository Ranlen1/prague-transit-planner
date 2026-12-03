#include "transit_network.h"

#include <fstream>
#include <stdexcept>
#include <algorithm>

namespace
{
    std::vector<std::string> line_processing(const std::string &s)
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
}

TransitNetwork::TransitNetwork()
{
    std::map<std::pair<int, int>, std::vector<edge>> temporary_edges_;

    load_stops();
    load_routes();
    load_calendar();
    load_trips();
    load_stop_times(temporary_edges_);

    move_temporary_edges(temporary_edges_);
    sort_edges();
}

std::string TransitNetwork::route_type(int type)
{
    switch(type)
    {
        case 0: return "tram";
        case 1: return "metro";
        case 2: return "rail";
        case 3: return "bus";
        case 4: return "ferry";
        case 7: return "funicular";
        case 11: return "trolleybus";
        default: return "other";
    }
}

int TransitNetwork::clock_to_seconds(const std::string &time)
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

std::pair<double, double> TransitNetwork::gps_to_metres(double latitude, double longitude)
{
    latitude -= 49.90;
    longitude -= 14.20;

    std::pair<double, double> answer{latitude * 111229.06, longitude * 71695.75};

    return answer;
}

void TransitNetwork::load_stops()
{
    std::ifstream stops_file("../data/stops.txt");

    if(!stops_file.is_open())
        throw std::runtime_error("could not load stops.txt");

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
        int location_type = stops_vector[6].empty() ? 0 : std::stoi(stops_vector[6]);

        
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
            stations_list_.push_back({stops_vector[0], stops_vector[1], stops_vector[10], stop_latitude, stop_longitude});

            station_id_to_int_[stops_vector[0]] = number_of_stations;
            station_names_to_int_[stops_vector[1]].push_back(number_of_stations);
            number_of_stations ++;
        }
    }

}

void TransitNetwork::load_routes()
{
    std::ifstream routes_file("../data/routes.txt");
    if(!routes_file.is_open())
        throw std::runtime_error("could not load routes.txt");

    std::string line;
    std::getline(routes_file, line);


    std::vector<std::string> route_line;

    while(std::getline(routes_file, line))
    {
        if(!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        route_line = line_processing(line); 
        route_id_[route_line[0]] = {route_line[2], std::stoi(route_line[4])};
    }

}

void TransitNetwork::load_calendar()
{
    std::ifstream calendar_file("../data/calendar.txt");

    if(!calendar_file.is_open())
        throw std::runtime_error("could not load calendar.txt");

    std::string line;
    std::getline(calendar_file, line);

    std::vector<std::string> calendar_line;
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
        calendar_id_[calendar_line[0]] = days;
    }
}

void TransitNetwork::load_trips()
{
    std::ifstream trips_file("../data/trips.txt");

    if(!trips_file.is_open())
        throw std::runtime_error("could not load trips.txt");

    std::string line;
    std::getline(trips_file, line);

    std::vector<std::string> trips_line;

    while(std::getline(trips_file, line))
    {
        if(!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        trips_line = line_processing(line);
        trip_connector_[trips_line[2]] = {trips_line[0], trips_line[1], trips_line[3]};
    }
}

void TransitNetwork::load_stop_times(std::map<std::pair<int, int>, std::vector<edge>> &temporary_edges)
{
    std::ifstream stop_times_file("../data/stop_times.txt");

    if(!stop_times_file.is_open())
        throw std::runtime_error("could not load stop_times.txt"); 

    std::string line;
    std::vector<std::string> line_first;
    std::vector<std::string> line_second;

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

        if(line_first[0] == line_second[0])
        {
            if(station_id_to_int_.find(line_first[3]) != station_id_to_int_.end() && station_id_to_int_.find(line_second[3]) != station_id_to_int_.end())
            {
                station &current_station = stations_list_[station_id_to_int_[line_second[3]]];

                auto trip_it = trip_connector_.find(line_second[0]);
                if(trip_it == trip_connector_.end())
                    throw std::runtime_error("Could not find trip_id: " + line_second[0]);

                auto route_it = route_id_.find(std::get<0>(trip_it->second));
                if(route_it == route_id_.end())
                    throw std::runtime_error("Could not find route_id: " + std::get<0>(trip_it->second));

                auto calendar_it = calendar_id_.find(std::get<1>(trip_it->second));
                if(calendar_it == calendar_id_.end())
                    throw std::runtime_error("Could not find calendar_id: " + std::get<1>(trip_it->second));

                temporary_edges[{station_id_to_int_[line_first[3]], station_id_to_int_[line_second[3]]}].push_back({clock_to_seconds(line_second[2]), clock_to_seconds(line_first[1]), station_id_to_int_[line_first[3]], route_it->second.second, (line_first[7] != "1") ? 1 : 0, (line_second[6] != "1") ? 1 : 0, &trip_it->first, (line_second[5].empty()) ? &std::get<2>(trip_it->second) : &*stop_signs_list_.insert(line_second[5]).first, &route_it->second.first, &calendar_it->second});
            }
        }
    }
}

void TransitNetwork::move_temporary_edges(std::map<std::pair<int, int>, std::vector<edge>> &temporary_edges)
{
    for(auto &temporary_edges_hash : temporary_edges)
    {
        stations_list_[temporary_edges_hash.first.first].edges.push_back(std::move(temporary_edges_hash.second));
    }
}

void TransitNetwork::sort_edges()
{
    for(station &current_station : stations_list_)
    {
        for(std::vector<edge> &edges : current_station.edges)
        {
            std::sort(edges.begin(), edges.end(), [](const edge &a, const edge &b)
            {
                    return a.leave_time < b.leave_time;
            });
        }
    }
}
