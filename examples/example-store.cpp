#include <iostream>
#include <string>
#include "store.h"

class Producer : public simcpp::Process
{
public:
    explicit Producer(simcpp::SimulationPtr sim, simcpp::StorePtr<std::string> store)
        : Process(sim), store(store)
    {
    }

    bool Run() override
    {
        auto sim = this->sim.lock();

        PT_BEGIN();

        for (i = 0; i < 100; ++i)
        {
            PROC_WAIT_FOR(sim->timeout(2.0));
            event = store->put(sim, std::make_shared<std::string>("spam " + std::to_string(i)));
            PROC_WAIT_FOR(event);
            std::cout << "Produced spam at " << sim->get_now() << std::endl;
        }

        PT_END();
    }

private:
    simcpp::StorePtr<std::string> store;
    simcpp::StorePutPtr<std::string> event{};
    int i;
};

class Consumer : public simcpp::Process
{
public:
    explicit Consumer(simcpp::SimulationPtr sim, simcpp::StorePtr<std::string> store, int name)
        : Process(sim), store(store), name(name)
    {
    }

    bool Run() override
    {
        auto sim = this->sim.lock();

        PT_BEGIN();

        while (sim->has_next())
        {
            PROC_WAIT_FOR(sim->timeout(1.0));
            std::cout << name << " requesting spam at " << sim->get_now() << std::endl;
            event = store->get(sim);
            PROC_WAIT_FOR(event);
            auto item = *(event->get_item());
            std::cout << name << " got " << item << " at " << sim->get_now() << std::endl;
        }

        PT_END();
    }

private:
    simcpp::StorePtr<std::string> store;
    simcpp::StoreGetPtr<std::string> event{};
    int name;
};

int main()
{
    auto sim = simcpp::Simulation::create();
    auto store = simcpp::Store<std::string>::create(2);
    sim->start_process<Producer>(store);
    sim->start_process<Consumer>(store, 0);
    sim->start_process<Consumer>(store, 1);
    sim->advance_by(4);
    // sim->run();
    return 0;
}