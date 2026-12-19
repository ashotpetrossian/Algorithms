#pragma once

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

namespace algo::numbers {

// Returns a boolean table `is_prime` of size `limit + 1` where is_prime[x] is true iff x is prime.
// Runs in O(n log log n) time, handles limit == 0/1 safely, and avoids i * i overflow.
[[nodiscard]] inline std::vector<bool> sieve_is_prime(std::size_t limit) {
    if (limit == std::numeric_limits<std::size_t>::max()) {
        throw std::overflow_error("sieve_is_prime: limit + 1 overflows size_t");
    }
    std::vector<bool> is_prime(limit + 1, true);
    is_prime[0] = false;
    if (limit >= 1) {
        is_prime[1] = false;
    }

    // Mark even numbers > 2 directly, then sieve only odd primes with stride 2 * i.
    for (std::size_t j = 4; j <= limit; j += 2) {
        is_prime[j] = false;
        if (limit - j < 2) {
            break;
        }
    }

    for (std::size_t i = 3; i <= limit / i; i += 2) {
        if (is_prime[i]) {
            const std::size_t step = i * 2;
            for (std::size_t j = i * i; j <= limit; j += step) {
                is_prime[j] = false;
                if (limit - j < step) {
                    break; // Prevent size_t wrap-around near SIZE_MAX.
                }
            }
        }
    }
    return is_prime;
}

// Returns all prime numbers <= limit in ascending order.
[[nodiscard]] inline std::vector<std::size_t> primes_up_to(std::size_t limit) {
    const auto table = sieve_is_prime(limit);
    std::vector<std::size_t> primes;
    if (limit >= 2) {
        primes.push_back(2);
        for (std::size_t i = 3; i <= limit; i += 2) {
            if (table[i]) {
                primes.push_back(i);
            }
            if (limit - i < 2) {
                break;
            }
        }
    }
    return primes;
}

} // namespace algo::numbers
