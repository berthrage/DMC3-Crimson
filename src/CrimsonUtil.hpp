#pragma once
#include <inttypes.h>
#include "../ThirdParty/ImGui/imgui.h"
namespace CrimsonUtil {
int GetPlayerIndexFromAddr(uintptr_t playerPtr);
std::string GetWeaponNameById(uint8 weaponId);
float sexy_clamp(const float val, const float minVal, const float maxVal);
float smoothstep(float edge0, float edge1, float x);
std::uint32_t Uint8toAABBGGRR(uint8 colorUint8[4]);
ImVec4 HexToImVec4(uint32_t hexColor);
std::uint32_t HexToAABBGGRR(uint32_t hex);

struct Quat { float x, y, z, w; };
Quat MatToQuat(const float* m);
void QuatToMat(const Quat& q, float* m);
Quat QuatSlerp(const Quat& a, Quat b, float t);
void BuildRootMatrix(float* m, const float* position, const float* rotationDegrees);


template <typename T>
void ReverseNonNull(std::vector<T*>& vec) {
	// Extract non-null elements
	std::vector<T*> nonNullElements;
	for (T* elem : vec) {
		if (elem != nullptr) {
			nonNullElements.push_back(elem);
		}
	}

	// Reverse the non-null elements
	std::reverse(nonNullElements.begin(), nonNullElements.end());

	// Reinsert the reversed non-null elements back into the original vector
	auto it = nonNullElements.begin();
	for (T*& elem : vec) {
		if (elem != nullptr) {
			elem = *it++;
		}
	}
}

template <typename T>
T lerp(const T& a, const T& b, float t) {
	return a + t * (b - a);
}
}