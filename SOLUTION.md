# Cache replacement implementation

`src.hpp` implements the supplied interface without STL containers. A singly
linked list owns the resident pages. Each page stores its insertion timestamp,
latest timestamp, and a circular array of its last k visit timestamps. Every
visit updates this history regardless of the active replacement policy.

FIFO minimizes insertion time, LRU minimizes latest visit time, and MRU
maximizes latest visit time. LRU-K first considers pages with fewer than k
visits, ordered by their first visit. Otherwise it minimizes the kth most
recent timestamp, found at the next write position of the full circular array.
Eviction and explicit removal destroy the page and its history, so reinsertion
starts fresh. Queries never change the cache.

Visit, TryEvict, and RemovePage take O(n) time. Construction, policy changes,
and size/empty/full queries take O(1). Destruction releases all n pages.
Storage is O(nk); timestamp arrays are allocated without initialization and
only populated entries are read. Copying is disabled to prevent shared
ownership and double deletion. A zero-capacity cache stores no pages.

## Local verification

- Supplied main.cpp: passed.
- tests/cache_test.cpp: 600,000 randomized operations against a reference
  model storing full histories, with all policy queries checked each step.
- Same randomized test under AddressSanitizer and UndefinedBehaviorSanitizer:
  passed, with no reported errors or leaks.

Run the reference tests with:

```sh
mkdir -p build
g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic tests/cache_test.cpp -o build/cache_test
build/cache_test
```

The supplied submission client was missing its `submit_code` method. The
method now posts the language and source to the existing submission endpoint
and records the returned submission ID, as intended by its CLI.

## Online judge result

- Submission ID: 879610
- Submitted implementation: commit 07c8195
- Result: Accepted, 100/100
- All eight groups passed, including performance and Valgrind checks.
- Submissions used: 1 of 5.
