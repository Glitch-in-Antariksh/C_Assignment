# Adaptive Food Delivery Network (CEP 3)

A small C program that simulates how a food delivery platform decides **which rider should
deliver which order**. It is built for the *Data Structures Using C* course, CEP 3:
*Adaptive Food Delivery Network Optimization*.

The program is deliberately small so that every part can be explained and traced by hand.

---

## 1. The problem

A delivery platform receives many orders. Each order must be given to a rider so that:

- customers get their food quickly (priority customers first),
- riders do not travel more than necessary,
- a rider never carries more than their capacity,
- orders are handled again if something changes (cancellation, rider unavailable,
  restaurant closed),
- the system warns when an order is likely to be late.

## 2. What the program does

1. Loads the city map, restaurants, riders, orders and priority settings from text files.
2. Puts incoming orders in a **queue**, then moves them into a **priority heap** ordered by
   delivery deadline.
3. For each order (most urgent first), finds the **best rider**: the available rider with
   enough capacity who can deliver it in the shortest estimated time.
4. Prints the assignment, the route, the estimated time (ETA) and a **delay alert** if the
   ETA is longer than the target for that customer's subscription.
5. Lets you cancel orders, mark riders or restaurants unavailable, and mark deliveries
   complete. After every change, waiting orders are tried again automatically.

---

## 3. Data structures used

| Structure | Used for | Why this one | Cost |
|---|---|---|---|
| **Circular queue** | Incoming orders, in arrival order | First come, first in; reuses array space | enqueue / dequeue **O(1)** |
| **Binary min-heap** (priority queue) | Picking the next most urgent order | Always gives the smallest deadline first | insert / remove **O(log N)** |
| **Weighted graph** (adjacency matrix) | The city: locations are vertices, roads are edges with distance in km | Simple to display and trace; fine for a small city | space **O(V²)** |
| **Singly linked list** | Riders | Riders can be added or removed easily; we scan them one by one | scan **O(R)** |

**Algorithm:** Dijkstra's shortest path (array version) finds the shortest route between two
locations. Cost **O(V²)**.

### Records

```c
Order:      id, orderTime, restaurantID, customerLocation, quantity,
            tier (1 Premium, 2 Standard, 3 Basic),
            status (0 pending, 1 assigned, 2 delivered, 3 cancelled),
            riderID, estimatedTime, distance, arrivalSequence

Rider:      id, location, capacity, load, available, down, next
Restaurant: id, name, location, available, prepTime
```

---

## 4. How priority works

Each order gets a **deadline**:

```
deadline = order time + SLA for the customer's tier
```

The SLA (target delivery time in minutes) is read from `config.txt`:

| Tier | Default SLA |
|---|---|
| PREMIUM | 25 min |
| STANDARD | 40 min |
| BASIC | 60 min |

The heap always returns the order with the **earliest deadline**. If two deadlines are equal,
the order that arrived first goes first (`arrivalSequence`).

**Why deadline and not just tier?** Premium customers still go first, but an old Basic order
slowly becomes more urgent than a new Standard one, so Basic orders are not ignored forever.

> Note: when you display the heap, the numbers are printed in **array order**, not sorted
> order. A heap only guarantees that the first element is the most urgent.

---

## 5. How a rider is chosen

For one order, the program checks every rider and **skips** a rider if:

- the rider is unavailable or marked down, or
- `current load + order quantity > capacity`, or
- no road route exists to the restaurant or the customer, or
- the restaurant is closed.

For every remaining rider:

```
km  = shortest distance (rider -> restaurant) + shortest distance (restaurant -> customer)
ETA = restaurant preparation time + 2 minutes x km
```

The rider with the **smallest ETA** gets the order. Their load increases by the order
quantity, the order becomes *assigned*, and the route is printed. If `ETA > SLA` for the
order's tier, a **DELAY ALERT** is printed.

If no rider qualifies, the order stays in the heap and is tried again later.

### When are waiting orders retried?

Automatically, after any change that could help them:

- a delivery is completed (rider free again, at a new location),
- an order is cancelled (capacity released),
- a rider becomes available, or a rider goes down and their orders return to pending,
- a restaurant reopens.

---

## 6. Files

Keep all files in one folder and run the program from that folder.

| File | Purpose |
|---|---|
| `main.c` | The whole program |
| `city_data.txt` | Locations and roads |
| `restaurants.txt` | Restaurants |
| `riders.txt` | Riders |
| `orders.txt` | Orders |
| `config.txt` | SLA minutes per tier (optional; defaults are used if missing) |
| `DESIGN_NOTE.txt` | Design decisions, complexity, limitations |
| `TEST_CASES.txt` | Manual test checklist |

### File formats

**city_data.txt**
```
number_of_locations
location_id location_name          (one line per location)
number_of_roads
from_location to_location distance_km   (one line per two-way road)
```

**restaurants.txt**
```
number_of_restaurants
restaurant_id name location_id available(1/0) preparation_minutes
```

**riders.txt**
```
number_of_riders
rider_id location_id capacity available(1/0)
```

**orders.txt**
```
number_of_orders
order_time order_id restaurant_id customer_location quantity PREMIUM|STANDARD|BASIC
```

**config.txt**
```
SLA_PREMIUM 25
SLA_STANDARD 40
SLA_BASIC 60
```

The loader checks the data and stops with a clear message (file name and line number) for
problems such as unknown locations, duplicate IDs or invalid values.

### Sample city

```
        4        3
 Central --- North --- East
    |          |         |
    2          5         4
    |          |         |
  South ---- West ---- Airport
        2        3
```

(Central–North 4, Central–South 2, North–East 3, North–West 5, East–Airport 4,
South–West 2, West–Airport 3.)

---

## 7. Build and run

```
gcc -std=c11 -Wall -Wextra -pedantic main.c -o cep3
./cep3            (on Windows: cep3.exe)
```

In CLion: *Run > Edit Configurations > Working directory* must be the folder that contains
`main.c` and the `.txt` files (not `cmake-build-debug`).

---

## 8. Menu

| Option | Action |
|---|---|
| 1 | Show the city road network |
| 2 | Show all orders and their status |
| 3 | Show all riders (location, load/capacity, status) |
| 4 | Process incoming orders: queue -> heap -> assign riders |
| 5 | Cancel an order (releases rider capacity, retries waiting orders) |
| 6 | Mark a rider available / unavailable (their orders return to pending and are reassigned) |
| 7 | Open / close a restaurant |
| 8 | Mark an order delivered (frees capacity, moves rider to the customer location) |
| 9 | Exit |

Invalid input (for example a letter instead of a number) is cleared and you return to the menu.

---

## 9. Example run (sample data)

Option **4** on the supplied files:

```
Priority heap: 5001 5004 5007 5002 5005 5006 5003 5008
Order 5001 assigned to Rider 204 | ETA 32 min | 10 km
Route: East -> North -> East -> Airport
DELAY ALERT: Order 5001 may exceed its 25-minute tier target. Notify customer.
Order 5004 assigned to Rider 203 | ETA 47 min | 16 km
...
Order 5003 assigned to Rider 201 | ETA 30 min | 9 km
```

How to read it:

- Order 5001 is Premium and arrived at time 0, so its deadline is 25: the earliest.
- Rider 204 starts at East, goes to the restaurant at North (3 km), then North -> East ->
  Airport (7 km). Total 10 km. ETA = 12 prep + 2 x 10 = 32 minutes.
- 32 > 25, so a delay alert is printed.
- Standard order 5003 (deadline 42) is served before Basic order 5002 (deadline 61), even
  though 5002 arrived earlier. This is the effect of deadline priority.

### Suggested demo for the worked example

1. **4** - orders arrive and are assigned.
2. **8**, order `5001` - delivered; rider 204 moves to Airport and becomes free.
3. **5**, order `5002` - cancelled; capacity released.
4. **6**, rider `201`, `0` - rider goes down; their orders return to pending and are
   reassigned to other riders.
5. **2** and **3** - show the final order and rider states.

---

## 10. Objectives and what is covered

| Objective from the brief | Status | How |
|---|---|---|
| Assign riders to maximise satisfaction | Done | Deadline-based heap, best-ETA rider |
| Minimise delivery time, limit rider distance | Partly | Shortest routes and ETA; no separate distance-first mode |
| Order batching | Partly | A rider can hold several orders within capacity; no batch route optimisation |
| Reassign on cancellation or delay | Partly | Cancellation and rider-down trigger reassignment; delay only raises an alert |
| Predict delays and recommend actions | Partly | ETA vs SLA, alert with "notify customer" |
| Different rider capacities | Done | Capacity and load per rider |
| Priority by subscription | Done | Tier SLA in `config.txt` |
| Restaurant temporarily unavailable | Done | Menu option 7 |
| Traffic changes | Not implemented | Road distances are fixed |
| Outputs: assignment, route, ETA, reassignment, delay alerts | Done | Printed for each order |

### Distance vs throughput (the engineering trade-off)

- **Minimising each order's time** (what this program does) gets food to customers quickly, but
  the chosen rider may be far away, so riders travel more in total.
- **Minimising rider distance** (always choose the nearest rider) saves kilometres, but
  waiting orders can pile up when nearby riders are full.
- This program chooses time first, because customer waiting time is the main goal, and
  limits overload with capacity checks.

---

## 11. Complexity summary

| Operation | Time |
|---|---|
| Enqueue / dequeue order | O(1) |
| Heap insert / remove | O(log N) |
| Shortest path (Dijkstra, array) | O(V²) |
| Choose a rider for one order | O(R x V²) |
| One retry pass over N waiting orders | O(N x R x V²) worst case |

N = orders, R = riders, V = locations. Space is O(V²) for the road matrix plus O(N + R) for
orders and riders.

---

## 12. Tests

`TEST_CASES.txt` lists 10 manual tests: normal assignment, insufficient capacity, no
available rider, restaurant unavailable, cancellation, rider unavailable and reassignment,
delivery completion, no route, duplicate order ID, invalid menu input.

---

## 13. Limitations

- Fixed-size arrays: up to 20 locations, 20 restaurants and 100 orders. It is not a 20,000
  orders/day system. For scale, use adjacency lists with a heap-based Dijkstra, dynamic
  arrays and a hash table for order lookup.
- Road distances are static; there is no live traffic.
- There is no simulation clock; deliveries are marked complete from the menu.
- The ETA is computed from the rider's *current* location and does not include stops the
  rider has already been given. With several orders on one rider, later ETAs are optimistic.
- There is no multi-stop route optimisation for batched orders.
- Delay prediction is a simple rule (ETA > SLA), not a learned model.

---

## 14. SDG mapping

Primary: **SDG 9** (Industry, Innovation and Infrastructure). Related: **SDG 11**
(Sustainable Cities) and **SDG 12** (Responsible Consumption and Production), since shorter
routes and fewer wasted trips reduce fuel use and delays.
