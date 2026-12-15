# Testing CatMap

Everything here was tested on 15 Dec 2026.

## Unit tests

The tests project (`tests/tests.vcxproj`, using doctest) has **155 test cases with 30,101 checks, and all of them pass**.

To run them in Visual Studio: right-click **tests**, click **Set as Startup Project**, then **Debug → Start Without Debugging**.

They cover:

- every data structure in `include/dsa`: linked list, hash map, BST, stack, circular queue, the rate limiter's linked queue, min-heap, campus tree, graph, merge sort, quick sort, binary search and edit distance
- the modules in `src`: accounts, feeding, cats and community

`test_speed.cpp` also prints timings that compare the algorithms:

- merge sort vs quick sort, including quick sort's worst case on a list that's already in order
- a heap vs sorting everything to get the 10 smallest
- binary search vs checking names one by one

## Testing the whole app

**Setup:** CatMap ran on the laptop. The laptop opened it at `localhost:8080`. An Android phone on the same Wi-Fi opened it at `http://<laptop address>:8080`.

**Devices:** a Windows laptop and an Android phone. It was **not** tested on an iPhone (Safari).

### On each device

| Check | Laptop | Android |
|---|---|---|
| D1. Pick a nickname; it's remembered after closing the browser | Pass | Pass |
| D2. The map drags and zooms, and tapping a building picks it | Pass | Pass |
| D3. Add a cat with a photo (the phone used its camera) | Pass | Pass |
| D4. After "I fed it", add a photo of the cat eating | Pass | Pass |
| D5. Search for a cat by name | Pass | Pass |
| D6. Every page fits the screen, with nothing cut off or overlapping | Pass | Pass |

### Once, on the laptop

| Check | Result |
|---|---|
| A1. A cat's 4th feeding in a day asks "Feed anyway?" first | Pass |
| A2. A 6th feeding by the same person within 10 minutes is refused | Pass |
| A3. Nicknames and cat names with `<`, `>` or `\|` are refused | Pass |
| A4. A file that isn't a photo (a text file renamed .jpg) is refused | Pass |
| A5. Tapping a trait again takes the agreement back | Pass |
| A6. Traits ticked while adding a cat show on its page straight away | Pass |
| A7. Part of a name finds the cat; an empty search just shows the normal page | Pass |
| A8. A misspelled name offers "Did you mean?" | Pass |
| A9. Browsing by trait lists every cat with that trait | Pass |
| A10. The nearest cats look right from three different places | Pass |
| A11. An admin can take a cat's photo down and put it back, and take down a photo of a cat eating; a phone can't switch admin on | Pass |
| A12. Restarting CatMap loses nothing, including taken-down photos | Pass |

### Problems found and fixed

| Problem | Fix |
|---|---|
| `main.cpp` didn't compile on Windows. A variable was called `near`, and `windows.h` turns that word into nothing | renamed it to `nearby` ("Fix the Windows build: rename near") |
| The "Add a photo of it eating?" bar looked messy: the browser's grey Choose File button, and "Not now" split over two lines | tidied the bar, and drew the photo picker as one of CatMap's own buttons ("Tidy the photo bar and the photo picker") |
| Opening `localhost:8080/admin` gave no sign that anything had happened | the map page now says whether admin went on or off ("Say when admin is switched on or off") |

New cats also now show in "Just happened" as "Biscuit at Fresh was added".

Test data stays in the `data` folder. `.gitignore` keeps that folder off GitHub.

## Opening CatMap on a phone

1. Connect the laptop and the phone to the same Wi-Fi. A phone's hotspot or a portable router both work, and CatMap doesn't need the internet.
2. On the laptop, set that network to **Private** (Settings → Network & internet → Wi-Fi → its properties). Make sure Windows Firewall allows catmap on Private networks.
3. Start CatMap. In PowerShell, run `(Get-NetIPAddress -AddressFamily IPv4 -InterfaceAlias "Wi-Fi").IPAddress` to get the laptop's address.
4. On the phone, open `http://<that address>:8080`. If the phone's mobile data is on, turn it off, so the phone stays on the Wi-Fi.
5. Admin can only be switched on at the laptop itself, at `localhost:8080/admin`.
