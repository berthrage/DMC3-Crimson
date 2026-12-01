// UNSTUPIFY(Disclaimer: by 5%)... POOOF
#include "Core/Core.hpp"
#include "DMC3Input.hpp"
#include "Config.hpp"
#include "Global.hpp"
#include "Vars.hpp"
#include <cstdio>
#include <math.h>
#include "Core/Macros.h"

namespace CrimsonUtil {
int GetPlayerIndexFromAddr(uintptr_t playerPtr) {
    int playerIndexFound = 10; // if none is found then it'll return 10.

    old_for_all(uint8, playerIndex, PLAYER_COUNT) {
        if (playerPtr == crimsonPlayer[playerIndex].playerPtr || playerPtr == crimsonPlayer[playerIndex].clonePtr) {
            playerIndexFound = playerIndex;
        }
    }

    return playerIndexFound;
}

std::string GetWeaponNameById(uint8 weaponId) {
	switch (weaponId) {
	case WEAPON::REBELLION:
		return "Rebellion";
	case WEAPON::CERBERUS:
		return "Cerberus";
	case WEAPON::AGNI_RUDRA:
		return "Agni & Rudra";
	case WEAPON::NEVAN:
		return "Nevan";
	case WEAPON::BEOWULF_DANTE:
		return "Beowulf";
	case WEAPON::EBONY_IVORY:
		return "Ebony & Ivory";
	case WEAPON::SHOTGUN:
		return "Shotgun";
	case WEAPON::ARTEMIS:
		return "Artemis";
	case WEAPON::SPIRAL:
		return "Spiral";
	case WEAPON::KALINA_ANN:
		return "Kalina Ann";
	case WEAPON::YAMATO_VERGIL:
		return "Yamato";
	case WEAPON::BEOWULF_VERGIL:
		return "Beowulf";
	case WEAPON::YAMATO_FORCE_EDGE:
		return "Force Edge";
}

	return "GREVIOUS ERROR";
}

std::uint32_t Uint8toAABBGGRR(uint8 colorUint8[4]) {
    // Combine into AABBGGRR format
    std::uint32_t color = (colorUint8[3] << 24) | (colorUint8[2] << 16) | (colorUint8[1] << 8) | colorUint8[0];
    return color;
}

std::uint32_t HexToAABBGGRR(uint32_t hex) {
	// Map hex to RGBA
	uint8_t r = (hex >> 24) & 0xFF;
	uint8_t g = (hex >> 16) & 0xFF;
	uint8_t b = (hex >> 8) & 0xFF;
	uint8_t a = hex & 0xFF;

	// Convert RGBA to AABBGGRR
	return (a << 24) | (b << 16) | (g << 8) | r;
}

ImVec4 HexToImVec4(uint32_t hexColor) {
	float r = ((hexColor >> 24) & 0xFF) / 255.0f;
	float g = ((hexColor >> 16) & 0xFF) / 255.0f;
	float b = ((hexColor >> 8) & 0xFF) / 255.0f;
	float a = (hexColor & 0xFF) / 255.0f;
	return ImVec4(r, g, b, a);
}

float sexy_clamp(const float val, const float minVal, const float maxVal) {
	return std::max(minVal, std::min(val, maxVal));
}

float smoothstep(float edge0, float edge1, float x) {
	x = sexy_clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
	return x * x * (3 - 2 * x);
}

struct Quat { float x, y, z, w; };

// Row lengths are the scale, the rotation part is read as a transposed column-vector rotation.
Quat MatToQuat(const float* m) {
	float r[9];
	float scale[3];
	for (int i = 0; i < 3; i++) {
		scale[i] = sqrtf(m[i * 4 + 0] * m[i * 4 + 0] + m[i * 4 + 1] * m[i * 4 + 1] + m[i * 4 + 2] * m[i * 4 + 2]);
		if (scale[i] < 1e-8f) {
			scale[i] = 1.0f;
		}
	}
	r[0] = m[0] / scale[0]; r[1] = m[4] / scale[1]; r[2] = m[8] / scale[2];
	r[3] = m[1] / scale[0]; r[4] = m[5] / scale[1]; r[5] = m[9] / scale[2];
	r[6] = m[2] / scale[0]; r[7] = m[6] / scale[1]; r[8] = m[10] / scale[2];
	float trace = r[0] + r[4] + r[8];
	Quat q;
	if (trace > 0.0f) {
		float s = sqrtf(trace + 1.0f) * 2.0f;
		q.w = 0.25f * s;
		q.x = (r[7] - r[5]) / s;
		q.y = (r[2] - r[6]) / s;
		q.z = (r[3] - r[1]) / s;
	}
	else if (r[0] > r[4] && r[0] > r[8]) {
		float s = sqrtf(1.0f + r[0] - r[4] - r[8]) * 2.0f;
		q.w = (r[7] - r[5]) / s;
		q.x = 0.25f * s;
		q.y = (r[1] + r[3]) / s;
		q.z = (r[2] + r[6]) / s;
	}
	else if (r[4] > r[8]) {
		float s = sqrtf(1.0f + r[4] - r[0] - r[8]) * 2.0f;
		q.w = (r[2] - r[6]) / s;
		q.x = (r[1] + r[3]) / s;
		q.y = 0.25f * s;
		q.z = (r[5] + r[7]) / s;
	}
	else {
		float s = sqrtf(1.0f + r[8] - r[0] - r[4]) * 2.0f;
		q.w = (r[3] - r[1]) / s;
		q.x = (r[2] + r[6]) / s;
		q.y = (r[5] + r[7]) / s;
		q.z = 0.25f * s;
	}
	float length = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
	if (length > 1e-8f) {
		q.x /= length; q.y /= length; q.z /= length; q.w /= length;
	}
	else {
		q.x = q.y = q.z = 0.0f; q.w = 1.0f;
	}
	return q;
}

void QuatToMat(const Quat& q, float* m) {
	float r[9];
	r[0] = 1.0f - 2.0f * (q.y * q.y + q.z * q.z);
	r[1] = 2.0f * (q.x * q.y - q.z * q.w);
	r[2] = 2.0f * (q.x * q.z + q.y * q.w);
	r[3] = 2.0f * (q.x * q.y + q.z * q.w);
	r[4] = 1.0f - 2.0f * (q.x * q.x + q.z * q.z);
	r[5] = 2.0f * (q.y * q.z - q.x * q.w);
	r[6] = 2.0f * (q.x * q.z - q.y * q.w);
	r[7] = 2.0f * (q.y * q.z + q.x * q.w);
	r[8] = 1.0f - 2.0f * (q.x * q.x + q.y * q.y);
	m[0] = r[0]; m[1] = r[3]; m[2] = r[6]; m[3] = 0.0f;
	m[4] = r[1]; m[5] = r[4]; m[6] = r[7]; m[7] = 0.0f;
	m[8] = r[2]; m[9] = r[5]; m[10] = r[8]; m[11] = 0.0f;
	m[12] = 0.0f; m[13] = 0.0f; m[14] = 0.0f; m[15] = 1.0f;
}

Quat QuatSlerp(const Quat& a, Quat b, float t) {
	float dot = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
	if (dot < 0.0f) {
		dot = -dot;
		b.x = -b.x; b.y = -b.y; b.z = -b.z; b.w = -b.w;
	}
	Quat out;
	if (dot > 0.9995f) {
		out.x = a.x + (b.x - a.x) * t;
		out.y = a.y + (b.y - a.y) * t;
		out.z = a.z + (b.z - a.z) * t;
		out.w = a.w + (b.w - a.w) * t;
	}
	else {
		float theta = acosf(dot);
		float sinTheta = sinf(theta);
		float wa = sinf((1.0f - t) * theta) / sinTheta;
		float wb = sinf(t * theta) / sinTheta;
		out.x = a.x * wa + b.x * wb;
		out.y = a.y * wa + b.y * wb;
		out.z = a.z * wa + b.z * wb;
		out.w = a.w * wa + b.w * wb;
	}
	float length = sqrtf(out.x * out.x + out.y * out.y + out.z * out.z + out.w * out.w);
	if (length > 1e-8f) {
		out.x /= length; out.y /= length; out.z /= length; out.w /= length;
	}
	else {
		out = a;
	}
	return out;
}

// Row-vector root matrix, rotation X then Y then Z.
void BuildRootMatrix(float* m, const float* position, const float* rotationDegrees) {
	constexpr float DEG_TO_RAD = 3.14159265f / 180.0f;
	float rx = rotationDegrees[0] * DEG_TO_RAD, ry = rotationDegrees[1] * DEG_TO_RAD, rz = rotationDegrees[2] * DEG_TO_RAD;
	float cx = cosf(rx), sx = sinf(rx), cy = cosf(ry), sy = sinf(ry), cz = cosf(rz), sz = sinf(rz);
	m[0] = cy * cz;                  m[1] = cy * sz;                  m[2] = -sy;                m[3] = 0.0f;
	m[4] = sx * sy * cz - cx * sz;   m[5] = sx * sy * sz + cx * cz;   m[6] = sx * cy;            m[7] = 0.0f;
	m[8] = cx * sy * cz + sx * sz;   m[9] = cx * sy * sz - sx * cz;   m[10] = cx * cy;           m[11] = 0.0f;
	m[12] = position[0]; m[13] = position[1]; m[14] = position[2]; m[15] = 1.0f;
}

}
