#include "graph_traversal.h"
#include "transit_network.h"

#include <exception>
#include <iostream>

GraphTraversal::GraphTraversal()
try : transit_network_(TransitNetwork::getInstance())
{}
catch(const std::exception& exception)
{
    std::cerr << exception.what() << '\n';
}
