#include "pch.h"

#include "Core/WorldGenerator.h"
#include "Core/Biome.h"
#include "Core/Tile.h"
#include "Core/Texture.h"
#include "Core/EnumString.h"
#include "Manager/PathMgr.h"
#include "Manager/ResourceMgr.h"
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <queue>
#include <functional>

#define PI 3.14159265358979323846

unsigned int WorldGenerator::seed = 0;

int WorldGenerator::calcDist(const POINT& a, const POINT& b)
{
    return sqrt(pow(a.y - b.y, 2) + pow(a.x - b.x, 2));
}

// 바이옴의 성장 가능성: 각도(1°)마다 얼마나 뻗으려 하는지의 가중치 표
vector<double> WorldGenerator::MakeBiomeGrowthWeights(int weightCount, int maxAdjustPercent)
{
    // 가중치마다 1 ± maxAdjustPercent% 뽑기
    vector<double> weightDraws(weightCount);
    for (int i = 0; i < weightCount; ++i)
    {
        weightDraws[i] = 1 + (rand() % (2 * maxAdjustPercent + 1) - maxAdjustPercent) / 100.0;
    }

    // 이웃과 1:2:1 평균: 이웃 가중치끼리 값이 확 튀지 않게
    vector<double> anchorWeights(weightCount);
    for (int i = 0; i < weightCount; ++i)
    {
        anchorWeights[i] = (weightDraws[(i + weightCount - 1) % weightCount] + 2 * weightDraws[i] + weightDraws[(i + 1) % weightCount]) / 4;
    }

    vector<double> growthWeights(360);
    double squareMean = 0;
    for (int degree = 0; degree < 360; ++degree)
    {
        int anchorIndex = degree * weightCount / 360;
        double toNextRatio = (degree * weightCount % 360) / 360.0;
        growthWeights[degree] = anchorWeights[anchorIndex] + (anchorWeights[(anchorIndex + 1) % weightCount] - anchorWeights[anchorIndex]) * toNextRatio;
        squareMean += growthWeights[degree] * growthWeights[degree] / 360;
    }

    // 넓이가 몫과 같도록 정규화
    for (int degree = 0; degree < 360; ++degree)
    {
        growthWeights[degree] /= sqrt(squareMean);
    }
    return growthWeights;
}

// Prim 알고리즘 MST
vector<pair<int, int>> WorldGenerator::generateMST(const vector<POINT>& biomeCenters)
{
    int biomecnt = biomeCenters.size();
    vector<bool> isInMST(biomecnt, false);
    vector<int> minDistance(biomecnt, INT_MAX);
    vector<int> prev(biomecnt, -1);
    vector<pair<int, int>> mstEdges;

    minDistance[0] = 0;

    for (int iter = 0; iter < biomecnt; ++iter)
    {
        int currBiome = -1;
        for (int i = 0; i < biomecnt; ++i)
        {
            if (!isInMST[i] && (currBiome == -1 || minDistance[i] < minDistance[currBiome]))
            {
                currBiome = i;
            }
        }

        isInMST[currBiome] = true;

        if (prev[currBiome] != -1)
        {
            mstEdges.push_back({ prev[currBiome], currBiome });
        }

        // 거리 갱신
        for (int next = 0; next < biomecnt; ++next)
        {
            if (!isInMST[next])
            {
                int distance = calcDist(biomeCenters[currBiome], biomeCenters[next]);
                if (distance < minDistance[next])
                {
                    minDistance[next] = distance;
                    prev[next] = currBiome;
                }
            }
        }
    }

    return mstEdges;
}

void WorldGenerator::bfsExpandBiome(const POINT& center, int& biomeTiles, BiomeType biome, vector<vector<Terrain>>& worldMap, int worldWidth, int worldHeight)
{
    std::priority_queue<std::pair<int, std::pair<int, int>>, std::vector<std::pair<int, std::pair<int, int>>>, std::greater<std::pair<int, std::pair<int, int>>>> q;
    std::vector<std::vector<bool>> visited(worldHeight, std::vector<bool>(worldWidth, false));
    q.push({ 0, { center.x, center.y } });  // 중심 좌표에서 시작

    int placedTiles = 0;
    std::vector<std::pair<int, int>> directions = { {1,0}, {-1,0}, {0,1}, {0,-1} }; // 4방향 확장

    // 중심에서 인접한 타일로 확장하는 BFS 루프
    while (!q.empty() && placedTiles < biomeTiles)
    {
        POINT current = { q.top().second.first, q.top().second.second };
        q.pop();

        int intY = current.y;
        int intX = current.x;

        // 월드 경계를 넘지 않도록 범위 검사 추가
        if (intY >= 0 && intY < worldHeight && intX >= 0 && intX < worldWidth && !visited[intY][intX])
        {
            visited[intY][intX] = true;

            // 다른 바이옴 타일일 경우 건너뜀
            if (worldMap[intY][intX].getBiomeType() != BiomeType::Water && worldMap[intY][intX].getBiomeType() != biome)
            {
                continue;
            }

            // 물일 경우에만 타일 배치
            if (worldMap[intY][intX].getBiomeType() == BiomeType::Water)
            {
                worldMap[intY][intX].setBiomeType(biome);
                worldMap[intY][intX].setTileType(biomeDefs[(UINT)biome].tiles[0]);
                placedTiles++;
            }

            // 인접한 타일을 큐에 추가 (경계 내에서만 추가)
            for (const auto& dir : directions)
            {
                POINT nextTile = { intX + dir.first, intY + dir.second };
                if (nextTile.y >= 0 && nextTile.y < worldHeight && nextTile.x >= 0 && nextTile.x < worldWidth && !visited[nextTile.y][nextTile.x])
                {
                    int squaredDistance = (nextTile.y - center.y) * (nextTile.y - center.y) + (nextTile.x - center.x) * (nextTile.x - center.x);
                    q.push({ squaredDistance, { nextTile.x, nextTile.y } });
                }
            }
        }
    }

    biomeTiles -= placedTiles;
}

void WorldGenerator::ExpandBiome(const POINT& center, int& biomeTiles, BiomeType biome, const vector<double>& growthWeights, vector<vector<Terrain>>& worldMap)
{
    int worldHeight = (int)worldMap.size();
    int worldWidth = (int)worldMap[0].size();

    std::priority_queue<std::pair<double, std::pair<int, int>>, std::vector<std::pair<double, std::pair<int, int>>>, std::greater<std::pair<double, std::pair<int, int>>>> q;
    std::vector<std::vector<bool>> visited(worldHeight, std::vector<bool>(worldWidth, false));
    q.push({ 0, { center.x, center.y } });

    int placedTiles = 0;
    std::vector<std::pair<int, int>> directions = { {1,0}, {-1,0}, {0,1}, {0,-1} };

    while (!q.empty() && placedTiles < biomeTiles)
    {
        POINT current = { q.top().second.first, q.top().second.second };
        q.pop();

        int intY = current.y;
        int intX = current.x;

        // 월드 경계를 넘지 않도록 범위 검사 추가
        if (intY >= 0 && intY < worldHeight && intX >= 0 && intX < worldWidth && !visited[intY][intX])
        {
            visited[intY][intX] = true;

            // 다른 바이옴 타일일 경우 건너뜀
            if (worldMap[intY][intX].getBiomeType() != BiomeType::Water && worldMap[intY][intX].getBiomeType() != biome)
            {
                continue;
            }

            // 물일 경우에만 타일 배치
            if (worldMap[intY][intX].getBiomeType() == BiomeType::Water)
            {
                worldMap[intY][intX].setBiomeType(biome);
                worldMap[intY][intX].setTileType(biomeDefs[(UINT)biome].tiles[0]);
                placedTiles++;
            }

            // 인접한 타일을 큐에 추가
            for (const auto& dir : directions)
            {
                POINT nextTile = { intX + dir.first, intY + dir.second };
                if (nextTile.y >= 0 && nextTile.y < worldHeight && nextTile.x >= 0 && nextTile.x < worldWidth && !visited[nextTile.y][nextTile.x])
                {
                    int squaredDistance = (nextTile.y - center.y) * (nextTile.y - center.y) + (nextTile.x - center.x) * (nextTile.x - center.x);
                    double nextTileWeight = growthWeights[((int)lround(atan2(nextTile.y - center.y, nextTile.x - center.x) * 180 / PI) + 360) % 360];
                    q.push({ squaredDistance / (nextTileWeight * nextTileWeight), { nextTile.x, nextTile.y } });
                }
            }
        }
    }

    biomeTiles -= placedTiles;
}

// QPC를 통한 난수 시드 생성
unsigned int WorldGenerator::DrawSeed()
{
    LARGE_INTEGER qpc;
    QueryPerformanceCounter(&qpc);
    SetSeed((unsigned int)qpc.QuadPart);
    return seed;
}

// 월드 생성. 타일을 다 채우지 못한 바이옴이 있으면 실패
bool WorldGenerator::tryGenerateWorld(WorldType worldType, World*& world)
{
    World* wld = new World(worldType, seed);
    wld->SetWorldSize(false);
    vector<vector<Terrain>>& worldMap = wld->getTerrains();

    srand(seed);
    int worldHeight = (int)worldMap.size();
    int worldWidth = (int)worldMap[0].size();

    const std::vector<BiomeType>& requiredBiomes = worldDefs[worldType].biomes;
    int extraBiomeCount = rand() % 5;

    std::vector<BiomeType> biomes;

    biomes.reserve(requiredBiomes.size() + extraBiomeCount);
    biomes.assign(requiredBiomes.begin(), requiredBiomes.end());
    
    for (int i = 0; i < extraBiomeCount; ++i)
    {
        biomes.push_back(requiredBiomes[1 + rand() % (requiredBiomes.size() - 1)]);
    }
    for (size_t i = biomes.size() - 1; i > 1; --i)
    {
        swap(biomes[i], biomes[1 + rand() % i]);
    }

    // 중심좌표
    int centerY = worldHeight / 2;
    int centerX = worldWidth / 2;

    // 바이옴당 타일 수 계산 및 조정
    float landPercentage = 0.35f;
    int maxChangeTile = static_cast<int>(worldHeight * worldWidth * landPercentage);
    vector<int> biomeTileTargets(biomes.size());

    int maxAdjustPercent = (worldWidth == WSREGULAR) ? 40 : 20;   // +- AdjustPercent to Allocated Tile to Biome

    // 바이옴 비중 조정
    vector<int> biomeAdjustPercents(biomes.size());
    int adjustPercentSum = -1;
    while (adjustPercentSum < 0)
    {
        adjustPercentSum = 0;
        for (size_t i = 0; i < biomes.size(); ++i)
        {
            biomeAdjustPercents[i] = rand() % (2 * maxAdjustPercent + 1) - maxAdjustPercent;
            adjustPercentSum += biomeAdjustPercents[i];
        }
    }

    // 조정된 비중을 타일수에 반영
    for (size_t i = 0; i < biomes.size(); ++i)
    {
        biomeTileTargets[i] = (maxChangeTile * (100 + biomeAdjustPercents[i]) + 100 * biomes.size() - 1) / (100 * biomes.size());
    }

    // 바이옴 중심좌표 생성
    vector<POINT> biomeCenters;
    double spawnRadius = sqrt(biomeTileTargets[0] / PI);
    biomeCenters.push_back({ centerX, centerY });

    // 레거시: 외곽 바이옴 전부를 등각 고리에 놓던 배치
    /*
    for (size_t i = 0; i < biomes.size(); ++i)
    {
        POINT newCenter = { centerX, centerY };

        if (i > 0)
        {
            double angle = (i - 1) * 2 * PI / (biomes.size() - 1);
            double distance = spawnRadius + sqrt(biomeTileTargets[i] / PI);
            newCenter.y = centerY + lround(sin(angle) * distance);
            newCenter.x = centerX + lround(cos(angle) * distance);
        }

               biomeCenters.push_back(newCenter); // 중심 추가
    }
    */

    // 중앙 바이옴 성장 가중치 생성
    int spawnWeightCount = 11 + rand() % 14;
    vector<double> spawnGrowthWeights = MakeBiomeGrowthWeights(spawnWeightCount, maxAdjustPercent);

    // 중앙 바이옴 확정
    ExpandBiome(biomeCenters[0], biomeTileTargets[0], biomes[0], spawnGrowthWeights, worldMap);

    // 외곽 바이옴 성장 가중치 생성
    vector<vector<double>> outerGrowthWeights(biomes.size() - 1);
    for (size_t i = 1; i < biomes.size(); ++i)
    {
        int weightCount = 11 + rand() % 14;
        outerGrowthWeights[i - 1] = MakeBiomeGrowthWeights(weightCount, maxAdjustPercent);
    }

    // 2차 바이옴 원점 배치
    vector<double> originDistances(biomes.size() - 1);
    for (size_t i = 1; i < biomes.size(); ++i)
    {
        originDistances[i - 1] = spawnRadius + sqrt(biomeTileTargets[i] / PI);
    }

    int originCount = 2 + rand() % 5;
    originCount = min(originCount, (int)originDistances.size());
    vector<int> gapShares(originCount);
    for (int i = 0; i < originCount; ++i)
    {
        gapShares[i] = rand() + 1;
    }
    double startAngle = rand() % 360;

    vector<double> originAngles;
    for (; originCount >= 2; --originCount)
    {
        vector<double> minAngleGaps(originCount);
        double minAngleSum = 0;
        int shareSum = 0;
        for (int i = 0; i < originCount; ++i)
        {
            double nearDistance = min(originDistances[i], originDistances[(i + 1) % originCount]);
            double farDistance = max(originDistances[i], originDistances[(i + 1) % originCount]);
            minAngleGaps[i] = acos(nearDistance / (2 * farDistance)) * 180 / PI;
            minAngleSum += minAngleGaps[i];
            shareSum += gapShares[i];
        }
        if (minAngleSum >= 360)
        {
            continue;
        }

        biomeCenters.resize(1);
        originAngles.clear();
        double restAngle = 360 - minAngleSum;
        double targetAngle = startAngle;
        for (int i = 0; i < originCount; ++i)
        {
            for (int step = 0; step < 720; ++step)
            {
                double candidateAngle = targetAngle + (step % 2 == 0 ? -step / 2 : (step + 1) / 2);
                if (originAngles.empty() == false && (candidateAngle <= originAngles.back() || candidateAngle >= originAngles.front() + 360))
                {
                    continue;
                }

                int candidateDegree = ((int)lround(candidateAngle) % 360 + 360) % 360;
                double contactDistance = spawnRadius * spawnGrowthWeights[candidateDegree] + sqrt(biomeTileTargets[i + 1] / PI) * outerGrowthWeights[i][(candidateDegree + 180) % 360];
                double candidateDistance = min(originDistances[i], contactDistance);
                double candidateRadian = candidateAngle * PI / 180;
                POINT origin = { centerX + lround(cos(candidateRadian) * candidateDistance), centerY + lround(sin(candidateRadian) * candidateDistance) };
                if (worldMap[origin.y][origin.x].getBiomeType() == biomes[0])
                {
                    continue;
                }
                if (i > 0 && calcDist(biomeCenters.back(), origin) <= max(calcDist(biomeCenters[0], origin), calcDist(biomeCenters[0], biomeCenters.back())))
                {
                    continue;
                }
                if (i >= 2 && i == originCount - 1 && calcDist(biomeCenters[1], origin) <= max(calcDist(biomeCenters[0], origin), calcDist(biomeCenters[0], biomeCenters[1])))
                {
                    continue;
                }

                biomeCenters.push_back(origin);
                originAngles.push_back(candidateAngle);
                break;
            }
            if ((int)originAngles.size() == i)
            {
                break;
            }
            targetAngle += minAngleGaps[i] + restAngle * gapShares[i] / shareSum;
        }
        if ((int)originAngles.size() == originCount)
        {
            break;
        }
    }

    // 2차 바이옴 확정
    for (size_t i = 1; i < biomeCenters.size(); ++i)
    {
        ExpandBiome(biomeCenters[i], biomeTileTargets[i], biomes[i], outerGrowthWeights[i - 1], worldMap);
    }

    // 레거시: 경로 깔기, 외곽 전부 성장, 실패 검사
    /*
    // 경로를 따라 타일 배치
    for (size_t i = 1; i < biomes.size(); ++i)
    {
        POINT start = biomeCenters[i];
        POINT end = biomeCenters[0];

        int deltaY = end.y - start.y;
        int deltaX = end.x - start.x;
        int steps = max(abs(deltaY), abs(deltaX));

        float yIncrement = deltaY / static_cast<float>(steps);
        float xIncrement = deltaX / static_cast<float>(steps);

        float currentY = start.y;
        float currentX = start.x;

        for (int j = 0; j <= steps; ++j)
        {
            int intY = static_cast<int>(currentY);
            int intX = static_cast<int>(currentX);

            if (intY >= 0 && intY < worldHeight && intX >= 0 && intX < worldWidth)
            {
                if (worldMap[intY][intX].getBiomeType() != BiomeType::Water)
                {
                    break;
                }

                worldMap[intY][intX].setBiomeType(biomes[i]);
                worldMap[intY][intX].setTileType(biomeDefs[(UINT)biomes[i]].tiles[0]);
                biomeTileTargets[i]--;
            }

            currentY += yIncrement;
            currentX += xIncrement;
        }
    }

    // 각 바이옴 중심 주변에 타일 배치 (BFS)
    for (size_t i = 1; i < biomes.size(); ++i)
    {
        bfsExpandBiome(biomeCenters[i], biomeTileTargets[i], biomes[i], worldMap, worldWidth, worldHeight);
    }

    for (size_t i = 0; i < biomes.size(); ++i)
    {
        if (biomeTileTargets[i] > 0)
        {
            delete wld;
            return false;
        }
    }
    */

    // 타일 세트 로딩
    for (int y = 0; y < worldHeight; ++y)
    {
        for (int x = 0; x < worldWidth; ++x)
        {
            TileDef& tileDef = tileDefs[(UINT)worldMap[y][x].getTileType()];
            if (tileDef.tiles[0].texture != nullptr)
            {
                continue;
            }
            wstring tileName = EnumString::ToWString(tileDef.type);
            wstring setPath = PathMgr::GetInst()->GetContentPath();
            setPath += L"\\Textures\\Terrain\\" + tileName + L"\\" + tileDef.setName + L"\\";
            for (int index = 0; index < tileDef.tileCount; ++index)
            {
                wchar_t indexName[8] = {};
                swprintf_s(indexName, L"%03d", index);
                wstring texName = tileName + L"_" + tileDef.setName + L"_" + indexName + L".png";
                tileDef.tiles[index].texture = ResourceMgr::GetInst()->LoadTexture(texName, setPath + texName);
                if (tileDef.tiles[index].texture->GetImage() == nullptr)
                {
                    tileDef.tiles[0].texture = nullptr;
                    delete wld;
                    return false;
                }
            }

            wstring mapPath = PathMgr::GetInst()->GetContentPath();
            mapPath += L"\\Textures\\UI\\Map\\" + tileName + L"\\";
            wstring mapName = L"Map_" + tileName + L"_000.png";
            if (ResourceMgr::GetInst()->LoadTexture(mapName, mapPath + mapName)->GetImage() == nullptr)
            {
                tileDef.tiles[0].texture = nullptr;
                delete wld;
                return false;
            }
        }
    }

    world = wld;

    return true;
}
