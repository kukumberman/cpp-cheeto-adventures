#pragma once
#include <string>
#include <cryptopp/base64.h>

using namespace CryptoPP;

class Cipher
{
	std::string m_Key;

public:
	Cipher(std::string key)
	{
		m_Key = key;
	}

	void Update(std::string key)
	{
		m_Key = key;
	}

	std::string Encrypt(std::string data)
	{
		return Base64Encode(Xor(data, m_Key));
	}

	std::string Decrypt(std::string data)
	{
		return Xor(Base64Decode(data), m_Key);
	}

	static std::string Xor(std::string data, std::string key)
	{
		std::string buffer = data;

		for (size_t i = 0; i < data.size(); i++)
		{
			buffer[i] ^= key[i % key.size()];
		}

		return buffer;
	}

	static std::string Base64Encode(std::string data)
	{
		std::string encoded;
		StringSource ss(data, true, new Base64Encoder(new StringSink(encoded)));
		return encoded;
	}

	static std::string Base64Decode(std::string data)
	{
		std::string decoded;
		StringSource ss(data, true, new Base64Decoder(new StringSink(decoded)));
		return decoded;
	}
};
