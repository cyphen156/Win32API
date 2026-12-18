#pragma once
#include <functional>

struct tEvent;

// When the requested event is done, runs the function its owner connected
class EventCallback
{
private:
	function<void(tEvent, bool)> action;	// connected by the owner

public:
	EventCallback(const function<void(tEvent, bool)>& action);

	void Invoke(tEvent request, bool isSucceeded);
};