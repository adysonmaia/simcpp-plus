#ifndef STORE_H_
#define STORE_H_

#include <queue>
#include "base_resource.h"

#define INF_CAPACITY (std::size_t)-1

namespace simcpp
{
    template <typename T>
    class StorePut;
    template <typename T>
    class StoreGet;
    template <typename T>
    class Store;

    template <typename T>
    using StorePutPtr = std::shared_ptr<StorePut<T>>;
    template <typename T>
    using StoreGetPtr = std::shared_ptr<StoreGet<T>>;
    template <typename T>
    using StorePtr = std::shared_ptr<Store<T>>;
    template <typename T>
    using StoreWeakPtr = std::weak_ptr<Store<T>>;

    /**
     * Request to put an item into a store.
     * The request is triggered once there is space for the item in the store
     *
     * @tparam T Class of the item
     */
    template <typename T>
    class StorePut : public Put
    {
    public:
        /**
         * Construct a new request to put an item into a store in a simulation
         *
         * @param sim The simulation
         * @param resource The store resource
         * @param item The item to be stored
         */
        explicit StorePut(SimulationPtr sim, BaseResourcePtr resource, const std::shared_ptr<T> &item) : Put(sim, resource), item(item) {}
        /**
         * Get the item in the request
         *
         * @return Item requested to be stored
         */
        const std::shared_ptr<T> &get_item() const { return item; }
        /**
         * Set the item in the request
         *
         * @param item New item
         */
        void set_item(const std::shared_ptr<T> &item) { this->item = item; }

    private:
        std::shared_ptr<T> item;
    };

    /**
     * Request to get an item from a store.
     * The request is triggered once there is an item available in the store.
     *
     * @tparam T Class of the item
     */
    template <typename T>
    class StoreGet : public Get
    {
    public:
        /**
         * Construct a new request to get an item from a store in a simulation
         *
         * @param sim The simulation
         * @param resource The store resource
         * @param item The item to be obtained
         */
        explicit StoreGet(SimulationPtr sim, BaseResourcePtr resource) : Get(sim, resource), item(nullptr) {}
        /**
         * Get the requested item
         *
         * @return requested item or nullptr if request is not yet completed
         */
        const std::shared_ptr<T> &get_item() const { return item; }
        /**
         * Set the item in the request
         *
         * @param item New item
         */
        void set_item(const std::shared_ptr<T> &item) { this->item = item; }

    private:
        std::shared_ptr<T> item;
    };

    /**
     * Resource with certain slots for storing objects.
     * By default, the storing capacity is unlimited and objects are put and retrieved from the store in a first-in first-out order
     *
     * @tparam T Class of the stored items
     */
    template <typename T>
    class Store : public BaseResource
    {
    public:
        /**
         * Create a Store resource with certain capacity
         *
         * @param capacity Maximum capacity of the store
         * @return Created store
         */
        static StorePtr<T> create(std::size_t capacity = INF_CAPACITY)
        {
            return std::make_shared<Store<T>>(capacity);
        }

        /**
         * Construct a new Store object
         *
         * @param capacity Maximum capacity of the store
         */
        explicit Store(std::size_t capacity) : capacity(capacity) {}

        /**
         * Request to put an item into the store in a simulation
         *
         * @param sim The simulation
         * @param item The item to be stored
         * @return Put request
         */
        StorePutPtr<T> put(const SimulationPtr &sim, const std::shared_ptr<T> &item)
        {
            auto event = sim->event<StorePut<T>>(shared_from_this(), item);
            enqueue_put(event);
            return event;
        }
        /**
         * Request to get an item out of the store in a simulation
         *
         * @param sim The simulation
         * @return Get request
         */
        StoreGetPtr<T> get(const SimulationPtr &sim)
        {
            auto event = sim->event<StoreGet<T>>(shared_from_this());
            enqueue_get(event);
            return event;
        }

        /**
         * Clear the store items
         *
         * @param abort Whether to abort or not the pending requests
         */
        void clear(bool abort = false) override
        {
            items = {};
            BaseResource::clear(abort);
        }

        /**
         * Get the maximum capacity of the resource
         *
         * @return Resource capacity
         */
        std::size_t get_capacity() const { return capacity; }

    private:
        std::queue<std::shared_ptr<T>> items{};
        std::size_t capacity;

        bool do_put(PutPtr event)
        {
            auto put_event = std::dynamic_pointer_cast<StorePut<T>>(event);
            if (items.size() < capacity && put_event)
            {
                items.push(put_event->get_item());
                put_event->trigger();
            }
            return false;
        }

        bool do_get(GetPtr event)
        {
            auto get_event = std::dynamic_pointer_cast<StoreGet<T>>(event);
            if (!items.empty() && get_event)
            {
                auto item = items.front();
                items.pop();
                get_event->set_item(item);
                get_event->trigger();
            }
            return false;
        }
    };

} // namespace simcpp

#endif // STORE_H_