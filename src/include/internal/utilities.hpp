#pragma once

#include <chrono>

namespace iris::util {
    struct timer_t {
    private:
        using clock = std::chrono::steady_clock;
        template<typename Clock>
        using time_point = std::chrono::time_point<Clock>;

        time_point<clock> start_time;
        time_point<clock> end_time;

        bool ended = false;

        clock::duration elapsed();
    public:
        timer_t(bool start = true);
        void start();
        void stop();
        double ms();
        double us();
        double sec();
        double min();
        double hr();
        enum class unit_flag_t : uint8_t {
            us   = 1 << 0,
            ms   = 1 << 1,
            sec  = 1 << 2,
            min  = 1 << 3,
            hr   = 1 << 4,
            day  = 1 << 5,
            all  = us | ms | sec | min | hr | day,
        };
        [[nodiscard]] std::string to_str(unit_flag_t flags = unit_flag_t::all);
    };
    
    template<auto OnConstruct, auto OnDestruct>
    struct scoped_action {
        constexpr scoped_action() noexcept {
            OnConstruct();
        }

        constexpr ~scoped_action() noexcept {
            OnDestruct();
        }
    };

    void wait_for(double seconds) noexcept;
}
