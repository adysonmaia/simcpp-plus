#include <iostream>
#include "resource.h"

class User : public simcpp::Process
{
public:
    explicit User(simcpp::SimulationPtr sim, simcpp::ResourcePtr resource) : Process(sim), resource(resource) {}

    bool Run() override
    {
        auto sim = this->sim.lock();

        PT_BEGIN();

        request = resource->request(sim);               // Generate a request event
        PROC_WAIT_FOR(request);                         // Wait for access
        PROC_WAIT_FOR(sim->timeout(1));                 // Do something
        PROC_WAIT_FOR(resource->release(sim, request)); // Release the resource

        PT_END();
    }

private:
    simcpp::ResourcePtr resource;
    simcpp::RequestPtr request{};
};

int main()
{
    auto sim = simcpp::Simulation::create();
    auto resource = simcpp::Resource::create(1); // Create resource with capacity = 1

    sim->start_process<User>(resource);
    sim->run();
    return 0;
}