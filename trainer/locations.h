// Teleport targets of title build 930.048.020.
// Fixed points carry coordinates the game itself produced. Named places are resolved by the game at run
// time (place id = joaat of the place's name key -> world position); a place the game has no position for
// is reported when picked. Only two place ids are confirmed so far, the rest are candidates.
#pragma once

struct TeleportPoint { const char* label; float x, y, z, heading; };
static const TeleportPoint g_teleportPoints[] = {
    { "Brian's Lockup", -3253.326f, -6553.112f, 3.195f, -1.0f },
    { "Donnie's Trailer", -2675.446f, -6052.897f, 3.241f, -1.0f },
    { "Robbery site 1 (unnamed)", -2953.502f, -6370.469f, 3.651f, -1.0f },
    { "Robbery site 2 (unnamed)", -2460.859f, -5979.773f, 6.361f, -1.0f },
    { "Robbery site 3 (unnamed, Kingfishers)", -3488.931f, -4487.179f, 8.425f, -1.0f },
    { "Robbery site 4 (unnamed)", -2669.711f, -3594.638f, 18.944f, -1.0f },
    { "Player start area", -3049.000f, -6618.000f, 3.000f, -1.0f },
};

struct PlaceId { unsigned id; const char* label; };
static const PlaceId g_placeIds[] = {
    { 0x40848EAFu, "3-Point Range" },
    { 0x1A31C7F5u, "7th Avenue Garage" },
    { 0x0404506Du, "Alien Range" },
    { 0xB1D2DF11u, "Atlantic Court Garage" },
    { 0x33D5374Fu, "Bayside Apartment" },
    { 0x9EB155FEu, "Bonita Court Garage" },
    { 0xAFB47CADu, "Brian's Lockup" },
    { 0x5EEBE2FEu, "Caledonia Boulevard Garage" },
    { 0x32468987u, "Compound Range" },
    { 0x56EF80E6u, "Cops & Robbers Range" },
    { 0xF6C7BF3Cu, "Donnie's Trailer" },
    { 0xF2202F3Cu, "Dunk's Trailer" },
    { 0x6DE7F4B9u, "Free Fire Range" },
    { 0x6F1DFC45u, "Hook Range" },
    { 0x7612350Fu, "Hunting Range" },
    { 0x4FDF20E8u, "Jason's Keys House" },
    { 0xABD9EF40u, "Loop Range" },
    { 0xDF428BDAu, "Market Range" },
    { 0xCBB82AEEu, "Maryam's House" },
    { 0x1A8BCCCAu, "Maze Range" },
    { 0x42185437u, "NE 15th Street Garage" },
    { 0xF9A969E8u, "Paradise Garage" },
    { 0x48312F2Fu, "Pegassi Residences Garage" },
    { 0x95D1720Au, "Persistence Road Garage" },
    { 0x25DAB739u, "Port Gellhorn Motel" },
    { 0x70DDCD20u, "Port Gellhorn Station Garage" },
    { 0x7B86B5D0u, "Saloon Range" },
    { 0xDB6118B4u, "Shore Court Garage" },
    { 0x05ED16A9u, "Thompson Court Garage" },
    { 0x614FD9E8u, "Vela Rota Drive Garage" },
    { 0x687B69E4u, "Villa Range" },
    { 0xD9449166u, "Zombie Range" },
};
