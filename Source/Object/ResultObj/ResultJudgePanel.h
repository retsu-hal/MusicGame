#pragma once
#include "GameObject.h"
#include <vector>

class ResultJudgePanel : public GameObject
{
private:
	enum PAGE
	{
		PAGE_JUDGE,		
		PAGE_DETAIL,	

		PAGE_MAX
	};

	// ページの部品と、見せるときの透明度のセット
	struct PagePart
	{
		class Polygon2D* polygon;
		float alpha;
	};

	std::vector<PagePart> m_PageParts[PAGE_MAX];	
	int   m_Page = PAGE_JUDGE;						
	float m_Time = 0.0f;						
	class Audio* m_SelectSE = nullptr;			

public:
	void Init() override;
	void Update() override;
};