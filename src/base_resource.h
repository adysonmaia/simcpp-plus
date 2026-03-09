#ifndef BASE_RESOURCE_H_
#define BASE_RESOURCE_H_

#include <vector>
#include <memory>
#include "simcpp.h"

namespace simcpp
{

    class Put;
    class Get;
    class BaseResource;
    using PutPtr = std::shared_ptr<Put>;
    using GetPtr = std::shared_ptr<Get>;
    using BaseResourcePtr = std::shared_ptr<BaseResource>;
    using BaseResourceWeakPtr = std::weak_ptr<BaseResource>;

    /**
     * Generic event for requesting to put something into a resource
     *
     */
    class Put : public Event
    {
    public:
        /**
         * Construct a new event object for requesting to put something into a resource in a simulation
         *
         * @param sim The simulator
         * @param resource The resource
         */
        explicit Put(SimulationPtr sim, BaseResourcePtr resource);
        /**
         * Abort the event
         *
         */
        void Aborted() override;

    protected:
        BaseResourceWeakPtr resource;
    };

    /**
     * Generic event for requesting to get something from a resource
     *
     */
    class Get : public Event
    {
    public:
        /**
         * Construct a new event object for requesting to get something from a resource in a simulation
         *
         * @param sim The simulator
         * @param resource The resource
         */
        explicit Get(SimulationPtr sim, BaseResourcePtr resource);
        /**
         * Abort the event
         *
         */
        void Aborted() override;

    protected:
        BaseResourceWeakPtr resource;
    };

    /**
     * Abstract base class for a shared resource
     *
     * You can put something into the resources or get something out of it.
     * Subclasses must implement put and get methods that return an event that is triggered once the operation is completed.
     * If a put request cannot complete immediately (for example if the resource has reached a capacity limit)
     * it is enqueued in the put_queue for later processing. Likewise for get requests.
     *
     */
    class BaseResource : public std::enable_shared_from_this<BaseResource>
    {
    public:
        /**
         * Construct a new Base Resource object
         *
         */
        explicit BaseResource();
        virtual ~BaseResource();

        /**
         * Clear pending requests in the queues
         *
         * @param abort Whether to abort or not the pending requests
         */
        virtual void clear(bool abort = false);

        friend class Put;
        friend class Get;

    protected:
        std::vector<PutPtr> put_queue{};
        std::vector<GetPtr> get_queue{};

        /**
         * Enqueue a put event
         *
         * @param event Put event
         */
        void enqueue_put(PutPtr event);

        /**
         * Enqueue a get event
         *
         * @param event Get event
         */
        void enqueue_get(GetPtr event);

        /**
         * Trigger put events
         *
         * This method is called once a new put event has been created or a get event has been processed.
         *
         */
        void trigger_put();

        /**
         * Trigger get events
         *
         * This method is called once a new get event has been created or a put event has been processed.
         *
         */
        void trigger_get();

        /**
         * Perform the Get operation
         *
         * This method needs to be implemented by subclasses.
         * If the conditions for the get event are met, the method must trigger the event.
         * This method is called by trigger_get for every event in the get_queue,
         * as long as the return value does not evaluate False
         *
         * @param event Get event
         * @return Whether the next event in the queue should be processed or not
         */
        virtual bool do_put(PutPtr event) = 0;

        /**
         * Perform the Put operation
         *
         * This method needs to be implemented by subclasses.
         * If the conditions for the put event are met, the method must trigger the event.
         * This method is called by trigger_put for every event in the put_queue,
         * as long as the return value does not evaluate False
         *
         * @param event Put event
         * @return Whether the next event in the queue should be processed or not
         */
        virtual bool do_get(GetPtr event) = 0;
    };

} // namespace simcpp

#endif // BASE_RESOURCE_H_
