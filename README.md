# Crown's Deed

A fantasy board game for 2-4 players, set on a dimly lit tavern table. Roll the dice, claim land, grow an elven dwelling into a Sanctuary and drive your rivals into bankruptcy.

Built with Unreal Engine 5.8 (C++ and Blueprint). The game is still in development, and its interface is currently in Turkish.

> This is a showcase repository. It contains the game's C++ source code, Python asset-generation scripts and screenshots. The map, Blueprints, models and third-party asset packs are not included, so it cannot be built or run on its own.

![The game board](docs/gorseller/tahta.jpg)

| Game setup | Fate card | Sanctuary |
|---|---|---|
| ![Game setup screen](docs/gorseller/kurulum.jpg) | ![Royal Reward card](docs/gorseller/kart.jpg) | ![A Sanctuary with the Narbash figure behind it](docs/gorseller/mabet.jpg) |

## How to play

1. Choose the number of players, then names, colors and figures: Golem, Greystone, Narbash or Wukong.
2. Everyone starts with 1,500 gold. On your turn, click **ZAR AT** (Roll Dice) or press **Space**.
3. Buy an unowned property or pass. Pay rent when you land on someone else's.
4. Each time you return to your own property you can develop it: a banner, three levels of house and finally a Sanctuary.
5. A player who runs out of gold goes bankrupt, and their properties go back on the market. The last player at the table wins.

### Spaces

| Space | In-game name | Effect |
|---|---|---|
| Property | Mülk | Can be bought and developed, and earns rent |
| Guild | Lonca | A special property that can be bought |
| Orb of Fate | Kader Küresi | Draws a card with even odds: Angels' Grace (good) or Pit of Misfortune (bad) |
| Feast | Ziyafet | Raises the rent of one property |
| Treasure Chest | Hazine Sandığı | Gives 100, 150 or 200 gold |
| Tax | Vergi | Takes a payment for the royal treasury |
| Starting Shrine | Başlangıç Sunağı | Gives gold to players who pass it |
| Arena | Arena | Applies a random arena card for now; a dice duel is planned |
| Dark Dungeon | Karanlık Zindan | Landing here is just a visit; some cards lock you up |
| Mystic Journey | Mistik Yolculuk | A rest stop for now; teleportation is planned |

## Status

- [x] 2-4 players on one computer
- [x] Property, rent, card and bankruptcy rules
- [x] Online foundation: the rules run on the host's computer
- [ ] Online play with room codes, and reconnecting after a dropped connection (in progress)
- [ ] Player candles, Dungeon, Mystic Journey and Arena duel
- [ ] Sound effects and building sparkles

## Source code

The rules run only on the host's computer. Players send requests, and the results are replicated to every screen. Games played on a single computer use the same code.

Class and function names are in Turkish.

| File | Responsibility |
|---|---|
| [`PiyonKontrol`](Source/MunoPoly/PiyonKontrol.cpp) | Player pawn: turn flow, dice, movement, space effects and balance |
| [`SiraYonetici`](Source/MunoPoly/SiraYonetici.cpp) | Player list, turn order and end of game |
| [`OyunModu`](Source/MunoPoly/OyunModu.cpp) | Game mode: accepts connecting players |
| [`KareVerisi`](Source/MunoPoly/KareVerisi.cpp) | Board space: ownership, rent and buildings |
| [`TahtaDizici`](Source/MunoPoly/TahtaDizici.cpp) | Data and layout of the 40-space board |
| [`TekZar`](Source/MunoPoly/TekZar.cpp) | Physics-based die |
| [`KartGosterici`](Source/MunoPoly/KartGosterici.cpp) | Card draw animation |
| [`KameraYonetici`](Source/MunoPoly/KameraYonetici.cpp) | Board, dice and pawn cameras |
| [`KurulumEkrani`](Source/MunoPoly/KurulumEkrani.cpp) | Setup and game over screens |

The Python scripts in `SourceArt` generate the card decks, dice tray, parchment textures, angel wing emblem and elven building.

The project started under the name MunoPoly, and the C++ module still carries it.

## Rights

The source code is available to read, but no open source license is granted. All rights reserved. Third-party models visible in the screenshots (Paragon characters and Fab packs) belong to their respective owners and are not part of this repository.
