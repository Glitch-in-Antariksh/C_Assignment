/*
 * CEP-3: Adaptive Food Delivery Network Optimization
 * Presentation-sized C11 prototype.
 *
 * Data structures:
 *   - Circular queue: incoming orders
 *   - Binary min-heap: subscription-priority order selection
 *   - Adjacency matrix + Dijkstra: shortest road route
 *   - Singly linked list: riders
 *
 * Build: gcc -std=c11 -Wall -Wextra -pedantic main.c -o cep3
 * Run from the folder containing the .txt data files.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LOCATIONS 20
#define MAX_ORDERS 100
#define MAX_RESTAURANTS 20
#define INF 999999
#define LINE_LEN 256

typedef struct {
    int id;
    char name[32];
} Location;

typedef struct {
    int id;
    int location;
    int available;
    int prepTime;
    char name[32];
} Restaurant;

typedef struct {
    int id;
    int orderTime;
    int restaurantID;
    int customerLocation;
    int quantity;
    int tier;              /* 1 = Premium, 2 = Standard, 3 = Basic */
    int status;            /* 0 = pending, 1 = assigned, 2 = delivered, 3 = cancelled */
    int riderID;
    int estimatedTime;
    int distance;
    int arrivalSequence;
} Order;

typedef struct Rider {
    int id;
    int location;
    int capacity;
    int available;
    int load;
    int down;
    struct Rider *next;
} Rider;

typedef struct {
    int data[MAX_ORDERS];
    int front, rear, count;
} CircularQueue;

typedef struct {
    int orderIndex[MAX_ORDERS];
    int count;
} MinHeap;

static Location locations[MAX_LOCATIONS];
static Restaurant restaurants[MAX_RESTAURANTS];
static Order orders[MAX_ORDERS];
static int road[MAX_LOCATIONS][MAX_LOCATIONS];
static int locationCount, restaurantCount, orderCount;
static Rider *riderHead = NULL;
static CircularQueue incoming;
static MinHeap priorityHeap;
static int sla[4] = {0, 25, 40, 60};

static void clearInput(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {}
}

static int readInt(const char *prompt, int *value) {
    printf("%s", prompt);
    if (scanf("%d", value) != 1) {
        clearInput();
        puts("Invalid input. Returning to menu.");
        return 0;
    }
    clearInput();
    return 1;
}

static int locationIndex(int id) {
    for (int i = 0; i < locationCount; i++)
        if (locations[i].id == id) return i;
    return -1;
}

static int restaurantIndex(int id) {
    for (int i = 0; i < restaurantCount; i++)
        if (restaurants[i].id == id) return i;
    return -1;
}

static Rider *findRider(int id) {
    Rider *r = riderHead;
    while (r != NULL) {
        if (r->id == id) return r;
        r = r->next;
    }
    return NULL;
}

static int loadConfig(void) {
    FILE *fp = fopen("config.txt", "r");
    char key[64];
    int value;
    if (fp == NULL) return 1; /* Defaults are usable. */
    while (fscanf(fp, "%63s %d", key, &value) == 2) {
        if (strcmp(key, "SLA_PREMIUM") == 0) sla[1] = value;
        else if (strcmp(key, "SLA_STANDARD") == 0) sla[2] = value;
        else if (strcmp(key, "SLA_BASIC") == 0) sla[3] = value;
    }
    fclose(fp);
    return 1;
}

static int loadCity(void) {
    FILE *fp = fopen("city_data.txt", "r");
    char line[LINE_LEN], name[32];
    int roads, id, u, v, km;
    if (fp == NULL) {
        puts("Could not open city_data.txt.");
        return 0;
    }
    if (fgets(line, sizeof(line), fp) == NULL ||
        sscanf(line, "%d", &locationCount) != 1 ||
        locationCount < 1 || locationCount > MAX_LOCATIONS) {
        fclose(fp);
        puts("Invalid location count in city_data.txt.");
        return 0;
    }
    for (int i = 0; i < locationCount; i++) {
        if (fgets(line, sizeof(line), fp) == NULL ||
            sscanf(line, "%d %31s", &id, name) != 2) {
            fclose(fp);
            printf("city_data.txt:%d invalid location.\n", i + 2);
            return 0;
        }
        for (int j = 0; j < i; j++) {
            if (locations[j].id == id) {
                fclose(fp);
                printf("city_data.txt:%d duplicate location ID %d.\n", i + 2, id);
                return 0;
            }
        }
        locations[i].id = id;
        strcpy(locations[i].name, name);
    }
    for (int i = 0; i < locationCount; i++)
        for (int j = 0; j < locationCount; j++)
            road[i][j] = (i == j) ? 0 : INF;

    if (fgets(line, sizeof(line), fp) == NULL ||
        sscanf(line, "%d", &roads) != 1 || roads < 0) {
        fclose(fp);
        puts("Invalid road count in city_data.txt.");
        return 0;
    }
    for (int i = 0; i < roads; i++) {
        if (fgets(line, sizeof(line), fp) == NULL ||
            sscanf(line, "%d %d %d", &u, &v, &km) != 3) {
            fclose(fp);
            printf("city_data.txt:%d invalid road.\n", locationCount + i + 3);
            return 0;
        }
        int a = locationIndex(u), b = locationIndex(v);
        if (a < 0 || b < 0 || a == b || km <= 0) {
            fclose(fp);
            printf("city_data.txt:%d invalid road endpoints/distance.\n", locationCount + i + 3);
            return 0;
        }
        road[a][b] = km;
        road[b][a] = km;
    }
    fclose(fp);
    return 1;
}

static int loadRestaurants(void) {
    FILE *fp = fopen("restaurants.txt", "r");
    char line[LINE_LEN], name[32];
    int count, id, loc, available, prep;
    if (fp == NULL) return 0;
    if (fgets(line, sizeof(line), fp) == NULL ||
        sscanf(line, "%d", &count) != 1 ||
        count < 0 || count > MAX_RESTAURANTS) {
        fclose(fp);
        return 0;
    }
    restaurantCount = count;
    for (int i = 0; i < count; i++) {
        if (fgets(line, sizeof(line), fp) == NULL ||
            sscanf(line, "%d %31s %d %d %d", &id, name, &loc, &available, &prep) != 5 ||
            locationIndex(loc) < 0 || (available != 0 && available != 1) || prep < 0) {
            fclose(fp);
            printf("restaurants.txt:%d invalid record.\n", i + 2);
            return 0;
        }
        for (int j = 0; j < i; j++) {
            if (restaurants[j].id == id) {
                fclose(fp);
                printf("restaurants.txt:%d duplicate restaurant ID %d.\n", i + 2, id);
                return 0;
            }
        }
        restaurants[i].id = id;
        strcpy(restaurants[i].name, name);
        restaurants[i].location = loc;
        restaurants[i].available = available;
        restaurants[i].prepTime = prep;
    }
    fclose(fp);
    return 1;
}

static int loadRiders(void) {
    FILE *fp = fopen("riders.txt", "r");
    char line[LINE_LEN];
    int count, id, loc, capacity, available;
    if (fp == NULL) return 0;
    if (fgets(line, sizeof(line), fp) == NULL ||
        sscanf(line, "%d", &count) != 1 || count < 0) {
        fclose(fp);
        return 0;
    }
    for (int i = 0; i < count; i++) {
        Rider *r = malloc(sizeof(*r));
        if (r == NULL || fgets(line, sizeof(line), fp) == NULL ||
            sscanf(line, "%d %d %d %d", &id, &loc, &capacity, &available) != 4 ||
            locationIndex(loc) < 0 || capacity < 1 ||
            (available != 0 && available != 1)) {
            free(r);
            fclose(fp);
            printf("riders.txt:%d invalid record.\n", i + 2);
            return 0;
        }
        if (findRider(id) != NULL) {
            free(r);
            fclose(fp);
            printf("riders.txt:%d duplicate rider ID %d.\n", i + 2, id);
            return 0;
        }
        r->id = id;
        r->location = loc;
        r->capacity = capacity;
        r->available = available;
        r->load = 0;
        r->down = 0;
        r->next = riderHead;
        riderHead = r;
    }
    fclose(fp);
    return 1;
}

static int loadOrders(void) {
    FILE *fp = fopen("orders.txt", "r");
    char line[LINE_LEN], tier[32];
    int count, time, id, rest, customer, qty;
    if (fp == NULL) return 0;
    if (fgets(line, sizeof(line), fp) == NULL ||
        sscanf(line, "%d", &count) != 1 || count < 0 || count > MAX_ORDERS) {
        fclose(fp);
        return 0;
    }
    orderCount = count;
    for (int i = 0; i < count; i++) {
        Order *o = &orders[i];
        if (fgets(line, sizeof(line), fp) == NULL ||
            sscanf(line, "%d %d %d %d %d %31s", &time, &id, &rest, &customer, &qty, tier) != 6 ||
            restaurantIndex(rest) < 0 || locationIndex(customer) < 0 || qty < 1) {
            fclose(fp);
            printf("orders.txt:%d invalid record.\n", i + 2);
            return 0;
        }
        for (int j = 0; j < i; j++) {
            if (orders[j].id == id) {
                fclose(fp);
                printf("orders.txt:%d duplicate order ID %d.\n", i + 2, id);
                return 0;
            }
        }
        int tierValue = 0;
        if (strcmp(tier, "PREMIUM") == 0) tierValue = 1;
        else if (strcmp(tier, "STANDARD") == 0) tierValue = 2;
        else if (strcmp(tier, "BASIC") == 0) tierValue = 3;
        if (tierValue == 0) {
            fclose(fp);
            printf("orders.txt:%d invalid subscription tier.\n", i + 2);
            return 0;
        }
        o->id = id;
        o->orderTime = time;
        o->restaurantID = rest;
        o->customerLocation = customer;
        o->quantity = qty;
        o->tier = tierValue;
        o->status = 0;
        o->riderID = -1;
        o->estimatedTime = 0;
        o->distance = 0;
        o->arrivalSequence = i;
    }
    fclose(fp);
    return 1;
}

static void enqueue(CircularQueue *q, int index) {
    if (q->count == MAX_ORDERS) {
        puts("Incoming queue is full.");
        return;
    }
    q->rear = (q->rear + 1) % MAX_ORDERS;
    q->data[q->rear] = index;
    q->count++;
}

static int dequeue(CircularQueue *q) {
    if (q->count == 0) return -1;
    int value = q->data[q->front];
    q->front = (q->front + 1) % MAX_ORDERS;
    q->count--;
    return value;
}

static int higherPriority(int a, int b) {
    Order *x = &orders[a], *y = &orders[b];
    int deadlineX = x->orderTime + sla[x->tier];
    int deadlineY = y->orderTime + sla[y->tier];
    if (deadlineX != deadlineY) return deadlineX < deadlineY;
    return x->arrivalSequence < y->arrivalSequence;
}

static void heapInsert(int index) {
    int i = priorityHeap.count++;
    priorityHeap.orderIndex[i] = index;
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (!higherPriority(priorityHeap.orderIndex[i], priorityHeap.orderIndex[parent])) break;
        int temp = priorityHeap.orderIndex[i];
        priorityHeap.orderIndex[i] = priorityHeap.orderIndex[parent];
        priorityHeap.orderIndex[parent] = temp;
        i = parent;
    }
}

static int heapRemove(void) {
    if (priorityHeap.count == 0) return -1;
    int result = priorityHeap.orderIndex[0];
    priorityHeap.count--;
    if (priorityHeap.count == 0) return result;
    priorityHeap.orderIndex[0] = priorityHeap.orderIndex[priorityHeap.count];
    int i = 0;
    for (;;) {
        int left = 2 * i + 1, right = left + 1, best = i;
        if (left < priorityHeap.count &&
            higherPriority(priorityHeap.orderIndex[left], priorityHeap.orderIndex[best])) best = left;
        if (right < priorityHeap.count &&
            higherPriority(priorityHeap.orderIndex[right], priorityHeap.orderIndex[best])) best = right;
        if (best == i) break;
        int temp = priorityHeap.orderIndex[i];
        priorityHeap.orderIndex[i] = priorityHeap.orderIndex[best];
        priorityHeap.orderIndex[best] = temp;
        i = best;
    }
    return result;
}

static int shortestPath(int sourceID, int destinationID, int *distance) {
    int source = locationIndex(sourceID), destination = locationIndex(destinationID);
    int dist[MAX_LOCATIONS], visited[MAX_LOCATIONS] = {0};
    if (source < 0 || destination < 0) return 0;
    for (int i = 0; i < locationCount; i++) dist[i] = INF;
    dist[source] = 0;
    for (int step = 0; step < locationCount; step++) {
        int u = -1, best = INF;
        for (int i = 0; i < locationCount; i++) {
            if (!visited[i] && dist[i] < best) {
                best = dist[i];
                u = i;
            }
        }
        if (u == -1) break;
        visited[u] = 1;
        for (int v = 0; v < locationCount; v++) {
            if (!visited[v] && road[u][v] != INF && dist[u] + road[u][v] < dist[v])
                dist[v] = dist[u] + road[u][v];
        }
    }
    if (dist[destination] == INF) return 0;
    *distance = dist[destination];
    return 1;
}

static void displayRoute(int sourceID, int destinationID, int skipStart) {
    int source = locationIndex(sourceID), destination = locationIndex(destinationID);
    int dist[MAX_LOCATIONS], parent[MAX_LOCATIONS], visited[MAX_LOCATIONS] = {0};
    if (source < 0 || destination < 0) {
        printf("Invalid location");
        return;
    }
    for (int i = 0; i < locationCount; i++) {
        dist[i] = INF;
        parent[i] = -1;
    }
    dist[source] = 0;
    for (int step = 0; step < locationCount; step++) {
        int u = -1, best = INF;
        for (int i = 0; i < locationCount; i++)
            if (!visited[i] && dist[i] < best) best = dist[i], u = i;
        if (u == -1) break;
        visited[u] = 1;
        for (int v = 0; v < locationCount; v++) {
            if (!visited[v] && road[u][v] != INF && dist[u] + road[u][v] < dist[v]) {
                dist[v] = dist[u] + road[u][v];
                parent[v] = u;
            }
        }
    }
    if (dist[destination] == INF) {
        printf("No route");
        return;
    }
    int path[MAX_LOCATIONS], count = 0;
    for (int at = destination; at != -1 && count < MAX_LOCATIONS; at = parent[at])
        path[count++] = at;
    for (int i = count - 1 - skipStart; i >= 0; i--) {
        printf("%s", locations[path[i]].name);
        if (i > 0) printf(" -> ");
    }
}

static void displayCity(void) {
    puts("\nCITY ROAD NETWORK (km)");
    printf("      ");
    for (int i = 0; i < locationCount; i++) printf("%5d", locations[i].id);
    puts("");
    for (int i = 0; i < locationCount; i++) {
        printf("%5d ", locations[i].id);
        for (int j = 0; j < locationCount; j++) {
            if (road[i][j] == INF) printf("%5s", "-");
            else printf("%5d", road[i][j]);
        }
        puts("");
    }
}

static int calculateETA(Rider *r, Order *o, int *km, int *eta) {
    int ri = restaurantIndex(o->restaurantID), toRestaurant, toCustomer;
    if (ri < 0 || !restaurants[ri].available) return 0;
    if (!shortestPath(r->location, restaurants[ri].location, &toRestaurant)) return 0;
    if (!shortestPath(restaurants[ri].location, o->customerLocation, &toCustomer)) return 0;
    *km = toRestaurant + toCustomer;
    *eta = restaurants[ri].prepTime + (*km * 2); /* Simple 2 min/km travel estimate. */
    return 1;
}

static Rider *chooseRider(Order *o, int *bestKm, int *bestETA) {
    Rider *best = NULL;
    int bestTime = INF;
    for (Rider *r = riderHead; r != NULL; r = r->next) {
        int km, eta;
        if (!r->available || r->down || r->load + o->quantity > r->capacity) continue;
        if (!calculateETA(r, o, &km, &eta)) continue;
        if (eta < bestTime) {
            best = r;
            bestTime = eta;
            *bestKm = km;
            *bestETA = eta;
        }
    }
    return best;
}

static void showHeap(void) {
    printf("Priority heap: ");
    for (int i = 0; i < priorityHeap.count; i++)
        printf("%d ", orders[priorityHeap.orderIndex[i]].id);
    puts("");
}

static void retryPending(void) {
    int deferred[MAX_ORDERS], deferredCount = 0;
    int attempts = priorityHeap.count;
    for (int i = 0; i < attempts; i++) {
        int index = heapRemove();
        if (index < 0) break;
        Order *o = &orders[index];
        if (o->status != 0) continue;
        int ri = restaurantIndex(o->restaurantID);
        int km = 0, eta = 0;
        Rider *r = NULL;
        if (ri >= 0 && restaurants[ri].available)
            r = chooseRider(o, &km, &eta);
        if (r == NULL) {
            deferred[deferredCount++] = index;
            continue;
        }
        r->load += o->quantity;
        r->available = (r->load < r->capacity);
        o->status = 1;
        o->riderID = r->id;
        o->distance = km;
        o->estimatedTime = eta;
        printf("Order %d assigned to Rider %d | ETA %d min | %d km\n",
               o->id, r->id, eta, km);
        printf("Route: ");
        displayRoute(r->location, restaurants[ri].location, 0);
        printf(" -> ");
        displayRoute(restaurants[ri].location, o->customerLocation, 1);
        puts("");
        if (eta > sla[o->tier]) {
            printf("DELAY ALERT: Order %d may exceed its %d-minute tier target. Notify customer.\n",
                   o->id, sla[o->tier]);
        }
    }
    for (int i = 0; i < deferredCount; i++) heapInsert(deferred[i]);
}

static void loadIncomingToHeap(void) {
    int index;
    while ((index = dequeue(&incoming)) != -1)
        if (orders[index].status == 0) heapInsert(index);
}

static void displayOrders(void) {
    puts("\nID    Time  Restaurant  Customer  Qty  Tier      Status     Rider");
    for (int i = 0; i < orderCount; i++) {
        const char *tier = orders[i].tier == 1 ? "PREMIUM" :
                           orders[i].tier == 2 ? "STANDARD" : "BASIC";
        const char *status = orders[i].status == 0 ? "PENDING" :
                             orders[i].status == 1 ? "ASSIGNED" :
                             orders[i].status == 2 ? "DELIVERED" : "CANCELLED";
        printf("%-5d %-5d %-11d %-9d %-4d %-9s %-10s %d\n",
               orders[i].id, orders[i].orderTime, orders[i].restaurantID,
               orders[i].customerLocation, orders[i].quantity, tier, status, orders[i].riderID);
    }
}

static void displayRiders(void) {
    puts("\nRIDER STATUS");
    for (Rider *r = riderHead; r != NULL; r = r->next)
        printf("Rider %d | location %d | load %d/%d | %s\n",
               r->id, r->location, r->load, r->capacity,
               r->down ? "DOWN" : r->available ? "AVAILABLE" : "AT CAPACITY");
}

static void processOrders(void) {
    loadIncomingToHeap();
    showHeap();
    retryPending();
    puts("Orders that could not be assigned remain in the priority heap for a later retry.");
}

static void cancelOrder(void) {
    int id;
    if (!readInt("Order ID to cancel: ", &id)) return;
    for (int i = 0; i < orderCount; i++) {
        if (orders[i].id == id) {
            if (orders[i].status == 2 || orders[i].status == 3) {
                puts("Order is already delivered or cancelled.");
                return;
            }
            if (orders[i].status == 1) {
                Rider *r = findRider(orders[i].riderID);
                if (r != NULL) {
                    r->load -= orders[i].quantity;
                    if (r->load < r->capacity && !r->down) r->available = 1;
                }
            }
            orders[i].status = 3;
            puts("Order cancelled.");
            retryPending();
            return;
        }
    }
    puts("Unknown order ID.");
}

static void changeRiderStatus(void) {
    int id, status;
    if (!readInt("Rider ID: ", &id)) return;
    if (!readInt("Enter 1 for available, 0 for unavailable: ", &status)) return;
    Rider *r = findRider(id);
    if (r == NULL) {
        puts("Unknown rider.");
        return;
    }
    if (status == 0) {
        r->down = 1;
        r->available = 0;
        for (int i = 0; i < orderCount; i++) {
            if (orders[i].status == 1 && orders[i].riderID == id) {
                orders[i].status = 0;
                orders[i].riderID = -1;
                orders[i].estimatedTime = 0;
                orders[i].distance = 0;
            }
        }
        r->load = 0;
        puts("Rider unavailable. Their assigned orders have been returned to pending.");
    } else if (status == 1) {
        r->down = 0;
        r->available = (r->load < r->capacity);
        puts("Rider marked available.");
    } else {
        puts("Invalid availability value.");
        return;
    }
    /* Rebuild heap from all pending orders. */
    priorityHeap.count = 0;
    for (int i = 0; i < orderCount; i++)
        if (orders[i].status == 0) heapInsert(i);
    retryPending();
}

static void changeRestaurantStatus(void) {
    int id, status;
    if (!readInt("Restaurant ID: ", &id)) return;
    if (!readInt("Enter 1 for open, 0 for unavailable: ", &status)) return;
    int index = restaurantIndex(id);
    if (index < 0) {
        puts("Unknown restaurant.");
        return;
    }
    if (status != 0 && status != 1) {
        puts("Invalid availability value.");
        return;
    }
    restaurants[index].available = status;
    printf("Restaurant %d is now %s.\n", id, status ? "open" : "unavailable");
    retryPending();
}

static void addLoadedOrdersToQueue(void) {
    for (int i = 0; i < orderCount; i++)
        if (orders[i].status == 0) enqueue(&incoming, i);
}

static void completeDelivery(void) {
    int id;
    if (!readInt("Order ID to mark delivered: ", &id)) return;
    for (int i = 0; i < orderCount; i++) {
        if (orders[i].id == id) {
            if (orders[i].status != 1) {
                puts("Only an assigned order can be marked delivered.");
                return;
            }
            Rider *r = findRider(orders[i].riderID);
            if (r != NULL) {
                r->load -= orders[i].quantity;
                if (r->load < r->capacity && !r->down) r->available = 1;
                r->location = orders[i].customerLocation;
            }
            orders[i].status = 2;
            puts("Delivery completed. Rider capacity released.");
            retryPending();
            return;
        }
    }
    puts("Unknown order ID.");
}

static void freeRiders(void) {
    while (riderHead != NULL) {
        Rider *temp = riderHead;
        riderHead = riderHead->next;
        free(temp);
    }
}

int main(void) {
    int choice = 0;
    if (!loadConfig() || !loadCity() || !loadRestaurants() ||
        !loadRiders() || !loadOrders()) {
        puts("System could not load its data. Check the .txt files.");
        freeRiders();
        return 1;
    }
    incoming.rear = -1;
    addLoadedOrdersToQueue();
    puts("City, restaurants, riders and orders loaded from external files.");

    do {
        puts("\n===== ADAPTIVE FOOD DELIVERY NETWORK =====");
        puts("1. Display city road network");
        puts("2. Display orders");
        puts("3. Display riders");
        puts("4. Process incoming orders");
        puts("5. Cancel an order");
        puts("6. Change rider availability");
        puts("7. Change restaurant availability");
        puts("8. Mark an order delivered");
        puts("9. Exit");
        if (!readInt("Choice: ", &choice)) continue;
        switch (choice) {
            case 1: displayCity(); break;
            case 2: displayOrders(); break;
            case 3: displayRiders(); break;
            case 4: processOrders(); break;
            case 5: cancelOrder(); break;
            case 6: changeRiderStatus(); break;
            case 7: changeRestaurantStatus(); break;
            case 8: completeDelivery(); break;
            case 9: puts("Exiting."); break;
            default: puts("Invalid menu option.");
        }
    } while (choice != 9);

    freeRiders();
    return 0;
}
