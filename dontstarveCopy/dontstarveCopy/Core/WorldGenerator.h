#pragma once

#include "Terrain.h"
#include "World.h"

class WorldGenerator
{
private:
    static unsigned int seed;

public:
    static unsigned int GetSeed() { return seed; }
    static void SetSeed(unsigned int newSeed) { seed = newSeed; }
    static unsigned int DrawSeed();

private:
    static bool tryGenerateWorld(WorldType worldType, World*& world);

    static int calcDist(const POINT& a, const POINT& b);
    static vector<pair<int, int>> generateMST(const vector<POINT>& biomeCenters);
    static void bfsExpandBiome(const POINT& center, int& biomeTiles, BiomeType biome, vector<vector<Terrain>>& worldMap, int worldWidth, int worldHeight);

    friend class SceneMgr;
};
