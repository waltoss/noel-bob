// Bob's head as pixel art. Each character below is one pixel: edit the
// picture right here, or change a colour in headArtColor().
//   .  see-through      o  outline          w  white (eyes, teeth)
//   h  hair             H  hair curl        e  pupil
//   s  skin             S  skin shadow      c  cheek
//   b  beard            B  beard curl       m  mouth        n  nostril
#pragma once

#include <Arduino.h>
#include <Shapes.h>

constexpr int16_t BOB_ART_WIDTH = 42;
constexpr int16_t BOB_ART_HEIGHT = 52;

constexpr uint16_t headArtColor(char pixel) {
  using easel::rgb;
  switch (pixel) {
    case 'o': return rgb(30, 18, 14);
    case 'h': return rgb(58, 38, 28);
    case 'H': return rgb(98, 68, 48);
    case 's': return rgb(232, 180, 140);
    case 'S': return rgb(200, 140, 105);
    case 'c': return rgb(236, 150, 130);
    case 'b': return rgb(48, 32, 26);
    case 'B': return rgb(84, 58, 44);
    case 'w': return rgb(255, 255, 255);
    case 'e': return rgb(25, 20, 25);
    case 'm': return rgb(140, 40, 50);
    case 'n': return rgb(150, 95, 75);
    default: return 0;
  }
}

constexpr const char *BOB_ART[BOB_ART_HEIGHT] = {
  "......................o...................",
  "...............oooo.oohoo.................",
  "..............ohhhhohhhHhoooooo...........",
  "...........ooohhHhhhhhhhhhhhhhho..........",
  ".........oohhohhhhhHhhhhhhHhhhho..........",
  "........ohhhHhhhhhhhhhhhhhhhhHhhooo.......",
  "........ohhhhhhHhhhhhhHhhhhhhhhhhhho......",
  "......ooHhhhhhhhhhHhhhhhhHhhhhhhhhhho.....",
  ".....ohhhhhHhhhhhhHhhhhhhhhhHhhhhhHho.....",
  "....ohhhhhhhhhHhhhhhhHhhhhhhhhhhhhhhoo....",
  "....ohhHhhhhhhhhhhhhhhhhHhhhhhhhhhhhhho...",
  "....ohhhhhHhhhhhhHhhhhhhhhhhhhhhhHhhhhho..",
  "....ohhhhhhhhHhhhhhhHhhhhhhhhhhhhhhhHhho..",
  "...ohhHhhhhhhHhhhhhhhhhHhhhhhhHhhhhhhhho..",
  "...ohhhhhHhhhhshHhssshhhssshhhhhHhhhhhho..",
  "..ohhhhhhhhhhssssssssssssssssshhhhhhhhho..",
  "..ohhHhhhhhhssssssssssssssssssshhhhHhhho..",
  "...ohhhhhhhssssssssssssssssssssshhhhhhHo..",
  "....ohhhHhhssssssssssssssssssssshhhhhhho..",
  "...ohhhhhhssssssssssssssssssssssshHhhhho..",
  "...ohhhhhhsshhssssssssssssssshhsshhhhHo...",
  "...ohhhHhsshhhhhhhssssssshhhhhHhsshhhho...",
  "....ohhhhssshhhhhHssssssshhhhhhssshhhho...",
  "...ohhhhhssssssssssssssssssssssssshhHhho..",
  "...ohhHhhssssoooossssssssssoooossshhhhho..",
  "...ohhhSsssssweewssssssssssweewssssShhho..",
  "....ohSSbbsssweewsssssSssssweewssbbSSho...",
  "....oHSSbbbssSSSSsssssSssssSSSSsbbbSSho...",
  "....oSSSbbbbssssssssssSssssssssbbbbSSSo...",
  ".....oSSBbbbbbssssssssSssssssbbbbbbSSo....",
  ".....oSbbbbBbbbsssssssSsssssbbbbbbBbSo....",
  "......oSbbbbbbbbsssSSsSSsssbbbbbbbbSo.....",
  ".......obbbbbbbbbbsnSSSnsbbbbbBbbbbo......",
  ".......obbBbbbbbbbbbbbbbbbbbbbbbbBbo......",
  ".......obbbbbbbbbbbbbbbbbbbbbbbbbbbo......",
  ".......obbbbbbbbbbbbbbbbbbbbbBbbbbbo......",
  ".......obbbbbbbbBbbbbbbbbbbbbbbbBbbo......",
  ".......obbbbbbbmbbbbbbbbbBbmbbbbbbbo......",
  "........obbbBbbmwwwwwwwwwwwmBbbbbbo.......",
  "........obbbbbbbwwwwwwwwwwwbbbbbbbo.......",
  "........obbbbbbbbmmmmmmmmmbbbbbbbbo.......",
  ".........obBbbbbbbbbbbbbbbbBbbbbbo........",
  ".........obbbbbbbbbbbbbbbbbbbbbbbo........",
  "..........obbbbbbbbbbbbBbbbbbbBbo.........",
  "...........obbbbbbbbbbbbbbbbbbbo..........",
  "...........obbbbbbbBbbbbbbbbbbbo..........",
  "............obbbbbbbbbbbbbbbbBo...........",
  ".............obbbbbbbbbbbbbbbo............",
  "..............obbbbbbbbbbBbbo.............",
  "...............oobbbbbbbbboo..............",
  ".................ooooboooo................",
  ".....................o....................",
};
