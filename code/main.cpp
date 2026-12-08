#include "transit_network.h"

#include <iostream>
#include <chrono>

int main()
{
    auto start = std::chrono::steady_clock::now();

    try
    {
    TransitNetwork& network = TransitNetwork::getInstance();
    }

    catch (const std::exception &exception)
    {
        std::cerr << exception.what() << '\n';
        return 1;
    }

    auto end = std::chrono::steady_clock::now();
    auto duration_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    std::cout << "Cas behu: " << duration_ms.count() << " ms\n";

    return 0;
    
}
