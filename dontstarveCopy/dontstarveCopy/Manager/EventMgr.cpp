#include "pch.h"
#include "EventMgr.h"
#include "SceneMgr.h"
#include "Scene.h"
#include "Interface/Event/IHittable.h"
#include "EventCallback.h"

EventMgr::EventMgr() {}

EventMgr::~EventMgr() {}

void EventMgr::Execute(const tEvent& event)
{
	EVENT_TYPE evtType = event.eEvent;

	switch (evtType)
	{
	case EVENT_TYPE::CREATE_OBJ:
	{
		Object* newObj = (Object*)event.lParam;
		ObjType objType = (ObjType)event.wParam;

		SceneMgr::GetInst()->GetCurScene()->AddObj(newObj, objType);
		break;
	}
	case EVENT_TYPE::DELETE_OBJ:
	{
		Object* deadObj = (Object*)event.lParam;
		deadObj->SetDead();
		SceneMgr::GetInst()->GetCurScene()->RemoveObj(deadObj);
		m_vecDeadObj.push_back(deadObj);
		break;
	}
	case EVENT_TYPE::CREATE_SCENE:
	{
		EventCallback* callback = (EventCallback*)event.wParam;
		bool isCreated = SceneMgr::GetInst()->CreateScene((SceneType)event.lParam);

		callback->Invoke(event, isCreated);
		break;
	}
	case EVENT_TYPE::CHANGE_SCENE:
	{
		SceneMgr::GetInst()->ChangeScene((SceneType)event.lParam);
		break;
	}
	case EVENT_TYPE::HIT:
	{
		IHittable* target = (IHittable*)event.lParam;
		int damage = (int)event.wParam;

		target->OnHit(damage);
		break;
	}
	}
}

void EventMgr::update()
{
	for (size_t i = 0; i < m_vecDeadObj.size(); ++i)
	{
		delete m_vecDeadObj[i];
	}
	m_vecDeadObj.clear();

	size_t queuedCount = m_vecEvent.size();
	for (size_t i = 0; i < m_vecEvent.size(); ++i)
	{
		Execute(m_vecEvent[i]);
	}

	vector<tEvent> nextFrameInputs;
	for (size_t i = queuedCount; i < m_vecEvent.size(); ++i)
	{
		if (m_vecEvent[i].eEvent != EVENT_TYPE::KEY_INPUT && m_vecEvent[i].eEvent != EVENT_TYPE::MOUSE_MOVE)
		{
			continue;
		}
		nextFrameInputs.push_back(m_vecEvent[i]);
	}
	m_vecEvent.assign(nextFrameInputs.begin(), nextFrameInputs.end());
}

void EventMgr::AddEvent(const tEvent& event)
{
	m_vecEvent.push_back(event);
}