#pragma once

#include "transit_network.h"

class GraphTraversal
{
public:
    static GraphTraversal &getInstance()
    {
        static GraphTraversal instance;
        return instance;
    }

    GraphTraversal(const GraphTraversal&) = delete;
    GraphTraversal &operator=(const GraphTraversal&) = delete;

    const TransitNetwork& get_transit_network() const { return transit_network_;}

private:

    const TransitNetwork &transit_network_; 
    GraphTraversal();
};
