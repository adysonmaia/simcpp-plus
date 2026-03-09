#ifndef CONTAINER_H_
#define CONTAINER_H_

#include "base_resource.h"
#include <type_traits>

namespace simcpp
{
    template <typename T>
    class ContainerPut;
    template <typename T>
    class ContainerGet;
    template <typename T>
    class Container;

    template <typename T>
    using ContainerPutPtr = std::shared_ptr<ContainerPut<T>>;
    template <typename T>
    using ContainerGetPtr = std::shared_ptr<ContainerGet<T>>;
    template <typename T>
    using ContainerPtr = std::shared_ptr<Container<T>>;

    /**
     * Request to put an amount of matter into a container.
     * The request will be triggered once there is enough space in the container available.
     *
     * @tparam T Type of the matter. It must be a numeric type.
     */
    template <typename T>
    class ContainerPut : public Put
    {
    public:
        /**
         * Construct a new request to put an amount of matter into a container in a simulation.
         *
         * @param sim The Simulation
         * @param resource The container resource
         * @param amount The amount of matter. It must be larger than zero.
         */
        explicit ContainerPut(SimulationPtr sim, BaseResourcePtr resource, const T amount) : Put(sim, resource), amount(amount)
        {
            static_assert(std::is_arithmetic<T>::value, "Type T must be numeric");
            if (amount <= 0)
            {
                throw std::invalid_argument("Amount must be > 0.");
            }
        }

        /**
         * Get the amount of matter to be deposited.
         *
         * @return The amount of matter
         */
        const T get_amount() const { return amount; }

    private:
        T amount;
    };

    /**
     * Request to get an amount of matter from a container.
     * The request will be triggered once there is enough matter available in the container.
     *
     * @tparam T Type of the matter. It must be a numeric type.
     */
    template <typename T>
    class ContainerGet : public Get
    {
    public:
        /**
         * Construct a new request to get an amount of matter from a container in a simulation.
         *
         * @param sim The simulation.
         * @param resource The container resource.
         * @param amount The amount of matter. It must be larger than zero.
         */
        explicit ContainerGet(SimulationPtr sim, BaseResourcePtr resource, const T amount) : Get(sim, resource), amount(amount)
        {
            static_assert(std::is_arithmetic<T>::value, "Type T must be numeric");
            if (amount <= 0)
            {
                throw std::invalid_argument("Amount must be > 0.");
            }
        }

        /**
         * Get the amount of matter to be obtained.
         *
         * @return The amount of matter
         */
        const T get_amount() const { return amount; }

    private:
        T amount;
    };

    /**
     * Resource containing up to a capacity of matter
     * which may either be continuous (like water) or discrete (like apples).
     * It supports requests to put or get matter into/from the container.
     *
     * The capacity defines the size of the container.
     * The initial amount of matter is specified by init
     *
     * @tparam T Type of the matter. It must be a numeric type.
     */
    template <typename T>
    class Container : public BaseResource
    {
    public:
        /**
         * Create a Container resource with a certain capacity in a simulation.
         *
         * @param init Initial amount of matter in the container.
         * @param capacity The size of the container.
         * @return Created container
         */
        static ContainerPtr<T> create(const T init, const T capacity)
        {
            return std::make_shared<Container<T>>(init, capacity);
        }

        /**
         * Construct a new Container object
         *
         * @param init Initial amount of matter in the container.
         * @param capacity The size of the container.
         */
        explicit Container(const T init, const T capacity) : level(init), capacity(capacity)
        {
            static_assert(std::is_arithmetic<T>::value, "Type T must be numeric");
            if (capacity <= 0)
                throw std::invalid_argument("capacity must be > 0.");
            if (init < 0)
                throw std::invalid_argument("initial amount must be >= 0.");
            if (init > capacity)
                throw std::invalid_argument("initial amount must be <= capacity.");
        }

        /**
         * Request to put an amount of matter into the container in a simulation.
         *
         * @param sim The simulation
         * @param amount The amount of matter
         * @return Put request
         */
        ContainerPutPtr<T> put(const SimulationPtr &sim, const T amount)
        {
            auto event = sim->event<ContainerPut<T>>(shared_from_this(), amount);
            enqueue_put(event);
            return event;
        }

        /**
         * Request to get an amount of matter out of the container in a simulation.
         *
         * @param sim The simulation
         * @param amount The amount of matter
         * @return Get request
         */
        ContainerGetPtr<T> get(const SimulationPtr &sim, const T amount)
        {
            auto event = sim->event<ContainerGet<T>>(shared_from_this(), amount);
            enqueue_get(event);
            return event;
        }

        /**
         * Get the current amount of the matter in the container.
         *
         * @return current level
         */
        const T get_level() const { return level; }

        /**
         * Get the maximum capacity of the container.
         *
         * @return maximum capacity
         */
        const T get_capacity() const { return capacity; }

    private:
        T capacity;
        T level;

        bool do_put(PutPtr event)
        {
            auto put_event = std::dynamic_pointer_cast<ContainerPut<T>>(event);
            if (put_event && capacity - level >= put_event->get_amount())
            {
                level += put_event->get_amount();
                put_event->trigger();
                return true;
            }
            return false;
        }

        bool do_get(GetPtr event)
        {
            auto get_event = std::dynamic_pointer_cast<ContainerGet<T>>(event);
            if (get_event && level >= get_event->get_amount())
            {
                level -= get_event->get_amount();
                get_event->trigger();
                return true;
            }
            return false;
        }
    };

} // namespace simcpp

#endif // CONTAINER_H_