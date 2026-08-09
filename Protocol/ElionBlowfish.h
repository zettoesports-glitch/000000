#ifndef __ELION_BLOWFISH_H__
#define __ELION_BLOWFISH_H__

#pragma once

#include <cstdint>
#include <cstddef>

// Blowfish block cipher (ECB, block size 8 bytes) compatible with the
// MUBlowfish implementation used by the Elion client.
class ElionBlowfish
{
public:
	enum
	{
		BytesLength = 8,
		KeyLength = 56,
	};

	ElionBlowfish(const uint8_t *key, size_t keyLength);

	// Encrypt or decrypt `size` bytes in place. size must be a multiple of BytesLength.
	bool Encrypt(uint8_t *buffer, size_t size);
	bool Decrypt(uint8_t *buffer, size_t size);

private:
	void Encipher(uint32_t &xl, uint32_t &xr);
	void Decipher(uint32_t &xl, uint32_t &xr);
	bool Process(uint8_t *buffer, size_t size, bool encrypt);

	uint32_t PArray[18];
	uint32_t SBox[4][256];
};

#endif