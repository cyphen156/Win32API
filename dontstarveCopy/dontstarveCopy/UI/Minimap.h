#pragma once
#include "Map.h"

class Minimap : public Map
{
private:
	Vec2D previousLookAt;

protected:
	void OnOpen() override;

public:
	Minimap();
	~Minimap();
	virtual void update();

	void Refresh() override;
};