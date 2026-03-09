# SimCpp-Plus

SimCpp-Plus is an extension of [SimCpp](https://github.com/luteberget/simcpp), a discrete event simulation framework in C++, including Shared Resource capabilities of [SimPy](https://simpy.readthedocs.io/en/latest/contents.html).

Shared Resources are a way to model process interaction that forms a congestion point where processes queue up in order to use them.

There are three categories of shared resources:

* [Resources](#resources) - Resources that can be used by a limited number of processes at a time.
* [Containers](#containers) - Resources that model the production and consumption of a homogeneous, undifferentiated bulk.
* [Stores](#stores) - Resources that allow the production and consumption of objects.

## Getting Started

First check the [SimCpp documentation](https://github.com/luteberget/simcpp) to learn the basics to write a discrete event simulation using the SimCpp API.  
Then, you can look the [SimPy documentation](https://simpy.readthedocs.io/en/latest/topical_guides/resources.html) for shared resources to get a general idea of how these resources work.

## Shared Resources 

All resources share the same basic concept: The resource itself is some kind of a container with a, usually limited, capacity. Processes can either try to put something into the resource or try to get something out. If the resource is full or empty, they have to queue up and wait.

### Resources

Resources can be used by a limited number of processes at a time (e.g., a gas station with a limited number of fuel pumps). Processes request these resources to become a user (or to “own” them) and have to release them once they are done (e.g., vehicles arrive at the gas station, use a fuel-pump, if one is available, and leave when they are done).

SimCpp-Plus only implements the `Resource` type from SimPy. `PriorityResource` and `PreemptiveResource` are not yet supported. 

The `Resource` is conceptually a *semaphore*. It is created by calling `simcpp::Resource::create()` with an optional parameter specifying its capacity. It must be a positive number and defaults to 1. Then, requesting a resource is modeled by calling `simcpp::Resource::request()` method, and releasing the resource by calling `simcpp::Resource::release()`

Here is a basic example for using a resource:

```c++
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
````

This example can be compiled with `g++ -O3 -w examples/example-minimal.cpp src/simcpp.cpp src/base_resource.cpp src/resource.cpp -I./src/ -o example`.  
Another example can be found at [examples/example-resource.cpp](/examples/example-resource.cpp) file.

Note, that you have to release the resource under all conditions; for example, if you got interrupted while waiting for or using the resource.

### Containers

Containers help you modelling the production and consumption of a homogeneous, undifferentiated bulk. It may either be continuous (like water) or discrete (like apples).

You can use this, for example, to model the gas / petrol tank of a gas station. Tankers increase the amount of gasoline in the tank while cars decrease it.

The following example is a very simple model of a gas station with a limited number of fuel dispensers (modeled as `Resource`) and a tank modeled as `Container`:

```c++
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
````

This example can be compiled with `g++ -O3 -w examples/example-container.cpp src/simcpp.cpp src/base_resource.cpp src/resource.cpp -I./src/ -o example-container`.  
When executed with `./example-container`, it produces the following output:

```text
Car 0 arriving at 0
Car 0 starts refueling at 0
Car 0 done refueling at 5
Car 1 arriving at 5
Car 1 starts refueling at 5
Car 1 done refueling at 10
Car 2 arriving at 10
Car 2 starts refueling at 10
Calling tanker at 15
Car 3 arriving at 15
Car 3 starts refueling at 15
Tanker arriving at 25
Car 2 done refueling at 30
Car 3 done refueling at 30
```

Containers allow you to retrieve their current level with `simcpp::Container::get_level()` method as well as their capacity with `simcpp::Container::get_capacity()` method.

### Stores

Using Stores you can model the production and consumption of concrete objects (in contrast to the rather abstract “amount” stored in containers).

SimCpp-Plus only implements the `Store` type from SimPy. `FilterStore` and `PriorityStore` are not yet supported. 

Here is a simple example modelling a generic producer/consumer scenario:

```c++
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
    return 0;
}
```

This example can be compiled with `g++ -O3 -w examples/example-store.cpp src/simcpp.cpp src/base_resource.cpp -I./src/ -o example-store`.  
When executed with `./example-store`, it produces the following output:

```text
0 requesting spam at 1
1 requesting spam at 1
Produced spam at 2
0 got spam 0 at 2
0 requesting spam at 3
Produced spam at 4
1 got spam 1 at 4
```

As with the other resource types, you can get a store’s capacity via the `simcpp::Store::get_capacity()` method.