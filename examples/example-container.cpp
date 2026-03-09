#include <iostream>
#include "container.h"
#include "resource.h"

class GasStation;
class Tanker;
class Car;
class CarGenerator;

using GasStationPtr = std::shared_ptr<GasStation>;

class GasStation : public simcpp::Process
{
public:
    explicit GasStation(simcpp::SimulationPtr sim) : Process(sim)
    {
        gas_tank = simcpp::Container<int>::create(100, 1000);
        fuel_dispensers = simcpp::Resource::create(2);
    }

    bool Run() override
    {
        auto sim = this->sim.lock();

        PT_BEGIN();
        while (sim->has_next())
        {
            if (gas_tank->get_level() < 100)
            {
                std::cout << "Calling tanker at " << sim->get_now() << std::endl;
                sim->start_process<Tanker>(std::dynamic_pointer_cast<GasStation>(shared_from_this()));
            }
            PROC_WAIT_FOR(sim->timeout(15));
        }
        PT_END();
    }

    simcpp::ContainerPtr<int> gas_tank{};
    simcpp::ResourcePtr fuel_dispensers{};
};

class Tanker : public simcpp::Process
{
public:
    explicit Tanker(simcpp::SimulationPtr sim, const GasStationPtr &gas_station)
        : Process(sim), gas_station(gas_station)
    {
    }

    bool Run() override
    {
        auto sim = this->sim.lock();
        int amount;

        PT_BEGIN();

        PROC_WAIT_FOR(sim->timeout(10));
        std::cout << "Tanker arriving at " << sim->get_now() << std::endl;
        amount = gas_station->gas_tank->get_capacity() - gas_station->gas_tank->get_level();
        event = gas_station->gas_tank->put(sim, amount);
        PROC_WAIT_FOR(event);

        PT_END();
    }

private:
    GasStationPtr gas_station;
    simcpp::ContainerPutPtr<int> event{};
};

class Car : public simcpp::Process
{
public:
    explicit Car(simcpp::SimulationPtr sim, const GasStationPtr &gas_station, const int name)
        : Process(sim), gas_station(gas_station), name(name)
    {
    }

    bool Run() override
    {
        auto sim = this->sim.lock();

        PT_BEGIN();
        std::cout << "Car " << name << " arriving at " << sim->get_now() << std::endl;
        request = gas_station->fuel_dispensers->request(sim);
        PROC_WAIT_FOR(request);

        std::cout << "Car " << name << " starts refueling at " << sim->get_now() << std::endl;
        PROC_WAIT_FOR(gas_station->gas_tank->get(sim, 40));
        PROC_WAIT_FOR(sim->timeout(5));
        std::cout << "Car " << name << " done refueling at " << sim->get_now() << std::endl;

        PROC_WAIT_FOR(gas_station->fuel_dispensers->release(sim, request));
        PT_END();
    }

private:
    GasStationPtr gas_station;
    int name;
    simcpp::RequestPtr request{};
};

class CarGenerator : public simcpp::Process
{
public:
    explicit CarGenerator(simcpp::SimulationPtr sim, const GasStationPtr &gas_station)
        : Process(sim), gas_station(gas_station)
    {
    }

    bool Run() override
    {
        auto sim = this->sim.lock();

        PT_BEGIN();
        for (i = 0; i < 4; ++i)
        {
            sim->start_process<Car>(gas_station, i);
            PROC_WAIT_FOR(sim->timeout(5));
        }
        PT_END();
    }

private:
    GasStationPtr gas_station;
    int i;
};

int main()
{
    auto sim = simcpp::Simulation::create();
    auto gas_station = std::make_shared<GasStation>(sim);
    sim->run_process(gas_station);
    sim->start_process<CarGenerator>(gas_station);
    sim->run();
    return 0;
}