#include <bits/stdc++.h>
using namespace std;

class JobEngine {
    struct Job {
        function<void()> task;
    };

    queue<Job> jobQueue;
    mutex mtx;
    condition_variable cv;

    vector<thread> workers;
    atomic<bool> running;

    atomic<long long> jobsSubmitted;
    atomic<long long> jobsCompleted;
    atomic<long long> jobsFailed;

    void workerLoop() {
        while (true) {
            Job job;
            {
                unique_lock<mutex> lock(mtx);
                cv.wait(lock, [&]() {
                    return !jobQueue.empty() || !running;
                });

                if (!running && jobQueue.empty())
                    return;

                job = move(jobQueue.front());
                jobQueue.pop();
            }

            try {
                job.task();
                jobsCompleted++;
            } catch (...) {
                jobsFailed++;
            }
        }
    }

public:
    JobEngine(int threadCount = thread::hardware_concurrency())
        : running(true),
          jobsSubmitted(0),
          jobsCompleted(0),
          jobsFailed(0) {
        for (int i = 0; i < threadCount; i++)
            workers.emplace_back(&JobEngine::workerLoop, this);
    }

    ~JobEngine() {
        shutdown();
    }

    template <typename F>
    auto submit(F&& func) -> future<decltype(func())> {
        using RetType = decltype(func());

        promise<RetType> prom;
        future<RetType> fut = prom.get_future();

        {
            unique_lock<mutex> lock(mtx);
            if (!running)
                throw runtime_error("Engine is shutting down");

            jobQueue.push(Job{
                [func = forward<F>(func), p = move(prom)]() mutable {
                    try {
                        p.set_value(func());
                    } catch (...) {
                        p.set_exception(current_exception());
                    }
                }
            });

            jobsSubmitted++;
        }

        cv.notify_one();
        return fut;
    }

    void shutdown() {
        if (!running.exchange(false))
            return;

        cv.notify_all();
        for (auto &t : workers)
            if (t.joinable())
                t.join();
    }

    void printMetrics() {
        cout << "Jobs Submitted : " << jobsSubmitted << "\n";
        cout << "Jobs Completed : " << jobsCompleted << "\n";
        cout << "Jobs Failed    : " << jobsFailed << "\n";
    }
};
