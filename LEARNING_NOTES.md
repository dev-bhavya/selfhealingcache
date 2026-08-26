# Self-Healing Cache: Learning and Design Notes

Last updated: 2026-08-25

## Goal

Build an in-memory key-value store in C++ with:

- average O(1) lookup;
- a custom LRU eviction policy;
- TTL-based expiration;
- thread safety;
- segmented locking for concurrency.

The implementation is being built and reviewed incrementally. Correctness is established before TTL or concurrency is added.

## Learning approach

- Implement one small operation at a time.
- Compile with warnings, AddressSanitizer, and UndefinedBehaviorSanitizer.
- State and test invariants instead of relying only on expected output.
- Keep `using namespace std;` in learning `.cpp` files for readability.
- Avoid `using namespace std;` in future header files because it affects every file that includes the header.

## Canonical repository and source layout

The canonical project repository is now:

```text
/Users/bhavymit/Projects/selfhealingcache
```

Future reviews, builds, and documentation updates should use this lowercase Git repository rather than the earlier `/Users/bhavymit/Projects/SelfHealingCache` learning directory.

Current source responsibilities:

| File | Responsibility |
|---|---|
| `Node.h` | Node data and link representation |
| `DoublyLinkedList.h` | List interface |
| `DoublyLinkedList.cpp` | List operation implementations |
| `LRUCache.h` | Cache interface and owned state declaration |
| `LRUCache.cpp` | Cache behavior implementation |
| `main.cpp` | Temporary learning driver and integration checks |
| `.vscode/tasks.json` | Multi-file C++17 build task |
| `.vscode/launch.json` | LLDB launch configuration |

The repository uses separate declarations and definitions as the way forward. Learning helpers may remain in `main.cpp` temporarily, but completed cache behavior should migrate behind the `LRUCache` interface.

## Planned architecture

```text
SegmentedCache
  -> Segment selected using hash(key)
      -> unordered_map: key to Node pointer
      -> custom doubly linked list: LRU order
      -> mutex: protects that segment
```

The map will provide average O(1) lookup. The custom list will provide O(1) recency updates and eviction when the relevant node is already known.

## Roadmap

1. Nodes and pointer traversal - completed.
2. Doubly linked list operations - completed.
3. Hash-indexed single-thread behavior and bounded eviction helper - completed.
4. Owning single-threaded `LRUCache` class - in progress.
5. Memory ownership and cleanup.
6. TTL using a monotonic clock.
7. Thread safety with one mutex as a learning step.
8. Segmented locking.
9. Concurrency tests, stress tests, and documentation of limitations.

## Completed milestone: nodes and traversal

Each `Node` currently stores an integer key, integer value, and pointers to the next and previous nodes.

Key pointer concepts:

| Expression | Meaning |
|---|---|
| `Node node` | an actual Node object |
| `Node* pointer` | a variable containing a Node's address |
| `&node` | the address of an object |
| `*pointer` | the actual object at that address; this is dereferencing |
| `pointer->key` | shorthand for `(*pointer).key` |
| `nullptr` | a pointer that points to no object |

Traversal functions accept `const Node*` because they move a local pointer through the list but do not modify the nodes.

### Object lifetime decision

The current nodes and list are local stack objects. This is sufficient for pointer-learning exercises because they remain alive until `main()` exits. Heap allocation with `new` is not needed yet and would require clear ownership plus matching deletion.

## Completed milestone: insert at front

Verified on 2026-08-22 with Apple Clang, warnings enabled, AddressSanitizer, and UndefinedBehaviorSanitizer.

After inserting nodes 1, 2, and 3 at the front:

```text
head/MRU -> node3 <-> node2 <-> node1 <- tail/LRU
```

Observed traversal:

```text
Forward:  3 2 1
Backward: 1 2 3
```

### List orientation contract

The project uses these definitions:

- `head` is the most recently used end.
- `tail` is the least recently used end.
- `next` moves from head toward tail.
- `prev` moves from tail toward head.

The opposite pointer orientation can also work with the same complexity. The selected convention is preferred because `next` traversal begins at `head`, matches common linked-list terminology, and reduces translation errors when studying standard resources.

The important correctness rule is consistency: all insertion, removal, traversal, promotion, and eviction operations must follow the same contract.

### Current invariants

For a valid list:

- an empty list has `head == nullptr` and `tail == nullptr`;
- a one-node list has `head == tail`;
- `head->prev == nullptr` when the list is non-empty;
- `tail->next == nullptr` when the list is non-empty;
- if `A->next == B`, then `B->prev == A`;
- every node reachable from head is also reachable from tail in reverse.

## Completed milestone: remove a known node

Implement `removeNode(Node* node)` in the doubly linked list. It will detach a node without deleting it.

Required cases:

1. `node == nullptr`;
2. removing the only node;
3. removing the head;
4. removing the tail;
5. removing a middle node.

After removal, clear the removed node's `prev` and `next` pointers. This makes its detached state explicit and reduces accidental reuse of stale links.

This operation must be O(1): it receives the node pointer directly and must not search the list.

### First review: correction required

The first implementation compiled cleanly on 2026-08-22, but runtime sanitizer verification found a null-pointer dereference when `removeNode(nullptr)` attempted to read `node->next` before checking the pointer itself.

Additional invariant failures identified during review:

- removing the head must clear the new head's `prev` link;
- removing the tail must clear the new tail's `next` link;
- `node->next == nullptr && node->prev == nullptr` is not sufficient proof that the node is the list's only node, because any detached node has the same links;
- the only-node case should be identified through the list's ownership boundaries: the supplied node is both `head` and `tail`;
- testing only forward traversal can hide a broken `prev` chain, so both traversal directions must be checked after every mutation.

For this learning implementation, `removeNode` has the precondition that a non-null supplied node belongs to this list. Verifying arbitrary membership would require an O(n) search and would conflict with the O(1) operation required by the future LRU cache.

### Second review: implementation corrected

The corrected implementation was compiled and executed on 2026-08-22 with warnings, AddressSanitizer, and UndefinedBehaviorSanitizer enabled. The null, only-node, head, tail, and middle control paths now preserve the intended links by inspection, and the exercised sequence completed without runtime errors.

The final test requirement was subsequently added: both forward and backward traversal are now checked after each removal. The exercised middle, head, tail, only-node, and null cases run without sanitizer failures.

## Completed milestone: move a node to the front

Purpose: when an LRU cache successfully accesses an existing key, that entry becomes the most recently used entry and must move to `head`.

The operation should compose the already verified list operations: detach the known node and insert that same node at the front. It must remain O(1), must not allocate or delete a node, and must treat a null pointer as a no-op. A node already at `head` should leave the observable order unchanged.

Verified cases on 2026-08-22:

- moving a middle node to head;
- moving tail to head;
- moving the existing head;
- passing a null pointer;
- checking both traversal directions after each operation.

## Completed milestone: detach the tail for eviction

Implement an O(1) list operation that removes and returns the current tail node. It should return `nullptr` for an empty list. For a non-empty list, preserve the old tail pointer, reuse the verified `removeNode` operation to detach it, and return that same pointer without allocating or deleting anything.

This will become the LRU cache's eviction primitive: the cache needs the removed node's key so it can also remove the matching map entry before the node's memory is eventually released by the cache owner.

Verified on 2026-08-22: successive calls returned keys 1, 2, and 3 from the order `3 2 1`, left the list empty, and then returned `nullptr`. Compilation and execution completed without warnings or sanitizer failures.

`removeNode` already clears the detached node's links, so clearing them again inside `removeTail` is harmless but redundant. Reverse traversal after each removal and explicit checks of the returned node's cleared links remain useful test-quality improvements.

At this point the custom doubly linked list supports all primitives required by LRU ordering:

- insert a node at the MRU end;
- detach a known node;
- promote a known node to MRU;
- detach and return the LRU node.

## Completed milestone: add a hash index without cache ownership

Use `unordered_map<int, Node*>` as a temporary index over the existing stack-allocated nodes. This exercise connects the key-lookup structure to the custom recency structure without adding heap ownership yet.

The index must map each key to the exact same `Node` object that is linked in the list. A successful lookup should provide the node pointer, which can be passed directly to `moveToFront` in O(1). A missing lookup must be detected without creating a new map entry.

Using `unordered_map` does not violate the from-scratch LRU requirement: the map supplies key lookup, while the custom list and cache code implement recency and eviction policy.

Verified on 2026-08-22:

- the index mapped keys 1, 2, and 3 to the exact stack-allocated list nodes;
- finding key 2 returned its node pointer and promoted the order from `3 2 1` to `2 3 1`;
- finding missing key 99 returned `end()` and did not alter list order;
- forward and backward traversal remained consistent;
- compilation and sanitizer execution completed cleanly.

`find()` is preferred for lookup because `operator[]` inserts a default value when the key is absent. A future test should also assert that map size remains unchanged after a miss.

## Completed milestone: implement cache get behavior

Implement a temporary `getValue` function using the existing map and list. It should look up a key without inserting it, return a clear miss result when absent, and promote the found node to `head` before returning its value.

This establishes an important LRU fact: `get` reads the stored value but mutates recency state. Consequently, the future thread-safe implementation cannot treat a successful `get` as a lock-free or shared-read-only operation.

Verified on 2026-08-22:

- key 2 returned value 20 and changed order from `3 2 1` to `2 3 1`;
- missing key 99 returned the temporary sentinel -1 without changing order;
- key 1 returned value 10 and changed order to `1 2 3`;
- forward and backward traversal agreed after every call;
- compiler warnings and runtime sanitizers were clean.

The test should additionally check `mapping.size()` before and after the miss. The implementation uses `find()`, so the current code does not insert on a miss, but an explicit test will protect that behavior from future regression.

## Completed milestone: update an existing cache entry

Implement the existing-key portion of `put` as a temporary standalone function. It should search without inserting, return `false` when the key is absent, and on a hit update the existing node's value, promote that same node to `head`, and return `true`.

This step deliberately excludes new-node allocation, capacity enforcement, eviction, and deletion. Those introduce memory ownership and will be handled in the following milestone.

Verified on 2026-08-22:

- updating key 2 returned `true`, changed its value from 20 to 200, and promoted it to head;
- map size remained 3;
- updating missing key 99 returned `false`, and the subsequent get returned the temporary miss sentinel;
- list order and map size remained unchanged on the miss;
- warnings and sanitizers were clean.

## Completed milestone: insert a caller-owned new node

Implement a temporary `insertNewNode` function that accepts the existing map, list, and a `Node*`. The caller continues to own the stack-allocated node during this exercise.

Required contract:

- return `false` for `nullptr`;
- return `false` when the key already exists, without changing either structure;
- otherwise add the key-to-pointer entry, insert the same node at head, and return `true`;
- do not allocate, delete, or enforce capacity yet.

Prefer inserting into the map before mutating the list. Map insertion can fail because of a duplicate key and can throw during allocation; changing the list only after successful map insertion avoids needing to roll back a partial list update. This begins the broader topic of keeping multiple data structures consistent when one logical operation updates both.

### First review: implementation correct, duplicate test correction required

The implementation compiled and ran cleanly with sanitizers on 2026-08-22. New key 4 was inserted at head and null input was rejected without mutation.

The duplicate test created a separate node with key 2 but accidentally passed the already-inserted key-4 node to `insertNewNode`. Before completing the milestone, pass the separate duplicate-key node and verify that key 2 still maps to the original node address and original value. Give the duplicate a visibly different value so an unintended replacement cannot be hidden.

### Second review: completed

The duplicate test was corrected to pass the separate key-2 node. New, duplicate, and null cases all preserved map/list size and order as intended, and sanitizer execution remained clean. Explicit assertions for pointer identity and a visibly different duplicate value remain recommended test-strength improvements.

## Next milestone: enforce capacity with one LRU eviction

Implement a temporary `evictIfNeeded` function over the existing map and list. If map size is within capacity, return `nullptr` without mutation. If size exceeds capacity by one, detach the list tail, erase that node's key from the map, and return the detached node pointer.

The caller still owns the stack node, so this milestone must not delete it. The function temporarily assumes each insertion can exceed capacity by at most one; this matches one-at-a-time `put` calls and will be captured as a precondition until the logic is encapsulated.

This operation demonstrates a cross-structure invariant: every node in the recency list must have exactly one matching map entry, and every map pointer must refer to a node currently present in the list.

### Review status: logic correct, capacity type correction required

Verified on 2026-08-22: with capacity 3 and order `4 3 2 1`, the function returned node 1, erased key 1, preserved order `4 3 2`, and returned `nullptr` on the following within-capacity call. Runtime sanitizers were clean.

The compiler reported a signed/unsigned comparison because `unordered_map::size()` returns an unsigned size type while capacity is currently `int`. Capacity should use `size_t` consistently. Besides removing the warning, this prevents negative capacity from being silently converted to a very large unsigned value.

## Remaining roadmap from bounded eviction

Approximately 11 learning milestones remain:

1. close the capacity-type correction;
2. introduce an owning `LRUCache` class and explicit node-lifetime policy;
3. implement the new-key `put` path with allocation and cleanup;
4. unify existing-key update, insertion, eviction, and `get` inside the class;
5. cover capacity-zero, duplicate, removal, and single-thread correctness cases;
6. add TTL representation and lazy expiration on `get`;
7. add TTL-aware updates and explicit expired-entry cleanup;
8. add a single mutex as a correctness-first concurrency baseline;
9. design key routing, capacity distribution, and semantics for segments;
10. implement segmented locking and per-segment LRU/TTL;
11. run concurrency stress/race checks, benchmark, and finalize design documentation.

Estimated remaining effort at the current incremental pace is roughly 12-20 focused hours. At one hour per day, expect about 2-3 weeks; at two focused hours per day, about 1-2 weeks. Concurrency debugging is the largest uncertainty and may extend this range.

## Repository structure review: 2026-08-23

### Verified

- Git repository is on branch `main` with the source-layout commits present.
- The VS Code task compiles all three translation units: `main.cpp`, `DoublyLinkedList.cpp`, and `LRUCache.cpp`.
- The same multi-file project compiled and ran with AddressSanitizer and UndefinedBehaviorSanitizer enabled.
- No runtime sanitizer failure occurred when constructing `LRUCache(3)`.
- `Node.h` and `DoublyLinkedList.h` use `#pragma once`.
- List state remains private and its declarations are separated from definitions.

### Improvements required before node ownership

1. `LRUCache::capacity` and its constructor parameter must use `size_t`, matching container sizes and preventing negative-capacity conversion problems.
2. Delete the `LRUCache` copy constructor and copy-assignment operator. Once the class owns heap nodes, default shallow copying would allow two caches to delete the same nodes.
3. Add `#pragma once` to `LRUCache.h`.
4. Remove `using namespace std;` from `LRUCache.h`. It remains acceptable in learning `.cpp` files, but a header injects it into every including translation unit.
5. Remove `<iostream>` from `LRUCache.h`; implementation-only output dependencies belong in `LRUCache.cpp`.
6. The constructor currently prints as a side effect. This is acceptable during a short learning checkpoint, but the cache library should ultimately remain silent and let callers decide how to log.
7. The current compiler warning reports that private field `capacity` is unused. This is expected until `put` enforces capacity, but warning-free builds remain the target.
8. The existing standalone `getValue`, update, insert, and eviction helpers in `main.cpp` are temporary scaffolding. Their behavior should move into `LRUCache` rather than remain public free functions.

### Current ownership contract

The intended contract remains:

```text
LRUCache owns every dynamically allocated Node.
unordered_map stores non-owning Node pointers.
DoublyLinkedList stores non-owning Node pointers.
Eviction and destruction release owned nodes exactly once.
```

This contract is documented but not implemented yet: the current `LRUCache` constructor creates no nodes and has no destructor. The next implementation milestone must establish the safe class interface before allocation begins.

## Ownership milestone review: 2026-08-25

### Interface hardening status

Completed:

- `LRUCache.h` now has `#pragma once`;
- `LRUCache` capacity and constructor parameter use `size_t`;
- the map type is qualified with `std::` in the header;
- `LRUCache` copy construction and copy assignment are deleted;
- `DoublyLinkedList` copy construction is deleted.

Remaining interface improvements:

- delete `DoublyLinkedList` copy assignment as well;
- remove implementation-only `<iostream>` from `LRUCache.h`;
- prefer `std::size_t` with `<cstddef>` in the header;
- make `size()` and `contains()` `const` because they do not mutate cache state;
- eventually remove constructor printing from library classes.

### Owned insertion status

The new-key path correctly rejects duplicates, allocates a node, inserts the same pointer into the map and list, and evicts plus deletes the LRU node when capacity is exceeded. A review-only no-op destructor allowed the capacity-2 sequence to run and confirmed that key 1 is evicted while keys 2 and 3 remain.

The actual project does not currently link because `~LRUCache()` is declared in the header but has no definition in `LRUCache.cpp`. This is a required correctness fix, not a minor test gap. The destructor must delete every node still owned by the cache exactly once and leave no list/map entry referring to deleted storage.

The current platform's AddressSanitizer reports that explicit leak detection is unsupported, so destructor correctness must also be established through ownership reasoning and observable cleanup tests rather than treating the sanitizer as proof of no leaks.

### Next correction target

Complete the destructor and remaining copy-assignment protection before adding final `put`/`get` methods. One safe cleanup strategy is to repeatedly detach the list tail, erase its key from the map, and delete that node until the list is empty. Do not dereference a node after deletion.

### Correction review: ownership cleanup completed

Verified on 2026-08-25 using the real project without a destructor stub:

- all translation units link successfully;
- `DoublyLinkedList` copy assignment is now deleted;
- the cache destructor repeatedly detaches tail, erases its map entry, and deletes the node;
- capacity-2 insertion evicts key 1 and retains keys 2 and 3;
- duplicate key 3 is rejected;
- program shutdown reaches the real destructor without invalid-access sanitizer errors.

One interface correction remains: `size_t const size()` and `bool const contains(...)` apply `const` to values returned by copy, where it has no useful effect. The member-function qualifier belongs after the parameter list: `size() const` and `contains(...) const`. Use `std::size_t` in the public header with `<cstddef>`.

## Next milestone: move get behavior into LRUCache

After correcting the const placement, add `LRUCache::get(int key)`. A miss returns the temporary sentinel -1 without mutation. A hit promotes the mapped node to list head and returns its value.

Verify LRU behavior through the public interface: with capacity 2, insert keys 1 and 2, access key 1, then insert key 3. Key 2—not key 1—must be evicted. This proves that a successful get updates recency rather than merely returning a value.

## Future design decisions

### LRU

New or accessed nodes move to `head`. When capacity is exceeded, the node at `tail` is evicted. A `get()` changes recency, so it is not a logically read-only cache operation.

### TTL

Expiration will use `std::chrono::steady_clock`, which is monotonic. Initial expiration will be lazy during access, followed by an explicit cleanup operation. Background cleanup will be considered only after correctness is established.

### Segmented locking

Each segment will own its map, list, capacity, and mutex. Operations on different segments can proceed concurrently. This produces exact LRU order within each segment, not one globally exact LRU order across the entire cache.

## References

- [VisuAlgo linked-list visualization](https://visualgo.net/en/list?mode=LL)
- [cppreference: unordered_map](https://en.cppreference.com/cpp/container/unordered_map)
- [cppreference: steady_clock](https://en.cppreference.com/cpp/chrono/steady_clock)
- [C++ Core Guidelines: concurrency](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#cp-concurrency)

## Verification command

```bash
clang++ -std=c++17 -Wall -Wextra -Wpedantic \
  -fsanitize=address,undefined -g \
  main.cpp DoublyLinkedList.cpp LRUCache.cpp -o cache_lab

./cache_lab
```

## Batched milestone checkpoint: 2026-08-25

To reduce review overhead, implementation review is being batched. The final
`put` API and `std::optional<int>` return type for `get` have been attempted,
and TTL metadata is now in progress. Lazy expiry removal in `get` is explicitly
postponed until the current code compiles.

The current multi-file build does not compile. The key learning issue is the
difference between a duration and a time point:

```text
ttl                         = duration, for example 500 milliseconds
steady_clock::now()         = time point
steady_clock::now() + ttl   = time point stored as expiresAt
```

Required corrections before lazy expiry:

- `Node` must receive and store `steady_clock::time_point`, not construct a
  time point directly from the TTL duration;
- use `auto` or `steady_clock::time_point` for `now() + ttl`, not
  `milliseconds`;
- an empty `optional<int>` is returned as `nullopt`, not `nullptr`;
- complete the migration from `putNew` to `put`, including callers and the new
  key insertion path;
- retain the earlier interface correction: `size() const` and
  `contains(int) const` use trailing member-function `const`.

Review evidence: all three translation units were compiled together with C++17,
strict warnings, AddressSanitizer, and UndefinedBehaviorSanitizer. Compilation
stopped at the type/signature errors above, so no runtime or sanitizer claim is
made for this checkpoint.

## Four-milestone batch review: 2026-08-25

The final `put`, `optional`-returning `get`, TTL metadata, and lazy expiration
path now compile and pass the combined review. The project and an independent
review harness were built from all translation units with C++17, strict
warnings, AddressSanitizer, and UndefinedBehaviorSanitizer. Verified behavior:

- a successful `get` promotes its node, so the correct LRU key is evicted;
- updating an existing key changes its value and resets its expiry without
  increasing cache size;
- storing `-1` remains distinguishable from a miss through `optional<int>`;
- accessing an expired key removes it from the list and map, deletes it, and
  returns `nullopt`;
- capacity zero finishes with no stored entry;
- no sanitizer error occurred in these scenarios.

### TTL lifetime clarification

Reaching `expiresAt` does not automatically run code or delete a node. The
current implementation uses lazy expiration: the allocation remains in the map
and list until `get` checks that particular key, normal capacity eviction removes
it, or the cache destructor runs. Consequently, before `get(expiredKey)`, the
current `contains(expiredKey)` is true and `size()` includes that expired entry.

Automatic prompt removal would require an active cleanup mechanism, such as a
periodic cleanup method invoked by the application or a background thread. That
adds scheduling, synchronization, shutdown, and lifetime concerns, so it should
follow basic thread safety rather than be added now.

### Improvements before concurrency

- In `put`, use one `mapping.find(key)` result instead of `contains(key)` followed
  by `mapping[key]`. Besides avoiding a second lookup, this prevents
  `operator[]` from becoming dangerous when locking is introduced.
- Restore an early return for capacity zero to avoid allocating a node only to
  evict and delete it immediately.
- Define whether public `contains` and `size` expose physical membership or
  logical, unexpired membership. The current behavior is physical membership.
