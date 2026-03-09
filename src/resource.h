#ifndef RESOURCE_H_
#define RESOURCE_H_

#include "base_resource.h"
#include <list>

namespace simcpp
{
    class Request;
    class Release;
    class Resource;
    using RequestPtr = std::shared_ptr<Request>;
    using ReleasePtr = std::shared_ptr<Release>;
    using ResourcePtr = std::shared_ptr<Resource>;

    /**
     * Event for requesting access a resource.
     *
     * If the maximum capacity of users has not yet been reached, the request is triggered immediately.
     * If the maximum capacity has been reached, the request is triggered once an earlier usage request on the
     * resource is released.
     *
     */
    class Request : public Put
    {
    public:
        /**
         * Construct a new Request object for a resource in a simulation.
         *
         * @param sim The simulation
         * @param resource The requested resource
         */
        explicit Request(SimulationPtr sim, BaseResourcePtr resource);
    };

    /**
     * Event for releasing the usage of a resource granted by a request.
     * This event is triggered immediately.
     *
     */
    class Release : public Get
    {
    public:
        /**
         * Construct a new Release object for a requested resource in a simulation.
         *
         * @param sim The simulation
         * @param resource The requested resource
         * @param request The request
         */
        explicit Release(SimulationPtr sim, BaseResourcePtr resource, const RequestPtr &request);

        /**
         * Get the request for access a resource.
         *
         * @return The request
         */
        const RequestPtr &get_request() const;

    private:
        RequestPtr request;
    };

    /**
     * Resource with a capacity of usage slots that can be requested by processes.
     *
     * If all slots are taken, requests are enqueued.
     * Once a usage request is released, a pending request will be triggered.
     *
     */
    class Resource : public BaseResource
    {
    public:
        /**
         * Create a resource with certain capacity.
         *
         * @param capacity Maximum capacity of the resource
         * @return Created resource
         */
        static ResourcePtr create(std::size_t capacity = 1);

        /**
         * Construct a new Resource object.
         *
         * @param capacity Maximum capacity of the resource
         */
        explicit Resource(std::size_t capacity);

        /**
         * Request to access the resource in a simulation.
         *
         * @param sim The simulation
         * @return Request event
         */
        RequestPtr request(const SimulationPtr &sim);

        /**
         * Release the requested access of the resource in a simulation.
         *
         * @param sim The simulation
         * @param request The access request
         * @return Release event
         */
        ReleasePtr release(const SimulationPtr &sim, const RequestPtr &request);

        /**
         * Get the number of users currently using the resource.
         *
         * @return number of users
         */
        std::size_t get_count() const;

        /**
         * Get the maximum number of users that can currently use the resource.
         *
         * @return maximum users capacity
         */
        std::size_t get_capacity() const;

        /**
         * Clear all requests, including pending and granted requests.
         *
         * @param abort Whether to abort or not the requests
         */
        void clear(bool abort = false) override;

    private:
        std::list<RequestPtr> users{};
        std::size_t capacity;
        bool do_put(PutPtr event);
        bool do_get(GetPtr event);
    };

} // namespace simcpp

#endif // RESOURCE_H_
