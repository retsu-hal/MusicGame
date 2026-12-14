#pragma once


#include "main.h"
#include "Profiler.h"
#include "GameObject.h"	// RemoveGameObject で delete するので完全な型が必要
#include <typeinfo>

// 前方宣言
class Scene;

class Manager
{

private:
	static std::list<GameObject*> m_GameObjects;
	
	static float m_DeltaTime;
	static Scene* m_Scene;
	static Scene* m_NextScene;
	static float m_ChangeSceneTime;

	static bool  m_ShowDebug;			//  F1 のデバッグ画面を出しているか
	static bool  m_DebugChangedMouse;	//  開くときに相対→絶対に変えたか（閉じるとき戻す用）

public:
	static void Init();
	static void Uninit();
	static void Update();
	static void Draw();
	static float GetDeltaTime() { return m_DeltaTime; }
	static void DrawDebugWindow();	//  F1 のデバッグ画面（ImGui）

	static const std::list<GameObject*>& GetAllGameObjects() { return m_GameObjects; }

	template<typename T>
	static T* AddGameObject()
	{
		T* gameObject = nullptr;
		{
			gameObject = new T();
			gameObject->Init();
		}
		m_GameObjects.push_back(gameObject);

		return gameObject;
	}

	static void RemoveGameObject(GameObject* gameobject)
	{
		m_GameObjects.remove(gameobject);
		delete gameobject;
	}

	template<typename T>
	static T* GetGameObject()
	{
		for (GameObject* gameObject : m_GameObjects)
		{
			T* find = dynamic_cast<T*>(gameObject);
			if (find!=nullptr)
			{
				return find;
			}
		}

		return nullptr;
	}

	template<typename T>
	static std::vector<T*>GetGameObjects()
	{
		std::vector<T*> gameObjects;
		for (GameObject* gameObject : m_GameObjects)
		{
			T* find = dynamic_cast<T*>(gameObject);
			if (find != nullptr)
			{
				gameObjects.push_back(find);
			}
		}
		return gameObjects;
	}

	template<typename T>
	static void ChangeScene(float Time=0.0f)
	{
		if(m_NextScene == nullptr)
		{
			m_ChangeSceneTime = Time;
			m_NextScene = new T();
		}
	}
};