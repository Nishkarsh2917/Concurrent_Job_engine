#include "JobEngine.cpp"

int main() {
    JobEngine engine(4);

    auto f1 = engine.submit([]() {
        long long sum = 0;
        for (int i = 1; i <= 10000000; i++)
            sum += i;
        return sum;
    });

    auto f2 = engine.submit([]() {
        int cnt = 0;
        for (int i = 2; i <= 1000000; i++) {
            bool prime = true;
            for (int j = 2; j * j <= i; j++)
                if (i % j == 0) {
                    prime = false;
                    break;
                }
            if (prime) cnt++;
        }
        return cnt;
    });

    auto f3 = engine.submit([]() -> int {
        throw runtime_error("Job failed intentionally");
    });

    try {
        cout << "Sum result: " << f1.get() << "\n";
        cout << "Prime count: " << f2.get() << "\n";
        cout << f3.get() << "\n";
    } catch (exception &e) {
        cout << "Caught exception: " << e.what() << "\n";
    }

    engine.shutdown();
    engine.printMetrics();
}
