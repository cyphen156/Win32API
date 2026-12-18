#include "pch.h"
#include "EventCallback.h"
#include "EventMgr.h"

EventCallback::EventCallback(const function<void(tEvent, bool)>& action)
	: action(action)
{
}

void EventCallback::Invoke(tEvent request, bool isSucceeded)
{
	action(request, isSucceeded);
}
