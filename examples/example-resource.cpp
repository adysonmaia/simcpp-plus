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
        request = resource->request(sim);
        PROC_WAIT_FOR(request);
        print_stats();
        PROC_WAIT_FOR(sim->timeout(1.0));
        PROC_WAIT_FOR(resource->release(sim, request));
        print_stats();
        PT_END();
    }

    void print_stats()
    {
        if (!resource || sim.expired())
            return;
        auto sim = this->sim.lock();
        std::cout << resource->get_count() << " of " << resource->get_capacity() << " slots are allocated at time " << sim->get_now() << std::endl;
    }

private:
    simcpp::ResourcePtr resource;
    simcpp::RequestPtr request{};
};

int main()
{
    auto sim = simcpp::Simulation::create();
    auto resource = simcpp::Resource::create(2);

    sim->start_process<User>(resource);
    sim->start_process<User>(resource);
    sim->start_process<User>(resource);
    sim->run();
    return 0;
}