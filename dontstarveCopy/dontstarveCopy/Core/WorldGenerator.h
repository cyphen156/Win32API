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

    static bool LoadWorldAssets(const World& world);
private:
    static bool tryGenerateWorld(WorldType worldType, World*& world);

    static int calcDist(const POINT& a, const POINT& b);
    static vector<double> MakeBiomeGrowthWeights(int weightCount, int maxAdjustPercent); // 바이옴의 성장 가능성을 결정짓는 함수로서 이 가중치는 보장되지 않는 경향성을 의미한다.
    static vector<pair<int, int>> generateMST(const vector<POINT>& biomeCenters);
    static void bfsExpandBiome(const POINT& center, int& biomeTiles, BiomeType biome, vector<vector<Terrain>>& worldMap, int worldWidth, int worldHeight);
    static void ExpandBiome(const POINT& center, int& biomeTiles, BiomeType biome, const vector<double>& growthWeights, vector<vector<Terrain>>& worldMap, vector<POINT>& grownTiles);
    static void UndoBiomeGrowth(vector<POINT>& grownTiles, int& biomeTiles, vector<vector<Terrain>>& worldMap);

    friend class SceneMgr;
};
