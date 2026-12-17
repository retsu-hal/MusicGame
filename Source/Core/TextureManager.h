#pragma once
#include "main.h"
#include <string>
#include <unordered_map>
#include <mutex>

class TextureManager
{
private:
	static std::unordered_map<std::wstring, ID3D11ShaderResourceView*> m_Pool;
	static std::mutex m_Mutex;	// 2つのスレッドが同時に m_Pool をさわらないための鍵

	public:
		static ID3D11ShaderResourceView* Load(const wchar_t* filename);
		static void Unload();
};

