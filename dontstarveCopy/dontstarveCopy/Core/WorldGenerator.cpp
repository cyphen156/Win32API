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

vector<double> WorldGenerator::MakeBiomeGrowthWeights(int weightCount, int maxAdjustPercent)
{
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

void WorldGenerator::ExpandBiome(const POINT& center, int& biomeTiles, BiomeType biome, const vector<double>& growthWeights, vector<vector<Terrain>>& worldMap, vector<POINT>& grownTiles)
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

        if (intY >= 0 && intY < worldHeight && intX >= 0 && intX < worldWidth && !visited[intY][intX])
        {
            visited[intY][intX] = true;

            // 같은 종류라도 물이 아니면 이미 놓인 다른 바이옴의 칸이라 건너뜀
            if (worldMap[intY][intX].getBiomeType() != BiomeType::Water)
            {
                continue;
            }

            worldMap[intY][intX].setBiomeType(biome);
            worldMap[intY][intX].setTileType(biomeDefs[(UINT)biome].tiles[0]);
            placedTiles++;
            grownTiles.push_back({ intX, intY });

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

void WorldGenerator::UndoBiomeGrowth(vector<POINT>& grownTiles, int& biomeTiles, vector<vector<Terrain>>& worldMap)
{
    for (const POINT& tile : grownTiles)
    {
        worldMap[tile.y][tile.x].setBiomeType(BiomeType::Water);
        worldMap[tile.y][tile.x].setTileType(biomeDefs[(UINT)BiomeType::Water].tiles[0]);
    }
    biomeTiles += (int)grownTiles.size();
    grownTiles.clear();
}

unsigned int WorldGenerator::DrawSeed()
{
    LARGE_INTEGER qpc;
    QueryPerformanceCounter(&qpc);
    SetSeed((unsigned int)qpc.QuadPart);
    return seed;
}

bool WorldGenerator::LoadWorldAssets(const World& world)
{
    const vector<vector<Terrain>>& worldMap = world.getTerrains();
    int worldHeight = (int)worldMap.size();
    int worldWidth = (int)worldMap[0].size();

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
                    return false;
                }
            }

            wstring mapPath = PathMgr::GetInst()->GetContentPath();
            mapPath += L"\\Textures\\UI\\Map\\" + tileName + L"\\";
            wstring mapName = L"Map_" + tileName + L"_000.png";
            if (ResourceMgr::GetInst()->LoadTexture(mapName, mapPath + mapName)->GetImage() == nullptr)
            {
                tileDef.tiles[0].texture = nullptr;
                return false;
            }
        }
    }

    return true;
}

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

    int centerY = worldHeight / 2;
    int centerX = worldWidth / 2;

    float landPercentage = 0.35f;
    int maxChangeTile = static_cast<int>(worldHeight * worldWidth * landPercentage);
    vector<int> biomeTileTargets(biomes.size());

    int maxAdjustPercent = (worldWidth == WSREGULAR) ? 40 : 20;   // 바이옴 몫 조정과 성장 가중치가 같이 쓰는 ± 범위(%)

    // 바이옴 몫의 합이 땅 전체보다 작아지지 않게 조정 합이 음수면 다시 뽑음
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

    for (size_t i = 0; i < biomes.size(); ++i)
    {
        biomeTileTargets[i] = (maxChangeTile * (100 + biomeAdjustPercents[i]) + 100 * biomes.size() - 1) / (100 * biomes.size());
    }

    // 조정된 타일 수와 넓이가 같은 기준원의 반지름: 배치 규칙은 바이옴이 방향마다 이 반지름 × 성장 가중치까지 뻗는다고 예측함
    // 성장이 biomeTileTargets를 남은 칸 수로 깎으므로 성장 전에 구해 둠
    vector<double> biomeRadii(biomes.size());
    
    for (size_t i = 0; i < biomes.size(); ++i)
    {
        biomeRadii[i] = sqrt(biomeTileTargets[i] / PI);
    }

    vector<POINT> biomeCenters;
    double spawnRadius = biomeRadii[0];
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

    // 바이옴마다 성장으로 깐 칸: 회귀할 때 이 칸만 물로 되돌림
    vector<vector<POINT>> biomeGrownTiles(biomes.size());
    vector<double> spawnGrowthWeights;
    vector<vector<double>> outerGrowthWeights(biomes.size() - 1);
    bool allBiomesPlaced = false;

    // 1차 회귀: 놓인 바이옴을 모두 되돌리고 중앙 가중치부터 다시
    for (int spawnTry = 0; spawnTry < 5 && allBiomesPlaced == false; ++spawnTry)
    {
        for (size_t i = 0; i < biomeCenters.size(); ++i)
        {
            UndoBiomeGrowth(biomeGrownTiles[i], biomeTileTargets[i], worldMap);
        }
        biomeCenters.resize(1);

        int spawnWeightCount = 11 + rand() % 14;
        spawnGrowthWeights = MakeBiomeGrowthWeights(spawnWeightCount, maxAdjustPercent);

        ExpandBiome(biomeCenters[0], biomeTileTargets[0], biomes[0], spawnGrowthWeights, worldMap, biomeGrownTiles[0]);

        for (size_t i = 1; i < biomes.size(); ++i)
        {
            int weightCount = 11 + rand() % 14;
            outerGrowthWeights[i - 1] = MakeBiomeGrowthWeights(weightCount, maxAdjustPercent);
        }

        // 2차 회귀: 2차·3차를 되돌리고 2차 배치 값부터 다시
        for (int secondTry = 0; secondTry < 10 && allBiomesPlaced == false; ++secondTry)
        {
            for (size_t i = 1; i < biomeCenters.size(); ++i)
            {
                UndoBiomeGrowth(biomeGrownTiles[i], biomeTileTargets[i], worldMap);
            }
            biomeCenters.resize(1);

            // 2차 바이옴 원점 배치
            vector<double> originDistances(biomes.size() - 1);
            for (size_t i = 1; i < biomes.size(); ++i)
            {
                originDistances[i - 1] = spawnRadius + biomeRadii[i];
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
                        double contactDistance = spawnRadius * spawnGrowthWeights[candidateDegree] + biomeRadii[i + 1] * outerGrowthWeights[i][(candidateDegree + 180) % 360];
                        double candidateDistance = min(originDistances[i], contactDistance);
                        double candidateRadian = candidateAngle * PI / 180;
                        POINT origin = { centerX + (int)(cos(candidateRadian) * candidateDistance), centerY + (int)(sin(candidateRadian) * candidateDistance) };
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

            // 2개까지 줄여도 놓지 못하면 2차 회귀
            if (originCount < 2)
            {
                continue;
            }

            for (size_t i = 1; i < biomeCenters.size(); ++i)
            {
                ExpandBiome(biomeCenters[i], biomeTileTargets[i], biomes[i], outerGrowthWeights[i - 1], worldMap, biomeGrownTiles[i]);
            }

            // 3차 바이옴 순차 배치 시작

            // 2차 바이옴 사이에 원점이 생겨서 중간에 끼인형태의 바이옴이 형성되 시각적으로 그냥 평평한데 타일 타입만 다른 케이스를 방지하기 위한 정책
            // 2차 바이옴의 생성에 사용되었던 MST중 가장 긴 거리 방지용 원의 반지름으로 사용함
            double secondRangeRadius = 0;
            for (size_t i = 1; i < biomeCenters.size(); ++i)
            {
                secondRangeRadius = max(secondRangeRadius, hypot(biomeCenters[i].x - centerX, biomeCenters[i].y - centerY));
            }

            // 3차 재시도: 후보가 없으면 그 바이옴 가중치를 다시 뽑고, 합계 50번 실패하면 2차 회귀
            int thirdTries = 0;
            size_t i = biomeCenters.size();
            while (i < biomes.size() && thirdTries < 50)
            {
                const vector<double>& newWeights = outerGrowthWeights[i - 1];
                double reachLeft = 0;
                double reachRight = 0;
                double reachUp = 0;
                double reachDown = 0;
                for (int degree = 0; degree < 360; ++degree)
                {
                    double reach = biomeRadii[i] * newWeights[degree];
                    reachRight = max(reachRight, cos(degree * PI / 180) * reach);
                    reachLeft = max(reachLeft, -cos(degree * PI / 180) * reach);
                    reachDown = max(reachDown, sin(degree * PI / 180) * reach);
                    reachUp = max(reachUp, -sin(degree * PI / 180) * reach);
                }

                // 통과한 칸만 표시: 짝마다 겹침을 허용하는 바이옴이 달라 한 짝에서 떨어진 칸도 다른 짝에서는 통과할 수 있음
                vector<vector<bool>> candidateTiles(worldHeight, vector<bool>(worldWidth, false));
                vector<POINT> candidateOrigins;
                for (size_t p = 1; p < biomeCenters.size(); ++p)
                {
                    const vector<double>& partnerWeights = outerGrowthWeights[p - 1];
                    for (int degree = 0; degree < 360; ++degree)
                    {
                        double contactDistance = biomeRadii[p] * partnerWeights[degree] + biomeRadii[i] * newWeights[(degree + 180) % 360];
                        double nearestDistance = min(biomeRadii[p] + biomeRadii[i], contactDistance);
                        double radian = degree * PI / 180;
                        for (double distance = contactDistance; distance >= nearestDistance; distance -= 1)
                        {
                            POINT origin = { biomeCenters[p].x + (int)(cos(radian) * distance), biomeCenters[p].y + (int)(sin(radian) * distance) };
                            if (origin.x < 0 || origin.x >= worldWidth || origin.y < 0 || origin.y >= worldHeight)
                            {
                                continue;
                            }
                            if (candidateTiles[origin.y][origin.x] || worldMap[origin.y][origin.x].getBiomeType() != BiomeType::Water)
                            {
                                continue;
                            }

                            bool overlapsOther = false;
                            for (size_t b = 0; b < biomeCenters.size(); ++b)
                            {
                                if (b == p)
                                {
                                    continue;
                                }
                                const vector<double>& otherWeights = (b == 0) ? spawnGrowthWeights : outerGrowthWeights[b - 1];
                                double dx = origin.x - biomeCenters[b].x;
                                double dy = origin.y - biomeCenters[b].y;
                                int otherDegree = ((int)lround(atan2(dy, dx) * 180 / PI) + 360) % 360;
                                if (hypot(dx, dy) < biomeRadii[b] * otherWeights[otherDegree] + biomeRadii[i] * newWeights[(otherDegree + 180) % 360])
                                {
                                    overlapsOther = true;
                                    break;
                                }
                            }
                            if (overlapsOther)
                            {
                                continue;
                            }
                            if (hypot(origin.x - centerX, origin.y - centerY) <= secondRangeRadius)
                            {
                                continue;
                            }
                            if (origin.x - reachLeft < 0 || origin.x + reachRight > worldWidth - 1 || origin.y - reachUp < 0 || origin.y + reachDown > worldHeight - 1)
                            {
                                continue;
                            }

                            candidateTiles[origin.y][origin.x] = true;
                            candidateOrigins.push_back(origin);
                        }
                    }
                }

                if (candidateOrigins.empty())
                {
                    ++thirdTries;
                    int weightCount = 11 + rand() % 14;
                    outerGrowthWeights[i - 1] = MakeBiomeGrowthWeights(weightCount, maxAdjustPercent);
                    continue;
                }

                int highDraw = rand();
                int lowDraw = rand();
                biomeCenters.push_back(candidateOrigins[((highDraw << 15) | lowDraw) % candidateOrigins.size()]);
                ExpandBiome(biomeCenters.back(), biomeTileTargets[i], biomes[i], newWeights, worldMap, biomeGrownTiles[i]);
                ++i;
            }
            allBiomesPlaced = (biomeCenters.size() == biomes.size());
        }
    }

    if (allBiomesPlaced == false)
    {
        delete wld;
        return false;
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

    world = wld;

    return true;
}

