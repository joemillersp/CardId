# CardId

A Windows desktop experiment in recognizing playing cards with OpenCV. The C++ code compares image regions against suit and rank templates. A Qt interface displays card and count information.

## Explore the code

- [card.cpp](BlackJack/card.cpp) loads the rank templates and identifies the rank of a detected card.
- [processor.cpp](BlackJack/processor.cpp) handles image processing and suit templates.
- [main.cpp](BlackJack/main.cpp) builds the Qt interface.

## Build and run

Open `BlackJack.sln` in Visual Studio with the C++ desktop workload and the v143 toolset. The x64 project uses Qt 5 and OpenCV 4. Check the project's include and library paths against your local installation. Run from the solution directory so the relative `cards/` paths resolve.

The reference images are specific to the original card layout. Recognition on arbitrary decks or layouts has not been validated.
