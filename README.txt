CEP-3 PRESENTATION VERSION
===========================

This is a deliberately small, explainable C11 prototype for the 20-mark CEP presentation.
It preserves the main syllabus data structures and demonstrates their interaction.

BUILD (GCC / MinGW):
  gcc -std=c11 -Wall -Wextra -pedantic main.c -o cep3

Run the executable with the current working directory set to this folder.
In CLion: Run > Edit Configurations > Working directory = the folder containing main.c
and the .txt files.

FILES:
  main.c             C implementation
  city_data.txt      locations and undirected road distances
  restaurants.txt    restaurant ID, name, location, availability, prep time
  riders.txt         rider ID, location, carrying capacity, availability
  orders.txt         order time, order ID, restaurant ID, customer location, quantity, tier
  config.txt         SLA target in minutes for each subscription tier
  DESIGN_NOTE.txt    data structures, algorithms, complexity and limitations
  TEST_CASES.txt     small manual test plan

DATA FILE FORMATS:
city_data.txt:
  number_of_locations
  location_id location_name
  ... one line per location ...
  number_of_roads
  from_location to_location distance_km
  ... one line per undirected road ...

restaurants.txt:
  number_of_restaurants
  restaurant_id name location_id available(1/0) preparation_minutes

riders.txt:
  number_of_riders
  rider_id location_id capacity available(1/0)

orders.txt:
  number_of_orders
  order_time order_id restaurant_id customer_location quantity PREMIUM|STANDARD|BASIC

config.txt:
  SLA_PREMIUM minutes
  SLA_STANDARD minutes
  SLA_BASIC minutes

HOW TO DEMONSTRATE:
1. Choose 1 to show the city adjacency matrix.
2. Choose 2 and 3 to show the loaded orders and riders.
3. Choose 4 to transfer orders from the circular queue to the priority heap and assign riders.
4. Choose 5 to cancel an assigned/pending order.
5. Choose 6 to make a rider unavailable or available. Orders assigned to a rider taken down return to pending.
6. Choose 7 to temporarily close/reopen a restaurant.
7. Choose 8 to complete a delivery and release rider capacity.

IMPORTANT:
- This is a small prototype, not a live delivery platform.
- The ETA is a simple estimate: restaurant preparation time + 2 minutes per route kilometre.
- Priority is Premium, then Standard, then Basic; ties use earlier order time and input order.
- The graph is intentionally small so Dijkstra can be traced on a slide.
- Rider delivery completion is manually triggered from the menu, rather than scheduled by a simulation clock.
- The prototype demonstrates basic capacity constraints. It does not implement a multi-stop vehicle-routing optimizer or automatic batch-route optimization.
- Traffic updates and real GPS/traffic APIs are outside the presentation scope.
