#include "transit_network.h"

#include <fstream>
#include <stdexcept>
#include <algorithm>
#include <cmath>

namespace
{
    std::vector<std::string> pid_line_processing(const std::string &s)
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
                vector_element += ch;
            else
            {
                return_output.push_back(vector_element);
                vector_element.clear();
            }
        }
        return_output.push_back(vector_element);
        return return_output;
    }

    std::vector<std::string> walk_line_processing(const std::string &s)
    {
        std::vector<std::string> return_output;
        std::string str;

        for(char ch: s)
        {
            if(ch != ' ')
                str += ch;
            else
            {
                return_output.push_back(str);
                str.clear();
            }
        }

        return_output.push_back(str);
        return return_output;
    }

    void move_temporary_edges(std::map<std::pair<int, int>, std::vector<TransitNetwork::edge>> &temporary_edges, std::vector<TransitNetwork::station> &stations_list)
    {
        for(auto &temporary_edges_hash : temporary_edges)
        {
            stations_list[temporary_edges_hash.first.first].edges.push_back(std::move(temporary_edges_hash.second));
        }
    }

    void sort_edges(std::vector<TransitNetwork::station> &stations_list)
    {
        for(TransitNetwork::station &current_station : stations_list)
        {
            for(std::vector<TransitNetwork::edge> &edges : current_station.edges)
            {
                std::sort(edges.begin(), edges.end(), [](const TransitNetwork::edge &a, const TransitNetwork::edge &b)
                {
                        return a.leave_time < b.leave_time;
                });
            }
        }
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

    move_temporary_edges(temporary_edges_, stations_list_);
    sort_edges(stations_list_);

    load_prague_walk();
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
    longitude -= 14.18;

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
            line.pop_back();

        stops_vector = pid_line_processing(line);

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

        if(zone_id.empty())
            is_in_prague = false;

        if(stop_latitude < 49.90 || stop_latitude > 50.20 || stop_longitude < 14.18 || stop_longitude > 14.80)
            is_in_prague = false;

        if(is_in_prague && location_type == 0)
        {
            std::pair<double, double> latitude_and_longitude = gps_to_metres(stop_latitude, stop_longitude);
            stations_list_.push_back({stops_vector[0], stops_vector[1], stops_vector[10], latitude_and_longitude.first, latitude_and_longitude.second, {}, -1});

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
            line.pop_back();

        route_line = pid_line_processing(line); 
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
            line.pop_back();

        calendar_line = pid_line_processing(line);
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
            line.pop_back();

        trips_line = pid_line_processing(line);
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
    line_first = pid_line_processing(line);

    while(std::getline(stop_times_file, line))
    {
        if(!line.empty() && line.back() == '\r')
            line.pop_back();

        line_second = std::move(line_first);
        line_first = pid_line_processing(line);

        if(line_first[0] == line_second[0])
        {
            if(station_id_to_int_.find(line_first[3]) != station_id_to_int_.end() && station_id_to_int_.find(line_second[3]) != station_id_to_int_.end())
            {
                auto trip_it = trip_connector_.find(line_second[0]);
                if(trip_it == trip_connector_.end())
                    throw std::runtime_error("Could not find trip_id: " + line_second[0]);

                auto route_it = route_id_.find(std::get<0>(trip_it->second));
                if(route_it == route_id_.end())
                    throw std::runtime_error("Could not find route_id: " + std::get<0>(trip_it->second));

                auto calendar_it = calendar_id_.find(std::get<1>(trip_it->second));
                if(calendar_it == calendar_id_.end())
                    throw std::runtime_error("Could not find calendar_id: " + std::get<1>(trip_it->second));

                temporary_edges[{station_id_to_int_[line_second[3]], station_id_to_int_[line_first[3]]}].push_back({clock_to_seconds(line_second[2]), clock_to_seconds(line_first[1]), station_id_to_int_[line_first[3]], route_it->second.second, (line_first[7] != "1") ? 1 : 0, (line_second[6] != "1") ? 1 : 0, &trip_it->first, (line_second[5].empty()) ? &std::get<2>(trip_it->second) : &*stop_signs_list_.insert(line_second[5]).first, &route_it->second.first, &calendar_it->second});
            }
        }
    }
}

void TransitNetwork::load_prague_walk()
{
    std::ifstream prague_walk_file("../data/prague_walk.txt");

    if(!prague_walk_file.is_open())
        throw std::runtime_error("could not load prague_walk.txt");

    std::string line;
    const int latitude_grid_size = 223, longitude_grid_size = 297;
    int number_of_vertices = 0;
    std::vector<std::string> line_vector;
    long long vertice_id;

    std::vector<std::tuple<std::pair<double, double>, int, bool>> temporary_vertices;
    std::vector<std::vector<int>> edges;
    std::vector<int> edge;
    std::vector<std::vector<std::vector<int>>> vertices_grid(latitude_grid_size, std::vector<std::vector<int>>(longitude_grid_size));
    std::unordered_map<long long, int> vertices_to_int;

    while(std::getline(prague_walk_file, line))
    {
        if(!line.empty() && line.back() == '\r')
            line.pop_back();

        line_vector = walk_line_processing(line);

        if(line_vector[0] == "N")
        {
            vertice_id = std::stoll(line_vector[1]);
            vertices_to_int[vertice_id] = number_of_vertices;

            std::pair<double, double> latitude_and_longitude = gps_to_metres(std::stod(line_vector[2]), std::stod(line_vector[3])); 

            temporary_vertices.push_back({latitude_and_longitude, 0, false});
            vertices_grid[latitude_and_longitude.first/150][latitude_and_longitude.second/150].push_back(number_of_vertices);

            number_of_vertices++;
        }
        else
        {
            int path_length = std::stoi(line_vector[4]);
            edge.clear();
            for(int i = 5; i < 5 + path_length; i++)
            {
                int vertice = vertices_to_int[std::stoll(line_vector[i])];
                
                if(i == 5 || i == 5 + path_length - 1)
                    std::get<2>(temporary_vertices[vertice]) = true;
                else
                    std::get<1>(temporary_vertices[vertice]) ++;

                edge.push_back(vertice);
            }

            edges.push_back(edge);
            edge.clear();
        }
    }

    std::vector<int> latitude_offset = {0, 1, -1, 0, 0, 1, -1, 1, -1};
    std::vector<int> longitude_offset = {0, 0, 0, 1, -1, 1, -1, -1, 1};

    std::unordered_map<int, int> old_id_to_new_id;
    std::unordered_map<int, int> station_id_to_walk_id;
    int new_vertice_counter = 0;

    for(int i = 0; i < stations_list_.size(); i++)
    {
        station &current_station = stations_list_[i];
        int latitude_grid_position = current_station.stop_latitude/150;
        int longitude_grid_position = current_station.stop_longitude/150;
        std::pair<int, double> best_distance = {-1, 500.0};

        for(int j = 0; j < 9; j++)
        {
            if(latitude_grid_position + latitude_offset[j] >= 0 && latitude_grid_position + latitude_offset[j] < latitude_grid_size && longitude_grid_position + longitude_offset[j] >= 0 && longitude_grid_position + longitude_offset[j] < longitude_grid_size)
            {
                for(int vertice : vertices_grid[latitude_grid_position + latitude_offset[j]][longitude_grid_position + longitude_offset[j]])
                {
                    double latitude_distance = current_station.stop_latitude - std::get<0>(temporary_vertices[vertice]).first;
                    double longitude_distance = current_station.stop_longitude - std::get<0>(temporary_vertices[vertice]).second;
                    double distance = std::sqrt(latitude_distance * latitude_distance + longitude_distance * longitude_distance);

                    if(distance < best_distance.second)
                    {
                        best_distance.second = distance;
                        best_distance.first = vertice;
                    }
                }
            }
        }
        if(best_distance.first == -1)
        {
            throw std::runtime_error("station " + stations_list_[i].stop_name + " has no nearby walking vertices");
        }
        if(old_id_to_new_id.find(best_distance.first) == old_id_to_new_id.end())
        {
            old_id_to_new_id[best_distance.first] = new_vertice_counter;
            station_id_to_walk_id[i] = new_vertice_counter+1;

            walking_vertices_.push_back({-1, {{new_vertice_counter+1, best_distance.second}}});
            walking_vertices_.push_back({i, {{new_vertice_counter, best_distance.second}}});


            new_vertice_counter += 2;
        }
        else
        {
            int new_id = old_id_to_new_id[best_distance.first];
            station_id_to_walk_id[i] = new_vertice_counter;

            std::get<1>(walking_vertices_[new_id]).push_back({new_vertice_counter, best_distance.second});
            walking_vertices_.push_back({i, {{new_id, best_distance.second}}});

            new_vertice_counter ++;
        }

        std::get<2>(temporary_vertices[best_distance.first]) = true;
    }

    for(std::vector<int> &edge : edges)
    {
        double distance = 0;
        int last_important_vertice = 0;
        for(int i = 1; i < edge.size(); i++)
        {
            double latitude_distance = std::get<0>(temporary_vertices[edge[i]]).first - std::get<0>(temporary_vertices[edge[i-1]]).first;
            double longitude_distance = std::get<0>(temporary_vertices[edge[i]]).second - std::get<0>(temporary_vertices[edge[i-1]]).second;

            distance += std::sqrt(latitude_distance * latitude_distance + longitude_distance * longitude_distance);

            if(std::get<2>(temporary_vertices[edge[i]]) || std::get<1>(temporary_vertices[edge[i]]) >= 2)
            {
                int first_new_id, second_new_id;
                if(old_id_to_new_id.find(edge[last_important_vertice]) == old_id_to_new_id.end()) 
                {
                    old_id_to_new_id[edge[last_important_vertice]] = new_vertice_counter;
                    walking_vertices_.push_back({-1, {}});
                    first_new_id = new_vertice_counter;
                    new_vertice_counter++;
                }
                else
                    first_new_id = old_id_to_new_id[edge[last_important_vertice]];

                if(old_id_to_new_id.find(edge[i]) == old_id_to_new_id.end()) 
                {
                    old_id_to_new_id[edge[i]] = new_vertice_counter;
                    walking_vertices_.push_back({-1, {}});
                    second_new_id = new_vertice_counter;
                    new_vertice_counter++;
                }
                else
                    second_new_id = old_id_to_new_id[edge[i]];

                std::get<1>(walking_vertices_[first_new_id]).push_back({second_new_id, distance});
                std::get<1>(walking_vertices_[second_new_id]).push_back({first_new_id, distance});

                distance = 0;
                last_important_vertice = i;
            }
        }
    }
    for(int i = 0; i < stations_list_.size(); i++)
    {
        stations_list_[i].walk_vertice_id = station_id_to_walk_id[i];
        for(int j = i+1; j < stations_list_.size(); j++)
        {
            double latitude_distance = stations_list_[i].stop_latitude - stations_list_[j].stop_latitude; 
            double longitude_distance = stations_list_[i].stop_longitude - stations_list_[j].stop_longitude;
            double distance_squared = latitude_distance * latitude_distance + longitude_distance *longitude_distance;
            if(distance_squared * 1.20 < 4900)//if any station is within 70 metres, we will create edge, the 1.2 multiplicator is there because of railings, pedestrian crossings etc.
            {
                std::get<1>(walking_vertices_[station_id_to_walk_id[i]]).push_back({station_id_to_walk_id[j], std::sqrt(distance_squared)});
                std::get<1>(walking_vertices_[station_id_to_walk_id[j]]).push_back({station_id_to_walk_id[i], std::sqrt(distance_squared)});
            }
        }
    }
}
