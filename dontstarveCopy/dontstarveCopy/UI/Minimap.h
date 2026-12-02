#pragma once
#include "Map.h"

class Minimap : public Map
{
private:

public:
	Minimap();
	~Minimap();

	virtual void update();
};