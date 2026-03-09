#include "base_resource.h"
#include <functional>
#include <algorithm>
#include <stdexcept>

namespace simcpp
{

    /* Put */

    Put::Put(SimulationPtr sim, BaseResourcePtr resource) : Event(sim), resource(resource) {}

    void Put::Aborted()
    {
        if (is_triggered() || this->resource.expired())
            return;
        auto resource = this->resource.lock();
        const auto begin = resource->put_queue.begin();
        const auto end = resource->put_queue.end();
        auto iter = std::find_if(begin, end, [this](const PutPtr &p)
                                 { return p.get() == this; });
        if (iter != end)
            resource->put_queue.erase(iter);
    }

    /* Get */

    Get::Get(SimulationPtr sim, BaseResourcePtr resource) : Event(sim), resource(resource) {}

    void Get::Aborted()
    {
        if (is_triggered() || this->resource.expired())
            return;
        auto resource = this->resource.lock();
        const auto begin = resource->get_queue.begin();
        const auto end = resource->get_queue.end();
        auto iter = std::find_if(begin, end, [this](const GetPtr &p)
                                 { return p.get() == this; });
        if (iter != end)
            resource->get_queue.erase(iter);
    }

    /* Base Resource */

    BaseResource::BaseResource() {}

    BaseResource::~BaseResource()
    {
        clear(true);
    }

    void BaseResource::clear(bool abort)
    {
        for (auto &event : get_queue)
        {
            if (!event)
                continue;
            if (abort)
                event->abort();
            else
                event->trigger();
        }
        for (auto &event : put_queue)
        {
            if (!event)
                continue;
            if (abort)
                event->abort();
            else
                event->trigger();
        }
    }

    void BaseResource::enqueue_put(PutPtr event)
    {
        put_queue.push_back(event);
        event->add_handler(std::bind(&BaseResource::trigger_get, this));
        trigger_put();
    }

    void BaseResource::enqueue_get(GetPtr event)
    {
        get_queue.push_back(event);
        event->add_handler(std::bind(&BaseResource::trigger_put, this));
        trigger_get();
    }

    void BaseResource::trigger_put()
    {
        std::size_t idx = 0;
        while (idx < put_queue.size())
        {
            auto put_event = put_queue[idx];
            const auto proceed = do_put(put_event);
            if (put_event && !put_event->is_triggered())
            {
                ++idx;
            }
            else
            {
                if (put_queue.at(idx).get() != put_event.get())
                {
                    throw std::runtime_error("Put queue invariant violated");
                }
                put_queue.erase(put_queue.begin() + idx);
            }
            if (!proceed)
                break;
        }
    }

    void BaseResource::trigger_get()
    {
        std::size_t idx = 0;
        while (idx < get_queue.size())
        {
            auto get_event = get_queue[idx];
            const auto proceed = do_get(get_event);
            if (get_event && !get_event->is_triggered())
            {
                ++idx;
            }
            else
            {
                if (get_queue.at(idx).get() != get_event.get())
                {
                    throw std::runtime_error("Get queue invariant violated");
                }
                get_queue.erase(get_queue.begin() + idx);
            }
            if (!proceed)
                break;
        }
    }

}
