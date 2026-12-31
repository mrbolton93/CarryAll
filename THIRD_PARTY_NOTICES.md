# Third-party notices

The empty duffel (`src/trunk_duffel.h`) contains code adapted from these projects, and
uses the game addresses and memory layouts they found. Adding a bag follows Stash Bag
and Kerosene; finding the car's trunk follows Smart Trunk. All three use the MIT License,
printed once below.

- [Stash Bag](https://github.com/Maxello1/kerosene-stash-bag):
  Copyright (c) 2026 Maxello1 and the Stash Bag contributors
- [Kerosene](https://github.com/ACDevkit/Kerosene):
  Copyright (c) 2026 ACDevkit and the Kerosene contributors
  (https://github.com/ACDevkit/Kerosene, https://kerosene.gg)
- [Smart Trunk](https://github.com/jnsdias/smart-trunk):
  Copyright (c) 2026 NaveeleaL (Merge Da Bags)
  Copyright (c) 2026 Jonas (Smart Trunk)

[VItamins](https://github.com/NaveeleaL/VItamins) (MIT, Copyright (c) 2026 NaveeleaL),
which Smart Trunk builds on, gave background on how bags are stored.

Facts only, no code: the duffel item types and the name of its 3D model from Kerosene's lists;
trunk sizes and item names from
[Save Garage](https://github.com/NotHGM/save-garage), and function names and research
notes from [VISE](https://github.com/letilav0/vise). How to delete an object from the world follows
the VISE SDK, from the same project. The settings menu (`src/settings_menu.h`) follows the
function table in its MIT-licensed SDK sample `custom_menu_plugin.cpp`.
The two game functions that take a gun off the body and put it back (`src/bag_store.h`), and their
order, come from [Gun Locker](https://github.com/shuwarida/gun-locker) (MIT, Copyright (c) 2026 shuwarida).
The layout of PlayStation controller reports comes from [SDL](https://github.com/libsdl-org/SDL)
and VISE Menu.

## MIT License

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
