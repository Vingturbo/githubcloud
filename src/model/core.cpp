#include "core.hpp"

namespace core
{
    mg_mgr g_mgr;
    std::vector<InetWorkRegMsg_t *> g_tasks;
    std::mutex g_tasks_mutex;

    const uint8_t *find_crlfcrlf(const uint8_t *p, size_t n)
    {
        if (n < 4)
            return nullptr;
        for (size_t i = 0; i + 4 <= n; i++)
        {
            if (p[i] == '\r' && p[i + 1] == '\n' && p[i + 2] == '\r' && p[i + 3] == '\n')
                return p + i;
        }
        return nullptr;
    }

    void enqueue(InetWorkRegMsg_t *msg, const uint8_t *data, size_t len)
    {
        {
            std::lock_guard<std::mutex> lock(msg->queue_mutex);
            msg->queue.insert(msg->queue.end(), data, data + len);
        }
        if (msg->fn)
            msg->fn(msg);
    }

    void on_event(mg_connection *c, int ev, void *ev_data)
    {
        auto *msg = static_cast<InetWorkRegMsg_t *>(c->fn_data);

        switch (ev)
        {
        case MG_EV_CONNECT:
        {
            int err = ev_data ? *(int *)ev_data : -1;
            std::fprintf(stderr, "[EV] CONNECT err=%d (%s) fn_data=%p\n",
                         err, err ? strerror(err) : "ok", (void *)msg);
            break;
        }
        case MG_EV_OPEN:
            std::fprintf(stderr, "[EV] OPEN fn_data=%p\n", (void *)msg);
            break;
        case MG_EV_RESOLVE:
            std::fprintf(stderr, "[EV] RESOLVE\n");
            break;
        case MG_EV_TLS_HS:
            std::fprintf(stderr, "[EV] TLS_HS done\n");
            break;
        case MG_EV_READ:
            std::fprintf(stderr, "[EV] READ len=%u\n", (unsigned)c->recv.len);
            break;
        case MG_EV_WRITE:
            std::fprintf(stderr, "[EV] WRITE\n");
            break;
        case MG_EV_HTTP_MSG:
            std::fprintf(stderr, "[EV] HTTP_MSG\n");
            break;
        case MG_EV_CLOSE:
            std::fprintf(stderr, "[EV] CLOSE\n");
            break;
        case MG_EV_POLL:
            break;
        default:
            std::fprintf(stderr, "[EV] %d\n", ev);
            break;
        }

        if (!msg)
            return; // fn_data 无效时直接返回，不崩

        if (ev == MG_EV_CONNECT)
        {
            int err = ev_data ? *(int *)ev_data : -1;
            if (err != 0)
                msg->error = true;
        }
        else if (ev == MG_EV_READ)
        {
            if (!msg->header_consumed)
            {
                const uint8_t *p = find_crlfcrlf((const uint8_t *)c->recv.buf, c->recv.len);
                if (!p)
                {
                    if (c->recv.len > 3)
                        mg_iobuf_del(&c->recv, 0, c->recv.len - 3);
                    return;
                }
                size_t header_len = (size_t)(p - (const uint8_t *)c->recv.buf) + 4;
                size_t body_len = c->recv.len - header_len;
                if (body_len > 0)
                    enqueue(msg, (const uint8_t *)c->recv.buf + header_len, body_len);
                mg_iobuf_del(&c->recv, 0, header_len + body_len);
                msg->header_consumed = true;
                return;
            }
            if (c->recv.len > 0)
            {
                enqueue(msg, (const uint8_t *)c->recv.buf, c->recv.len);
                mg_iobuf_del(&c->recv, 0, c->recv.len);
            }
        }
        else if (ev == MG_EV_HTTP_MSG || ev == MG_EV_CLOSE)
        {
            if (msg->finished.exchange(true))
                return;
            if (ev == MG_EV_CLOSE && !msg->header_consumed)
                msg->error = true;
            if (msg->out)
            {
                std::fclose(msg->out);
                msg->out = nullptr;
            }
            if (msg->fn)
                msg->fn(msg);
        }
    }

    void RegInetWork(InetWorkRegMsg_t &WorkMsg)
    {
        mg_connection *c = mg_http_connect(&g_mgr, WorkMsg.url.c_str(), on_event, &WorkMsg);

        if (!c)
        {
            WorkMsg.error = true;
            WorkMsg.finished = true;
            if (WorkMsg.fn)
                WorkMsg.fn(&WorkMsg);
            return;
        }

        std::lock_guard<std::mutex> lock(g_tasks_mutex);
        g_tasks.push_back(&WorkMsg);
    }

    std::vector<InetWorkRegMsg_t *> snapshot_tasks()
    {
        std::lock_guard<std::mutex> lock(g_tasks_mutex);
        return g_tasks;
    }

    void remove_task(InetWorkRegMsg_t *msg)
    {
        std::lock_guard<std::mutex> lock(g_tasks_mutex);
        auto it = std::find(g_tasks.begin(), g_tasks.end(), msg);
        if (it != g_tasks.end())
            g_tasks.erase(it);
    }
}