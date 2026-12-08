#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <tuple>
#include <map>

class TransitNetwork
{
public:
    static TransitNetwork &getInstance()
    {
        static TransitNetwork instance;
        return instance;
    }

    TransitNetwork(const TransitNetwork &) = delete;
    TransitNetwork &operator=(const TransitNetwork &) = delete;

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
        std::string platform_code;

        double stop_latitude;
        double stop_longitude;

        std::vector<std::vector<edge>> edges;

        int walk_vertice_id;
    };


    const std::vector<station> &stations() const { return stations_list_; };
    const std::unordered_map<std::string, std::vector<int>> &station_names() const { return station_names_to_int_; }
    const std::vector<std::tuple<int, std::vector<std::pair<int, double>>>> &walking_vertices() const
    { return walking_vertices_; };


    static std::string route_type(int type);
    static int clock_to_seconds(const std::string &time);
    static std::pair<double, double> gps_to_metres(double latitude, double longitude);
    //this might be unnecesarry in static, so mby ill remove it later

private:
    TransitNetwork();

    std::vector<station> stations_list_;
    std::unordered_map<std::string, std::vector<int>> station_names_to_int_;
    std::vector<std::tuple<int, std::vector<std::pair<int, double>>>> walking_vertices_;
    //the first int in tuple indicates if it is a station_vertice, the vector holds id of the neighbouring vertices and the distance in metres between them

    std::unordered_map<std::string, int> station_id_to_int_; //i might be able to move this from classto constructor to save some memory but i am not entirely sure i will not use this in the future, so i will leave it here for now
    std::unordered_map<std::string, std::pair<std::string, int>> route_id_; //first string in pair is short name of the route and int is route type 
    std::unordered_map<std::string, std::vector<int>> calendar_id_;
    std::unordered_map<std::string, std::tuple<std::string, std::string, std::string>> trip_connector_; //key of this hashmap is trip id and the tuple inlcudes route id, service id and trip headsign respectively
    std::unordered_set<std::string> stop_signs_list_;

    void load_stops();
    void load_routes();
    void load_calendar();
    void load_trips();
    void load_stop_times(std::map<std::pair<int, int>, std::vector<edge>> &temporary_edges);

    void load_prague_walk();
};
