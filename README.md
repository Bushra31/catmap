# CatMap

A phone-friendly web app for looking after the stray cats on our NUST campus. It shows where cats were last spotted and which ones are hungry, and lets students log feedings and sightings.

Semester project for **CS250 Data Structures and Algorithms**. Written in C++ with our own data structures; uses no STL containers or algorithms.

<p>
  <img src="docs/screenshots/map.png" width="250" alt="The map page">
  <img src="docs/screenshots/cat.png" width="250" alt="A cat's page">
  <img src="docs/screenshots/search.png" width="250" alt="Searching with Did you mean">
</p>

## Features

- A campus map with a dot wherever cats were last seen, coloured by how hungry they are
- The nearest cats by walking time from the place you pick
- Adding cats with a photo, and logging feedings and sightings
- Searching by name with "Did you mean?", or browsing by trait
- Traits and badges, the hungriest cats, and what just happened
- Admins can take photos down
- An "Under the hood" panel shows the data structures at work (open `/workings`)

## Running it

1. Open `catmap.slnx` in Visual Studio 2026, with Desktop development with C++ installed.
2. Set **catmap** as the startup project, then click Debug → Start Without Debugging.
3. Open `http://localhost:8080`.

CatMap keeps its data in a `data` folder, which isn't put on GitHub. To run the unit tests, run the **tests** project. [TESTING.md](TESTING.md) explains how to open CatMap on a phone and has the test results.

## Data structures and algorithms

All of these are in `include/dsa`.

| | Used for |
|---|---|
| Linked list | each cat's timeline, and the cats at each place |
| Hash map | finding cats, traits and agreements by key |
| Binary search tree | cat names in A to Z order |
| Stack | walking the tree in order without recursion |
| Circular queue | the last 10 things that happened |
| Linked queue | the limit of 5 feedings in 10 minutes |
| Min-heap | the hungriest cats, and inside Dijkstra |
| Tree | campus → areas → places |
| Graph and Dijkstra | walking times, for the nearest cats |
| BFS | checking that every place can be reached (in the tests) |
| Merge sort | ordering the nearest cats and the badges |
| Quick sort | compared with merge sort in the speed tests |
| Binary search | the name search |
| Edit distance | "Did you mean?" |

## Team

- **Bushra Ushaq:** server, map and feeding; heap, stack, tree, graph, queues
- **Minahil Ahsaan Awan:** screens and cats; linked list, hash map, BST
- **Ukasha Muddaser:** search, traits and testing; sorting, searching, edit distance

## Libraries

- [cpp-httplib](https://github.com/yhirose/cpp-httplib): the web server
- [nlohmann/json](https://github.com/nlohmann/json): JSON
- [inja](https://github.com/pantor/inja): the page templates
- [doctest](https://github.com/doctest/doctest): unit tests

All four are MIT-licensed single-header libraries, in `include/lib`.
