#include "transit_network.h"

#include <iostream>
#include <chrono>

int main()
{
    auto start = std::chrono::steady_clock::now();

    TransitNetwork& network = TransitNetwork::getInstance();

    auto end = std::chrono::steady_clock::now();
    auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::cout << "Cas behu: " << duration_ms.count() << " ms\n";

    return 0;
    
}
