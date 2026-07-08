#pragma once
#include <cstdint> 
#include <vector>
#include <algorithm>
#include "SF/Maths/Maths.h"
namespace SF {


class Heightmap {
public:
    Heightmap(uint32_t size) : m_Size(size) {
        m_Data.resize(m_Size*m_Size);
    }



    template<typename Func>
    void Generate(Func&& func) {
        for (uint32_t y = 0; y < m_Size; y++)
            for (uint32_t x = 0; x < m_Size; x++)
                m_Data[y * m_Size + x] = func(x, y);
    }

    Maths::Vec4& Get(uint32_t x, uint32_t y) { return m_Data[y * m_Size + x]; }
    const Maths::Vec4& Get(uint32_t x, uint32_t y) const { return m_Data[y * m_Size + x]; }
	uint32_t Size() {return m_Size;}

	Maths::Vec4 LinearSample(float fx, float fy) const {
		// Clamp input coordinates
		fx = std::clamp(fx, 0.0f, static_cast<float>(m_Size - 1));
		fy = std::clamp(fy, 0.0f, static_cast<float>(m_Size - 1));
    
		int x0 = static_cast<int>(floorf(fx));
		int y0 = static_cast<int>(floorf(fy));
		int x1 = std::min(x0 + 1, (int)m_Size - 1);
		int y1 = std::min(y0 + 1, (int)m_Size - 1);
    
		float sx = fx - x0;
		float sy = fy - y0;
    
		const Maths::Vec4 & A = Get(x0, y0);
		const Maths::Vec4 & B = Get(x1, y0);
		const Maths::Vec4 & C = Get(x0, y1);
		const Maths::Vec4 & D = Get(x1, y1);
    
		Maths::Vec4 AB = A + (B - A) * sx;
		Maths::Vec4 CD = C + (D - C) * sx;
		Maths::Vec4 result = AB + (CD - AB) * sy;
    
		return result;
	}
    
private:
    std::vector<Maths::Vec4> m_Data;
    uint32_t m_Size = 0;
};



}