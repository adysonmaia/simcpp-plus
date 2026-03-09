#include "resource.h"

namespace simcpp
{

    /* Request  */

    Request::Request(SimulationPtr sim, BaseResourcePtr resource) : Put(sim, resource)
    {
    }

    /* Release */

    Release::Release(SimulationPtr sim, BaseResourcePtr resource, const RequestPtr &request) : Get(sim, resource), request(request)
    {
    }

    const RequestPtr &Release::get_request() const
    {
        return request;
    }

    /* Resource */

    ResourcePtr Resource::create(std::size_t capacity)
    {
        return std::make_shared<Resource>(capacity);
    }

    Resource::Resource(std::size_t capacity) : capacity(capacity)
    {
    }

    RequestPtr Resource::request(const SimulationPtr &sim)
    {
        auto event = sim->event<Request>(shared_from_this());
        enqueue_put(event);
        return event;
    }

    ReleasePtr Resource::release(const SimulationPtr &sim, const RequestPtr &request)
    {
        auto event = sim->event<Release>(shared_from_this(), request);
        enqueue_get(event);
        return event;
    }

    std::size_t Resource::get_count() const
    {
        return users.size();
    }

    std::size_t Resource::get_capacity() const
    {
        return capacity;
    }

    void Resource::clear(bool abort)
    {
        users = {};
        BaseResource::clear(abort);
    }

    bool Resource::do_put(PutPtr event)
    {
        auto put_event = std::dynamic_pointer_cast<Request>(event);
        if (users.size() < capacity && put_event)
        {
            users.push_back(put_event);
            put_event->trigger();
        }
        return false;
    }

    bool Resource::do_get(GetPtr event)
    {
        auto get_event = std::dynamic_pointer_cast<Release>(event);
        if (get_event)
        {
            const auto request = get_event->get_request();
            if (request)
            {
                const auto begin = users.begin();
                const auto end = users.end();
                auto iter = std::find(begin, end, request);
                if (iter != end)
                    users.erase(iter);
            }
            get_event->trigger();
        }
        return false;
    }
}